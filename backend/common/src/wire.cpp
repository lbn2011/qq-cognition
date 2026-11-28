#include "qq/wire.hpp"
#include <charconv>
#include <cstdio>
#include <regex>
namespace qq {
Result<Revision> parse_revision(std::string_view text) {
  if (text.empty() || text.size() > 20 || (text.size() > 1 && text.front() == '0')) {
    return Error{"VALIDATION_ERROR", "Expected canonical uint64 decimal", false, std::nullopt};
  }
  for (const char value : text) {
    if (value < '0' || value > '9') {
      return Error{"VALIDATION_ERROR", "Expected canonical uint64 decimal", false, std::nullopt};
    }
  }
  Revision value{};
  const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
  if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) {
    return Error{"VALIDATION_ERROR", "Revision exceeds uint64", false, std::nullopt};
  }
  return value;
}
std::string format_revision(Revision value) { return std::to_string(value); }
Result<Instant> parse_instant(std::string_view text) {
  static const std::regex pattern{R"(^([0-9]{4})-([0-9]{2})-([0-9]{2})T([0-9]{2}):([0-9]{2}):([0-9]{2})(\.[0-9]{1,9})?Z$)"};
  const std::string input{text};
  std::smatch parts;
  if (!std::regex_match(input, parts, pattern)) return Error{"VALIDATION_ERROR", "Expected UTC RFC3339 timestamp", false, std::nullopt};
  const auto part = [&parts](std::size_t index) { return std::stoi(parts[index].str()); };
  const std::chrono::year_month_day date{std::chrono::year{part(1)}, std::chrono::month{static_cast<unsigned>(part(2))}, std::chrono::day{static_cast<unsigned>(part(3))}};
  if (!date.ok() || part(1) < 1 || part(4) > 23 || part(5) > 59 || part(6) > 59) return Error{"VALIDATION_ERROR", "Invalid UTC calendar timestamp", false, std::nullopt};
  int fraction = 0;
  if (parts[7].matched) {
    auto digits = parts[7].str().substr(1);
    digits.append(3, '0');
    fraction = std::stoi(digits.substr(0, 3));
  }
  return Instant{std::chrono::sys_days{date}.time_since_epoch()} + std::chrono::hours{part(4)} + std::chrono::minutes{part(5)} + std::chrono::seconds{part(6)} + std::chrono::milliseconds{fraction};
}
std::string format_instant(Instant value) {
  const auto day = std::chrono::floor<std::chrono::days>(value);
  const std::chrono::year_month_day date{day};
  const std::chrono::hh_mm_ss time{value - day};
  char buffer[32]{};
  std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ", static_cast<int>(date.year()), static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()), static_cast<int>(time.hours().count()), static_cast<int>(time.minutes().count()), static_cast<int>(time.seconds().count()), static_cast<int>(time.subseconds().count()));
  return buffer;
}
}
