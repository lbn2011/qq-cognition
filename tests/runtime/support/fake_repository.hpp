#pragma once
#include "qq/core/identity.hpp"
#include "fake_clock.hpp"
#include <map>
#include <algorithm>
#include <set>
namespace qq::test {
// Test-only durable boundary: keep this object across runtime restarts. No service implementation.
struct FakeRepository final : IRuntimeRepository {
  FakeClock& clock;
  OwnerLease owner{"fixture-owner",1,Instant{std::chrono::seconds{1700003600}}};
  std::map<Id,SceneState> scenes;
  std::map<Id,NormalizedEvent> events;
  std::map<Id,Job> jobs;
  std::map<Id,DeliveryIntent> deliveries;
  std::vector<std::string> journal;
  std::set<Id> deleted;
  bool fail_renew=false, fail_receipt=false;
  Revision identity_revision=1;
  explicit FakeRepository(FakeClock& c):clock(c) {}
  static Error error(std::string code) { return {std::move(code),"Fixture repository rejected operation",false,{}};
    }
  static bool allowed(const AuthContext& a,const Scope& s) {
    return std::find(a.allowed_scenes.begin(),a.allowed_scenes.end(),s.scene_id)!=a.allowed_scenes.end();
  }
  bool fenced(const CommandContext& c) const { return c.owner.fence==owner.fence && c.owner.instance_id==owner.instance_id && owner.expires_at>clock.now_utc();
    }
  SceneState& scene(const Scope& s) {
    auto [it,inserted]=scenes.try_emplace(s.scene_id);
    if(inserted) {
      auto& v=it->second;
    v.scope=s;
    v.scene_kind=s.scene_id.find(":group:")!=std::string::npos?"group":"private";
      v.revision=1;
    v.policy.revision=1;
    v.policy.min_speak_interval_ms=1000;
      v.policy.foreground={2,8192,1024,2,1,1,20000};
    v.policy.deep={4,16384,4096,4,2,2,60000};
    v.policy.background=v.policy.foreground;
      v.affect.half_life_ms=600000;
    v.affect.updated_at=clock.now_utc();
    }
    return it->second;
  }
  Task<Result<OwnerLease>> acquire_owner(Id id,Instant expires) override { owner.instance_id=std::move(id);
    owner.expires_at=expires;
    co_return owner;
    }
  Task<Result<OwnerLease>> renew_owner(const OwnerLease& lease,Instant expires) override {
    if(fail_renew || lease.fence!=owner.fence) co_return error("OWNER_LOST");
    owner.expires_at=expires;
    co_return owner;
  }
  Task<Result<AppendEventResult>> append_event(const CommandContext& c,const IngressEvent& e) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    if(!allowed(c.auth,e.scope)) co_return error("NOT_FOUND");
    if(auto v=core::validate_ingress(e);std::holds_alternative<Error>(v)) co_return std::get<Error>(v);
    auto& s=scene(e.scope);
    auto it=events.find(e.event_id);
    if(it!=events.end()) co_return AppendEventResult{it->second.payload_sha256==e.payload_sha256?"duplicate":"conflict",it->second,s};
    Json json=e;
    json["revision"]="1";
    json["sequence"]=format_revision(++s.epoch);
    auto n=json.get<NormalizedEvent>();
    events.emplace(e.event_id,n);
    ++s.revision;
    journal.push_back("append:"+e.event_id);
    co_return AppendEventResult{"inserted",n,s};
  }
  Task<Result<SceneState>> get_scene(const AuthContext& a,const Scope& s) override {
    if(!allowed(a,s)) co_return error("NOT_FOUND");
    co_return scene(s);
  }
  Task<Result<std::vector<NormalizedEvent>>> pending_events(const AuthContext& a,std::uint32_t limit) override {
    std::vector<NormalizedEvent> out;
    for(const auto& [id,e]:events) { (void)id;
    if(allowed(a,e.scope) && e.sequence>scene(e.scope).watermark && out.size()<limit) out.push_back(e);
    }
    std::sort(out.begin(),out.end(),[](const auto& x,const auto& y){return x.sequence<y.sequence;});
    co_return out;
  }
  Task<Result<CommitResult<SceneState>>> observe(const CommandContext& c,const Scope& scope,Revision epoch,Revision watermark,const ParticipationDecision& d,const AffectState& affect) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    auto& s=scene(scope);
    if(epoch!=s.epoch) co_return error("STALE_EPOCH");
    s.watermark=watermark;
    s.last_decision=d;
    s.affect=affect;
    ++s.revision;
    journal.push_back("observe:"+scope.scene_id);
    co_return CommitResult<SceneState>{s,false};
  }
  Task<Result<CommitResult<SceneState>>> change_policy(const CommandContext&,const Scope&,Revision,const ScenePolicyPatch&) override { co_return error("UNAVAILABLE");
    }
  Task<Result<CommitResult<Job>>> create_job(const CommandContext& c,const JobSpec& spec) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    if(!allowed(c.auth,spec.scope)) co_return error("NOT_FOUND");
    auto id="job-"+c.idempotency_key;
    if(jobs.contains(id)) co_return CommitResult<Job>{jobs.at(id),true};
    Job j{id,1,spec,"queued",false,clock.now_utc(),clock.now_utc(),{}, {}};
    jobs.emplace(id,j);
    journal.push_back("job:"+id);
    co_return CommitResult<Job>{j,false};
  }
  Task<Result<Job>> get_job(const AuthContext& a,const Id& id) override {
    if(!jobs.contains(id) || !allowed(a,jobs.at(id).spec.scope)) co_return error("NOT_FOUND");
    co_return jobs.at(id);
  }
  Task<Result<CommitResult<Job>>> transition_job(const CommandContext& c,const Id& id,Revision rev,std::string state) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    if(!jobs.contains(id)) co_return error("NOT_FOUND");
    auto& j=jobs.at(id);
    if(j.revision!=rev) co_return Error{"REVISION_CONFLICT","Stale job",false,j.revision};
    if(j.state!="queued" && j.state!="running") co_return Error{"INVALID_STATE","Terminal job",false,j.revision};
    j.state=std::move(state);
    ++j.revision;
    j.updated_at=clock.now_utc();
    j.cancellation_requested=j.state=="cancelled";
    co_return CommitResult<Job>{j,false};
  }
  Task<Result<CommitResult<DeliveryIntent>>> admit_delivery(const CommandContext& c,const ReplyDraft& d) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    if(!allowed(c.auth,d.scope)) co_return error("NOT_FOUND");
    auto& s=scene(d.scope);
    if(d.scene_epoch!=s.epoch || d.observed_watermark!=s.watermark || d.policy_revision!=s.policy.revision || d.identity_revision!=identity_revision) co_return error("STALE_DRAFT");
    if(d.expires_at<=clock.now_utc()) co_return error("DEADLINE_EXCEEDED");
    if(d.reply_to && deleted.contains(*d.reply_to)) co_return error("SOURCE_DELETED");
    for(const auto& e:d.evidence_refs) if(deleted.contains(e.id)) co_return error("SOURCE_DELETED");
    if(s.activity.cooldown_until && *s.activity.cooldown_until>clock.now_utc()) co_return error("COOLDOWN");
    auto id="intent-"+d.draft_id;
    if(deliveries.contains(id)) co_return CommitResult<DeliveryIntent>{deliveries.at(id),true};
    DeliveryIntent intent{id,1,d,"admitted",{},clock.now_utc(),clock.now_utc()};
    for(std::uint32_t i=0;i<d.messages.size();++i) intent.message_receipts.push_back({i,"pending-"+std::to_string(i),"pending",clock.now_utc(),{}, {}});
    deliveries.emplace(id,intent);
    journal.push_back("admit:"+id);
    co_return CommitResult<DeliveryIntent>{intent,false};
  }
  Task<Result<CommitResult<DeliveryIntent>>> mark_sending(const CommandContext& c,const Id& id,Revision rev,std::uint32_t index,const Id& attempt) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    auto& d=deliveries.at(id);
    if(d.revision!=rev) co_return error("REVISION_CONFLICT");
    auto& r=d.message_receipts.at(index);
    if(r.state!="pending") co_return error("INVALID_STATE");
    r.state="sending";
    r.attempt_id=attempt;
    ++d.revision;
    d.state="sending";
    journal.push_back("sending:"+attempt);
    co_return CommitResult<DeliveryIntent>{d,false};
  }
  Task<Result<CommitResult<DeliveryIntent>>> record_receipt(const CommandContext& c,const Id& id,Revision rev,const MessageReceipt& receipt) override {
    if(!fenced(c)) co_return error("OWNER_LOST");
    if(fail_receipt) co_return error("UNAVAILABLE");
    auto& d=deliveries.at(id);
    auto& old=d.message_receipts.at(receipt.message_index);
    if(old.attempt_id==receipt.attempt_id && old.state==receipt.state) co_return CommitResult<DeliveryIntent>{d,true};
    if(d.revision!=rev) co_return error("REVISION_CONFLICT");
    if(old.state!="sending" && !(old.state=="pending" && receipt.state=="cancelled")) co_return error("INVALID_STATE");
    old=receipt;
    ++d.revision;
    d.updated_at=clock.now_utc();
    journal.push_back("receipt:"+receipt.state);
    auto& s=scene(d.draft.scope);
    if(receipt.state=="accepted" || receipt.state=="unknown") {
      s.activity.recent.push_back({id,receipt.message_index,receipt.state,receipt.at,d.draft.messages.at(receipt.message_index),"visible"});
      if(receipt.state=="accepted") s.activity.last_accepted_at=receipt.at;
    else s.activity.last_unknown_at=receipt.at;
      s.activity.cooldown_until=receipt.at+std::chrono::milliseconds{s.policy.min_speak_interval_ms};
    ++s.revision;
    }
    std::size_t accepted=0,rejected=0,active=0,unknown=0;
    for(const auto& r:d.message_receipts) { accepted+=r.state=="accepted";
    rejected+=r.state=="rejected";
    active+=r.state=="pending" || r.state=="sending";
    unknown+=r.state=="unknown";
    }
    d.state=unknown?"unknown":active?"sending":accepted==d.message_receipts.size()?"delivered":accepted?"partial":rejected?"failed":"cancelled";
    co_return CommitResult<DeliveryIntent>{d,false};
  }
  Task<Result<DeliveryIntent>> get_delivery(const AuthContext&,const Id& id) override {
    if(!deliveries.contains(id)) co_return error("NOT_FOUND");
    co_return deliveries.at(id);
  }
  Task<Result<std::vector<DeliveryIntent>>> pending_deliveries(const AuthContext&,std::uint32_t limit) override {
    std::vector<DeliveryIntent> out;
    for(const auto& [id,d]:deliveries) { (void)id;
    if((d.state=="admitted" || d.state=="sending") && out.size()<limit) out.push_back(d);
    } co_return out;
  }
};
}
