#pragma once
#include "qq/adapters/listen.hpp"
#include "qq/ports.hpp"
#include <boost/asio/any_io_executor.hpp>
namespace qq::adapters {
struct OneBotOptions {
  ListenOptions listen;
  Id self_id;
  std::string bearer_token;
  std::string path="/ingress/onebot/v11";
  std::chrono::milliseconds send_timeout{5000};
};
class OneBotGateway final : public IPlatformSender {
 public:
  using IngressSink=std::function<Task<Result<AppendEventResult>>(const IngressEvent&)>;
  OneBotGateway(boost::asio::any_io_executor,IClock&,IRuntime&,OneBotOptions);
  OneBotGateway(boost::asio::any_io_executor,IClock&,OneBotOptions,IngressSink);
  ~OneBotGateway();
  Task<Status> run(std::stop_token);
  std::uint16_t port() const noexcept;
  bool connected() const noexcept;
  Task<Result<SendOutcome>> send(const SendRequest&,std::stop_token) override;
 private:
  struct Impl;std::shared_ptr<Impl> impl_;
};
}
