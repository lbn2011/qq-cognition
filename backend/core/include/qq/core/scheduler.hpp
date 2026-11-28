#pragma once
#include "qq/ports.hpp"
#include <boost/asio/any_io_executor.hpp>
#include <memory>
namespace qq::core {
struct BudgetUsage { std::uint64_t calls{},input_tokens{},output_tokens{},tool_attempts{},children{}; };
class BudgetLedger {
 public:
  explicit BudgetLedger(IClock&);
  ~BudgetLedger();
  Status root(const Id&,const Budget&,Instant deadline,std::string lane="foreground");
  Result<Budget> remaining(const Id&) const;
  std::string lane(const Id&) const;
  Status settle(const Id&,std::uint32_t reserved_input,std::uint32_t reserved_output,std::uint32_t used_input,std::uint32_t used_output);
  Status child(const Id& parent,const Id&,const Budget&,Instant deadline);
  Status call(const Id&,std::uint32_t input,std::uint32_t output);
  Status tool(const Id&);
  Status check(const Id&) const;
  BudgetUsage usage(const Id&) const;
  void cancel(const Id&);
  void retire(const Id&);
 private:
  struct Impl; std::unique_ptr<Impl> impl_;
};
struct SchedulerOptions { std::size_t concurrency=2,foreground_reserved=1,global_queue=96,per_scene_queue=16,foreground_queue=64,background_queue=32; std::chrono::milliseconds aging{30000}; };
class Scheduler {
 public:
  Scheduler(boost::asio::any_io_executor,IClock&,SchedulerOptions={});
  ~Scheduler();
  Status enqueue(const Job&);
  std::optional<Job> try_take();
  Task<Result<Job>> wait(std::stop_token);
  Task<Status> acquire(const Job&,std::stop_token);
  void finish(const Id&);
  void cancel(const Id&);
  std::size_t queued() const;
 private:
  struct Impl; std::unique_ptr<Impl> impl_;
};
class BudgetedModelClient final : public IModelClient {
 public:
  BudgetedModelClient(IModelClient&,BudgetLedger&,Scheduler&,IClock&);
  ModelCapabilities capabilities() const override;
  Task<Result<ModelResponse>> generate(const ModelRequest&,const DeltaSink&,std::stop_token) override;
 private:
  IModelClient& provider_; BudgetLedger& ledger_; Scheduler& scheduler_; IClock& clock_;
};
}
