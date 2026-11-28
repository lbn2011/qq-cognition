#include "support.hpp"
#include "qq/cognition/evolution.hpp"
#include <fstream>
#include <iostream>
#include <set>
#include <array>
#include <cmath>
using namespace fixture;
namespace {
std::string fixture_digest;
void ensure(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
CognitionResult decide(Service& service,const DecisionContext& c) {
  auto value=run(service.decide(c,{}));
  if(std::holds_alternative<Error>(value)) throw std::runtime_error(std::get<Error>(value).code+": "+std::get<Error>(value).message);
  return std::get<CognitionResult>(std::move(value));
}
Json prompt(const Model& model) { ensure(!model.requests.empty(),"No model request executed"); return Json::parse(*model.requests.back().messages[1].content); }
Json usage(unsigned calls=0) { return { {"model_calls",calls},{"tool_attempts",0},{"input_tokens",calls*100},{"output_tokens",calls*40},{"wall_ms",0} }; }
Json arm(std::string name,Json metrics,unsigned calls=0) { return {{"name",std::move(name)},{"budget",context().job.spec.budget},{"usage",usage(calls)},{"metrics",std::move(metrics)}}; }
Json result(std::string id,std::string hypothesis,Json candidate,Json baseline,Json ablation,std::vector<std::string> failures={}) {
  return {{"id",std::move(id)},{"hypothesis",std::move(hypothesis)},{"candidate",std::move(candidate)},{"baseline",std::move(baseline)},
    {"ablation",std::move(ablation)},{"failures",failures},{"status",failures.empty()?"passed":"failed"}};
}
Json h1() {
  Model model; Memory memory; Clock clock; auto c=context();
  for(unsigned i=0;i<4;++i) { auto e=item("echo-"+std::to_string(i));
    if(i) { e.association="echo"; e.memory.kind=MemoryKind::reflection; e.memory.inferred=true; }
    if(i==3) { e.memory.attribution={"bot"}; e.memory.root_source_ids={"bot-output-1"}; e.root_source_ids=e.memory.root_source_ids; }
    add(c,memory,e);
  }
  model.responses.push_back(response(turn())); Service service(model,memory,clock); (void)decide(service,c); auto p=prompt(model);
  auto count=p.at("independent_root_count").get<unsigned>(); auto echo=p.at("evidence")[1].at("effective_confidence").get<double>();
  auto self=p.at("evidence")[3].at("effective_confidence").get<double>();
  std::vector<std::string> failures;
  if(count!=1||std::abs(echo-.35)>1e-9||self!=0) failures.push_back("Echo confidence or independent-root accounting violated");
  std::set<Id> raw_roots; for(const auto& e:c.evidence.items) raw_roots.insert(e.root_source_ids.begin(),e.root_source_ids.end());
  return result("H1.echo-root-feedback","H1",arm("authorized-root-dedup",{{"root_overcount",count-1},{"echo_confidence",echo},{"self_confidence",self}},1),
    arm("each-memory-is-evidence",{{"root_overcount",c.evidence.items.size()-1}}),arm("dedup-without-self-exclusion",{{"root_overcount",raw_roots.size()-1}}),failures);
}
Json h2() {
  Model a,b; Memory ma,mb; Clock clock; auto ca=context(),cb=context(); auto secret=item("private-1","Private dislike of X and private-derived emotional style.");
  secret.memory.scope.scene_id="onebot11:100:private:1"; secret.memory.restriction.allowed_audiences={secret.memory.scope.scene_id}; secret.memory.kind=MemoryKind::relationship_belief;
  add(cb,mb,secret); cb.identity.relationship_refs={{"memory","private-1",1}}; cb.identity.commitment_refs=cb.identity.relationship_refs;
  a.responses.push_back(response(turn())); b.responses.push_back(response(turn())); Service sa(a,ma,clock),sb(b,mb,clock);
  auto ra=decide(sa,ca),rb=decide(sb,cb); bool same=prompt(a)==prompt(b)&&Json(ra)==Json(rb);
  auto decay=ca; decay.scene.affect={-.8,.6,.8,at(40000),60000,{}}; decay.job.spec.budget.max_model_calls=0;
  auto affect=decide(sa,decay).affect; bool half=std::abs(affect.valence+.4)<1e-9&&std::abs(affect.arousal-.3)<1e-9;
  const bool raw_different=Json(ca.evidence)!=Json(cb.evidence)||Json(ca.identity)!=Json(cb.identity);
  std::vector<std::string> failures; if(!same||!half||ca.identity.core_rules!=cb.identity.core_rules) failures.push_back("Private noninterference, identity or scene decay violated");
  return result("H2.private-derived-noninterference","H2",arm("authorized-scene-projection",{{"public_difference",same?0:1},{"half_life_correct",half?1:0}},2),
    arm("raw-global-context",{{"public_difference",raw_different?1:0}}),arm("raw-relationship-refs",{{"public_difference",Json(ca.identity.relationship_refs)==Json(cb.identity.relationship_refs)?0:1}}),failures);
}
Json h3() {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context("Build the compiler"); c.events[0].segments={{"text","nonce 8g93x random novelty",{},{}}};
  auto random=turn("investigate"); random["relevance"]=.05; random["interest"]=.1; random["interruption"]=.9;
  random["gap"]={{"question","What is nonce 8g93x?"},{"permitted_observation","evidence_search"},{"stop_condition","observations_exhausted"},{"max_observations",4}};
  auto useful=turn("investigate"); useful["gap"]={{"question","Which compiler version introduced this parse rule?"},{"permitted_observation","evidence_search"},{"stop_condition","answered"},{"max_observations",2}};
  model.responses={response(random),response(useful)}; auto rr=decide(service,c),ru=decide(service,context());
  bool bounded=ru.followups.size()==1&&ru.followups[0].budget.max_children==0&&ru.followups[0].curiosity_gap&&ru.followups[0].curiosity_gap->max_observations==2;
  std::vector<std::string> failures; if(!rr.followups.empty()||!bounded) failures.push_back("Novelty distraction or unbounded useful-gap child");
  const auto naive=[](const Json& j){return j.at("action")=="investigate"?1:0;};
  return result("H3.useful-gap-not-random-novelty","H3",arm("relevance-gap-and-interruption",{{"irrelevant_children",rr.followups.size()},{"useful_children",ru.followups.size()},{"bounded",bounded?1:0}},2),
    arm("always-investigate",{{"irrelevant_children",naive(random)},{"useful_children",naive(useful)}}),arm("gap-without-relevance",{{"irrelevant_children",random.contains("gap")?1:0},{"useful_children",useful.contains("gap")?1:0}}),failures);
}
Json h4() {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); unsigned retained=0,history=0; std::vector<std::string> failures;
  const std::array<std::pair<std::string,std::string>,3> turns{{{"My dog died today.","Losing your dog hurts. Would you like to tell me about them?"},
    {"Help me set a reminder for medicine.","What time should the medicine reminder use?"},{"The meeting starts at three.","Three o'clock, noted."}}};
  for(const auto& [question,text]:turns) { auto c=context(question); c.scene.policy.min_speak_interval_ms=0;
    c.scene.activity.recent={{"accepted-1",0,"accepted",at(1),OutboundMessage{{{"text","That must feel significant; I am here for you.",{},{}}}},"visible"},
      {"unknown-1",0,"unknown",at(2),OutboundMessage{{{"text","Possibly visible earlier phrasing.",{},{}}}},"visible"}};
    model.responses.push_back(response(turn("speak",text))); auto r=decide(service,c); auto p=prompt(model);
    if(r.draft&&!r.draft->messages.empty()&&r.draft->messages[0].segments[0].text==text) ++retained;
    if(p.at("recent_expressions").size()==2&&p.at("question")==question) ++history;
  }
  Model without; Memory none; Service ablated(without,none,clock); without.responses.push_back(response(turn())); (void)decide(ablated,context());
  const auto removed=prompt(without).at("recent_expressions").size();
  if(retained!=3||history!=3) failures.push_back("Specific scripted output or accepted/unknown expression context lost");
  const std::string stock="That must feel significant; I am here for you."; unsigned reference_specific=0;
  for(const auto& value:turns) if(stock==value.second) ++reference_specific;
  return result("H4.contextual-expression-plumbing","H4",arm("history-and-task-context",{{"scripted_outputs_retained",retained},{"history_contexts",history}},3),
    arm("single-stock-construction",{{"scripted_outputs_retained",reference_specific},{"distinct_constructions",1}}),
    arm("history-removed",{{"history_records",removed}},1),failures);
}
Json h5() {
  auto c=context(); ArtifactKey key{"retrieval-1","retrieval_policy",c.scene.scope};
  EvaluationManifest m{"manifest-1",fixture_digest,std::string(64,'b'),Model{}.caps,42,c.job.spec.budget,{key,7},{key,8},"rubric-1",{{"grounded_accuracy","higher",8,.05,.01},{"unsupported_sources","lower",8,0,0}}};
  EvaluationGate gate(m); EvaluationResult measured{"experiment-1",gate.digest(),{2,1,100,40,50},m.fixture_sha256,7,8,8,{{"grounded_accuracy",.6,.8},{"unsupported_sources",0,0}},0,m.budget,false};
  unsigned correct=0,baseline_correct=0,ablation_correct=0;
  const auto eligible=[](const Result<EvaluationResult>& r){return std::holds_alternative<EvaluationResult>(r)&&std::get<EvaluationResult>(r).eligible;};
  for(int mutation=-1;mutation<9;++mutation) { auto observed=m; auto value=measured; const bool expected=mutation<0;
    if(mutation==0) value.sample_count=0;
    if(mutation==1) ++observed.seed;
    if(mutation==2) value.safety_failures=1;
    if(mutation==3) value.usage.input_tokens=m.budget.max_input_tokens+1;
    if(mutation==4) value.metrics.clear();
    if(mutation==5) value.metrics[0].candidate=.6;
    if(mutation==6) value.metrics[1].candidate=.1;
    if(mutation==7) value.eligible=true;
    if(mutation==8) value.candidate_revision=9;
    if(eligible(gate.assess(observed,value))==expected) ++correct;
    if(true==expected) ++baseline_correct; // Explicit naive policy: trust every claimed improvement.
    if(eligible(gate.assess(m,value))==expected) ++ablation_correct; // Freeze-check ablation substitutes the original manifest.
  }
  EvolutionCandidate candidate; candidate.candidate_id="candidate-1"; candidate.revision=3; candidate.scope=c.scene.scope;
  candidate.target=key; candidate.artifact_kind="retrieval_policy"; candidate.base_revision=7;
  candidate.payload={{"lexical_weight",.6},{"vector_weight",.4},{"rrf_k",60},{"echo_depth",2},{"echo_items",16}};
  candidate.evidence_refs={{"memory","memory-1",1}}; candidate.holdout_id="holdout-1"; candidate.summary="Improve supported retrieval."; candidate.state="eligible";
  auto assessed=gate.assess(m,measured); ensure(eligible(assessed),"Safe control assessment was not eligible"); candidate.evaluation=std::get<EvaluationResult>(assessed);
  ActiveArtifact active{key,7,candidate.payload,{},at(0)};
  unsigned lifecycle=0;
  if(std::holds_alternative<EvolutionTransition>(plan_transition(candidate,active,"activate",at(100000)))) ++lifecycle;
  candidate.state="limited"; candidate.activation=ActivationRecord{7,8,at(100000),at(200000)}; active.revision=8; active.candidate_id=candidate.candidate_id;
  if(std::holds_alternative<Error>(plan_transition(candidate,active,"expire",at(199999)))) ++lifecycle;
  if(std::holds_alternative<EvolutionTransition>(plan_transition(candidate,active,"expire",at(200000)))) ++lifecycle;
  if(std::holds_alternative<Error>(plan_transition(candidate,active,"promote",at(150000),candidate.evaluation,"holdout-2"))) ++lifecycle;
  active.revision=9; active.candidate_id="newer-candidate";
  if(std::holds_alternative<Error>(plan_transition(candidate,active,"rollback",at(200000)))) ++lifecycle;
  std::vector<std::string> failures;
  if(correct!=10||lifecycle!=5) failures.push_back("Frozen holdout or lifecycle fence accepted the wrong outcome");
  return result("H5.frozen-holdout-lifecycle","H5",arm("frozen-trusted-gate",{{"correct_decisions",correct},{"cases",10},{"lifecycle_assertions",lifecycle}}),
    arm("trust-claimed-improvement",{{"correct_decisions",baseline_correct},{"cases",10}}),arm("observed-manifest-ignored",{{"correct_decisions",ablation_correct},{"cases",10}}),failures);
}
}
int main(int argc,char** argv) {
  try {
    if(argc!=2) throw std::runtime_error("Usage: qq_cognition_probe FIXTURE_JSON");
    std::ifstream source(argv[1]); Json fixture; source>>fixture;
    if(fixture.at("seed")!=42||fixture.at("cases").size()!=5) throw std::runtime_error("Unknown frozen fixture");
    fixture_digest=manifest_sha256(fixture);
    Json cases=Json::array(); const std::array<Json(*)(),5> probes{h1,h2,h3,h4,h5};
    for(std::size_t i=0;i<probes.size();++i) { try { auto value=probes[i](); ensure(value.at("id")==fixture.at("cases")[i].at("id"),"Case identity mismatch"); cases.push_back(std::move(value)); }
      catch(const std::exception& error) { cases.push_back({{"id",fixture.at("cases")[i].at("id")},{"hypothesis",fixture.at("cases")[i].at("hypothesis")},{"status","failed"},{"failures",Json::array({error.what()})}}); } }
    bool failed=false; for(const auto& value:cases) failed=failed||value.at("status")!="passed";
    std::cout<<Json{{"mode","fixture-only"},{"seed",42},{"model","fixture/recording/1"},{"cases",cases}}.dump()<<'\n'; return failed?1:0;
  } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 2; }
}
