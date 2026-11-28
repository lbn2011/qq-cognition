#include "detail.hpp"
namespace qq::cognition::detail {
std::optional<Error> invalid_context(const DecisionContext& c,const Job& job,IClock& clock,std::stop_token stop) {
  if(stop.stop_requested()||job.cancellation_requested) return failure("CANCELLED","Cognition cancelled before use.");
  if(clock.now_utc()>=job.spec.deadline_at) return failure("DEADLINE_EXCEEDED","Cognition deadline expired.");
  if(job.state!="running"||job.job_id!=c.job.job_id||job.revision!=c.job.revision||!same_scope(job.spec.scope,c.scene.scope)||
     job.spec.scene_epoch!=c.scene.epoch||job.spec.identity_revision!=c.identity.revision||job.spec.policy_revision!=c.scene.policy.revision)
    return failure("REVISION_CONFLICT","Cognition context no longer matches its admitted job.");
  if(c.events.size()>32||c.active_artifacts.size()>16) return failure("INVALID_CONTEXT","Context bounds exceeded.");
  try { (void)Json(job.spec); (void)Json(c.scene.policy); (void)Json(c.identity); (void)Json(c.scene.affect); }
  catch(const std::exception&) { return failure("INVALID_CONTEXT","Malformed trusted context."); }
  for(const auto& ref:job.spec.artifact_refs) {
    if(std::none_of(c.active_artifacts.begin(),c.active_artifacts.end(),[&](const auto& a){return Json(a.key)==Json(ref.key)&&a.revision==ref.revision;}))
      return failure("REVISION_CONFLICT","Active artifact changed before cognition.");
  }
  return {};
}
bool addressed(const DecisionContext& c,const Config& config) {
  if(c.scene.scene_kind=="private") return true;
  for(const auto& event:c.events) if(same_scope(event.scope,c.scene.scope)&&event.account_id==c.scene.scope.account_id&&event.sequence<=c.scene.watermark&&event.author_id!=config.bot_id)
    for(const auto& segment:event.segments) if(segment.type=="mention"&&segment.target_id==config.bot_id) return true;
  return false;
}
bool cooling_down(const SceneState& scene,Instant now) {
  if(scene.activity.cooldown_until&&now<*scene.activity.cooldown_until) return true;
  auto last=scene.activity.last_accepted_at;
  if(scene.activity.last_unknown_at&&(!last||*scene.activity.last_unknown_at>*last)) last=scene.activity.last_unknown_at;
  for(const auto& record:scene.activity.recent) if((record.outcome=="accepted"||record.outcome=="unknown")&&(!last||record.recorded_at>*last)) last=record.recorded_at;
  return last&&now<*last+std::chrono::milliseconds{scene.policy.min_speak_interval_ms};
}
CognitionResult quiet(const DecisionContext& c,Instant now,std::string reason) {
  CognitionResult result; result.decision={"observe",{std::move(reason)},"Observe without interrupting.",{}};
  result.affect=decay_affect(c.scene.affect,now); return result;
}
namespace {
void keys(const Json& j,const std::set<std::string>& required,const std::set<std::string>& optional={}) {
  if(!j.is_object()) throw std::invalid_argument("Expected object");
  for(const auto& key:required) if(!j.contains(key)) throw std::invalid_argument("Missing terminal field");
  for(auto it=j.begin();it!=j.end();++it) if(!required.contains(it.key())&&!optional.contains(it.key())) throw std::invalid_argument("Unexpected terminal field");
}
void text(const Json& value,std::size_t maximum,bool allow_empty=false) {
  if(!value.is_string()||value.get_ref<const std::string&>().size()>maximum||(!allow_empty&&value.get_ref<const std::string&>().empty())) throw std::invalid_argument("Invalid bounded text");
}
void array(const Json& value,std::size_t maximum) { if(!value.is_array()||value.size()>maximum) throw std::invalid_argument("Invalid bounded list"); }
}
void strict_terminal(const Json& j,bool specialist) {
  if(specialist) keys(j,{"summary","evidence_refs","memory_proposals","followups"},{"evolution_candidate"});
  else keys(j,{"action","summary","relevance","interest","commitment","interruption","confidence","uncertain","valence","arousal","evidence_refs","messages","followups"},{"gap","memory_proposals"});
  text(j.at("summary"),specialist?1024:240);
  array(j.at("evidence_refs"),16); (void)j.at("evidence_refs").get<std::vector<EvidenceRef>>();
  array(j.at("followups"),2);
  for(const auto& follow:j.at("followups")) {
    keys(follow,{"kind","question"},{"gap"}); text(follow.at("question"),512);
    const auto kind=follow.at("kind").get<std::string>();
    if(kind!="deep"&&kind!="recall"&&kind!="research"&&kind!="consolidate"&&kind!="critique"&&kind!="curiosity") throw std::invalid_argument("Forbidden specialist");
    if((kind=="curiosity")!=follow.contains("gap")) throw std::invalid_argument("Gap required iff curiosity");
    if(follow.contains("gap")) (void)follow.at("gap").get<CuriosityGap>();
  }
  if(j.contains("memory_proposals")) { array(j.at("memory_proposals"),8); (void)j.at("memory_proposals").get<std::vector<MemoryCandidate>>(); }
  if(specialist) { if(j.contains("evolution_candidate")) (void)j.at("evolution_candidate").get<EvolutionProposal>(); return; }
  const auto action=j.at("action").get<std::string>();
  if(action!="observe"&&action!="speak"&&action!="investigate") throw std::invalid_argument("Unknown action");
  for(const auto* field:{"relevance","interest","commitment","interruption","confidence","arousal","valence"}) {
    const auto& value=j.at(field);
    if(!value.is_number()||!std::isfinite(value.get<double>())||value.get<double>()>(1.0)||value.get<double>()<(std::string_view(field)=="valence"?-1.0:0.0)) throw std::invalid_argument("Invalid semantic score");
  }
  if(!j.at("uncertain").is_boolean()) throw std::invalid_argument("Invalid uncertainty");
  array(j.at("messages"),3);
  for(const auto& value:j.at("messages")) {
    auto message=value.get<OutboundMessage>();
    for(const auto& segment:message.segments) if(segment.type!="text"||segment.target_id||segment.media_ref||segment.text.empty()||segment.text.size()>4096) throw std::invalid_argument("Generated content must be bounded text");
  }
  if(action=="speak"&&j.at("messages").empty()) throw std::invalid_argument("Speech needs content");
  if(action!="speak"&&!j.at("messages").empty()) throw std::invalid_argument("Silent actions cannot smuggle messages");
  if(j.contains("gap")) (void)j.at("gap").get<CuriosityGap>();
}
Json terminal_schema(bool specialist) {
  Json props={{"summary",{{"type","string"},{"minLength",1},{"maxLength",specialist?1024:240}}},
    {"evidence_refs",{{"type","array"},{"maxItems",16},{"items",{{"type","object"}}}}},
    {"followups",{{"type","array"},{"maxItems",2},{"items",{{"type","object"}}}}}};
  std::vector<std::string> required{"summary","evidence_refs","followups"};
  if(specialist) { props["memory_proposals"]={{"type","array"},{"maxItems",8},{"items",{{"type","object"}}}}; required.push_back("memory_proposals"); props["evolution_candidate"]={{"type","object"}}; }
  else {
    props["action"]={{"type","string"},{"enum",Json::array({"observe","speak","investigate"})}}; required.push_back("action");
    for(const auto* name:{"relevance","interest","commitment","interruption","confidence","arousal","valence"}) { props[name]={{"type","number"},{"minimum",std::string_view(name)=="valence"?-1:0},{"maximum",1}}; required.emplace_back(name); }
    props["uncertain"]={{"type","boolean"}}; required.push_back("uncertain");
    props["messages"]={{"type","array"},{"maxItems",3},{"items",{{"type","object"}}}}; required.push_back("messages");
    props["gap"]={{"type","object"}}; props["memory_proposals"]={{"type","array"},{"maxItems",8},{"items",{{"type","object"}}}};
  }
  return {{"type","object"},{"additionalProperties",false},{"properties",props},{"required",required}};
}
Result<std::vector<EvidenceRef>> checked_refs(const Json& j,const Prepared& prepared) {
  auto refs=j.get<std::vector<EvidenceRef>>();
  for(const auto& ref:refs) if(std::none_of(prepared.permitted.begin(),prepared.permitted.end(),[&](const auto& allowed){return same_ref(allowed,ref);})) return failure("UNSUPPORTED_EVIDENCE","Model cited evidence outside its authorized context.");
  return refs;
}
Result<std::vector<MemoryCandidate>> checked_proposals(const Json& j,const Prepared& prepared,const DecisionContext& c,const Config& config,Instant now) {
  std::vector<MemoryCandidate> result;
  if(!j.contains("memory_proposals")) return result;
  for(auto value:j.at("memory_proposals").get<std::vector<MemoryCandidate>>()) {
    if(!same_scope(value.scope,c.scene.scope)||value.source_refs.empty()||value.source_refs.size()>16) return failure("UNSAFE_SOURCE","Memory proposal requires current scene sources.");
    auto checked=checked_refs(Json(value.source_refs),prepared); if(std::holds_alternative<Error>(checked)) return std::get<Error>(checked);
    if(value.kind==MemoryKind::relationship_belief) {
      if(!value.inferred||value.confidence>.75) return failure("UNSAFE_SOURCE","Relationship beliefs must remain bounded hypotheses.");
      for(const auto& old:prepared.memories) if(old.kind==MemoryKind::relationship_belief&&now-old.observed_at<std::chrono::milliseconds{config.relationship_update_interval_ms}) return failure("RATE_LIMITED","Relationship proposals are low frequency.");
    }
    if(value.inferred) value.confidence=std::min(value.confidence,.75);
    if(value.requested_restriction.allowed_audiences!=std::vector<Id>{c.scene.scope.scene_id}) return failure("UNSAFE_SOURCE","Proposal cannot broaden its scene audience.");
    result.push_back(std::move(value));
  }
  return result;
}
}
