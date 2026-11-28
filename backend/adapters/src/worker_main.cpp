#include "qq/adapters/worker.hpp"
#include "qq/core/clock.hpp"
#include "net.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/signal_set.hpp>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string_view>
namespace {
std::string environment(const char* key,bool required=true){const auto* value=std::getenv(key);if(!value||!*value){if(required)throw std::invalid_argument("Missing worker environment configuration");return {};}std::string result(value);if(result.size()>65536)throw std::invalid_argument("Worker environment value is too large");return result;}
}
int main(int argc,char** argv){
  if(argc==2&&std::string_view(argv[1])=="--help"){
    std::cout<<"qq-worker: portable broker client for an explicitly configured HTTP inference engine\n"
      <<"Required environment: QQ_WORKER_BROKER_URL, QQ_WORKER_TOKEN, QQ_WORKER_ID,\n"
      <<"  QQ_WORKER_CAPABILITIES (JSON WorkerCapability array), QQ_WORKER_ENGINE_URL\n"
      <<"Optional environment: QQ_WORKER_ENGINE_TOKEN, QQ_WORKER_CA_FILE\n"
      <<"Engine POST: {operation,model_id,model_revision,dimensions,input};\n"
      <<"  response: the exact EmbedOutput, RerankOutput, or ClassifyOutput object.\n"
      <<"Plaintext connections are limited to loopback. Remote connections require TLS.\n"
      <<"SIGINT/SIGTERM cancels local inference. Reconnect does not replay requests.\n";
    return 0;
  }
  if(argc!=1){std::cerr<<"Usage: qq-worker [--help]\n";return 2;}
  try{
    qq::adapters::WorkerClientOptions options;options.broker_endpoint=environment("QQ_WORKER_BROKER_URL");options.bearer_token=environment("QQ_WORKER_TOKEN");options.worker_id=environment("QQ_WORKER_ID");options.engine_endpoint=environment("QQ_WORKER_ENGINE_URL");options.engine_bearer_token=environment("QQ_WORKER_ENGINE_TOKEN",false);options.ca_file=environment("QQ_WORKER_CA_FILE",false);
    const auto capabilities=qq::adapters::detail::bounded_json(environment("QQ_WORKER_CAPABILITIES"));if(!capabilities.is_array())throw std::invalid_argument("Invalid worker capabilities");
    for(const auto& value:capabilities)options.capabilities.push_back(value.get<qq::WorkerCapability>());
    boost::asio::io_context io;qq::core::SystemClock clock;qq::adapters::WorkerClient client(io.get_executor(),clock,std::move(options));std::stop_source stop;int exit_code=0;
    boost::asio::signal_set signals(io,SIGINT,SIGTERM);signals.async_wait([&stop](boost::system::error_code error,int){if(!error)stop.request_stop();});
    boost::asio::co_spawn(io,client.run(stop.get_token()),[&](std::exception_ptr error,qq::Status status){if(error||std::holds_alternative<qq::Error>(status)){std::cerr<<"Worker stopped after a transport or configuration failure\n";exit_code=1;}stop.request_stop();signals.cancel();});
    io.run();return exit_code;
  }catch(const std::exception&){std::cerr<<"Invalid worker configuration; see qq-worker --help\n";return 2;}
}
