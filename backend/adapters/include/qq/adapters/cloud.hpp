#pragma once
#include "qq/ports.hpp"
#include <boost/asio/any_io_executor.hpp>
#include <memory>
namespace qq::adapters {
struct CloudOptions {
  std::string endpoint;
  std::string bearer_token;
  ModelCapabilities capabilities;
  std::size_t max_response_bytes=1048576;
  std::chrono::milliseconds request_timeout{30000};
  std::string ca_file;
};
// Exactly one physical HTTP attempt; application injects the core budgeted wrapper.
class CloudModelClient final : public IModelClient {
 public:
  CloudModelClient(boost::asio::any_io_executor,IClock&,CloudOptions);
  ~CloudModelClient();
  ModelCapabilities capabilities() const override;
  Task<Result<ModelResponse>> generate(const ModelRequest&,const DeltaSink&,std::stop_token) override;
 private:
  struct Impl; std::shared_ptr<Impl> impl_;
};
}
