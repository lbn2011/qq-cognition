#include "qq/core/runtime.hpp"
#include "qq/core/identity.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <algorithm>
#include <array>
#include <atomic>
#include <deque>
#include <map>

namespace qq::core {
namespace {
Error unavailable() { return {"AUTHORITY_UNAVAILABLE","Runtime owner is not ready",false,{}}; }
bool same_scope(const Scope& a,const Scope& b) { return a.account_id==b.account_id&&a.scene_id==b.scene_id; }
bool terminal(const Job& job) { return job.state!="queued"&&job.state!="running"; }
Budget bounded(Budget a,const Budget& b) {
  a.max_model_calls=std::min(a.max_model_calls,b.max_model_calls); a.max_input_tokens=std::min(a.max_input_tokens,b.max_input_tokens);
  a.max_output_tokens=std::min(a.max_output_tokens,b.max_output_tokens); a.max_tool_attempts=std::min(a.max_tool_attempts,b.max_tool_attempts);
  a.max_children=std::min(a.max_children,b.max_children); a.max_depth=std::min(a.max_depth,b.max_depth); a.max_wall_ms=std::min(a.max_wall_ms,b.max_wall_ms); return a;
}
}
struct Runtime::Impl : std::enable_shared_from_this<Impl> {
  struct Actor {
    Scope scope; bool queued=false,running=false,overflow=false,commit_busy=false;
    std::vector<NormalizedEvent> events;
    std::deque<Job> deferred;
    std::optional<Id> active;
    std::deque<std::shared_ptr<boost::asio::steady_timer>> writers;
  };
  struct Control { AuthContext auth; std::stop_source stop; Id root; };
  boost::asio::strand<boost::asio::any_io_executor> owner;
  IRuntimeRepository& repository; IStateRepository& state; IMemoryService& memory; ICognition& cognition; IClock& clock;
  Scheduler& scheduler; BudgetLedger& ledger; RuntimeOptions options; DeliveryEngine delivery;
  std::atomic<bool> accepting{false}; bool started=false;
  OwnerLease lease; std::stop_source stop;
  std::map<Id,Actor> actors;
  std::map<Id,Control> controls;
  std::map<Id,std::size_t> families;
  std::shared_ptr<boost::asio::steady_timer> maintenance;
  Impl(boost::asio::any_io_executor ex,IRuntimeRepository& r,IStateRepository& s,IMemoryService& m,ICognition& c,IPlatformSender& p,IClock& k,Scheduler& q,BudgetLedger& l,RuntimeOptions o)
    :owner(boost::asio::make_strand(std::move(ex))),repository(r),state(s),memory(m),cognition(c),clock(k),scheduler(q),ledger(l),options(std::move(o)),delivery(r,p,k){}
  CommandContext command(const AuthContext& auth,std::string verb,const Id& key,const Json& value) const {
    const std::array<std::string,3> identity={std::move(verb),key,auth.principal_id};
    const std::array<std::string,1> fingerprint={value.dump()};
    auto id="runtime-"+tuple_sha256(identity);
    return {lease,auth,id,id,tuple_sha256(fingerprint),std::min(lease.expires_at,clock.now_utc()+std::chrono::seconds{5})};
  }
  void shutdown() {
    accepting.store(false); stop.request_stop();
    for(auto& [id,control]:controls) {control.stop.request_stop(); ledger.cancel(id); scheduler.cancel(id);}
    for(auto& [id,actor]:actors) { (void)id; for(const auto& waiter:actor.writers) waiter->cancel(); }
    if(maintenance) maintenance->cancel();
  }
  void inspect(const Error& error) { if(error.code=="OWNER_LOST") shutdown(); }
  Task<Status> enter(Actor& actor,std::stop_token token) {
    while(actor.commit_busy&&!token.stop_requested()) {
      auto timer=std::make_shared<boost::asio::steady_timer>(owner,Tick::max()); actor.writers.push_back(timer);
      std::stop_callback cancel{token,[ex=owner,timer]{boost::asio::post(ex,[timer]{timer->cancel();});}};
      boost::system::error_code ec; co_await timer->async_wait(boost::asio::redirect_error(boost::asio::use_awaitable,ec));
      std::erase(actor.writers,timer);
    }
    if(token.stop_requested()) co_return Error{"CANCELLED","Scene commit cancelled",false,{}};
    actor.commit_busy=true; co_return std::monostate{};
  }
  void leave(Actor& actor) { actor.commit_busy=false; if(!actor.writers.empty()) actor.writers.front()->cancel(); }
  struct Guard { Impl* self; Actor* actor; ~Guard(){if(actor) self->leave(*actor);} void release(){if(actor){self->leave(*actor);actor=nullptr;}} };
  Actor* actor(const Scope& scope) {
    auto it=actors.find(scope.scene_id); if(it!=actors.end()) return &it->second;
    if(actors.size()>=options.max_scenes) return nullptr;
    Actor value; value.scope=scope; return &actors.emplace(scope.scene_id,std::move(value)).first->second;
  }
  Task<Result<IdentitySnapshot>> identity(const AuthContext& auth) {
    auto result=co_await state.get(auth,options.identity_key);
    if(auto* error=std::get_if<Error>(&result)) co_return *error;
    try {
      auto record=std::get<StateRecord>(std::move(result));
      auto snapshot=record.payload.get<IdentitySnapshot>();
      if(record.revision!=snapshot.revision) co_return Error{"REVISION_CONFLICT","Identity projection is inconsistent",false,{}};
      co_return snapshot;
    } catch(const std::exception&) {co_return Error{"VALIDATION_ERROR","Invalid identity snapshot",false,{}};}
  }
  Task<Result<SceneState>> fresh(const Job& job,const AuthContext& auth,std::stop_token token) {
    if(!accepting.load()||token.stop_requested()) co_return Error{"CANCELLED","Job cancelled",false,{}};
    if(auto status=ledger.check(job.job_id);auto* error=std::get_if<Error>(&status)) co_return *error;
    auto current=co_await repository.get_scene(auth,job.spec.scope);
    if(auto* error=std::get_if<Error>(&current)) {inspect(*error); co_return *error;}
    auto scene=std::get<SceneState>(std::move(current));
    if(scene.epoch!=job.spec.scene_epoch||scene.policy.revision!=job.spec.policy_revision) co_return Error{"STALE_EPOCH","Scene changed during job",false,{}};
    auto snapshot=co_await identity(auth);
    if(auto* error=std::get_if<Error>(&snapshot)) co_return *error;
    if(std::get<IdentitySnapshot>(snapshot).revision!=job.spec.identity_revision) co_return Error{"STALE_EPOCH","Identity changed during job",false,{}};
    if(token.stop_requested()||!accepting.load()) co_return Error{"CANCELLED","Job cancelled",false,{}};
    auto evidence=co_await memory.validate_evidence(auth,job.spec.scope,job.spec.evidence_refs,"generation");
    if(auto* error=std::get_if<Error>(&evidence)) co_return *error;
    if(auto status=ledger.check(job.job_id);auto* error=std::get_if<Error>(&status)) co_return *error;
    if(token.stop_requested()||!accepting.load()) co_return Error{"CANCELLED","Job cancelled",false,{}};
    co_return scene;
  }
  Task<Status> transition(Job& job,std::string next,const AuthContext& auth) {
    auto context=command(auth,"transition",job.job_id+":"+next,Json{{"job",job.job_id},{"revision",format_revision(job.revision)},{"state",next}});
    auto result=co_await repository.transition_job(context,job.job_id,job.revision,std::move(next));
    if(auto* error=std::get_if<Error>(&result)) {inspect(*error); co_return *error;}
    job=std::get<CommitResult<Job>>(std::move(result)).value; co_return std::monostate{};
  }
  void retire(const Id& id) {
    auto it=controls.find(id); if(it==controls.end()) return;
    const auto root=it->second.root; controls.erase(it);
    auto family=families.find(root);
    if(family!=families.end()&&--family->second==0) {families.erase(family); ledger.retire(root);}
  }
  Task<Status> admit(Job job,const AuthContext& auth,std::optional<Id> parent={}) {
    auto* target=actor(job.spec.scope); if(!target) co_return Error{"QUEUE_FULL","Scene actor capacity is full",true,{}};
    if(controls.contains(job.job_id)) co_return std::monostate{};
    if(controls.size()>=96||target->deferred.size()>=16) co_return Error{"QUEUE_FULL","Runtime job queue is full",true,{}};
    Status reserve;
    Id root=job.job_id;
    if(parent) {
      auto found=controls.find(*parent); if(found==controls.end()) co_return Error{"BUDGET_EXHAUSTED","Parent job reservation ended",false,{}};
      root=found->second.root; reserve=ledger.child(*parent,job.job_id,job.spec.budget,job.spec.deadline_at);
    } else reserve=ledger.root(job.job_id,job.spec.budget,job.spec.deadline_at,job.spec.kind);
    if(auto* error=std::get_if<Error>(&reserve)) co_return *error;
    controls.emplace(job.job_id,Control{auth,{},root}); ++families[root];
    target->deferred.push_back(std::move(job)); co_return std::monostate{};
  }
  Task<Status> silence(const SceneState& scene,Revision watermark,std::string reason) {
    ParticipationDecision decision{"observe",{std::move(reason)},"Observed without autonomous effects",{}};
    auto ctx=command(options.auth,"observe-silence",scene.scope.scene_id+":"+format_revision(scene.epoch),Json{{"epoch",format_revision(scene.epoch)},{"watermark",format_revision(watermark)},{"decision",decision}});
    auto result=co_await repository.observe(ctx,scene.scope,scene.epoch,watermark,decision,scene.affect);
    if(auto* error=std::get_if<Error>(&result)) {inspect(*error); co_return *error;}
    co_return std::monostate{};
  }
  Task<Status> wake(const Scope& scope) {
    auto* target=actor(scope); if(!target) co_return Error{"QUEUE_FULL","Scene capacity is full",true,{}};
    if(!accepting.load()||target->running||target->queued) co_return std::monostate{};
    target->queued=true;
    if(!target->events.empty()) {
      auto current=co_await repository.get_scene(options.auth,scope);
      if(auto* error=std::get_if<Error>(&current)) {target->queued=false; inspect(*error); co_return *error;}
      auto scene=std::get<SceneState>(std::move(current));
      const auto last=std::max_element(target->events.begin(),target->events.end(),[](const auto& a,const auto& b){return a.sequence<b.sequence;})->sequence;
      const bool actionable=std::any_of(target->events.begin(),target->events.end(),[](const auto& e){return e.identity_strength=="strong"&&e.event_kind=="message";});
      if(!actionable||target->overflow) {
        auto entered=co_await enter(*target,stop.get_token());
        if(auto* error=std::get_if<Error>(&entered)) {target->queued=false; co_return *error;}
        Guard guard{this,target};
        auto status=co_await silence(scene,last,target->overflow?"budget":"uncertain");
        if(std::holds_alternative<std::monostate>(status)) {std::erase_if(target->events,[&](const auto& e){return e.sequence<=last;});target->overflow=false;}
        target->queued=false; co_return status;
      }
      auto snapshot=co_await identity(options.auth);
      if(auto* error=std::get_if<Error>(&snapshot)) {target->queued=false; co_return *error;}
      JobSpec spec; spec.kind="foreground";spec.scope=scope;spec.scene_epoch=scene.epoch;spec.identity_revision=std::get<IdentitySnapshot>(snapshot).revision;
      spec.policy_revision=scene.policy.revision;spec.budget=scene.policy.foreground;spec.deadline_at=clock.now_utc()+std::chrono::milliseconds{spec.budget.max_wall_ms};
      // Text is untrusted context; no command or tool interpretation occurs here.
      spec.question="Respond to the current authorized scene event window";
      auto context=command(options.auth,"event-job",scope.scene_id+":"+format_revision(scene.epoch)+":"+format_revision(lease.fence),Json(spec));
      auto created=co_await repository.create_job(context,spec);
      if(auto* error=std::get_if<Error>(&created)) {target->queued=false;inspect(*error);co_return *error;}
      auto job=std::get<CommitResult<Job>>(std::move(created)).value;
      if(!terminal(job)) {
        auto admitted=co_await admit(job,options.auth);
        if(auto* error=std::get_if<Error>(&admitted)) {target->queued=false;co_return *error;}
        // Foreground precedes deferred scene-local background work.
        auto found=std::find_if(target->deferred.begin(),target->deferred.end(),[&](const auto& j){return j.job_id==job.job_id;});
        if(found!=target->deferred.end()) std::rotate(target->deferred.begin(),found,std::next(found));
      }
    }
    if(target->deferred.empty()) {target->queued=false;co_return std::monostate{};}
    auto job=target->deferred.front(); target->deferred.pop_front();
    auto queued=scheduler.enqueue(job);
    if(auto* error=std::get_if<Error>(&queued)) {target->deferred.push_front(std::move(job));target->queued=false;co_return *error;}
    co_return std::monostate{};
  }
  void append(Actor& target,const NormalizedEvent& event) {
    if(std::any_of(target.events.begin(),target.events.end(),[&](const auto& e){return e.event_id==event.event_id;})) return;
    target.events.push_back(event);
    if(target.events.size()>32) {target.events.erase(target.events.begin());target.overflow=true;}
    if(target.active) {auto it=controls.find(*target.active);if(it!=controls.end()){it->second.stop.request_stop();ledger.cancel(it->first);}}
  }
  Task<Result<AppendEventResult>> ingest(IngressEvent event) {
    if(!accepting.load()) co_return unavailable();
    if(auto valid=validate_ingress(event);auto* error=std::get_if<Error>(&valid)) co_return *error;
    auto* target=actor(event.scope);
    if(target) {auto entered=co_await enter(*target,stop.get_token());if(auto* error=std::get_if<Error>(&entered))co_return *error;}
    Guard guard{this,target};
    if(!accepting.load()) co_return unavailable();
    auto context=command(options.auth,"ingest",event.event_id,Json(event));
    auto result=co_await repository.append_event(context,event);
    if(auto* error=std::get_if<Error>(&result)) {inspect(*error);co_return *error;}
    auto accepted=std::get<AppendEventResult>(result);
    if(accepted.disposition!="inserted") co_return accepted;
    if(target) append(*target,accepted.event);
    guard.release();
    if(target) {auto status=co_await wake(event.scope);(void)status;}
    else {auto status=co_await silence(accepted.scene,accepted.event.sequence,"budget");(void)status;}
    co_return accepted;
  }
  Task<Result<DecisionContext>> context(const Job& job,const AuthContext& auth,std::stop_token token) {
    auto scene=co_await fresh(job,auth,token);
    if(auto* error=std::get_if<Error>(&scene)) co_return *error;
    auto snapshot=co_await identity(auth);
    if(auto* error=std::get_if<Error>(&snapshot)) co_return *error;
    DecisionContext out;out.job=job;out.scene=std::get<SceneState>(std::move(scene));out.identity=std::get<IdentitySnapshot>(std::move(snapshot));
    if(auto* target=actor(job.spec.scope)) for(const auto& event:target->events) if(event.identity_strength=="strong"&&event.event_kind=="message") out.events.push_back(event);
    MemoryQuery query;query.scope=job.spec.scope;query.text=job.spec.question;query.use=MemoryUse::generation;query.limit=8;query.echo_depth=2;query.echo_items=16;
    auto evidence=co_await memory.query(auth,query,token);
    if(auto* value=std::get_if<EvidenceBundle>(&evidence)) out.evidence=*value;
    else co_return std::get<Error>(evidence);
    for(const auto& ref:job.spec.artifact_refs) {
      auto stored=co_await state.get(auth,StateKey{"active_artifact",ref.key.artifact_id,ref.key.scope});
      if(auto* error=std::get_if<Error>(&stored)) co_return *error;
      try {
        const auto& record=std::get<StateRecord>(stored);auto artifact=record.payload.get<ActiveArtifact>();
        if(record.revision!=ref.revision||artifact.revision!=ref.revision||artifact.key.artifact_id!=ref.key.artifact_id||artifact.key.artifact_kind!=ref.key.artifact_kind||artifact.key.scope.has_value()!=ref.key.scope.has_value()||(artifact.key.scope&&!same_scope(*artifact.key.scope,*ref.key.scope))) co_return Error{"STALE_EVIDENCE","Artifact revision changed",false,{}};
        out.active_artifacts.push_back(std::move(artifact));
      }catch(const std::exception&){co_return Error{"VALIDATION_ERROR","Invalid active artifact",false,{}};}
    }
    auto checked=co_await fresh(job,auth,token);if(auto* error=std::get_if<Error>(&checked))co_return *error;
    co_return out;
  }
  Task<Status> followups(const Job& parent,const AuthContext& auth,const std::vector<JobSpec>& proposals) {
    std::size_t index=0;
    for(auto spec:proposals) {
      auto available=ledger.remaining(parent.job_id);if(auto* error=std::get_if<Error>(&available))co_return *error;
      if(!same_scope(spec.scope,parent.spec.scope)) co_return Error{"FORBIDDEN","Follow-up scope cannot expand",false,{}};
      spec.budget=bounded(spec.budget,std::get<Budget>(available));spec.deadline_at=std::min(spec.deadline_at,parent.spec.deadline_at);
      spec.parent_id=parent.job_id;spec.scene_epoch=parent.spec.scene_epoch;spec.identity_revision=parent.spec.identity_revision;spec.policy_revision=parent.spec.policy_revision;
      auto ctx=command(auth,"child-job",parent.job_id+":"+std::to_string(index++),Json(spec));
      auto result=co_await repository.create_job(ctx,spec);if(auto* error=std::get_if<Error>(&result)){inspect(*error);co_return *error;}
      auto job=std::get<CommitResult<Job>>(std::move(result)).value;
      auto status=co_await admit(job,auth,parent.job_id);
      if(auto* error=std::get_if<Error>(&status)){auto cancelled=co_await transition(job,"cancelled",auth);(void)cancelled;co_return *error;}
    }
    co_return std::monostate{};
  }
  Task<Status> effects(const Job& job,const AuthContext& auth,const std::vector<MemoryCandidate>& proposals,const std::vector<JobSpec>& next,std::stop_token token) {
    for(std::size_t index=0;index<proposals.size();++index) {
      auto valid=co_await fresh(job,auth,token);if(auto* error=std::get_if<Error>(&valid))co_return *error;
      const auto& candidate=proposals[index];
      if(!same_scope(candidate.scope,job.spec.scope))co_return Error{"FORBIDDEN","Memory proposal scope cannot expand",false,{}};
      auto ctx=command(auth,"memory-proposal",job.job_id+":"+std::to_string(index),Json(candidate));
      auto result=co_await memory.propose(ctx,candidate);if(auto* error=std::get_if<Error>(&result))co_return *error;
    }
    co_return co_await followups(job,auth,next);
  }
  Task<Status> perform(Job& job,Actor& target,const AuthContext& auth,std::stop_token token) {
    auto running=co_await transition(job,"running",auth);if(auto* error=std::get_if<Error>(&running))co_return *error;
    auto prepared=co_await context(job,auth,token);if(auto* error=std::get_if<Error>(&prepared))co_return *error;
    auto snapshot=std::get<DecisionContext>(std::move(prepared));
    if(job.spec.kind!="foreground") {
      auto result=co_await cognition.execute(job,snapshot,token);if(auto* error=std::get_if<Error>(&result))co_return *error;
      auto entered=co_await enter(target,token);if(auto* error=std::get_if<Error>(&entered))co_return *error;Guard guard{this,&target};
      auto valid=co_await fresh(job,auth,token);if(auto* error=std::get_if<Error>(&valid))co_return *error;
      auto output=std::get<JobResult>(std::move(result));
      Json checked=output;(void)checked;
      co_return co_await effects(job,auth,output.memory_proposals,output.followups,token);
    }
    auto result=co_await cognition.decide(snapshot,token);if(auto* error=std::get_if<Error>(&result))co_return *error;
    auto entered=co_await enter(target,token);if(auto* error=std::get_if<Error>(&entered))co_return *error;Guard guard{this,&target};
    auto valid=co_await fresh(job,auth,token);if(auto* error=std::get_if<Error>(&valid))co_return *error;
    auto output=std::get<CognitionResult>(std::move(result));Json checked=output;(void)checked;
    Revision watermark=snapshot.scene.watermark;for(const auto& event:target.events)if(event.sequence<=job.spec.scene_epoch)watermark=std::max(watermark,event.sequence);
    auto ctx=command(auth,"observe",job.job_id,Json{{"epoch",format_revision(job.spec.scene_epoch)},{"watermark",format_revision(watermark)},{"decision",output.decision},{"affect",output.affect}});
    auto observed=co_await repository.observe(ctx,job.spec.scope,job.spec.scene_epoch,watermark,output.decision,output.affect);
    if(auto* error=std::get_if<Error>(&observed)){inspect(*error);co_return *error;}
    std::erase_if(target.events,[&](const auto& event){return event.sequence<=watermark;});
    auto applied=co_await effects(job,auth,output.memory_proposals,output.followups,token);if(auto* error=std::get_if<Error>(&applied))co_return *error;
    guard.release();
    if(output.draft&&output.decision.action=="speak") {
      auto final=co_await fresh(job,auth,token);if(auto* error=std::get_if<Error>(&final))co_return *error;
      const auto& draft=*output.draft;
      if(!same_scope(draft.scope,job.spec.scope)||draft.scene_epoch!=job.spec.scene_epoch||draft.identity_revision!=job.spec.identity_revision||draft.policy_revision!=job.spec.policy_revision||draft.observed_watermark!=watermark)co_return Error{"STALE_EPOCH","Draft stamps do not match observed snapshot",false,{}};
      auto send=co_await delivery.deliver(command(auth,"deliver",draft.draft_id,Json(draft)),draft,token);
      if(auto* error=std::get_if<Error>(&send)){inspect(*error);co_return *error;}
    }
    co_return std::monostate{};
  }
  Task<void> process(Job job) {
    auto* target=actor(job.spec.scope);if(!target){scheduler.finish(job.job_id);retire(job.job_id);co_return;}
    target->queued=false;target->running=true;target->active=job.job_id;
    auto found=controls.find(job.job_id);if(found==controls.end()){target->running=false;target->active.reset();scheduler.finish(job.job_id);co_return;}
    const auto auth=found->second.auth;const auto token=found->second.stop.get_token();
    Status result;
    try {result=co_await perform(job,*target,auth,token);}catch(const std::exception&){result=Error{"INTERNAL_ERROR","Runtime job failed safely",false,{}};}
    if(auto* error=std::get_if<Error>(&result))inspect(*error);
    if(!terminal(job)&&accepting.load()) {
      auto next=std::holds_alternative<std::monostate>(result)?"completed":token.stop_requested()?"cancelled":"failed";
      auto changed=co_await transition(job,next,auth);(void)changed;
    }
    target->running=false;target->active.reset();scheduler.finish(job.job_id);retire(job.job_id);
    if(accepting.load()){auto status=co_await wake(job.spec.scope);(void)status;}
  }
  Task<void> dispatch() {
    while(!stop.stop_requested()) {
      auto result=co_await scheduler.wait(stop.get_token());if(std::holds_alternative<Error>(result))break;
      auto self=shared_from_this();
      boost::asio::co_spawn(owner,process(std::get<Job>(std::move(result))),[self](std::exception_ptr error){if(error)self->shutdown();});
    }
  }
  Task<Status> recover_events() {
    auto result=co_await repository.pending_events(options.auth,128);if(auto* error=std::get_if<Error>(&result))co_return *error;
    for(const auto& event:std::get<std::vector<NormalizedEvent>>(result))if(auto* target=actor(event.scope))append(*target,event);
    co_return std::monostate{};
  }
  Task<Status> run(std::stop_token external) {
    if(started)co_return Error{"INVALID_STATE","Runtime already started",false,{}};started=true;
    if(options.max_scenes==0||options.max_scenes>1024||options.lease_duration<std::chrono::seconds{3}||options.maintenance_interval<std::chrono::milliseconds{1})co_return Error{"VALIDATION_ERROR","Invalid runtime bounds",false,{}};
    auto self=shared_from_this();std::stop_callback cancellation{external,[self]{boost::asio::post(self->owner,[self]{self->shutdown();});}};
    auto acquired=co_await repository.acquire_owner(options.instance_id,clock.now_utc()+options.lease_duration);
    if(auto* error=std::get_if<Error>(&acquired))co_return *error;lease=std::get<OwnerLease>(std::move(acquired));
    auto recovered=co_await delivery.recover(command(options.auth,"recovery",format_revision(lease.fence),Json::object()));if(auto* error=std::get_if<Error>(&recovered))co_return *error;
    auto pending=co_await recover_events();if(auto* error=std::get_if<Error>(&pending))co_return *error;
    if(external.stop_requested()||stop.stop_requested())co_return Error{"CANCELLED","Runtime start cancelled",false,{}};
    accepting.store(true);
    boost::asio::co_spawn(owner,dispatch(),[self](std::exception_ptr error){if(error)self->shutdown();});
    for(auto& [id,target]:actors){(void)id;auto status=co_await wake(target.scope);(void)status;}
    auto renewal=clock.now_tick()+options.lease_duration/3;
    maintenance=std::make_shared<boost::asio::steady_timer>(owner);
    while(!stop.stop_requested()) {
      maintenance->expires_after(options.maintenance_interval);boost::system::error_code ec;co_await maintenance->async_wait(boost::asio::redirect_error(boost::asio::use_awaitable,ec));
      if(stop.stop_requested())break;
      if(clock.now_tick()>=renewal) {
        auto renewed=co_await repository.renew_owner(lease,clock.now_utc()+options.lease_duration);
        if(auto* error=std::get_if<Error>(&renewed)){shutdown();co_return *error;}
        lease=std::get<OwnerLease>(std::move(renewed));renewal=clock.now_tick()+options.lease_duration/3;
      }
      auto restored=co_await recover_events();if(auto* error=std::get_if<Error>(&restored)){inspect(*error);if(!accepting.load())co_return *error;}
      for(auto& [id,target]:actors){(void)id;if(!target.running&&!target.queued){auto status=co_await wake(target.scope);(void)status;}}
    }
    shutdown();co_return std::monostate{};
  }
  Task<Result<Job>> submit(AuthContext auth,CreateJobRequest request,Id request_id,Id idempotency) {
    if(!accepting.load())co_return unavailable();
    try{Json checked=request;(void)checked;}catch(const std::exception&){co_return Error{"VALIDATION_ERROR","Invalid job request",false,{}};}
    const auto separator=request.scene_id.find(":group:");const auto private_separator=request.scene_id.find(":private:");
    const auto split=separator==std::string::npos?private_separator:separator;if(split==std::string::npos)co_return Error{"VALIDATION_ERROR","Invalid canonical scene",false,{}};
    Scope scope{request.scene_id.substr(0,split),request.scene_id};
    auto scene=co_await repository.get_scene(auth,scope);if(auto* error=std::get_if<Error>(&scene))co_return *error;
    auto snapshot=co_await identity(auth);if(auto* error=std::get_if<Error>(&snapshot))co_return *error;
    const auto& current=std::get<SceneState>(scene);
    const auto cap=request.kind=="foreground"?current.policy.foreground:request.kind=="deep"?current.policy.deep:current.policy.background;
    auto budget=bounded(request.budget,cap);if(Json(budget)!=Json(request.budget))co_return Error{"BUDGET_EXHAUSTED","Requested job exceeds current scene policy",false,{}};
    if(request.kind!="foreground"&&current.policy.proactive_paused)co_return Error{"FORBIDDEN","Proactive work is paused",false,{}};
    JobSpec spec{request.kind,scope,current.epoch,std::get<IdentitySnapshot>(snapshot).revision,current.policy.revision,budget,std::min(request.deadline_at,clock.now_utc()+std::chrono::milliseconds{budget.max_wall_ms}),request.question,{},{},{},request.curiosity_gap};
    auto ctx=command(auth,"submit",idempotency,Json(request));ctx.request_id=std::move(request_id);ctx.idempotency_key=std::move(idempotency);
    auto created=co_await repository.create_job(ctx,spec);if(auto* error=std::get_if<Error>(&created)){inspect(*error);co_return *error;}
    auto job=std::get<CommitResult<Job>>(std::move(created)).value;if(terminal(job))co_return job;
    auto admitted=co_await admit(job,auth);if(auto* error=std::get_if<Error>(&admitted))co_return *error;
    auto status=co_await wake(scope);if(auto* error=std::get_if<Error>(&status))co_return *error;co_return job;
  }
  Task<Result<Job>> cancel(AuthContext auth,Id id,Revision revision,Id request_id,Id idempotency) {
    if(!accepting.load())co_return unavailable();
    auto current=co_await repository.get_job(auth,id);if(auto* error=std::get_if<Error>(&current))co_return *error;
    auto job=std::get<Job>(std::move(current));
    if(job.revision!=revision)co_return Error{"REVISION_CONFLICT","Stale cancellation revision",false,job.revision};
    if(terminal(job))co_return Error{"INVALID_STATE","Terminal job cannot be cancelled",false,job.revision};
    auto ctx=command(auth,"cancel",id,Json{{"revision",format_revision(revision)}});ctx.request_id=std::move(request_id);ctx.idempotency_key=std::move(idempotency);
    auto result=co_await repository.transition_job(ctx,id,revision,"cancelled");if(auto* error=std::get_if<Error>(&result)){inspect(*error);co_return *error;}
    if(auto it=controls.find(id);it!=controls.end())it->second.stop.request_stop();ledger.cancel(id);scheduler.cancel(id);
    co_return std::get<CommitResult<Job>>(std::move(result)).value;
  }
};
Runtime::Runtime(boost::asio::any_io_executor ex,IRuntimeRepository& r,IStateRepository& s,IMemoryService& m,ICognition& c,IPlatformSender& p,IClock& k,Scheduler& q,BudgetLedger& l,RuntimeOptions o):impl_(std::make_shared<Impl>(std::move(ex),r,s,m,c,p,k,q,l,std::move(o))){}
Runtime::~Runtime(){auto self=impl_;boost::asio::post(self->owner,[self]{self->shutdown();});}
Task<Result<AppendEventResult>> Runtime::ingest(const IngressEvent& event){auto self=impl_;co_return co_await boost::asio::co_spawn(self->owner,self->ingest(event),boost::asio::use_awaitable);}
Task<Result<Job>> Runtime::submit(const AuthContext& auth,const CreateJobRequest& request,const Id& request_id,const Id& idempotency){auto self=impl_;co_return co_await boost::asio::co_spawn(self->owner,self->submit(auth,request,request_id,idempotency),boost::asio::use_awaitable);}
Task<Result<Job>> Runtime::cancel(const AuthContext& auth,const Id& id,Revision revision,const Id& request_id,const Id& idempotency){auto self=impl_;co_return co_await boost::asio::co_spawn(self->owner,self->cancel(auth,id,revision,request_id,idempotency),boost::asio::use_awaitable);}
Task<Status> Runtime::start(std::stop_token stop){auto self=impl_;co_return co_await boost::asio::co_spawn(self->owner,self->run(stop),boost::asio::use_awaitable);}
bool Runtime::ready()const noexcept{return impl_->accepting.load();}
}
