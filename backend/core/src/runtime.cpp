#include "qq/core/runtime.hpp"
namespace qq::core {
struct Runtime::Impl {};
Runtime::Runtime(boost::asio::any_io_executor,IRuntimeRepository&,IStateRepository&,IMemoryService&,ICognition&,IPlatformSender&,IClock&,Scheduler&,BudgetLedger&,RuntimeOptions):impl_(std::make_shared<Impl>()){}
Runtime::~Runtime()=default;
Task<Result<AppendEventResult>> Runtime::ingest(const IngressEvent&){co_return Error{"UNAVAILABLE","Runtime not implemented",false,{}};}
Task<Result<Job>> Runtime::submit(const AuthContext&,const CreateJobRequest&,const Id&,const Id&){co_return Error{"UNAVAILABLE","Runtime not implemented",false,{}};}
Task<Result<Job>> Runtime::cancel(const AuthContext&,const Id&,Revision,const Id&,const Id&){co_return Error{"UNAVAILABLE","Runtime not implemented",false,{}};}
Task<Status> Runtime::start(std::stop_token){co_return Error{"UNAVAILABLE","Runtime not implemented",false,{}};}
bool Runtime::ready() const noexcept{return false;}
}
