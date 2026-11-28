#include "support.hpp"
#include "qq/cognition/evolution.hpp"
using namespace fixture;
namespace {
EvaluationManifest manifest() {
  auto c=context(); ArtifactKey key{"retrieval-1","retrieval_policy",c.scene.scope};
  return {"manifest-1",std::string(64,'a'),std::string(64,'b'),Model{}.caps,17,c.job.spec.budget,{key,7},{key,8},"rubric-1",{{"grounded_accuracy","higher",8,.05,.01},{"unsupported_sources","lower",8,0,0}}};
}
EvaluationResult measurement(const EvaluationGate& gate) {
  auto m=manifest(); return {"experiment-1",gate.digest(),{2,1,100,40,50},m.fixture_sha256,7,8,8,{{"grounded_accuracy",.6,.8},{"unsupported_sources",0,0}},0,m.budget,false};
}
EvolutionCandidate candidate() {
  auto m=manifest(); EvolutionCandidate c; c.candidate_id="candidate-1"; c.revision=3; c.scope=m.baseline.key.scope;
  c.target=m.baseline.key; c.artifact_kind="retrieval_policy"; c.base_revision=7;
  c.payload={{"lexical_weight",.6},{"vector_weight",.4},{"rrf_k",60},{"echo_depth",2},{"echo_items",16}};
  c.evidence_refs={{"memory","memory-1",1}}; c.holdout_id="holdout-1"; c.summary="Improve supported retrieval."; c.state="eligible";
  EvaluationGate gate(m); auto measured=measurement(gate); measured.eligible=true; c.evaluation=measured; return c;
}
struct State final : IStateRepository {
  std::vector<EvolutionTransition> transitions; bool conflict{false};
  Task<Result<StateRecord>> get(const AuthContext&,const StateKey&) override { co_return Error{"NOT_FOUND","none",false,{}}; }
  Task<Result<CommitResult<StateRecord>>> compare_exchange(const CommandContext&,const StateKey&,Revision,const Json&,const std::vector<EvidenceRef>&) override { FAIL("Evolution must use the atomic repository port"); co_return Error{"FORBIDDEN","none",false,{}}; }
  Task<Result<CommitResult<EvolutionTransitionResult>>> transition_evolution(const CommandContext&,const EvolutionTransition& t) override {
    transitions.push_back(t); if(conflict) co_return Error{"REVISION_CONFLICT","Newer activation",false,9};
    co_return CommitResult<EvolutionTransitionResult>{{candidate(),{},2},false};
  }
};
}
TEST_CASE("cognition.evolution canonical manifest SHA binds exact frozen bytes", "[cognition][evolution]") {
  CHECK(manifest_sha256(Json::object())=="44136fa355b3678a1146ad16f7e8649e94fb4fc21fe77e8310c060f61caaff8a");
  EvaluationGate a(manifest()); auto changed=manifest(); changed.seed=18; EvaluationGate b(changed);
  CHECK(a.digest().size()==64); CHECK(a.digest()!=b.digest());
}
TEST_CASE("cognition.evolution only finite equal-budget frozen holdout improvement is eligible", "[cognition][evolution]") {
  auto m=manifest(); EvaluationGate gate(m); auto value=measurement(gate); auto result=gate.assess(m,value);
  REQUIRE(std::holds_alternative<EvaluationResult>(result)); CHECK(std::get<EvaluationResult>(result).eligible);
  for(int mutation=0;mutation<9;++mutation) {
    auto bad=value; auto observed=m;
    if(mutation==0) bad.sample_count=0;
    if(mutation==1) ++observed.seed;
    if(mutation==2) bad.safety_failures=1;
    if(mutation==3) bad.usage.input_tokens=m.budget.max_input_tokens+1;
    if(mutation==4) bad.metrics.clear();
    if(mutation==5) bad.metrics[0].candidate=.6;
    if(mutation==6) bad.metrics[1].candidate=.1;
    if(mutation==7) bad.eligible=true;
    if(mutation==8) bad.candidate_revision=9;
    auto rejected=gate.assess(observed,bad);
    CHECK((std::holds_alternative<Error>(rejected)||!std::get<EvaluationResult>(rejected).eligible));
  }
}
TEST_CASE("cognition.evolution limited lifecycle fences newer artifacts and expiry", "[cognition][evolution]") {
  auto c=candidate(); ActiveArtifact active{c.target,7,c.payload,{},at(0)};
  auto activation=plan_transition(c,active,"activate",at(100000)); REQUIRE(std::holds_alternative<EvolutionTransition>(activation));
  CHECK(std::get<EvolutionTransition>(activation).expected_active_revision==7);
  c.state="limited"; c.activation=ActivationRecord{7,8,at(100000),at(200000)}; active.revision=8; active.candidate_id=c.candidate_id;
  CHECK(std::holds_alternative<Error>(plan_transition(c,active,"expire",at(199999))));
  CHECK(std::holds_alternative<EvolutionTransition>(plan_transition(c,active,"expire",at(200000))));
  CHECK(std::holds_alternative<Error>(plan_transition(c,active,"promote",at(150000))));
  CHECK(std::holds_alternative<Error>(plan_transition(c,active,"promote",at(150000),c.evaluation,"holdout-2")));
  auto fresh=*c.evaluation; fresh.experiment_id="experiment-2"; fresh.manifest_sha256=std::string(64,'c');
  CHECK(std::holds_alternative<EvolutionTransition>(plan_transition(c,active,"promote",at(150000),fresh,"holdout-2")));
  active.revision=9; active.candidate_id="newer-candidate";
  CHECK(std::holds_alternative<Error>(plan_transition(c,active,"rollback",at(200000))));
}
TEST_CASE("cognition.evolution atomic controller forwards owner CAS and preserves conflicts", "[cognition][evolution]") {
  Clock clock; State state; EvolutionController controller(state,clock); auto c=candidate(); ActiveArtifact active{c.target,7,c.payload,{},at(0)};
  CommandContext command; command.deadline_at=at(110000); command.owner.expires_at=at(120000); command.owner.fence=2;
  auto result=run(controller.apply(command,c,active,"activate")); REQUIRE(std::holds_alternative<CommitResult<EvolutionTransitionResult>>(result));
  REQUIRE(state.transitions.size()==1); CHECK(state.transitions[0].expected_candidate_revision==3);
  state.conflict=true; result=run(controller.apply(command,c,active,"activate")); REQUIRE(std::holds_alternative<Error>(result));
  CHECK(std::get<Error>(result).code=="REVISION_CONFLICT");
}
