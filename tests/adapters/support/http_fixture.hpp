#pragma once
#include "qq/ports.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <functional>
#include <mutex>
#include <map>
#include <sstream>
#include <thread>
namespace qq::test {
namespace net=boost::asio;
namespace http=boost::beast::http;
using Tcp=net::ip::tcp;
struct HttpReply {
  unsigned status=200;
  std::string content_type="application/json";
  std::string body;
  std::vector<std::string> fragments;
  std::map<std::string,std::string> headers;
  std::chrono::milliseconds delay{};
  bool truncate=false;
};
class HttpFixture {
 public:
  using Request=http::request<http::string_body>;
  using Handler=std::function<HttpReply(const Request&,std::size_t)>;
  explicit HttpFixture(Handler handler):acceptor_(io_,Tcp::endpoint{net::ip::make_address("127.0.0.1"),0}),handler_(std::move(handler)) {
    net::co_spawn(io_,accept(),[this](std::exception_ptr error){if(error)record_error(error);});
    thread_=std::jthread([this]{io_.run();});
  }
  ~HttpFixture(){io_.stop();if(thread_.joinable())thread_.join();}
  HttpFixture(const HttpFixture&)=delete;
  HttpFixture& operator=(const HttpFixture&)=delete;
  std::string url()const{return "http://127.0.0.1:"+std::to_string(acceptor_.local_endpoint().port())+"/v1/chat/completions";}
  std::vector<Request> requests()const{std::lock_guard lock{mutex_};return requests_;}
  void rethrow()const{std::lock_guard lock{mutex_};if(error_)std::rethrow_exception(error_);}
 private:
  net::io_context io_;
  Tcp::acceptor acceptor_;
  Handler handler_;
  mutable std::mutex mutex_;
  std::vector<Request> requests_;
  std::exception_ptr error_;
  std::jthread thread_;
  void record_error(std::exception_ptr error){std::lock_guard lock{mutex_};error_=error;}
  Task<void> accept(){
    while(acceptor_.is_open()){
      boost::system::error_code ec;auto socket=co_await acceptor_.async_accept(net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
      net::co_spawn(io_,serve(std::move(socket)),[this](std::exception_ptr error){if(error)record_error(error);});
    }
  }
  Task<void> serve(Tcp::socket socket){
    boost::beast::flat_buffer input;http::request_parser<http::string_body> parser;parser.body_limit(1048576);boost::system::error_code ec;
    co_await http::async_read(socket,input,parser,net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
    auto request=parser.release();std::size_t index;
    {std::lock_guard lock{mutex_};index=requests_.size();requests_.push_back(request);}
    auto reply=handler_(request,index);
    if(reply.delay.count()>0){net::steady_timer timer{io_,reply.delay};co_await timer.async_wait(net::use_awaitable);}
    std::ostringstream header;header<<"HTTP/1.1 "<<reply.status<<" Fixture\r\nContent-Type: "<<reply.content_type<<"\r\nConnection: close\r\n";
    for(const auto& [key,value]:reply.headers)header<<key<<": "<<value<<"\r\n";
    if(reply.fragments.empty())header<<"Content-Length: "<<reply.body.size()<<"\r\n\r\n";
    else header<<"Transfer-Encoding: chunked\r\n\r\n";
    const auto prefix=header.str();co_await net::async_write(socket,net::buffer(prefix),net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
    if(reply.fragments.empty()){
      const auto size=reply.truncate?reply.body.size()/2:reply.body.size();co_await net::async_write(socket,net::buffer(reply.body.data(),size),net::redirect_error(net::use_awaitable,ec));
    }else{
      for(const auto& fragment:reply.fragments){std::ostringstream size;size<<std::hex<<fragment.size()<<"\r\n";const auto start=size.str();
        co_await net::async_write(socket,net::buffer(start),net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
        co_await net::async_write(socket,net::buffer(fragment),net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
        co_await net::async_write(socket,net::buffer("\r\n",2),net::redirect_error(net::use_awaitable,ec));if(ec)co_return;
      }
      if(!reply.truncate)co_await net::async_write(socket,net::buffer("0\r\n\r\n",5),net::redirect_error(net::use_awaitable,ec));
    }
  }
};
inline Json completion(std::string content="{\"value\":\"ok\"}"){
  return {{"choices",Json::array({{{"index",0},{"message",{{"role","assistant"},{"content",std::move(content)}}},{"finish_reason","stop"}}})},{"usage",{{"prompt_tokens",12},{"completion_tokens",8}}}};
}
inline std::string sse(const Json& value){return "data: "+value.dump()+"\r\n\r\n";}
inline std::vector<std::string> byte_fragments(const std::string& text){std::vector<std::string> out;out.reserve(text.size());for(char byte:text)out.emplace_back(1,byte);return out;}
}
