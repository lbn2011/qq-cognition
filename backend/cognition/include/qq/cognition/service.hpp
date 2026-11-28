#pragma once
#include "qq/ports.hpp"
namespace qq::cognition {
struct Config {
  double relevance_threshold{0.55};
  double interest_threshold{0.6};
  double interruption_ceiling{0.6};
  double confidence_threshold{0.6};
  std::uint32_t max_context_bytes{24576};
  std::uint32_t max_background_inflight{1};
  std::uint32_t max_foreground_inflight{4};
  std::uint32_t max_followups{2};
  std::uint32_t draft_ttl_ms{30000};
  std::uint32_t relationship_update_interval_ms{86400000};
  Id bot_id{"bot"};
};
// Dependencies must be the runtime's budgeted model port and current authorized memory service.
// This service owns no authoritative state, transport, worker or database connection.
class Service final : public ICognition {
 public:
  Service(IModelClient&, IMemoryService&, IClock&, Config = {});
  Task<Result<CognitionResult>> decide(const DecisionContext&, std::stop_token) override;
  Task<Result<JobResult>> execute(const Job&, const DecisionContext&, std::stop_token) override;
 private:
  IModelClient& model_;
  IMemoryService& memory_;
  IClock& clock_;
  Config config_;
};
}
