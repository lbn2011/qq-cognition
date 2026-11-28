#pragma once
#include <nlohmann/json.hpp>
#include "qq/wire.hpp"
namespace qq {
using Json = nlohmann::json;
Result<Json> parse_document(std::string_view bytes);
Status validate_contract(std::string_view name, const Json& value);
}
