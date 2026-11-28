#pragma once
#include "qq/ports.hpp"
namespace qq::cognition {
// Canonical JSON is sorted-object UTF-8 JSON, compact, with finite numbers only.
std::string manifest_sha256(const Json&);
// Construct only in the trusted experiment runner from registered policy, before observing outcomes.
class EvaluationGate {
 public:
  explicit EvaluationGate(EvaluationManifest);
  const std::string& digest() const noexcept { return digest_; }
  Result<EvaluationResult> assess(const EvaluationManifest& observed_manifest, const EvaluationResult& measured) const;
 private:
  EvaluationManifest frozen_;
  std::string digest_;
};
Result<EvolutionTransition> plan_transition(const EvolutionCandidate&, const ActiveArtifact&, std::string action, Instant now,
  std::optional<EvaluationResult> evaluation = {}, std::optional<Id> fresh_holdout = {});
// The repository, never this planner, owns atomic target/candidate CAS, history, audit and invalidation.
class EvolutionController {
 public:
  EvolutionController(IStateRepository&, IClock&);
  Task<Result<CommitResult<EvolutionTransitionResult>>> apply(const CommandContext&, const EvolutionCandidate&, const ActiveArtifact&,
    std::string action, std::optional<EvaluationResult> evaluation = {}, std::optional<Id> fresh_holdout = {});
 private:
  IStateRepository& state_;
  IClock& clock_;
};
}
