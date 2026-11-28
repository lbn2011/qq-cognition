#include "qq/memory/repositories.hpp"

#include <catch2/catch_test_macros.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/use_future.hpp>

#include <chrono>
#include <cstdlib>
#include <future>
#include <string>
#include <utility>

namespace {
template <class T>
T wait_for(qq::Task<T> task) {
  boost::asio::io_context context;
  auto result = boost::asio::co_spawn(context, std::move(task), boost::asio::use_future);
  context.run();
  return result.get();
}

qq::memory::MongoConfig service_config() {
  const char* uri = std::getenv("QQ_MONGO_URI");
  REQUIRE(uri != nullptr);
  const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
  return {uri, "qq_memory_test_" + suffix};
}
}

TEST_CASE("owner lease is acquired from the configured Mongo replica set", "[memory][service]") {
  auto repository = qq::memory::make_runtime_repository(service_config());
  const auto expiry = std::chrono::floor<std::chrono::milliseconds>(
      std::chrono::system_clock::now() + std::chrono::seconds(30));

  auto acquired = wait_for(repository->acquire_owner("memory-test-owner", expiry));

  REQUIRE(std::holds_alternative<qq::OwnerLease>(acquired));
  CHECK(std::get<qq::OwnerLease>(acquired).instance_id == "memory-test-owner");
  CHECK(std::get<qq::OwnerLease>(acquired).fence > 0);
}
