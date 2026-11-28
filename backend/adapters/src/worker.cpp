#include "qq/adapters/worker.hpp"
#include "qq/core/identity.hpp"
#include "net_ws.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
namespace qq::adapters {
namespace net=boost::asio;
namespace {
Error invalid_output(){return {"INVALID_WORKER_OUTPUT","Worker result violates its request contract",false,{}};}
Error unavailable(bool retryable=false){return {"WORKER_UNAVAILABLE","No ready configured worker is available",retryable,{}};}
bool same_model(const WorkerCapability& a,const WorkerRequest& b){return a.operation==b.operation&&a.model_id==b.model_id&&a.model_revision==b.model_revision&&a.dimensions==b.dimensions;}
bool same_model(const WorkerCapability& a,const WorkerCapability& b){return a.operation==b.operation&&a.model_id==b.model_id&&a.model_revision==b.model_revision&&a.dimensions==b.dimensions;}
Status input_valid(const WorkerRequest& request){
  try{
    (void)Json(request);if(request.input.dump().size()>65536)return Error{"INVALID_REQUEST","Worker input exceeds byte bound",false,{}};
    if(request.operation=="embed"){
      const auto input=request.input.get<EmbedInput>();std::size_t bytes=0;for(const auto& text:input.texts)bytes+=text.size();
      if(bytes>65536)return Error{"INVALID_REQUEST","Embedding input exceeds byte bound",false,{}};
    }else if(request.operation=="rerank"){(void)request.input.get<RerankInput>();}
    else if(request.operation=="classify"){
      const auto input=request.input.get<ClassifyInput>();const std::set<std::string> labels(input.labels.begin(),input.labels.end());
      if(labels.size()!=input.labels.size())return Error{"INVALID_REQUEST","Classification labels must be unique",false,{}};
    }else return Error{"INVALID_REQUEST","Unsupported worker operation",false,{}};
    return std::monostate{};
  }catch(const std::exception&){return Error{"INVALID_REQUEST","Invalid worker inference request",false,{}};}
}
}
std::string embedding_namespace(std::string_view provider,std::string_view model,std::string_view revision,std::uint32_t dimensions,std::string_view metric){
  const std::vector<std::string> tuple{std::string(provider),std::string(model),std::string(revision),std::to_string(dimensions),std::string(metric)};
  return "emb_"+core::tuple_sha256(tuple);
}
Status validate_worker_output(const WorkerRequest& request,const WorkerResult& result){
  try{
    if(std::holds_alternative<Error>(input_valid(request)))return invalid_output();
    (void)Json(result);
    if(result.request_id!=request.request_id||result.generation!=request.generation||result.embedding_namespace!=request.embedding_namespace||result.output.dump().size()>1048576)return invalid_output();
    if(request.operation=="embed"){
      const auto input=request.input.get<EmbedInput>();const auto value=result.output.get<EmbedOutput>();
      if(value.vectors.size()!=input.texts.size())return invalid_output();
      for(const auto& vector:value.vectors){if(vector.size()!=request.dimensions)return invalid_output();for(const auto number:vector)if(!std::isfinite(number))return invalid_output();}
    }else if(request.operation=="rerank"){
      const auto input=request.input.get<RerankInput>();const auto value=result.output.get<RerankOutput>();
      if(value.scores.size()!=input.documents.size())return invalid_output();for(const auto number:value.scores)if(!std::isfinite(number))return invalid_output();
    }else{
      const auto input=request.input.get<ClassifyInput>();const auto value=result.output.get<ClassifyOutput>();std::set<std::string> expected(input.labels.begin(),input.labels.end()),seen;
      if(value.scores.size()!=expected.size()||!expected.contains(value.label))return invalid_output();
      for(const auto& score:value.scores)if(!expected.contains(score.label)||!seen.insert(score.label).second||!std::isfinite(score.score)||score.score<0||score.score>1)return invalid_output();
      if(seen!=expected)return invalid_output();
    }
    return std::monostate{};
  }catch(const std::exception&){return invalid_output();}
}
struct WorkerBroker::Impl:std::enable_shared_from_this<WorkerBroker::Impl>{
  struct Peer {
    detail::WsPtr wire;std::size_t registration{};std::optional<WorkerHello> hello;Revision generation{};std::uint32_t active{};
    Tick opened{},seen{},ping{};
  };
  struct Pending {
    WorkerRequest request;std::shared_ptr<Peer> peer;net::steady_timer signal;std::optional<Result<WorkerResult>> result;Tick expires;bool written{};
    Pending(net::any_io_executor ex,WorkerRequest value,Tick end):request(std::move(value)),signal(std::move(ex)),expires(end){signal.expires_at(end);}
  };
  net::any_io_executor owner;IClock& clock;WorkerBrokerOptions options;std::unique_ptr<detail::WsListener> listener;net::steady_timer maintenance;
  std::map<Id,std::shared_ptr<Peer>> peers;std::map<Id,std::shared_ptr<Pending>> pending;std::deque<Id> waiting;std::map<Id,Revision> generations;
  mutable std::mutex views_mutex;std::map<Id,WorkerView> views;bool running{},stopped{};
  Impl(net::any_io_executor ex,IClock& time,WorkerBrokerOptions value):owner(net::make_strand(ex)),clock(time),options(std::move(value)),maintenance(owner){
    if(options.max_queue==0||options.max_queue>128||options.path.empty()||options.workers.size()>32)throw std::invalid_argument("Invalid worker broker bounds");
    std::set<Id> ids;std::set<std::string> credentials;
    for(const auto& worker:options.workers){
      if(worker.worker_id.empty()||worker.provider_id.empty()||worker.bearer_token.empty()||!detail::valid_token(worker.bearer_token)||!ids.insert(worker.worker_id).second||!credentials.insert(worker.bearer_token).second||worker.allow.size()>16||(worker.distance_metric!="Cosine"&&worker.distance_metric!="Dot"&&worker.distance_metric!="Euclid"))throw std::invalid_argument("Invalid worker registration");
      for(const auto& cap:worker.allow)(void)Json(cap);
    }
  }
  std::optional<std::size_t> authenticated(const detail::WsHandshake& handshake)const{
    if(handshake.target!=options.path)return {};const auto auth=handshake.headers.find("authorization");if(auth==handshake.headers.end())return {};
    for(std::size_t i=0;i<options.workers.size();++i)if(detail::constant_time_equal(auth->second,"Bearer "+options.workers[i].bearer_token))return i;
    return {};
  }
  void initialize(){
    auto weak=weak_from_this();detail::WsHandlers handlers;
    handlers.authorize=[weak](const detail::WsHandshake& handshake)->Status{auto self=weak.lock();if(!self||!self->authenticated(handshake))return Error{"UNAUTHORIZED","Worker authentication failed",false,{}};return std::monostate{};};
    handlers.opened=[weak](detail::WsPtr wire,const detail::WsHandshake& handshake)->Task<Status>{auto self=weak.lock();if(!self)co_return unavailable();auto registration=self->authenticated(handshake);if(!registration)co_return unavailable();auto peer=std::make_shared<Peer>();peer->wire=std::move(wire);peer->registration=*registration;peer->opened=peer->seen=peer->ping=self->clock.now_tick();self->peers.emplace(peer->wire->id(),peer);co_return std::monostate{};};
    handlers.message=[weak](detail::WsPtr wire,std::string text)->Task<Status>{auto self=weak.lock();if(!self)co_return unavailable();co_return co_await net::co_spawn(self->owner,self->message(std::move(wire),std::move(text)),net::use_awaitable);};
    handlers.closed=[weak](detail::WsPtr wire){if(auto self=weak.lock())net::post(self->owner,[self,wire]{self->disconnect(wire);});};
    // Listener callbacks use the same strand as broker state, including pre-upgrade authorization.
    listener=std::make_unique<detail::WsListener>(owner,options.listen,std::move(handlers));
  }
  void notify(){for(const auto& [id,item]:pending){(void)id;item->signal.expires_at(Tick::min());}}
  void publish(const std::shared_ptr<Peer>& peer,bool online=true){
    if(!peer->hello)return;online=online&&peer->wire->open();std::lock_guard lock(views_mutex);auto& view=views[peer->hello->worker_id];
    view.worker_id=peer->hello->worker_id;++view.revision;view.state=online?(std::any_of(peer->hello->capabilities.begin(),peer->hello->capabilities.end(),[](const auto& cap){return cap.ready;})?"ready":"degraded"):"offline";
    view.capabilities=peer->hello->capabilities;view.active_jobs=peer->active;view.last_seen_at=clock.now_utc();
  }
  bool current(const std::shared_ptr<Peer>& peer)const{
    if(!peer->hello)return false;const auto found=generations.find(peer->hello->worker_id);return found!=generations.end()&&found->second==peer->generation;
  }
  void disconnect(const detail::WsPtr& wire){
    const auto found=peers.find(wire->id());if(found==peers.end())return;auto peer=found->second;
    for(const auto& [id,item]:pending){(void)id;if(item->peer==peer&&!item->result){item->result=unavailable(false);item->signal.expires_at(Tick::min());}}
    peer->active=0;if(current(peer))publish(peer,false);peers.erase(found);notify();
  }
  Task<Status> message(detail::WsPtr wire,std::string text){
    const auto found=peers.find(wire->id());if(found==peers.end())co_return unavailable();auto peer=found->second;
    try{
      const auto frame=detail::bounded_json(text);const auto type=frame.at("type").get<std::string>();
      if(!peer->hello){
        if(type!="hello")co_return Error{"INVALID_FRAME","Worker hello is required",false,{}};
        auto hello=frame.get<WorkerHello>();const auto& registered=options.workers[peer->registration];if(hello.worker_id!=registered.worker_id)co_return Error{"UNAUTHORIZED","Worker identity is not credential-bound",false,{}};
        std::set<std::string> unique;
        for(auto& cap:hello.capabilities){
          const auto allowed=std::find_if(registered.allow.begin(),registered.allow.end(),[&](const auto& value){return same_model(value,cap);});
          if(allowed==registered.allow.end()||cap.max_concurrency>allowed->max_concurrency||cap.max_input_bytes>allowed->max_input_bytes||!unique.insert(Json::array({cap.operation,cap.model_id,cap.model_revision,cap.dimensions}).dump()).second)co_return Error{"INVALID_CAPABILITY","Worker capability is not allowlisted",false,{}};
          cap.ready=cap.ready&&allowed->ready;
        }
        auto& generation=generations[hello.worker_id];if(generation==std::numeric_limits<Revision>::max())co_return unavailable();++generation;
        for(const auto& [id,other]:peers){(void)id;if(other!=peer&&other->hello&&other->hello->worker_id==hello.worker_id)other->wire->abort();}
        peer->hello=std::move(hello);peer->generation=generation;peer->seen=peer->ping=clock.now_tick();publish(peer);
        auto sent=co_await wire->write(Json(WorkerWelcome{"welcome",generation,15000}).dump());notify();co_return sent;
      }
      if(!current(peer))co_return unavailable();
      if(type=="ping"||type=="pong"){
        const auto ping=frame.get<WorkerPing>();if(ping.session_id!=peer->hello->session_id)co_return Error{"INVALID_FRAME","Worker heartbeat session mismatch",false,{}};
        peer->seen=clock.now_tick();publish(peer);if(type=="ping")co_return co_await wire->write(Json(WorkerPing{"pong",peer->hello->session_id,clock.now_utc()}).dump());co_return std::monostate{};
      }
      if(type!="result"&&type!="error")co_return Error{"INVALID_FRAME","Unexpected worker frame",false,{}};
      const auto id=frame.at("request_id").get<Id>();const auto generation=checked_revision(frame.at("generation"));const auto match=pending.find(id);
      if(match==pending.end()||match->second->result||match->second->peer!=peer||generation!=peer->generation)co_return std::monostate{};
      auto item=match->second;
      if(clock.now_tick()>=item->expires||clock.now_utc()>=item->request.deadline_at)co_return std::monostate{};
      if(type=="result"){
        auto result=frame.get<WorkerResult>();auto valid=validate_worker_output(item->request,result);if(auto error=std::get_if<Error>(&valid))item->result=*error;else item->result=std::move(result);
      }else{
        (void)frame.get<WorkerError>();item->result=Error{"WORKER_ERROR","Remote inference failed",false,{}};
      }
      peer->seen=clock.now_tick();publish(peer);item->signal.expires_at(Tick::min());co_return std::monostate{};
    }catch(const std::exception&){co_return Error{"INVALID_FRAME","Malformed worker protocol frame",false,{}};}
  }
  void release(const std::shared_ptr<Pending>& item){
    if(item->peer&&item->peer->active>0){--item->peer->active;if(current(item->peer))publish(item->peer);}
    pending.erase(item->request.request_id);waiting.erase(std::remove(waiting.begin(),waiting.end(),item->request.request_id),waiting.end());notify();
  }
  std::shared_ptr<Peer> select(const WorkerRequest& request)const{
    for(const auto& [id,peer]:peers){
      (void)id;if(!current(peer)||!peer->wire->open())continue;std::uint32_t total=1;
      for(const auto& cap:peer->hello->capabilities)if(cap.ready)total=std::max(total,cap.max_concurrency);
      if(peer->active>=total)continue;
      for(const auto& cap:peer->hello->capabilities)if(cap.ready&&same_model(cap,request)&&request.input.dump().size()<=cap.max_input_bytes){
        const auto& registration=options.workers[peer->registration];if(request.embedding_namespace!=embedding_namespace(registration.provider_id,cap.model_id,cap.model_revision,cap.dimensions,registration.distance_metric))continue;
        std::uint32_t active=0;for(const auto& [key,item]:pending){(void)key;if(item->peer==peer&&item->request.operation==request.operation&&item->request.model_id==request.model_id&&item->request.model_revision==request.model_revision)++active;}
        if(active<cap.max_concurrency)return peer;
      }
    }
    return {};
  }
  Task<Result<WorkerResult>> infer(WorkerRequest request,std::stop_token stop){
    if(stop.stop_requested())co_return Error{"CANCELLED","Worker inference cancelled",false,{}};
    if(stopped)co_return unavailable();
    const auto valid=input_valid(request);if(auto error=std::get_if<Error>(&valid))co_return *error;
    const auto remaining=std::chrono::duration_cast<std::chrono::milliseconds>(request.deadline_at-clock.now_utc());if(remaining.count()<=0)co_return Error{"DEADLINE_EXCEEDED","Worker request expired",false,{}};
    bool configured=false,online=false;
    for(const auto& registration:options.workers)for(const auto& cap:registration.allow)if(cap.ready&&same_model(cap,request)&&request.input.dump().size()<=cap.max_input_bytes&&request.embedding_namespace==embedding_namespace(registration.provider_id,cap.model_id,cap.model_revision,cap.dimensions,registration.distance_metric))configured=true;
    for(const auto& [id,peer]:peers){(void)id;if(current(peer)&&peer->wire->open())for(const auto& cap:peer->hello->capabilities)if(cap.ready&&same_model(cap,request))online=true;}
    if(!configured)co_return Error{"INVALID_REQUEST","Worker model namespace is not configured",false,{}};if(!online)co_return unavailable(true);
    if(pending.size()>=options.max_queue)co_return Error{"CAPACITY_EXCEEDED","Worker inference queue is full",false,{}};
    if(pending.contains(request.request_id))co_return Error{"DUPLICATE_REQUEST","Worker request is already pending",false,{}};
    auto item=std::make_shared<Pending>(owner,std::move(request),clock.now_tick()+remaining);pending.emplace(item->request.request_id,item);waiting.push_back(item->request.request_id);auto self=shared_from_this();
    std::stop_callback callback{stop,[self,item]{net::post(self->owner,[item]{item->signal.expires_at(Tick::min());});}};
    while(!item->result){
      item->signal.expires_at(item->expires);
      if(stopped||stop.stop_requested()){item->result=Error{"CANCELLED","Worker inference cancelled",false,{}};break;}
      if(clock.now_tick()>=item->expires||clock.now_utc()>=item->request.deadline_at){item->result=Error{"DEADLINE_EXCEEDED","Worker inference expired",false,{}};break;}
      if(!item->peer&&!waiting.empty()&&waiting.front()==item->request.request_id){
        auto selected=select(item->request);
        if(selected){
          waiting.pop_front();item->peer=selected;item->request.generation=selected->generation;++selected->active;publish(selected);notify();
          const auto left=std::min(std::chrono::milliseconds{5000},std::chrono::duration_cast<std::chrono::milliseconds>(item->expires-clock.now_tick()));
          const auto sent=co_await selected->wire->write(Json(item->request).dump(),left,stop);
          if(auto error=std::get_if<Error>(&sent)){if(!item->result)item->result=error->code=="CANCELLED"?*error:unavailable(false);}else item->written=true;
          if(item->result)break;
        }
      }
      boost::system::error_code ec;co_await item->signal.async_wait(net::redirect_error(net::use_awaitable,ec));
    }
    if(item->written&&item->peer&&item->peer->wire->open()&&std::holds_alternative<Error>(*item->result)){
      const auto& error=std::get<Error>(*item->result);if(error.code=="CANCELLED"||error.code=="DEADLINE_EXCEEDED"){
        (void)co_await item->peer->wire->write(Json(WorkerCancel{"cancel",item->request.request_id,item->request.generation}).dump(),std::chrono::milliseconds{1000});
      }
    }
    auto result=std::move(*item->result);release(item);co_return result;
  }
  void shutdown(){stopped=true;maintenance.cancel();for(const auto& [id,peer]:peers){(void)id;peer->wire->abort();}notify();}
  Task<void> heartbeat(){
    while(!stopped){maintenance.expires_after(std::chrono::seconds{1});boost::system::error_code ec;co_await maintenance.async_wait(net::redirect_error(net::use_awaitable,ec));if(ec||stopped)break;
      std::vector<std::shared_ptr<Peer>> expired,pings;const auto now=clock.now_tick();
      for(const auto& [id,peer]:peers){(void)id;if((!peer->hello&&now-peer->opened>=std::chrono::seconds{5})||(peer->hello&&now-peer->seen>=std::chrono::seconds{45}))expired.push_back(peer);else if(peer->hello&&now-peer->ping>=std::chrono::seconds{15}){peer->ping=now;pings.push_back(peer);}}
      for(const auto& peer:expired)peer->wire->abort();
      for(const auto& peer:pings)(void)co_await peer->wire->write(Json(WorkerPing{"ping",peer->hello->session_id,clock.now_utc()}).dump(),std::chrono::milliseconds{1000});
    }
  }
  Task<Status> run(std::stop_token stop){
    if(running)co_return Error{"ALREADY_RUNNING","Worker broker is already running",false,{}};running=true;auto self=shared_from_this();std::stop_callback callback{stop,[self]{net::post(self->owner,[self]{self->shutdown();});}};
    net::co_spawn(owner,self->heartbeat(),[self](std::exception_ptr error){if(error)self->shutdown();});auto result=co_await listener->run(stop);shutdown();co_return result;
  }
};
WorkerBroker::WorkerBroker(net::any_io_executor ex,IClock& clock,WorkerBrokerOptions options):impl_(std::make_shared<Impl>(std::move(ex),clock,std::move(options))){impl_->initialize();}
WorkerBroker::~WorkerBroker()=default;
Task<Status> WorkerBroker::run(std::stop_token stop){auto self=impl_;co_return co_await net::co_spawn(self->owner,self->run(stop),net::use_awaitable);}
std::uint16_t WorkerBroker::port()const noexcept{return impl_->listener->port();}
Task<Result<WorkerResult>> WorkerBroker::infer(const WorkerRequest& request,std::stop_token stop){auto self=impl_;co_return co_await net::co_spawn(self->owner,self->infer(request,stop),net::use_awaitable);}
std::vector<WorkerView> WorkerBroker::snapshot(const AuthContext& auth)const{
  if(auth.principal_id.empty()||(auth.role!="admin"&&auth.role!="operator"&&auth.role!="viewer"))return {};
  std::lock_guard lock(impl_->views_mutex);std::vector<WorkerView> result;for(const auto& [id,view]:impl_->views){(void)id;result.push_back(view);}return result;
}
}
