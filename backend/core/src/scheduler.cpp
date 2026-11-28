#include "qq/core/scheduler.hpp"
namespace qq::core {
namespace { Error missing(){return {"BUDGET_EXCEEDED","Scheduler not implemented",false,{}};} }
struct BudgetLedger::Impl {};
BudgetLedger::BudgetLedger(IClock&):impl_(std::make_unique<Impl>()) {}
BudgetLedger::~BudgetLedger()=default;
Status BudgetLedger::root(const Id&,const Budget&,Instant){return missing();}
Status BudgetLedger::child(const Id&,const Id&,const Budget&,Instant){return missing();}
Status BudgetLedger::call(const Id&,std::uint32_t,std::uint32_t){return missing();}
Status BudgetLedger::tool(const Id&){return missing();}
Status BudgetLedger::check(const Id&) const{return missing();}
BudgetUsage BudgetLedger::usage(const Id&) const{return {};}
void BudgetLedger::cancel(const Id&){}
void BudgetLedger::retire(const Id&){}
struct Scheduler::Impl {};
Scheduler::Scheduler(boost::asio::any_io_executor,IClock&,SchedulerOptions):impl_(std::make_unique<Impl>()){}
Scheduler::~Scheduler()=default;
Status Scheduler::enqueue(const Job&){return missing();}
std::optional<Job> Scheduler::try_take(){return {};}
Task<Result<Job>> Scheduler::wait(std::stop_token){co_return missing();}
void Scheduler::finish(const Id&){}
void Scheduler::cancel(const Id&){}
std::size_t Scheduler::queued() const{return 0;}
BudgetedModelClient::BudgetedModelClient(IModelClient& p,BudgetLedger& l,Scheduler& s,IClock& c):provider_(p),ledger_(l),scheduler_(s),clock_(c){}
ModelCapabilities BudgetedModelClient::capabilities() const{return provider_.capabilities();}
Task<Result<ModelResponse>> BudgetedModelClient::generate(const ModelRequest&,const DeltaSink&,std::stop_token){(void)ledger_; (void)scheduler_; (void)clock_; co_return missing();}
}
