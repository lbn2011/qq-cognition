#pragma once
#include "qq/ports.hpp"
namespace qq::test {
struct FakeClock final : IClock {
  Instant utc{std::chrono::seconds{1700000000}};
  Tick tick{};
  Instant now_utc() const noexcept override { return utc; }
  Tick now_tick() const noexcept override { return tick; }
  void advance(std::chrono::milliseconds d) { utc+=d; tick+=d; }
};
}
