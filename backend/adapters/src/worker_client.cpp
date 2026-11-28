#include "qq/adapters/worker.hpp"
#include "net_ws.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <algorithm>
#include <atomic>
#include <map>
#include <set>
#include <stdexcept>
namespace qq::adapters {
namespace net=boost::asio;
struct WorkerClient::Impl:std::enable_shared_from_this<WorkerClient::Impl>{
  struct Operation {WorkerRequest request;detail::WsPtr wire;std::stop_source stop;bool cancelled{};};
  net::any_io_executor owner;IClock& clock;WorkerClientOptions options;net::steady_timer backoff;detail::WsPtr wire;
  std::atomic<bool> online{false};bool running{};Revision generation{};Id session;std::map<Id,std::shared_ptr<Operation>> operations;std::set<Id> consumed;
  Impl(net::any_io_executor ex,IClock& time,WorkerClientOptions value):owner(net::make_strand(ex)),clock(time),options(std::move(value)),backoff(owner){
    if(std::holds_alternative<Error>(detail::parse_url(options.broker_endpoint,true))||std::holds_alternative<Error>(detail::parse_url(options.engine_endpoint))||options.bearer_token.empty()||!detail::valid_token(options.bearer_token)||options.reconnect_backoff.count()<10||options.reconnect_backoff>std::chrono::seconds{10})throw std::invalid_argument("Invalid portable worker configuration");
    (void)Json(WorkerHello{"hello",1,options.worker_id,"configuration",options.capabilities});
  }
  void cancel_all(){online.store(false);for(const auto& [id,operation]:operations){(void)id;operation->cancelled=true;operation->stop.request_stop();}if(wire)wire->abort();}
  Task<void> execute(std::shared_ptr<Operation> operation){
    Result<WorkerResult> result=Error{"WORKER_ENGINE_ERROR","Local inference engine failed",false,{}};
    try{
      const auto& request=operation->request;const auto remaining=std::chrono::duration_cast<std::chrono::milliseconds>(request.deadline_at-clock.now_utc());
      if(remaining.count()>0&&!operation->stop.stop_requested()){
        detail::HttpOptions http;http.endpoint=options.engine_endpoint;http.bearer_token=options.engine_bearer_token;http.ca_file=options.ca_file;http.timeout=std::min(remaining,std::chrono::milliseconds{30000});
        http.body=Json{{"operation",request.operation},{"model_id",request.model_id},{"model_revision",request.model_revision},{"dimensions",request.dimensions},{"input",request.input}}.dump();
        auto response=co_await detail::http_request(owner,std::move(http),operation->stop.get_token());
        if(auto reply=std::get_if<detail::HttpResponse>(&response);reply&&reply->status==200){
          WorkerResult output{"result",request.request_id,request.generation,request.embedding_namespace,detail::bounded_json(reply->body)};
          const auto valid=validate_worker_output(request,output);if(auto error=std::get_if<Error>(&valid))result=*error;else result=std::move(output);
        }
      }
    }catch(const std::exception&){result=Error{"WORKER_ENGINE_ERROR","Local inference engine returned invalid output",false,{}};}
    const auto found=operations.find(operation->request.request_id);if(found!=operations.end()&&found->second==operation)operations.erase(found);
    if(!operation->cancelled&&!operation->stop.stop_requested()&&online.load()&&wire==operation->wire&&generation==operation->request.generation&&clock.now_utc()<operation->request.deadline_at){
      std::string frame;if(auto output=std::get_if<WorkerResult>(&result))frame=Json(*output).dump();else frame=Json(WorkerError{"error",operation->request.request_id,operation->request.generation,std::get<Error>(result)}).dump();
      (void)co_await operation->wire->write(std::move(frame),std::chrono::milliseconds{1000});
    }
  }
  Task<Status> receive(detail::WsPtr connection){
    auto read=co_await connection->read();if(auto error=std::get_if<Error>(&read))co_return *error;
    try{
      const auto welcome=detail::bounded_json(std::get<std::string>(read)).get<WorkerWelcome>();if(welcome.generation==0||welcome.heartbeat_interval_ms!=15000)co_return Error{"INVALID_FRAME","Invalid broker welcome",false,{}};generation=welcome.generation;
    }catch(const std::exception&){co_return Error{"INVALID_FRAME","Invalid broker welcome",false,{}};}
    online.store(true);consumed.clear();
    while(connection->open()){
      auto incoming=co_await connection->read();if(auto error=std::get_if<Error>(&incoming))co_return *error;
      try{
        const auto frame=detail::bounded_json(std::get<std::string>(incoming));const auto type=frame.at("type").get<std::string>();
        if(type=="ping"||type=="pong"){
          const auto ping=frame.get<WorkerPing>();if(ping.session_id!=session)co_return Error{"INVALID_FRAME","Broker heartbeat session mismatch",false,{}};
          if(type=="ping"){auto sent=co_await connection->write(Json(WorkerPing{"pong",session,clock.now_utc()}).dump(),std::chrono::milliseconds{1000});if(auto error=std::get_if<Error>(&sent))co_return *error;}continue;
        }
        if(type=="cancel"){
          const auto cancel=frame.get<WorkerCancel>();const auto found=operations.find(cancel.request_id);
          if(cancel.generation==generation&&found!=operations.end()&&found->second->wire==connection){found->second->cancelled=true;found->second->stop.request_stop();}continue;
        }
        if(type!="infer")co_return Error{"INVALID_FRAME","Unexpected broker frame",false,{}};
        auto request=frame.get<WorkerRequest>();if(request.generation!=generation)continue;
        if(consumed.contains(request.request_id))continue;if(consumed.size()>=4096)co_return Error{"CAPACITY_EXCEEDED","Worker session request bound reached",false,{}};consumed.insert(request.request_id);
        const auto cap=std::find_if(options.capabilities.begin(),options.capabilities.end(),[&](const auto& value){return value.ready&&value.operation==request.operation&&value.model_id==request.model_id&&value.model_revision==request.model_revision&&value.dimensions==request.dimensions;});
        std::optional<Error> rejected;
        if(cap==options.capabilities.end()||request.input.dump().size()>(cap==options.capabilities.end()?0:cap->max_input_bytes))rejected=Error{"CAPABILITY_UNAVAILABLE","Requested local capability is not ready",false,{}};
        else if(clock.now_utc()>=request.deadline_at)rejected=Error{"DEADLINE_EXCEEDED","Worker request expired",false,{}};
        else{
          std::size_t same=0;for(const auto& [id,operation]:operations){(void)id;if(operation->request.operation==request.operation&&operation->request.model_id==request.model_id&&operation->request.model_revision==request.model_revision)++same;}
          if(same>=cap->max_concurrency||operations.size()>=4||operations.contains(request.request_id))rejected=Error{"CAPACITY_EXCEEDED","Local inference concurrency bound reached",false,{}};
        }
        if(rejected){(void)co_await connection->write(Json(WorkerError{"error",request.request_id,request.generation,*rejected}).dump(),std::chrono::milliseconds{1000});continue;}
        auto operation=std::make_shared<Operation>();operation->request=std::move(request);operation->wire=connection;operations.emplace(operation->request.request_id,operation);auto self=shared_from_this();
        net::co_spawn(owner,self->execute(operation),[self,operation](std::exception_ptr error){if(error){const auto found=self->operations.find(operation->request.request_id);if(found!=self->operations.end()&&found->second==operation)self->operations.erase(found);operation->wire->abort();}});
      }catch(const std::exception&){co_return Error{"INVALID_FRAME","Malformed broker protocol frame",false,{}};}
    }
    co_return Error{"DISCONNECTED","Broker disconnected",false,{}};
  }
  Task<Status> run(std::stop_token stop){
    if(running)co_return Error{"ALREADY_RUNNING","Portable worker already started",false,{}};running=true;auto self=shared_from_this();
    std::stop_callback callback{stop,[self]{net::post(self->owner,[self]{self->cancel_all();self->backoff.expires_at(Tick::min());});}};
    auto delay=options.reconnect_backoff;
    while(!stop.stop_requested()){
      auto connected=co_await detail::ws_connect(owner,{options.broker_endpoint,options.bearer_token,options.ca_file,{}},stop);
      if(auto value=std::get_if<detail::WsPtr>(&connected)){
        wire=*value;session=detail::random_id();auto hello=co_await wire->write(Json(WorkerHello{"hello",1,options.worker_id,session,options.capabilities}).dump(),std::chrono::milliseconds{5000},stop);
        if(std::holds_alternative<std::monostate>(hello)){(void)co_await receive(wire);delay=options.reconnect_backoff;}cancel_all();wire.reset();
      }
      if(stop.stop_requested())break;backoff.expires_after(delay);boost::system::error_code ec;co_await backoff.async_wait(net::redirect_error(net::use_awaitable,ec));delay=std::min(delay*2,std::chrono::milliseconds{5000});
    }
    cancel_all();co_return std::monostate{};
  }
};
WorkerClient::WorkerClient(net::any_io_executor ex,IClock& clock,WorkerClientOptions options):impl_(std::make_shared<Impl>(std::move(ex),clock,std::move(options))){}
WorkerClient::~WorkerClient()=default;
Task<Status> WorkerClient::run(std::stop_token stop){auto self=impl_;co_return co_await net::co_spawn(self->owner,self->run(stop),net::use_awaitable);}
bool WorkerClient::connected()const noexcept{return impl_->online.load();}
}
