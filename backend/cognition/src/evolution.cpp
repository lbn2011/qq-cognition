#include "qq/cognition/evolution.hpp"
namespace qq::cognition {
std::string manifest_sha256(const Json&) { return {}; }
EvaluationGate::EvaluationGate(EvaluationManifest manifest) : frozen_(std::move(manifest)) {}
Result<EvaluationResult> EvaluationGate::assess(const EvaluationManifest&, const EvaluationResult&) const {
  (void)frozen_; return Error{"NOT_IMPLEMENTED", "Evaluation pending", false, {}};
}
Result<EvolutionTransition> plan_transition(const EvolutionCandidate&, const ActiveArtifact&, std::string, Instant,
 std::optional<EvaluationResult>, std::optional<Id>) { return Error{"NOT_IMPLEMENTED", "Lifecycle pending", false, {}}; }
EvolutionController::EvolutionController(IStateRepository& state,IClock& clock):state_(state),clock_(clock){}
Task<Result<CommitResult<EvolutionTransitionResult>>> EvolutionController::apply(const CommandContext&, const EvolutionCandidate&,
 const ActiveArtifact&,std::string,std::optional<EvaluationResult>,std::optional<Id>) {
 (void)state_; (void)clock_; co_return Error{"NOT_IMPLEMENTED", "Atomic transition pending", false, {}};
}
}
