#include "qq/wire.hpp"
namespace qq {
Result<Revision> parse_revision(std::string_view) {
  return Error{"VALIDATION_FAILED", "revision parsing not implemented", false, std::nullopt};
}
std::string format_revision(Revision value) { return std::to_string(value); }
}
