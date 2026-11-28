#pragma once
#include "qq/adapters/listen.hpp"
#include "qq/ports.hpp"
#include <boost/asio/any_io_executor.hpp>
namespace qq::adapters {
std::string embedding_namespace(std::string_view provider,std::string_view model,std::string_view revision,std::uint32_t dimensions,std::string_view metric="Cosine");
Status validate_worker_output(const WorkerRequest&,const WorkerResult&);
struct WorkerRegistration {
  Id worker_id;
  std::string bearer_token;
  Id provider_id;
  std::vector<WorkerCapability> allow;
  std::string distance_metric="Cosine";
};
struct WorkerBrokerOptions {
  ListenOptions listen;
  std::vector<WorkerRegistration> workers;
  std::string path="/api/v1/workers/connect";
  std::size_t max_queue=32;
};
class WorkerBroker final : public IWorkerBroker {
 public:
  WorkerBroker(boost::asio::any_io_executor,IClock&,WorkerBrokerOptions);
  ~WorkerBroker();
  Task<Status> run(std::stop_token);
  std::uint16_t port() const noexcept;
  Task<Result<WorkerResult>> infer(const WorkerRequest&,std::stop_token) override;
  std::vector<WorkerView> snapshot(const AuthContext&)const override;
 private:
  struct Impl;std::shared_ptr<Impl> impl_;
};
struct WorkerClientOptions {
  std::string broker_endpoint;
  std::string bearer_token;
  Id worker_id;
  std::vector<WorkerCapability> capabilities;
  std::string engine_endpoint;
  std::string engine_bearer_token;
  std::string ca_file;
  std::chrono::milliseconds reconnect_backoff{250};
};
class WorkerClient {
 public:
  WorkerClient(boost::asio::any_io_executor,IClock&,WorkerClientOptions);
  ~WorkerClient();
  Task<Status> run(std::stop_token);
  bool connected()const noexcept;
 private:
  struct Impl;std::shared_ptr<Impl> impl_;
};
}
