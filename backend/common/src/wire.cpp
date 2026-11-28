#include "qq/wire.hpp"
#include <charconv>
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
}
}
