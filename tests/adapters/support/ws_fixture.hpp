#pragma once
#include "qq/ports.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/use_future.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>
#include <catch2/catch_test_macros.hpp>
namespace qq::test {
namespace wsnet=boost::asio;
namespace wsbeast=boost::beast;
namespace websocket=boost::beast::websocket;
namespace wshttp=boost::beast::http;
class WsProbe {
 public:
  websocket::stream<wsbeast::tcp_stream> stream;
  explicit WsProbe(wsnet::any_io_executor executor):stream(executor){
    auto timeout=websocket::stream_base::timeout::suggested(wsbeast::role_type::client);timeout.handshake_timeout=std::chrono::milliseconds{500};stream.set_option(timeout);
  }
  Task<unsigned> connect(std::uint16_t port,std::string path="/onebot/v11",std::string token="fixture-token",std::string self="10001",std::string role="Universal"){
    co_await wsbeast::get_lowest_layer(stream).async_connect({wsnet::ip::make_address("127.0.0.1"),port},wsnet::use_awaitable);
    stream.set_option(websocket::stream_base::decorator([token=std::move(token),self=std::move(self),role=std::move(role)](websocket::request_type& request){request.set(wshttp::field::authorization,"Bearer "+token);request.set("X-Self-ID",self);request.set("X-Client-Role",role);}));
    websocket::response_type response;boost::system::error_code ec;co_await stream.async_handshake(response,"127.0.0.1",path,wsnet::redirect_error(wsnet::use_awaitable,ec));
    if(ec&&response.result_int()==0)throw boost::system::system_error(ec);co_return response.result_int();
  }
  Task<void> write(const Json& value){const auto text=value.dump();co_await stream.async_write(wsnet::buffer(text),wsnet::use_awaitable);}
  Task<Json> read(){wsbeast::flat_buffer input;co_await stream.async_read(input,wsnet::use_awaitable);co_return Json::parse(wsbeast::buffers_to_string(input.data()));}
  void abort(){boost::system::error_code ec;wsbeast::get_lowest_layer(stream).socket().close(ec);}
};
template<class Predicate>Task<void> until(Predicate predicate){
  auto executor=co_await wsnet::this_coro::executor;
  for(int n=0;n<200;++n){if(predicate())co_return;wsnet::steady_timer timer{executor,std::chrono::milliseconds{2}};co_await timer.async_wait(wsnet::use_awaitable);}
  REQUIRE(predicate());
}
template<class T>struct AsyncResult {std::optional<Result<T>> value;std::exception_ptr error;};
template<class T>std::shared_ptr<AsyncResult<T>> launch(wsnet::io_context& io,Task<Result<T>> task){
  auto result=std::make_shared<AsyncResult<T>>();wsnet::co_spawn(io,std::move(task),[result](std::exception_ptr error,Result<T> value){result->error=error;result->value=std::move(value);});return result;
}
template<class T>Task<Result<T>> completed(std::shared_ptr<AsyncResult<T>> result){
  co_await until([&]{return result->value.has_value();});if(result->error)std::rethrow_exception(result->error);co_return std::move(*result->value);
}
}
