#include "qq/validation.hpp"
#include "schema_data.hpp"
#include <algorithm>
#include <cmath>
#include <regex>
#include <set>
#include <stdexcept>
namespace qq {
namespace {
const Json& schema_root() {
  static const Json value = Json::parse(qq_schema_bytes());
  return value;
}
bool canonical_scope(const Json& value) {
  const auto account = value.at("account_id").get<std::string>();
  const auto scene = value.at("scene_id").get<std::string>();
  if (!std::regex_match(account, std::regex{"onebot11:[0-9]+"})) return false;
  const auto suffix = scene.starts_with(account + ":group:") ? account.size() + 7 : scene.starts_with(account + ":private:") ? account.size() + 9 : std::string::npos;
  if (suffix == std::string::npos || suffix >= scene.size()) return false;
  return std::all_of(scene.begin() + static_cast<std::ptrdiff_t>(suffix), scene.end(), [](unsigned char character) { return character >= '0' && character <= '9'; });
}
bool matches(const Json& rule, const Json& value, std::size_t depth = 0) {
  if (depth > 128) return false;
  if (rule.is_boolean()) return rule.get<bool>();
  if (rule.contains("$ref")) {
    const auto reference = rule.at("$ref").get<std::string>();
    if (!reference.starts_with("#/$defs/")) return false;
    if (!matches(schema_root().at("$defs").at(reference.substr(8)), value, depth + 1)) return false;
  }
  if (rule.contains("allOf")) for (const auto& item : rule.at("allOf")) if (!matches(item, value, depth + 1)) return false;
  for (const auto* keyword : {"anyOf", "oneOf"}) {
    if (rule.contains(keyword)) {
      std::size_t count = 0;
      for (const auto& item : rule.at(keyword)) if (matches(item, value, depth + 1)) ++count;
      if (count == 0 || (std::string_view{keyword} == "oneOf" && count != 1)) return false;
    }
  }
  if (rule.contains("not") && matches(rule.at("not"), value, depth + 1)) return false;
  if (rule.contains("if")) {
    const auto* branch = matches(rule.at("if"), value, depth + 1) ? "then" : "else";
    if (rule.contains(branch) && !matches(rule.at(branch), value, depth + 1)) return false;
  }
  if (rule.contains("const") && value != rule.at("const")) return false;
  if (rule.contains("enum")) {
    bool found = false;
    for (const auto& item : rule.at("enum")) if (item == value) found = true;
    if (!found) return false;
  }
  if (rule.contains("type")) {
    const auto type = rule.at("type").get<std::string>();
    const bool valid_type = (type == "null" && value.is_null()) ||
        (type == "object" && value.is_object()) || (type == "array" && value.is_array()) ||
        (type == "string" && value.is_string()) || (type == "integer" && value.is_number_integer()) ||
        (type == "number" && value.is_number()) || (type == "boolean" && value.is_boolean());
    if (!valid_type) return false;
  }
  if (rule.value("format", "") == "qq-budget") {
    if (value.contains("foreground_reserve") && value.contains("model_concurrency") && value.at("foreground_reserve").get<unsigned>() > value.at("model_concurrency").get<unsigned>()) return false;
  }
  if (rule.value("format", "") == "qq-scope" && !canonical_scope(value)) return false;
  if (value.is_object()) {
    if (rule.contains("minProperties") && value.size() < rule.at("minProperties").get<std::size_t>()) return false;
    if (rule.contains("maxProperties") && value.size() > rule.at("maxProperties").get<std::size_t>()) return false;
    if (rule.contains("required")) for (const auto& field : rule.at("required")) if (!value.contains(field.get<std::string>())) return false;
    const auto properties = rule.value("properties", Json::object());
    for (auto item = value.begin(); item != value.end(); ++item) {
      if (properties.contains(item.key())) {
        if (!matches(properties.at(item.key()), item.value(), depth + 1)) return false;
      } else if (rule.contains("additionalProperties") && !rule.at("additionalProperties").get<bool>()) return false;
    }
  }
  if (value.is_array()) {
    if (rule.contains("minItems") && value.size() < rule.at("minItems").get<std::size_t>()) return false;
    if (rule.contains("maxItems") && value.size() > rule.at("maxItems").get<std::size_t>()) return false;
    if (rule.value("uniqueItems", false)) for (std::size_t index = 0; index < value.size(); ++index) for (std::size_t previous = 0; previous < index; ++previous) if (value[index] == value[previous]) return false;
    if (rule.contains("items")) for (const auto& item : value) if (!matches(rule.at("items"), item, depth + 1)) return false;
  }
  if (value.is_string()) {
    const auto& text = value.get_ref<const std::string&>();
    std::size_t length = 0;
    for (const unsigned char character : text) if ((character & 0xc0U) != 0x80U) ++length;
    if (rule.contains("minLength") && length < rule.at("minLength").get<std::size_t>()) return false;
    if (rule.contains("maxLength") && length > rule.at("maxLength").get<std::size_t>()) return false;
    if (rule.contains("pattern") && !std::regex_search(text, std::regex{rule.at("pattern").get<std::string>()})) return false;
    if (rule.value("format", "") == "uint64" && std::holds_alternative<Error>(parse_revision(text))) return false;
    if (rule.value("format", "") == "date-time" && std::holds_alternative<Error>(parse_instant(text))) return false;
  }
  if (value.is_number()) {
    const auto number = value.get<double>();
    if (!std::isfinite(number)) return false;
    if (rule.contains("minimum") && number < rule.at("minimum").get<double>()) return false;
    if (rule.contains("maximum") && number > rule.at("maximum").get<double>()) return false;
    if (rule.contains("exclusiveMinimum") && number <= rule.at("exclusiveMinimum").get<double>()) return false;
    if (rule.contains("exclusiveMaximum") && number >= rule.at("exclusiveMaximum").get<double>()) return false;
  }
  return true;
}
}
Result<Json> parse_document(std::string_view bytes) {
  if (bytes.size() > 1048576) return Error{"PAYLOAD_TOO_LARGE", "JSON document exceeds 1 MiB", false, std::nullopt};
  try {
    std::vector<std::set<std::string>> objects;
    const auto callback = [&objects](int depth, Json::parse_event_t event, Json& item) {
      if (depth > 32) throw std::invalid_argument("JSON nesting exceeds 32");
      if (event == Json::parse_event_t::object_start) objects.emplace_back();
      if (event == Json::parse_event_t::key && !objects.back().insert(item.get<std::string>()).second) throw std::invalid_argument("Duplicate object key");
      if (event == Json::parse_event_t::object_end) objects.pop_back();
      if (event == Json::parse_event_t::value && item.is_number_float() && !std::isfinite(item.get<double>())) throw std::invalid_argument("Non-finite JSON number");
      return true;
    };
    return Json::parse(bytes.begin(), bytes.end(), callback, true, false);
  } catch (const std::exception&) {
    return Error{"INVALID_JSON", "Invalid, duplicate-key, non-finite, or over-deep JSON", false, std::nullopt};
  }
}
Status validate_contract(std::string_view name, const Json& value) {
  try {
    const auto& definitions = schema_root().at("$defs");
    const std::string key{name};
    if (!definitions.contains(key) || !matches(definitions.at(key), value)) return Error{"VALIDATION_ERROR", "Value does not match closed v1 contract " + key, false, std::nullopt};
    // Account-qualified scene checks run in the Scope schema format, including nested references.
    return std::monostate{};
  } catch (const std::exception&) {
    return Error{"VALIDATION_ERROR", "Invalid contract value", false, std::nullopt};
  }
}
}
