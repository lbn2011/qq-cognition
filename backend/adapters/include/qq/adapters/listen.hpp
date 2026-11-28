#pragma once
#include <boost/asio/ssl/context.hpp>
#include <memory>
#include <string>
#include <cstdint>
namespace qq::adapters {
struct ListenOptions {
  std::string address="127.0.0.1";
  std::uint16_t port=0;
  std::shared_ptr<boost::asio::ssl::context> tls;
};
}
