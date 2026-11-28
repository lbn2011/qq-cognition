#pragma once
#include "qq/core/scheduler.hpp"
#include "qq/core/delivery.hpp"
namespace qq::core {
struct RuntimeOptions {
  Id instance_id="qq-runtime";
  AuthContext auth;
  StateKey identity_key{"identity","main",{}};
  std::size_t max_scenes=64;
  std::chrono::milliseconds lease_duration{30000},maintenance_interval{1000};
};
class Runtime final : public IRuntime {
 public:
  Runtime(boost::asio::any_io_executor,IRuntimeRepository&,IStateRepository&,IMemoryService&,ICognition&,IPlatformSender&,IClock&,Scheduler&,BudgetLedger&,RuntimeOptions);
  ~Runtime();
  Task<Result<AppendEventResult>> ingest(const IngressEvent&) override;
  Task<Result<Job>> submit(const AuthContext&,const CreateJobRequest&,const Id& request_id,const Id& idempotency_key) override;
  Task<Result<Job>> cancel(const AuthContext&,const Id&,Revision expected,const Id& request_id,const Id& idempotency_key) override;
  Task<Status> start(std::stop_token) override;
  bool ready() const noexcept;
 private:
  struct Impl; std::shared_ptr<Impl> impl_;
};
}
