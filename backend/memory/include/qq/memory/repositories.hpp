#pragma once

#include "qq/ports.hpp"

#include <memory>
#include <string>

namespace qq::memory {
struct MongoConfig {
  std::string uri;
  std::string database;
};

std::shared_ptr<IRuntimeRepository> make_runtime_repository(MongoConfig config);
}
