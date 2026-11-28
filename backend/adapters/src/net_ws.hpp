#pragma once
#include "net.hpp"
#include "qq/adapters/listen.hpp"
#include <memory>
namespace qq::adapters::detail {
struct WsHandshake {std::string target;std::map<std::string,std::string> headers;};
class WsSession {
 public:
  virtual ~WsSession()=default;
  virtual Task<Status> write(std::string,std::chrono::milliseconds timeout=std::chrono::milliseconds{5000},std::stop_token={})=0;
  virtual Task<Result<std::string>> read()=0;
  virtual void abort()=0;
  virtual bool open()const noexcept=0;
  virtual Id id()const=0;
};
using WsPtr=std::shared_ptr<WsSession>;
struct WsHandlers {
  std::function<Status(const WsHandshake&)> authorize;
  std::function<Task<Status>(WsPtr,const WsHandshake&)> opened;
  std::function<Task<Status>(WsPtr,std::string)> message;
  std::function<void(WsPtr)> closed;
};
class WsListener {
 public:
  WsListener(boost::asio::any_io_executor,ListenOptions,WsHandlers);
  ~WsListener();
  Task<Status> run(std::stop_token);
  std::uint16_t port()const noexcept;
 private:struct Impl;std::shared_ptr<Impl> impl_;
};
struct WsConnect {std::string endpoint,bearer_token,ca_file;std::map<std::string,std::string> headers;};
Task<Result<WsPtr>> ws_connect(boost::asio::any_io_executor,WsConnect,std::stop_token);
Id random_id();
}
