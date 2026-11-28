#include "detail.hpp"
namespace qq::cognition {
namespace {
struct Slot {
  std::atomic_uint32_t& count;
  bool admitted;
  Slot(std::atomic_uint32_t& value,std::uint32_t maximum):count(value),admitted(value.fetch_add(1)<maximum) { if(!admitted) count.fetch_sub(1); }
  ~Slot() { if(admitted) count.fetch_sub(1); }
};
bool fits(const Budget& a,const Budget& b) {
  return a.max_model_calls<=b.max_model_calls&&a.max_input_tokens<=b.max_input_tokens&&a.max_output_tokens<=b.max_output_tokens&&a.max_tool_attempts<=b.max_tool_attempts&&a.max_children<=b.max_children&&a.max_depth<=b.max_depth&&a.max_wall_ms<=b.max_wall_ms;
}
}
Service::Service(IModelClient& model,IMemoryService& memory,IClock& clock,Config config)
 :model_(model),memory_(memory),clock_(clock),config_(std::move(config)) {
  if(config_.max_context_bytes<1024||config_.max_context_bytes>65536||config_.max_foreground_inflight==0||config_.max_background_inflight==0||config_.max_followups>2||config_.draft_ttl_ms==0)
    throw std::invalid_argument("Invalid bounded cognition configuration");
}
Task<Result<CognitionResult>> Service::decide(const DecisionContext& c,std::stop_token stop) {
  using namespace detail;
  try {
    if(auto invalid=invalid_context(c,c.job,clock_,stop)) co_return *invalid;
    if(c.job.spec.kind!="foreground"&&c.job.spec.kind!="deep") co_return failure("INVALID_JOB_KIND","Decision entry accepts foreground or deep work only.");
    const bool foreground=c.job.spec.kind=="foreground";
    Slot slot(foreground?foreground_inflight_:background_inflight_,foreground?config_.max_foreground_inflight:config_.max_background_inflight);
    if(!slot.admitted) co_return failure("CAPACITY_EXHAUSTED","Cognition lane is at its bounded capacity.");
    auto prepared_result=co_await prepare(memory_,clock_,c,config_,stop);
    if(std::holds_alternative<Error>(prepared_result)) co_return std::get<Error>(prepared_result);
    auto prepared=std::get<Prepared>(std::move(prepared_result));
    auto result=quiet(c,clock_.now_utc(),"no_relevance"); result.affect=prepared.affect;
    const bool direct=addressed(c,config_);
    if(c.scene.policy.proactive_paused&&!direct) { result.decision.reason_codes={"paused"}; co_return result; }
    if(cooling_down(c.scene,clock_.now_utc())) { result.decision.reason_codes={"cooldown"}; co_return result; }
    if(c.job.spec.budget.max_model_calls==0||c.job.spec.budget.max_input_tokens==0||c.job.spec.budget.max_output_tokens==0||c.job.spec.budget.max_wall_ms==0) { result.decision.reason_codes={"budget"}; co_return result; }
    auto completed=co_await complete(model_,memory_,clock_,c,std::move(prepared),config_,false,stop);
    if(std::holds_alternative<Error>(completed)) co_return std::get<Error>(completed);
    auto completion=std::get<Completion>(std::move(completed)); const auto& value=completion.value;
    auto refs=checked_refs(value.at("evidence_refs"),completion.prepared);
    if(std::holds_alternative<Error>(refs)) co_return std::get<Error>(refs);
    auto proposals=checked_proposals(value,completion.prepared,c,config_,clock_.now_utc());
    if(std::holds_alternative<Error>(proposals)) co_return std::get<Error>(proposals);
    result.memory_proposals=std::get<std::vector<MemoryCandidate>>(std::move(proposals));
    result.decision.summary=value.at("summary").get<std::string>(); result.decision.evidence_refs=std::get<std::vector<EvidenceRef>>(refs);
    result.affect=completion.prepared.affect;
    const bool relevant=value.at("relevance").get<double>()>=config_.relevance_threshold;
    const bool interested=value.at("interest").get<double>()>=config_.interest_threshold;
    const bool committed=value.at("commitment").get<double>()>=config_.interest_threshold;
    const bool interruption_ok=value.at("interruption").get<double>()<=config_.interruption_ceiling;
    const bool uncertain=value.at("uncertain").get<bool>()||value.at("confidence").get<double>()<config_.confidence_threshold;
    const bool engaged=relevant&&(direct||interested||committed)&&interruption_ok;
    if(!engaged) { result.decision.reason_codes={"no_relevance"}; result.memory_proposals.clear(); co_return result; }
    result.decision.reason_codes={direct?"direct_address":committed?"commitment":"topic_interest"};
    // Affect is a bounded, scene-local proposal based only on this authorized turn.
    if(!completion.prepared.document.at("events").empty()) {
      result.affect.valence=std::clamp(result.affect.valence+std::clamp(value.at("valence").get<double>()-result.affect.valence,-.15,.15),-1.0,1.0);
      result.affect.arousal=std::clamp(result.affect.arousal+std::clamp(value.at("arousal").get<double>()-result.affect.arousal,-.15,.15),0.0,1.0);
      result.affect.confidence=std::min(.8,value.at("confidence").get<double>());
      result.affect.updated_at=clock_.now_utc(); result.affect.evidence_refs=result.decision.evidence_refs;
      for(const auto& ref:completion.prepared.permitted) if(ref.kind=="event") { append_ref(result.affect.evidence_refs,ref); if(result.affect.evidence_refs.size()>=16) break; }
    }
    result.followups=followups(value,c,completion.remaining,config_,false);
    for(auto& follow:result.followups) follow.evidence_refs=result.decision.evidence_refs;
    if(uncertain) { result.decision.action=result.followups.empty()?"observe":"investigate"; result.decision.reason_codes={"uncertain"}; }
    else if(value.at("action")=="speak") {
      ReplyDraft draft; draft.draft_id=c.job.job_id+":draft"; draft.revision=1; draft.scope=c.scene.scope; draft.scene_epoch=c.scene.epoch;
      draft.observed_watermark=c.scene.watermark; draft.identity_revision=c.identity.revision; draft.policy_revision=c.scene.policy.revision;
      draft.evidence_refs=result.decision.evidence_refs; draft.messages=value.at("messages").get<std::vector<OutboundMessage>>();
      draft.expires_at=std::min(c.job.spec.deadline_at,clock_.now_utc()+std::chrono::milliseconds{config_.draft_ttl_ms}); draft.summary=result.decision.summary;
      if(!completion.prepared.document.at("events").empty()) draft.reply_to=completion.prepared.document.at("events").back().at("ref").at("id").get<Id>();
      result.draft=std::move(draft); result.decision.action="speak";
    } else result.decision.action=result.followups.empty()?"observe":"investigate";
    if(auto invalid=invalid_context(c,c.job,clock_,stop)) co_return *invalid;
    (void)Json(result); co_return result;
  } catch(const std::exception&) { co_return detail::failure("INVALID_COGNITION_RESULT","Cognition failed closed on malformed context or proposal."); }
}
Task<Result<JobResult>> Service::execute(const Job& job,const DecisionContext& c,std::stop_token stop) {
  using namespace detail;
  try {
    if(auto invalid=invalid_context(c,job,clock_,stop)) co_return *invalid;
    if(job.spec.kind=="foreground"||job.spec.kind=="deep") co_return failure("INVALID_JOB_KIND","Foreground and deep work use the decision entry.");
    Slot slot(background_inflight_,config_.max_background_inflight);
    if(!slot.admitted) co_return failure("CAPACITY_EXHAUSTED","Background cognition capacity is bounded.");
    if(c.scene.policy.proactive_paused&&!addressed(c,config_)) co_return failure("PAUSED","Autonomous cognition is paused in this scene.");
    auto prepared=co_await prepare(memory_,clock_,c,config_,stop);
    if(std::holds_alternative<Error>(prepared)) co_return std::get<Error>(prepared);
    auto completed=co_await complete(model_,memory_,clock_,c,std::get<Prepared>(std::move(prepared)),config_,true,stop);
    if(std::holds_alternative<Error>(completed)) co_return std::get<Error>(completed);
    auto completion=std::get<Completion>(std::move(completed)); const auto& value=completion.value;
    auto refs=checked_refs(value.at("evidence_refs"),completion.prepared); if(std::holds_alternative<Error>(refs)) co_return std::get<Error>(refs);
    auto proposals=checked_proposals(value,completion.prepared,c,config_,clock_.now_utc()); if(std::holds_alternative<Error>(proposals)) co_return std::get<Error>(proposals);
    JobResult result; result.summary=value.at("summary").get<std::string>(); result.evidence_refs=std::get<std::vector<EvidenceRef>>(std::move(refs));
    result.memory_proposals=std::get<std::vector<MemoryCandidate>>(std::move(proposals)); result.followups=followups(value,c,completion.remaining,config_,true);
    for(auto& follow:result.followups) follow.evidence_refs=result.evidence_refs;
    if(value.contains("evolution_candidate")) {
      auto proposal=value.at("evolution_candidate").get<EvolutionProposal>();
      if(!proposal.scope||!same_scope(*proposal.scope,c.scene.scope)||!proposal.target.scope||!same_scope(*proposal.target.scope,c.scene.scope)) co_return failure("UNSAFE_SOURCE","Evolution proposals cannot globalize scene evidence.");
      auto proof=checked_refs(Json(proposal.evidence_refs),completion.prepared); if(std::holds_alternative<Error>(proof)) co_return std::get<Error>(proof);
      bool external=false;
      for(const auto& ref:proposal.evidence_refs) for(const auto& memory:completion.prepared.memories) if(ref.kind=="memory"&&memory.memory_id==ref.id&&memory.revision==ref.revision&&!memory.inferred&&memory.status==MemoryStatus::supported&&
        (memory.kind==MemoryKind::raw_event||memory.kind==MemoryKind::attributed_fact)&&std::any_of(memory.attribution.begin(),memory.attribution.end(),[&](const auto& actor){return actor!=config_.bot_id;})&&
        std::any_of(memory.source_refs.begin(),memory.source_refs.end(),[](const auto& source){return source.kind=="event";})) external=true;
      if(!external) co_return failure("UNSAFE_SOURCE","Evolution requires an independent externally attributed outcome or correction.");
      const auto active=std::find_if(c.active_artifacts.begin(),c.active_artifacts.end(),[&](const auto& artifact){return Json(artifact.key)==Json(proposal.target)&&artifact.revision==proposal.base_revision;});
      if(active==c.active_artifacts.end()) co_return failure("REVISION_CONFLICT","Evolution proposal baseline is no longer active.");
      if(proposal.artifact_kind=="scheduling"&&!fits(proposal.payload.at("curiosity_budget").get<Budget>(),c.scene.policy.background)) co_return failure("BUDGET_EXHAUSTED","Scheduling evolution exceeds configured ceilings.");
      auto authorization=co_await memory_.validate_evidence(completion.prepared.auth,c.scene.scope,proposal.evidence_refs,"evaluation");
      if(std::holds_alternative<Error>(authorization)) co_return std::get<Error>(authorization);
      if(std::find(config_.holdout_ids.begin(),config_.holdout_ids.end(),proposal.holdout_id)==config_.holdout_ids.end()) co_return failure("UNKNOWN_HOLDOUT","A trusted registered holdout is required.");
      EvolutionCandidate candidate; candidate.candidate_id=job.job_id+":candidate:1"; candidate.revision=1;
      candidate.scope=proposal.scope; candidate.target=proposal.target; candidate.artifact_kind=proposal.artifact_kind; candidate.base_revision=proposal.base_revision;
      candidate.payload=std::move(proposal.payload); candidate.evidence_refs=std::move(proposal.evidence_refs); candidate.holdout_id=std::move(proposal.holdout_id);
      candidate.summary=std::move(proposal.summary); candidate.state="proposed";
      result.evolution_candidate=std::move(candidate);
    }
    if(auto invalid=invalid_context(c,job,clock_,stop)) co_return *invalid;
    (void)Json(result); co_return result;
  } catch(const std::exception&) { co_return detail::failure("INVALID_COGNITION_RESULT","Specialist proposal failed closed."); }
}
}
