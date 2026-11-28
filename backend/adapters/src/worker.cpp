#include "qq/adapters/worker.hpp"
namespace qq::adapters {
std::string embedding_namespace(std::string_view,std::string_view,std::string_view,std::uint32_t,std::string_view){return {};}
Status validate_worker_output(const WorkerRequest&,const WorkerResult&){return Error{"INVALID_REQUEST","Worker validation not implemented",false,{}};}
struct WorkerBroker::Impl {};
WorkerBroker::WorkerBroker(boost::asio::any_io_executor,IClock&,WorkerBrokerOptions):impl_(std::make_shared<Impl>()){}
WorkerBroker::~WorkerBroker()=default;
Task<Status> WorkerBroker::run(std::stop_token){co_return Error{"NOT_READY","Worker broker not implemented",false,{}};}
std::uint16_t WorkerBroker::port()const noexcept{return 0;}
Task<Result<WorkerResult>> WorkerBroker::infer(const WorkerRequest&,std::stop_token){co_return Error{"WORKER_UNAVAILABLE","Worker broker not implemented",false,{}};}
std::vector<WorkerView> WorkerBroker::snapshot(const AuthContext&)const{return {};}
struct WorkerClient::Impl {};
WorkerClient::WorkerClient(boost::asio::any_io_executor,IClock&,WorkerClientOptions):impl_(std::make_shared<Impl>()){}
WorkerClient::~WorkerClient()=default;
Task<Status> WorkerClient::run(std::stop_token){co_return Error{"NOT_READY","Worker client not implemented",false,{}};}
bool WorkerClient::connected()const noexcept{return false;}
}
