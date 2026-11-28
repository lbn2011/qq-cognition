#pragma once
#include "qq/ports.hpp"
#include <boost/asio/any_io_executor.hpp>
#include <functional>
#include <map>
namespace qq::adapters::detail {
struct Url { bool tls{};std::string scheme,host,port,target,authority; };
Result<Url> parse_url(std::string_view,bool websocket=false);
Json bounded_json(std::string_view);
bool valid_token(std::string_view);
bool constant_time_equal(std::string_view,std::string_view);
struct HttpOptions {
  std::string endpoint,bearer_token,body,ca_file;
  std::size_t max_bytes=1048576;
  std::chrono::milliseconds timeout{30000};
};
struct HttpResponse { unsigned status{};std::map<std::string,std::string> headers;std::string body; };
using HttpChunk=std::function<Status(std::string_view,bool event_stream)>;
Task<Result<HttpResponse>> http_request(boost::asio::any_io_executor,HttpOptions,std::stop_token,HttpChunk = {});
}
