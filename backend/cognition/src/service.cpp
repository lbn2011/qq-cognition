#include "qq/cognition/service.hpp"
namespace qq::cognition {
Service::Service(IModelClient& model, IMemoryService& memory, IClock& clock, Config config)
    : model_(model), memory_(memory), clock_(clock), config_(config) {}
Task<Result<CognitionResult>> Service::decide(const DecisionContext& context, std::stop_token) {
  // Compilable RED boundary: injected ports are deliberately not exercised yet.
  (void)model_; (void)memory_; (void)clock_;
  CognitionResult result;
  result.decision = {"observe", {"no_relevance"}, "No participation implemented.", {}};
  result.affect = context.scene.affect;
  co_return result;
}
Task<Result<JobResult>> Service::execute(const Job&, const DecisionContext&, std::stop_token) {
  co_return Error{"NOT_IMPLEMENTED", "Specialists pending.", false, {}};
}
}
