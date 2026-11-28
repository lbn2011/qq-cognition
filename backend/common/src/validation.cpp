#include "qq/validation.hpp"
namespace qq {
Result<Json> parse_document(std::string_view) {
  return Error{"INVALID_JSON", "strict parsing not implemented", false, std::nullopt};
}
Status validate_contract(std::string_view, const Json&) {
  return Error{"VALIDATION_ERROR", "contract validation not implemented", false, std::nullopt};
}
}
