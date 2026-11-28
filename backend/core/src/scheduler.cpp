#include "qq/core/scheduler.hpp"
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <algorithm>
#include <map>
#include <mutex>
#include <stdexcept>

namespace qq::core {
namespace {
Error budget_error(std::string text="Shared budget exhausted") { return {"BUDGET_EXHAUSTED",std::move(text),false,{}}; }
bool foreground(const Job& job) { return job.spec.kind=="foreground"; }
}
struct BudgetLedger::Impl {
  struct Entry { Budget cap; BudgetUsage used; Id root,parent; std::uint32_t depth{}; Tick expires; bool cancelled{}; std::string lane; };
  IClock& clock;
  mutable std::mutex mutex;
  std::map<Id,Entry> entries;
  explicit Impl(IClock& c):clock(c){}
  std::vector<Entry*> chain(const Id& id) {
    std::vector<Entry*> result;
    auto it=entries.find(id);
    while(it!=entries.end()) { result.push_back(&it->second); if(it->second.parent.empty()) break; it=entries.find(it->second.parent); }
    return result;
  }
  std::optional<Error> valid(const Id& id) const {
    auto it=entries.find(id);
    if(it==entries.end()) return budget_error("Unknown budget reservation");
    while(it!=entries.end()) {
      if(it->second.cancelled) return Error{"CANCELLED","Job cancelled",false,{}};
      if(clock.now_tick()>=it->second.expires) return Error{"DEADLINE_EXCEEDED","Job deadline reached",false,{}};
      if(it->second.parent.empty()) return {};
      it=entries.find(it->second.parent);
    }
    return budget_error("Missing parent reservation");
  }
  Tick expiry(const Budget& b,Instant deadline) const {
    const auto duration=std::min(deadline-clock.now_utc(),std::chrono::milliseconds{b.max_wall_ms});
    return clock.now_tick()+std::max(duration,std::chrono::milliseconds{0});
  }
};
BudgetLedger::BudgetLedger(IClock& c):impl_(std::make_unique<Impl>(c)){}
BudgetLedger::~BudgetLedger()=default;
Status BudgetLedger::root(const Id& id,const Budget& b,Instant deadline,std::string lane) {
  std::lock_guard lock{impl_->mutex};
  if(id.empty()||impl_->entries.contains(id)||impl_->entries.size()>=4096) return budget_error("Invalid or full reservation table");
  if(impl_->clock.now_utc()>=deadline||b.max_wall_ms==0) return Error{"DEADLINE_EXCEEDED","Job deadline reached",false,{}};
  impl_->entries.emplace(id,Impl::Entry{b,{},id,{},0,impl_->expiry(b,deadline),false,std::move(lane)});
  return std::monostate{};
}
Status BudgetLedger::child(const Id& parent,const Id& id,const Budget& b,Instant deadline) {
  std::lock_guard lock{impl_->mutex};
  if(auto error=impl_->valid(parent)) return *error;
  if(id.empty()||impl_->entries.contains(id)||impl_->entries.size()>=4096) return budget_error("Invalid child reservation");
  auto& p=impl_->entries.at(parent);
  auto chain=impl_->chain(parent);
  for(const auto* entry:chain) {
    if(entry->used.children>=entry->cap.max_children||p.depth+1-entry->depth>entry->cap.max_depth||
       b.max_model_calls>entry->cap.max_model_calls-entry->used.calls||
       b.max_input_tokens>entry->cap.max_input_tokens-entry->used.input_tokens||
       b.max_output_tokens>entry->cap.max_output_tokens-entry->used.output_tokens||
       b.max_tool_attempts>entry->cap.max_tool_attempts-entry->used.tool_attempts) return budget_error("Child exceeds parent reservation");
  }
  auto expires=std::min(p.expires,impl_->expiry(b,deadline));
  if(expires<=impl_->clock.now_tick()) return Error{"DEADLINE_EXCEEDED","Child deadline reached",false,{}};
  for(auto* entry:chain) ++entry->used.children;
  impl_->entries.emplace(id,Impl::Entry{b,{},p.root,parent,p.depth+1,expires,false,p.lane});
  return std::monostate{};
}
Status BudgetLedger::call(const Id& id,std::uint32_t input,std::uint32_t output) {
  std::lock_guard lock{impl_->mutex};
  if(auto error=impl_->valid(id)) return *error;
  auto chain=impl_->chain(id);
  for(const auto* entry:chain) if(entry->used.calls+1>entry->cap.max_model_calls||entry->used.input_tokens+input>entry->cap.max_input_tokens||entry->used.output_tokens+output>entry->cap.max_output_tokens) return budget_error();
  for(auto* entry:chain) { ++entry->used.calls; entry->used.input_tokens+=input; entry->used.output_tokens+=output; }
  return std::monostate{};
}
Status BudgetLedger::tool(const Id& id) {
  std::lock_guard lock{impl_->mutex};
  if(auto error=impl_->valid(id)) return *error;
  auto chain=impl_->chain(id);
  for(const auto* entry:chain) if(entry->used.tool_attempts>=entry->cap.max_tool_attempts) return budget_error();
  for(auto* entry:chain) ++entry->used.tool_attempts;
  return std::monostate{};
}
Status BudgetLedger::check(const Id& id) const {
  std::lock_guard lock{impl_->mutex};
  if(auto error=impl_->valid(id)) return *error;
  return std::monostate{};
}
BudgetUsage BudgetLedger::usage(const Id& id) const {
  std::lock_guard lock{impl_->mutex}; auto it=impl_->entries.find(id); return it==impl_->entries.end()?BudgetUsage{}:it->second.used;
}
Result<Budget> BudgetLedger::remaining(const Id& id) const {
  std::lock_guard lock{impl_->mutex};
  if(auto error=impl_->valid(id)) return *error;
  Budget result=impl_->entries.at(id).cap;
  for(const auto* entry:impl_->chain(id)) {
    const auto left=[](std::uint32_t cap,std::uint64_t used){return static_cast<std::uint32_t>(used>=cap?0:cap-used);};
    result.max_model_calls=std::min(result.max_model_calls,left(entry->cap.max_model_calls,entry->used.calls));
    result.max_input_tokens=std::min(result.max_input_tokens,left(entry->cap.max_input_tokens,entry->used.input_tokens));
    result.max_output_tokens=std::min(result.max_output_tokens,left(entry->cap.max_output_tokens,entry->used.output_tokens));
    result.max_tool_attempts=std::min(result.max_tool_attempts,left(entry->cap.max_tool_attempts,entry->used.tool_attempts));
    result.max_children=std::min(result.max_children,left(entry->cap.max_children,entry->used.children));
    result.max_depth=std::min(result.max_depth,entry->cap.max_depth-(impl_->entries.at(id).depth-entry->depth));
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(entry->expires-impl_->clock.now_tick()).count();
    result.max_wall_ms=std::min(result.max_wall_ms,static_cast<std::uint32_t>(std::max<std::int64_t>(0,ms)));
  }
  return result;
}
std::string BudgetLedger::lane(const Id& id) const {
  std::lock_guard lock{impl_->mutex}; auto it=impl_->entries.find(id); return it==impl_->entries.end()?"foreground":it->second.lane;
}
Status BudgetLedger::settle(const Id& id,std::uint32_t reserved_input,std::uint32_t reserved_output,std::uint32_t used_input,std::uint32_t used_output) {
  std::lock_guard lock{impl_->mutex};
  auto chain=impl_->chain(id); if(chain.empty()) return budget_error("Unknown reservation settlement");
  for(const auto* entry:chain) if(entry->used.input_tokens<reserved_input||entry->used.output_tokens<reserved_output) return budget_error("Invalid reservation settlement");
  bool overrun=false;
  for(auto* entry:chain) {
    entry->used.input_tokens=entry->used.input_tokens-reserved_input+used_input;
    entry->used.output_tokens=entry->used.output_tokens-reserved_output+used_output;
    overrun=overrun||entry->used.input_tokens>entry->cap.max_input_tokens||entry->used.output_tokens>entry->cap.max_output_tokens;
  }
  if(overrun) { for(auto* entry:chain) entry->cancelled=true; return budget_error("Provider usage exceeded reserved bounds"); }
  return std::monostate{};
}
void BudgetLedger::cancel(const Id& id) { std::lock_guard lock{impl_->mutex}; if(auto it=impl_->entries.find(id);it!=impl_->entries.end()) it->second.cancelled=true; }
void BudgetLedger::retire(const Id& id) {
  std::lock_guard lock{impl_->mutex};
  std::erase_if(impl_->entries,[&](const auto& pair){return pair.first==id||pair.second.root==id;});
}
struct Scheduler::Impl {
  struct Queued { Job job; Tick enqueued; std::uint64_t order; };
  boost::asio::any_io_executor executor;
  IClock& clock;
  SchedulerOptions options;
  mutable std::mutex mutex;
  std::vector<Queued> queue;
  std::map<Id,bool> active;
  std::vector<std::weak_ptr<boost::asio::steady_timer>> waiters;
  std::uint64_t order{};
  Impl(boost::asio::any_io_executor ex,IClock& c,SchedulerOptions o):executor(std::move(ex)),clock(c),options(o) {
    if(o.concurrency==0||o.foreground_reserved>o.concurrency||o.global_queue==0||o.per_scene_queue==0) throw std::invalid_argument("Invalid scheduler bounds");
  }
  void notify() {
    std::vector<std::shared_ptr<boost::asio::steady_timer>> timers;
    { std::lock_guard lock{mutex}; for(const auto& weak:waiters) if(auto timer=weak.lock()) timers.push_back(std::move(timer)); waiters.clear(); }
    for(const auto& timer:timers) boost::asio::post(executor,[timer]{timer->cancel();});
  }
};
Scheduler::Scheduler(boost::asio::any_io_executor ex,IClock& c,SchedulerOptions o):impl_(std::make_unique<Impl>(std::move(ex),c,o)){}
Scheduler::~Scheduler()=default;
Status Scheduler::enqueue(const Job& job) {
  {
    std::lock_guard lock{impl_->mutex};
    if(job.job_id.empty()||impl_->active.contains(job.job_id)||std::any_of(impl_->queue.begin(),impl_->queue.end(),[&](const auto& q){return q.job.job_id==job.job_id;})) return Error{"INVALID_STATE","Duplicate scheduler job",false,{}};
    if(job.spec.deadline_at<=impl_->clock.now_utc()) return Error{"DEADLINE_EXCEEDED","Queued job expired",false,{}};
    const auto scene_count=std::count_if(impl_->queue.begin(),impl_->queue.end(),[&](const auto& q){return q.job.spec.scope.account_id==job.spec.scope.account_id&&q.job.spec.scope.scene_id==job.spec.scope.scene_id;});
    const auto lane_count=std::count_if(impl_->queue.begin(),impl_->queue.end(),[&](const auto& q){return foreground(q.job)==foreground(job);});
    const auto lane_cap=foreground(job)?impl_->options.foreground_queue:impl_->options.background_queue;
    if(impl_->queue.size()>=impl_->options.global_queue||static_cast<std::size_t>(scene_count)>=impl_->options.per_scene_queue||static_cast<std::size_t>(lane_count)>=lane_cap) return Error{"QUEUE_FULL","Scheduler queue is full",true,{}};
    impl_->queue.push_back({job,impl_->clock.now_tick(),impl_->order++});
  }
  impl_->notify(); return std::monostate{};
}
std::optional<Job> Scheduler::try_take() {
  std::lock_guard lock{impl_->mutex};
  if(impl_->active.size()>=impl_->options.concurrency) return {};
  const auto background_active=std::count_if(impl_->active.begin(),impl_->active.end(),[](const auto& entry){return !entry.second;});
  std::optional<std::size_t> selected;
  auto rank=[&](const Impl::Queued& q) { return foreground(q.job)?0:(impl_->clock.now_tick()-q.enqueued>=impl_->options.aging?-1:1); };
  for(std::size_t i=0;i<impl_->queue.size();++i) {
    const auto& q=impl_->queue[i];
    if(!foreground(q.job)&&static_cast<std::size_t>(background_active)>=impl_->options.concurrency-impl_->options.foreground_reserved) continue;
    if(!selected||rank(q)<rank(impl_->queue[*selected])||(rank(q)==rank(impl_->queue[*selected])&&q.order<impl_->queue[*selected].order)) selected=i;
  }
  if(!selected) return {};
  Job result=std::move(impl_->queue[*selected].job); impl_->queue.erase(impl_->queue.begin()+static_cast<std::ptrdiff_t>(*selected));
  impl_->active.emplace(result.job_id,foreground(result)); return result;
}
Task<Result<Job>> Scheduler::wait(std::stop_token stop) {
  while(!stop.stop_requested()) {
    if(auto job=try_take()) co_return *job;
    auto timer=std::make_shared<boost::asio::steady_timer>(impl_->executor,Tick::max());
    { std::lock_guard lock{impl_->mutex}; impl_->waiters.push_back(timer); }
    if(auto job=try_take()) co_return *job;
    std::stop_callback callback{stop,[executor=impl_->executor,timer]{boost::asio::post(executor,[timer]{timer->cancel();});}};
    boost::system::error_code ec;
    co_await timer->async_wait(boost::asio::redirect_error(boost::asio::use_awaitable,ec));
  }
  co_return Error{"CANCELLED","Scheduler wait cancelled",false,{}};
}
Task<Status> Scheduler::acquire(const Job&,std::stop_token) { co_return budget_error("Capacity acquisition not implemented"); }
void Scheduler::finish(const Id& id) { {std::lock_guard lock{impl_->mutex}; impl_->active.erase(id);} impl_->notify(); }
void Scheduler::cancel(const Id& id) { {std::lock_guard lock{impl_->mutex}; std::erase_if(impl_->queue,[&](const auto& q){return q.job.job_id==id;});} impl_->notify(); }
std::size_t Scheduler::queued() const { std::lock_guard lock{impl_->mutex}; return impl_->queue.size(); }
BudgetedModelClient::BudgetedModelClient(IModelClient& p,BudgetLedger& l,Scheduler& s,IClock& c):provider_(p),ledger_(l),scheduler_(s),clock_(c){}
ModelCapabilities BudgetedModelClient::capabilities() const { return provider_.capabilities(); }
Task<Result<ModelResponse>> BudgetedModelClient::generate(const ModelRequest&,const DeltaSink&,std::stop_token) { (void)ledger_; (void)scheduler_; (void)clock_; co_return budget_error("Budgeted provider not implemented"); }
}
