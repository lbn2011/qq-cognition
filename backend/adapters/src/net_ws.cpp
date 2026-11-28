#include "net_ws.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <array>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <deque>
#include <stdexcept>
#include <type_traits>
namespace qq::adapters::detail {
namespace net=boost::asio;namespace beast=boost::beast;namespace http=beast::http;namespace ws=beast::websocket;
using Tcp=net::ip::tcp;using Tls=beast::ssl_stream<beast::tcp_stream>;
namespace {
Error closed(){return {"DISCONNECTED","WebSocket session unavailable",false,{}};}
std::string lower(std::string value){for(auto& c:value)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return value;}
template<class Stream>class Link final:public WsSession,public std::enable_shared_from_this<Link<Stream>> {
 public:
  using Wire=ws::stream<Stream>;
  net::any_io_executor owner;std::shared_ptr<Wire> wire;std::shared_ptr<net::ssl::context> tls;
  std::atomic<bool> live{false};
  Link(net::any_io_executor ex,std::shared_ptr<Wire> value,std::shared_ptr<net::ssl::context> context={}):owner(std::move(ex)),wire(std::move(value)),tls(std::move(context)),key(random_id()){}
  bool open()const noexcept override{return live.load();}
  Id id()const override{return key;}
  void abort()override {auto self=this->shared_from_this();net::post(owner,[self]{self->close_owned();});}
  void close_owned(){live.store(false);boost::system::error_code ec;auto& socket=beast::get_lowest_layer(*wire).socket();socket.cancel(ec);socket.close(ec);}
  void configure(){beast::get_lowest_layer(*wire).expires_never();wire->read_message_max(1048576);wire->set_option(ws::stream_base::timeout{std::chrono::seconds{5},std::chrono::seconds{45},true});wire->text(true);}
  Task<Status> write(std::string value,std::chrono::milliseconds timeout,std::stop_token stop)override {
    auto self=this->shared_from_this();co_return co_await net::co_spawn(owner,self->write_owned(std::move(value),timeout,stop),net::use_awaitable);
  }
  Task<Result<std::string>> read()override {auto self=this->shared_from_this();co_return co_await net::co_spawn(owner,self->read_owned(),net::use_awaitable);}
 private:
  struct Item {std::string text;net::steady_timer signal;std::optional<Status> result;std::stop_token stop;bool started{};Item(net::any_io_executor ex,std::string value,std::chrono::milliseconds timeout,std::stop_token token):text(std::move(value)),signal(std::move(ex)),stop(token){signal.expires_after(timeout);}};
  Id key;bool writing{},reading{};std::deque<std::shared_ptr<Item>> queue;
  Task<void> drain(){
    while(!queue.empty()){
      auto item=queue.front();
      if(!item->result){
        if(item->stop.stop_requested())item->result=Error{"CANCELLED","WebSocket write cancelled",false,{}};
        else if(item->signal.expiry()<=std::chrono::steady_clock::now())item->result=Error{"DEADLINE_EXCEEDED","WebSocket write expired",false,{}};
        else if(!live.load())item->result=closed();
        else {item->started=true;boost::system::error_code ec;co_await wire->async_write(net::buffer(item->text),net::redirect_error(net::use_awaitable,ec));if(!item->result)item->result=ec?Status{closed()}:Status{std::monostate{}};if(ec)close_owned();}
        item->signal.expires_at(Tick::min());
      }
      queue.pop_front();
    }
    writing=false;
  }
  Task<Status> write_owned(std::string value,std::chrono::milliseconds timeout,std::stop_token stop){
    if(stop.stop_requested())co_return Error{"CANCELLED","WebSocket write cancelled",false,{}};
    if(!live.load())co_return closed();
    if(value.size()>1048576||queue.size()>=32)co_return Error{"CAPACITY_EXCEEDED","WebSocket write bound reached",false,{}};
    if(timeout.count()<=0)co_return Error{"DEADLINE_EXCEEDED","WebSocket write expired",false,{}};
    auto item=std::make_shared<Item>(owner,std::move(value),timeout,stop);queue.push_back(item);auto self=this->shared_from_this();
    std::stop_callback callback{stop,[self,item]{net::post(self->owner,[item]{if(!item->result&&!item->started){item->result=Error{"CANCELLED","WebSocket write cancelled",false,{}};item->signal.expires_at(Tick::min());}});}};
    if(!writing){writing=true;net::co_spawn(owner,self->drain(),[self](std::exception_ptr error){if(error)self->close_owned();});}
    boost::system::error_code ec;co_await item->signal.async_wait(net::redirect_error(net::use_awaitable,ec));
    if(!item->result){item->result=Error{"DEADLINE_EXCEEDED","WebSocket write expired",false,{}};if(item->started)close_owned();}
    co_return *item->result;
  }
  Task<Result<std::string>> read_owned(){
    if(!live.load()||reading)co_return closed();reading=true;
    beast::flat_buffer buffer;boost::system::error_code ec;co_await wire->async_read(buffer,net::redirect_error(net::use_awaitable,ec));reading=false;
    if(ec||!wire->got_text()){close_owned();co_return closed();}
    co_return beast::buffers_to_string(buffer.data());
  }
};
template<class Stream>Task<void> serve(std::shared_ptr<Link<Stream>> link,WsHandlers handlers){
  auto deadline=std::make_shared<net::steady_timer>(link->owner);deadline->expires_after(std::chrono::seconds{5});
  deadline->async_wait([weak=std::weak_ptr<Link<Stream>>(link)](boost::system::error_code ec){if(!ec)if(auto value=weak.lock())value->close_owned();});
  bool accepted=false;
  try{
    boost::system::error_code ec;
    if constexpr(std::is_same_v<Stream,Tls>)co_await link->wire->next_layer().async_handshake(net::ssl::stream_base::server,net::redirect_error(net::use_awaitable,ec));
    if(!ec){
      beast::flat_buffer buffer;http::request_parser<http::empty_body> parser;parser.header_limit(16384);parser.body_limit(0);
      co_await http::async_read(link->wire->next_layer(),buffer,parser,net::redirect_error(net::use_awaitable,ec));
      if(!ec){
        const auto& request=parser.get();WsHandshake handshake;handshake.target=std::string(request.target());bool unique=true;
        for(const auto& field:request.base())if(!handshake.headers.emplace(lower(std::string(field.name_string())),std::string(field.value())).second)unique=false;
        Status authorized=Error{"UNAUTHORIZED","WebSocket authentication failed",false,{}};
        if(unique&&request.method()==http::verb::get&&ws::is_upgrade(request)&&handlers.authorize)authorized=handlers.authorize(handshake);
        if(std::holds_alternative<Error>(authorized)){
          http::response<http::string_body> response{http::status::unauthorized,11};response.keep_alive(false);response.body()="Unauthorized";response.prepare_payload();
          co_await http::async_write(link->wire->next_layer(),response,net::redirect_error(net::use_awaitable,ec));
        }else{
          link->configure();co_await link->wire->async_accept(request,net::redirect_error(net::use_awaitable,ec));
          if(!ec){deadline->cancel();link->live.store(true);accepted=true;
            auto opened=handlers.opened?co_await handlers.opened(link,handshake):Status{std::monostate{}};
            if(std::holds_alternative<std::monostate>(opened))while(link->open()){
              auto read=co_await link->read();if(std::holds_alternative<Error>(read))break;
              if(handlers.message){auto status=co_await handlers.message(link,std::get<std::string>(std::move(read)));if(std::holds_alternative<Error>(status))break;}
            }
          }
        }
      }
    }
  }catch(const std::exception&){}
  deadline->cancel();link->close_owned();if(accepted&&handlers.closed)handlers.closed(link);
}
template<class Stream>Task<Result<WsPtr>> dial(std::shared_ptr<Link<Stream>> link,const Url& url,WsConnect options,std::stop_token stop){
  auto resolver=std::make_shared<Tcp::resolver>(link->owner);auto timer=std::make_shared<net::steady_timer>(link->owner);timer->expires_after(std::chrono::seconds{5});
  timer->async_wait([resolver,link](boost::system::error_code ec){if(!ec){resolver->cancel();link->close_owned();}});
  struct Cleanup {std::shared_ptr<net::steady_timer> timer;~Cleanup(){timer->cancel();}} cleanup{timer};
  std::stop_callback callback{stop,[link,resolver]{net::post(link->owner,[link,resolver]{resolver->cancel();link->close_owned();});}};
  if(stop.stop_requested())co_return Error{"CANCELLED","WebSocket connection cancelled",false,{}};
  boost::system::error_code ec;auto endpoints=co_await resolver->async_resolve(url.host,url.port,net::redirect_error(net::use_awaitable,ec));
  if(ec)co_return closed();
  if(!url.tls&&std::any_of(endpoints.begin(),endpoints.end(),[](const auto& endpoint){return !endpoint.endpoint().address().is_loopback();}))co_return Error{"INVALID_CONFIG","Plaintext connection must remain loopback",false,{}};
  co_await beast::get_lowest_layer(*link->wire).async_connect(endpoints,net::redirect_error(net::use_awaitable,ec));if(ec)co_return closed();
  if constexpr(std::is_same_v<Stream,Tls>){
    auto& stream=link->wire->next_layer();stream.set_verify_mode(net::ssl::verify_peer);stream.set_verify_callback(net::ssl::host_name_verification(url.host));
    if(!SSL_set_tlsext_host_name(stream.native_handle(),url.host.c_str()))co_return Error{"TLS_ERROR","TLS hostname setup failed",false,{}};
    co_await stream.async_handshake(net::ssl::stream_base::client,net::redirect_error(net::use_awaitable,ec));if(ec)co_return Error{"TLS_ERROR","TLS peer or hostname verification failed",false,{}};
  }
  link->configure();link->wire->set_option(ws::stream_base::decorator([options](ws::request_type& request){request.set(http::field::authorization,"Bearer "+options.bearer_token);for(const auto& [name,value]:options.headers)request.set(name,value);}));
  co_await link->wire->async_handshake(url.authority,url.target,net::redirect_error(net::use_awaitable,ec));if(ec)co_return closed();
  link->live.store(true);co_return std::static_pointer_cast<WsSession>(link);
}
Task<Result<WsPtr>> connect_owned(net::any_io_executor owner,WsConnect options,std::stop_token stop){
  auto parsed=parse_url(options.endpoint,true);if(auto error=std::get_if<Error>(&parsed))co_return *error;
  if(options.bearer_token.empty()||!valid_token(options.bearer_token))co_return Error{"INVALID_CONFIG","Invalid WebSocket credential",false,{}};
  for(const auto& [name,value]:options.headers)if(!valid_token(name)||!valid_token(value))co_return Error{"INVALID_CONFIG","Invalid WebSocket header",false,{}};
  const auto url=std::get<Url>(parsed);
  try{if(url.tls){
    auto tls=std::make_shared<net::ssl::context>(net::ssl::context::tls_client);tls->set_options(net::ssl::context::no_sslv2|net::ssl::context::no_sslv3|net::ssl::context::no_tlsv1|net::ssl::context::no_tlsv1_1);
    if(options.ca_file.empty())tls->set_default_verify_paths();else tls->load_verify_file(options.ca_file);
    auto link=std::make_shared<Link<Tls>>(owner,std::make_shared<ws::stream<Tls>>(owner,*tls),tls);co_return co_await dial(link,url,std::move(options),stop);
  }
  auto link=std::make_shared<Link<beast::tcp_stream>>(owner,std::make_shared<ws::stream<beast::tcp_stream>>(owner));co_return co_await dial(link,url,std::move(options),stop);
  }catch(const std::exception&){co_return closed();}
}
}
struct WsListener::Impl:std::enable_shared_from_this<WsListener::Impl>{
  net::any_io_executor owner;Tcp::acceptor acceptor;ListenOptions options;WsHandlers handlers;std::map<Id,WsPtr> sessions;std::uint16_t bound_port{};bool running{},stopped{};
  Impl(net::any_io_executor ex,ListenOptions value,WsHandlers callbacks):owner(net::make_strand(ex)),acceptor(owner),options(std::move(value)),handlers(std::move(callbacks)){
    const auto address=net::ip::make_address(options.address);if(!address.is_loopback()&&!options.tls)throw std::invalid_argument("TLS required for non-loopback listener");
    const Tcp::endpoint endpoint{address,options.port};acceptor.open(endpoint.protocol());acceptor.set_option(Tcp::acceptor::reuse_address(true));acceptor.bind(endpoint);acceptor.listen(32);bound_port=acceptor.local_endpoint().port();
  }
  void shutdown(){stopped=true;boost::system::error_code ec;acceptor.cancel(ec);acceptor.close(ec);for(const auto& [id,session]:sessions){(void)id;session->abort();}}
  template<class Stream>void start(std::shared_ptr<Link<Stream>> link){
    const auto key=link->id();sessions.emplace(key,link);auto self=shared_from_this();
    net::co_spawn(owner,serve(link,handlers),[self,key,link](std::exception_ptr){link->abort();self->sessions.erase(key);});
  }
  Task<Status> run(std::stop_token stop){
    if(running)co_return Error{"ALREADY_RUNNING","WebSocket listener already started",false,{}};running=true;auto self=shared_from_this();
    std::stop_callback callback{stop,[self]{net::post(self->owner,[self]{self->shutdown();});}};
    while(!stopped&&!stop.stop_requested()){
      Tcp::socket socket{owner};boost::system::error_code ec;co_await acceptor.async_accept(socket,net::redirect_error(net::use_awaitable,ec));if(ec){if(stopped||stop.stop_requested())break;shutdown();co_return Error{"IO_ERROR","WebSocket accept failed",false,{}};}
      if(sessions.size()>=32){socket.close(ec);continue;}
      if(options.tls)start(std::make_shared<Link<Tls>>(owner,std::make_shared<ws::stream<Tls>>(std::move(socket),*options.tls),options.tls));
      else start(std::make_shared<Link<beast::tcp_stream>>(owner,std::make_shared<ws::stream<beast::tcp_stream>>(std::move(socket))));
    }
    shutdown();co_return std::monostate{};
  }
};
WsListener::WsListener(net::any_io_executor ex,ListenOptions options,WsHandlers handlers):impl_(std::make_shared<Impl>(std::move(ex),std::move(options),std::move(handlers))){}
WsListener::~WsListener()=default;
Task<Status> WsListener::run(std::stop_token stop){auto self=impl_;co_return co_await net::co_spawn(self->owner,self->run(stop),net::use_awaitable);}
std::uint16_t WsListener::port()const noexcept{return impl_->bound_port;}
Task<Result<WsPtr>> ws_connect(net::any_io_executor ex,WsConnect options,std::stop_token stop){auto owner=net::make_strand(ex);co_return co_await net::co_spawn(owner,connect_owned(owner,std::move(options),stop),net::use_awaitable);}
Id random_id(){std::array<unsigned char,16> bytes{};if(RAND_bytes(bytes.data(),static_cast<int>(bytes.size()))!=1)throw std::runtime_error("Random identifier unavailable");constexpr char digits[]="0123456789abcdef";std::string value;value.reserve(32);for(const auto byte:bytes){value+=digits[byte>>4];value+=digits[byte&15];}return value;}
}
