#pragma once
#include "qq/ports.hpp"
namespace qq::core {
class SystemClock final : public IClock {
 public:
  Instant now_utc() const noexcept override { return std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now()); }
  Tick now_tick() const noexcept override { return std::chrono::steady_clock::now(); }
};
}
