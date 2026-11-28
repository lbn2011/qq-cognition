#include "net.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <openssl/crypto.h>
#include <openssl/ssl.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cctype>
#include <memory>
#include <set>
#include <stdexcept>
#include <type_traits>
namespace qq::adapters::detail {
namespace net=boost::asio;
namespace beast=boost::beast;
namespace http=beast::http;
using Tcp=net::ip::tcp;
using Tls=beast::ssl_stream<beast::tcp_stream>;
namespace {
Error invalid_url(){return {"INVALID_CONFIG","Expected an explicit safe HTTP or WebSocket endpoint",false,{}};}
std::string lowercase(std::string text){for(auto& c:text)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return text;}
template<class View>std::string text(const View& value){return {value.data(),value.size()};}
struct Operation {
  std::shared_ptr<Tcp::resolver> resolver;
  net::steady_timer timer;
  std::function<void()> abort;
  bool done{},timed_out{},cancelled{};
  Operation(net::any_io_executor ex):resolver(std::make_shared<Tcp::resolver>(ex)),timer(std::move(ex)){}
  void cancel(bool timeout){if(done)return;timed_out=timeout;cancelled=!timeout;resolver->cancel();if(abort)abort();}
  Error error()const {if(cancelled)return {"CANCELLED","Network operation cancelled",false,{}};if(timed_out)return {"DEADLINE_EXCEEDED","Network deadline reached",false,{}};return {"IO_ERROR","Network operation failed",false,{}};}
};
struct Finish {std::shared_ptr<Operation> operation;~Finish(){operation->done=true;operation->timer.cancel();if(operation->abort)operation->abort();}};
template<class Stream>
Task<Result<HttpResponse>> exchange(std::shared_ptr<Stream> stream,std::shared_ptr<net::ssl::context> tls,const Url& url,const HttpOptions& options,std::stop_token stop,const HttpChunk& chunk){
  (void)tls;
  auto ex=co_await net::this_coro::executor;
  auto operation=std::make_shared<Operation>(ex);
  operation->abort=[stream]{boost::system::error_code ec;auto& socket=beast::get_lowest_layer(*stream).socket();socket.cancel(ec);socket.close(ec);};
  Finish finish{operation};
  std::stop_callback callback{stop,[ex,operation]{net::post(ex,[operation]{operation->cancel(false);});}};
  operation->timer.expires_after(options.timeout);
  operation->timer.async_wait([operation](boost::system::error_code ec){if(!ec)operation->cancel(true);});
  if(stop.stop_requested())co_return Error{"CANCELLED","Network operation cancelled",false,{}};
  boost::system::error_code ec;
  auto endpoints=co_await operation->resolver->async_resolve(url.host,url.port,net::redirect_error(net::use_awaitable,ec));
  if(ec)co_return operation->error();
  if(!url.tls&&std::any_of(endpoints.begin(),endpoints.end(),[](const auto& entry){return !entry.endpoint().address().is_loopback();}))co_return invalid_url();
  co_await beast::get_lowest_layer(*stream).async_connect(endpoints,net::redirect_error(net::use_awaitable,ec));
  if(ec)co_return operation->error();
  if constexpr(std::is_same_v<Stream,Tls>){
    stream->set_verify_mode(net::ssl::verify_peer);
    stream->set_verify_callback(net::ssl::host_name_verification(url.host));
    if(!SSL_set_tlsext_host_name(stream->native_handle(),url.host.c_str()))co_return Error{"TLS_ERROR","TLS hostname setup failed",false,{}};
    co_await stream->async_handshake(net::ssl::stream_base::client,net::redirect_error(net::use_awaitable,ec));
    if(ec)co_return Error{"TLS_ERROR","TLS peer or hostname verification failed",false,{}};
  }
  http::request<http::string_body> request{http::verb::post,url.target,11};
  request.set(http::field::host,url.authority);request.set(http::field::user_agent,"qq-cognition/1");
  request.set(http::field::content_type,"application/json");request.set(http::field::accept,"application/json, text/event-stream");request.keep_alive(false);
  if(!options.bearer_token.empty())request.set(http::field::authorization,"Bearer "+options.bearer_token);
  request.body()=options.body;request.prepare_payload();
  co_await http::async_write(*stream,request,net::redirect_error(net::use_awaitable,ec));
  if(ec)co_return operation->error();
  beast::flat_buffer input;http::response_parser<http::buffer_body> parser;parser.body_limit(options.max_bytes);parser.header_limit(16384);
  co_await http::async_read_header(*stream,input,parser,net::redirect_error(net::use_awaitable,ec));
  if(ec)co_return operation->error();
  HttpResponse response;response.status=parser.get().result_int();
  for(const auto& field:parser.get().base())response.headers.emplace(lowercase(text(field.name_string())),text(field.value()));
  auto content_type=response.headers.find("content-type");const bool event_stream=content_type!=response.headers.end()&&lowercase(content_type->second).starts_with("text/event-stream");
  std::size_t received=0;
  while(!parser.is_done()){
    std::array<char,8192> buffer{};parser.get().body().data=buffer.data();parser.get().body().size=buffer.size();
    co_await http::async_read_some(*stream,input,parser,net::redirect_error(net::use_awaitable,ec));
    const auto size=buffer.size()-parser.get().body().size;received+=size;
    if(received>options.max_bytes)co_return Error{"RESPONSE_TOO_LARGE","Network response exceeds limit",false,{}};
    if(size){
      if(chunk&&response.status==200){auto status=chunk(std::string_view{buffer.data(),size},event_stream);if(auto error=std::get_if<Error>(&status))co_return *error;}
      else response.body.append(buffer.data(),size);
    }
    if(ec==http::error::need_buffer)ec={};
    if(ec)co_return operation->error();
    if(stop.stop_requested()||operation->cancelled||operation->timed_out)co_return operation->error();
  }
  co_return response;
}
Task<Result<HttpResponse>> owned_request(net::any_io_executor ex,HttpOptions options,std::stop_token stop,HttpChunk chunk){
  auto parsed=parse_url(options.endpoint);if(auto error=std::get_if<Error>(&parsed))co_return *error;
  if(!valid_token(options.bearer_token)||options.max_bytes==0||options.max_bytes>1048576||options.body.size()>1048576)co_return Error{"INVALID_CONFIG","Invalid bounded HTTP request",false,{}};
  if(stop.stop_requested())co_return Error{"CANCELLED","Network operation cancelled",false,{}};
  if(options.timeout.count()<=0)co_return Error{"DEADLINE_EXCEEDED","Network deadline reached",false,{}};
  const auto& url=std::get<Url>(parsed);
  try{
    if(url.tls){
      auto tls=std::make_shared<net::ssl::context>(net::ssl::context::tls_client);
      tls->set_options(net::ssl::context::no_sslv2|net::ssl::context::no_sslv3|net::ssl::context::no_tlsv1|net::ssl::context::no_tlsv1_1);
      if(options.ca_file.empty())tls->set_default_verify_paths();else tls->load_verify_file(options.ca_file);
      auto stream=std::make_shared<Tls>(ex,*tls);co_return co_await exchange(stream,tls,url,options,stop,chunk);
    }
    co_return co_await exchange(std::make_shared<beast::tcp_stream>(ex),{},url,options,stop,chunk);
  }catch(const std::exception&){co_return Error{"IO_ERROR","Network request failed",false,{}};}
}
}
Result<Url> parse_url(std::string_view endpoint,bool websocket){
  if(endpoint.empty()||endpoint.size()>4096||std::any_of(endpoint.begin(),endpoint.end(),[](unsigned char c){return c<=32||c>=127;})||endpoint.find('#')!=std::string_view::npos)return invalid_url();
  const auto separator=endpoint.find("://");if(separator==std::string_view::npos)return invalid_url();
  Url url;url.scheme=std::string(endpoint.substr(0,separator));url.tls=url.scheme=="https"||url.scheme=="wss";
  if(websocket?(url.scheme!="ws"&&url.scheme!="wss"):(url.scheme!="http"&&url.scheme!="https"))return invalid_url();
  const auto rest=endpoint.substr(separator+3);const auto slash=rest.find('/');const auto authority=rest.substr(0,slash);
  if(authority.empty()||authority.find('@')!=std::string_view::npos||authority.find('?')!=std::string_view::npos)return invalid_url();
  url.authority=std::string(authority);url.target=slash==std::string_view::npos?"/":std::string(rest.substr(slash));url.port=url.tls?"443":"80";
  if(authority.front()=='['){const auto end=authority.find(']');if(end==std::string_view::npos)return invalid_url();url.host=std::string(authority.substr(1,end-1));if(end+1<authority.size()){if(authority[end+1]!=':')return invalid_url();url.port=std::string(authority.substr(end+2));}}
  else{const auto colon=authority.find(':');url.host=std::string(authority.substr(0,colon));if(colon!=std::string_view::npos)url.port=std::string(authority.substr(colon+1));if(std::any_of(url.host.begin(),url.host.end(),[](unsigned char c){return !(std::isalnum(c)||c=='.'||c=='-');}))return invalid_url();}
  unsigned port{};const auto [end,error]=std::from_chars(url.port.data(),url.port.data()+url.port.size(),port);if(error!=std::errc{}||end!=url.port.data()+url.port.size()||port==0||port>65535||url.host.empty())return invalid_url();
  if(!url.tls){boost::system::error_code ec;const auto address=net::ip::make_address(url.host,ec);if(url.host!="localhost"&&(ec||!address.is_loopback()))return invalid_url();}
  return url;
}
Json bounded_json(std::string_view input){
  if(input.size()>1048576)throw std::invalid_argument("JSON byte limit");
  std::vector<std::set<std::string>> objects;std::size_t nodes=0;
  return Json::parse(input.begin(),input.end(),[&](int depth,Json::parse_event_t event,Json& value){
    if(depth>32||++nodes>131072)throw std::invalid_argument("JSON nesting or node limit");
    if(event==Json::parse_event_t::object_start)objects.emplace_back();
    if(event==Json::parse_event_t::key&&(objects.empty()||!objects.back().insert(value.get<std::string>()).second))throw std::invalid_argument("Duplicate JSON key");
    if(event==Json::parse_event_t::object_end)objects.pop_back();
    return true;
  });
}
bool valid_token(std::string_view token){return token.size()<=4096&&std::all_of(token.begin(),token.end(),[](unsigned char c){return c>32&&c<127;});}
bool constant_time_equal(std::string_view a,std::string_view b){return a.size()==b.size()&&CRYPTO_memcmp(a.data(),b.data(),a.size())==0;}
Task<Result<HttpResponse>> http_request(net::any_io_executor ex,HttpOptions options,std::stop_token stop,HttpChunk chunk){
  auto owner=net::make_strand(ex);co_return co_await net::co_spawn(owner,owned_request(owner,std::move(options),stop,chunk),net::use_awaitable);
}
}
