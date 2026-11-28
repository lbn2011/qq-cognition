#include "qq/adapters/onebot_gateway.hpp"
#include "qq/adapters/onebot.hpp"
#include "net_ws.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <atomic>
#include <deque>
namespace qq::adapters {
namespace net=boost::asio;
namespace {SendOutcome unknown(){return {"unknown",{},Error{"DELIVERY_UNKNOWN","Platform acceptance is unknown",false,{}}};}}
struct OneBotGateway::Impl:std::enable_shared_from_this<Impl>{
  struct Pending {Id session;net::steady_timer signal;std::optional<SendOutcome> result;Pending(net::any_io_executor ex,Id key,std::chrono::milliseconds wait):session(std::move(key)),signal(std::move(ex)){signal.expires_after(wait);}};
  net::any_io_executor owner;IClock& clock;OneBotOptions options;IngressSink sink;OneBotCodec codec;
  std::unique_ptr<detail::WsListener> listener;detail::WsPtr current;std::atomic<bool> online{false};Revision sequence{};
  std::map<Id,std::shared_ptr<Pending>> pending;std::deque<IngressEvent> ingress;bool draining{};
  Impl(net::any_io_executor ex,IClock& time,OneBotOptions opts,IngressSink callback):owner(net::make_strand(ex)),clock(time),options(std::move(opts)),sink(std::move(callback)),codec(options.self_id){
    if(options.self_id.empty()||options.bearer_token.empty()||!detail::valid_token(options.bearer_token)||!sink||options.send_timeout.count()<=0||options.send_timeout>std::chrono::seconds{30})throw std::invalid_argument("Invalid OneBot configuration");
  }
  void init(){
    auto weak=weak_from_this();detail::WsHandlers handlers;
    handlers.authorize=[weak](const detail::WsHandshake& request)->Status{
      auto self=weak.lock();if(!self)return Error{"UNAUTHORIZED","OneBot authentication failed",false,{}};
      auto get=[&](const char* key){const auto it=request.headers.find(key);return it==request.headers.end()?std::string{}:it->second;};
      if(request.target!=self->options.path||!detail::constant_time_equal(get("authorization"),"Bearer "+self->options.bearer_token)||get("x-self-id")!=self->options.self_id||get("x-client-role")!="Universal")return Error{"UNAUTHORIZED","OneBot authentication failed",false,{}};
      return std::monostate{};
    };
    handlers.opened=[weak](detail::WsPtr session,const detail::WsHandshake&)->Task<Status>{auto self=weak.lock();if(!self)co_return Error{"NOT_READY","Gateway stopped",false,{}};co_return co_await net::co_spawn(self->owner,self->attach(std::move(session)),net::use_awaitable);};
    handlers.message=[weak](detail::WsPtr session,std::string frame)->Task<Status>{auto self=weak.lock();if(!self)co_return Error{"NOT_READY","Gateway stopped",false,{}};co_return co_await net::co_spawn(self->owner,self->receive(std::move(session),std::move(frame)),net::use_awaitable);};
    handlers.closed=[weak](detail::WsPtr session){if(auto self=weak.lock())net::post(self->owner,[self,session]{self->disconnect(session);});};
    listener=std::make_unique<detail::WsListener>(owner,options.listen,std::move(handlers));
  }
  void disconnect(const detail::WsPtr& session){
    for(auto& [id,wait]:pending){(void)id;if(wait->session==session->id()&&!wait->result){wait->result=unknown();wait->signal.expires_at(Tick::min());}}
    if(current==session){online.store(false);current.reset();}
  }
  Task<Status> attach(detail::WsPtr session){if(current){auto old=current;disconnect(old);old->abort();}current=std::move(session);sequence=0;online.store(true);co_return std::monostate{};}
  Task<void> drain(){
    while(!ingress.empty()){
      auto event=std::move(ingress.front());ingress.pop_front();auto result=co_await sink(event);
      if(std::holds_alternative<Error>(result)){if(current)current->abort();ingress.clear();break;}
    }
    draining=false;
  }
  Task<Status> receive(detail::WsPtr session,std::string text){
    if(current!=session)co_return Error{"STALE_SESSION","OneBot session replaced",false,{}};
    try{
      auto frame=detail::bounded_json(text);if(!frame.is_object())co_return Error{"INVALID_EVENT","Expected a OneBot object",false,{}};
      if(frame.contains("echo")){
        if(frame["echo"].is_string()){
          const auto it=pending.find(frame["echo"].get<std::string>());
          if(it!=pending.end()&&it->second->session==session->id()&&!it->second->result){
            auto result=codec.response(frame,it->first);if(auto response=std::get_if<std::optional<SendOutcome>>(&result);response&&*response){it->second->result=**response;it->second->signal.expires_at(Tick::min());}
          }
        }
        co_return std::monostate{};
      }
      auto normalized=codec.normalize(frame,clock.now_utc(),session->id(),++sequence);
      if(auto error=std::get_if<Error>(&normalized))co_return *error;
      auto event=std::get<std::optional<IngressEvent>>(std::move(normalized));if(!event)co_return std::monostate{};
      if(ingress.size()>=64)co_return Error{"CAPACITY_EXCEEDED","OneBot ingress queue full",false,{}};
      ingress.push_back(std::move(*event));if(!draining){draining=true;auto self=shared_from_this();net::co_spawn(owner,self->drain(),[self](std::exception_ptr error){if(error){self->draining=false;self->ingress.clear();if(self->current)self->current->abort();}});}
      co_return std::monostate{};
    }catch(const std::exception&){co_return Error{"INVALID_EVENT","Invalid bounded OneBot frame",false,{}};}
  }
  Task<Result<SendOutcome>> send(SendRequest request,std::stop_token stop){
    if(stop.stop_requested())co_return SendOutcome{"cancelled",{},Error{"CANCELLED","Send cancelled before dispatch",false,{}}};
    const auto timeout=std::min(options.send_timeout,request.deadline_at-clock.now_utc());
    if(timeout.count()<=0)co_return SendOutcome{"cancelled",{},Error{"DEADLINE_EXCEEDED","Send expired before dispatch",false,{}}};
    auto command=codec.command(request);if(auto error=std::get_if<Error>(&command))co_return *error;
    if(!current||!current->open())co_return Error{"PLATFORM_UNAVAILABLE","OneBot session unavailable",false,{}};
    if(pending.size()>=64||pending.contains(request.attempt_id))co_return Error{"CAPACITY_EXCEEDED","OneBot pending command bound reached",false,{}};
    auto session=current;auto wait=std::make_shared<Pending>(owner,session->id(),timeout);pending.emplace(request.attempt_id,wait);
    const auto written=co_await session->write(std::get<Json>(command).dump(),timeout,stop);
    if(auto error=std::get_if<Error>(&written);error&&!wait->result){wait->result=error->code=="CANCELLED"?SendOutcome{"cancelled",{},*error}:unknown();}
    if(!wait->result){boost::system::error_code ec;co_await wait->signal.async_wait(net::redirect_error(net::use_awaitable,ec));}
    auto result=wait->result.value_or(unknown());pending.erase(request.attempt_id);co_return result;
  }
};
OneBotGateway::OneBotGateway(net::any_io_executor ex,IClock& clock,IRuntime& runtime,OneBotOptions options):OneBotGateway(std::move(ex),clock,std::move(options),[&runtime](const IngressEvent& event)->Task<Result<AppendEventResult>>{co_return co_await runtime.ingest(event);}){}
OneBotGateway::OneBotGateway(net::any_io_executor ex,IClock& clock,OneBotOptions options,IngressSink sink):impl_(std::make_shared<Impl>(std::move(ex),clock,std::move(options),std::move(sink))){impl_->init();}
OneBotGateway::~OneBotGateway()=default;
Task<Status> OneBotGateway::run(std::stop_token stop){auto self=impl_;co_return co_await self->listener->run(stop);}
std::uint16_t OneBotGateway::port()const noexcept{return impl_->listener->port();}
bool OneBotGateway::connected()const noexcept{return impl_->online.load();}
Task<Result<SendOutcome>> OneBotGateway::send(const SendRequest& request,std::stop_token stop){auto self=impl_;co_return co_await net::co_spawn(self->owner,self->send(request,stop),net::use_awaitable);}
}
