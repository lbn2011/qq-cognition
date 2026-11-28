#pragma once
#include "qq/result.hpp"
#include <string_view>
#include <chrono>
namespace qq {
using Instant = std::chrono::sys_time<std::chrono::milliseconds>;
Result<Revision> parse_revision(std::string_view value);
std::string format_revision(Revision value);
Result<Instant> parse_instant(std::string_view value);
std::string format_instant(Instant value);
}
