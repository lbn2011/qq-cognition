#include <catch2/catch_test_macros.hpp>
#include "qq/wire.hpp"
#include "qq/validation.hpp"
#include "qq/ports.hpp"
#include <limits>
#include <fstream>
TEST_CASE("committed Python Schema fixtures agree with C++ contract validation", "[foundation]") {
  std::ifstream input(QQ_FIXTURE_FILE);
  REQUIRE(input.good());
  const auto cases = qq::Json::parse(input);
  REQUIRE(cases.size() > 121);
  for (const auto& fixture : cases) {
    INFO(fixture.at("name").get<std::string>());
    const auto result = qq::validate_contract(fixture.at("dto").get<std::string>(), fixture.at("value"));
    REQUIRE(std::holds_alternative<std::monostate>(result) == fixture.at("valid").get<bool>());
  }
}
TEST_CASE("uint64 boundary revisions preserve zero and maximum", "[foundation]") {
  for (const auto text : {"0", "1", "9007199254740993", "18446744073709551615"}) {
    const auto parsed = qq::parse_revision(text);
    REQUIRE(std::holds_alternative<qq::Revision>(parsed));
    REQUIRE(qq::format_revision(std::get<qq::Revision>(parsed)) == text);
  }
  REQUIRE(std::get<qq::Revision>(qq::parse_revision("18446744073709551615")) == std::numeric_limits<qq::Revision>::max());
  for (const auto text : {"", "-1", "+1", " 1", "1 ", "01", "1.0", "18446744073709551616"}) {
    REQUIRE(std::holds_alternative<qq::Error>(qq::parse_revision(text)));
  }
}
TEST_CASE("strict JSON accepts a typed scope and rejects duplicate keys", "[foundation]") {
  const auto valid = qq::parse_document(R"({"account_id":"onebot11:42","scene_id":"onebot11:42:group:7"})");
  REQUIRE(std::holds_alternative<qq::Json>(valid));
  REQUIRE(std::holds_alternative<std::monostate>(qq::validate_contract("Scope", std::get<qq::Json>(valid))));
  REQUIRE(std::holds_alternative<qq::Error>(qq::parse_document(R"({"a":1,"a":2})")));
}
TEST_CASE("revision above JavaScript safe range round-trips", "[foundation]") {
  const auto parsed = qq::parse_revision("9007199254740993");
  REQUIRE(std::holds_alternative<qq::Revision>(parsed));
  REQUIRE(std::get<qq::Revision>(parsed) == 9007199254740993ULL);
  REQUIRE(qq::format_revision(std::get<qq::Revision>(parsed)) == "9007199254740993");
}
TEST_CASE("revision rejects noncanonical and overflowing input", "[foundation]") {
  REQUIRE(std::holds_alternative<qq::Error>(qq::parse_revision("01")));
  REQUIRE(std::holds_alternative<qq::Error>(qq::parse_revision("18446744073709551616")));
}
TEST_CASE("typed wire preserves revisions and omits absent optional fields", "[foundation]") {
  const auto input = qq::Json::parse(R"({"kind":"event","id":"fixture:event:1","revision":"18446744073709551615"})");
  const auto value = input.get<qq::EvidenceRef>();
  REQUIRE(value.revision == std::numeric_limits<qq::Revision>::max());
  REQUIRE(qq::Json(value) == input);
  const qq::Error error{"VALIDATION_ERROR", "invalid", false, std::nullopt};
  REQUIRE_FALSE(qq::Json(error).contains("current_revision"));
  REQUIRE_THROWS_AS(qq::Json::parse(R"({"kind":"event","id":"x","revision":1})").get<qq::EvidenceRef>(), std::invalid_argument);
}
TEST_CASE("UTC calendar timestamps normalize to milliseconds", "[foundation]") {
  const auto parsed = qq::parse_instant("2024-02-29T23:59:58.123456Z");
  REQUIRE(std::holds_alternative<qq::Instant>(parsed));
  REQUIRE(qq::format_instant(std::get<qq::Instant>(parsed)) == "2024-02-29T23:59:58.123Z");
  for (const auto text : {"2023-02-29T00:00:00Z", "2026-11-28T24:00:00Z", "2026-11-28T00:00:00+00:00", "invalid"}) REQUIRE(std::holds_alternative<qq::Error>(qq::parse_instant(text)));
}
TEST_CASE("closed fields, scope, tombstone and assistant tool variants reject leaks", "[foundation]") {
  auto scope = qq::Json::parse(R"({"account_id":"onebot11:42","scene_id":"onebot11:43:group:7"})");
  REQUIRE(std::holds_alternative<qq::Error>(qq::validate_contract("Scope", scope)));
  scope["scene_id"] = "onebot11:42:group:7";
  scope["role"] = "admin";
  REQUIRE(std::holds_alternative<qq::Error>(qq::validate_contract("Scope", scope)));
  const auto deleted = qq::Json::parse(R"({"memory_id":"m:1","revision":"2","scope":{"account_id":"onebot11:42","scene_id":"onebot11:42:group:7"},"status":"deleted","deleted_at":"2026-11-28T00:00:00.000Z"})");
  auto view = deleted.get<qq::MemoryView>();
  REQUIRE(std::holds_alternative<qq::MemoryTombstone>(view));
  REQUIRE(qq::Json(view) == deleted);
  auto leak = deleted;
  leak["claim"] = "private erased claim";
  REQUIRE(std::holds_alternative<qq::Error>(qq::validate_contract("MemoryView", leak)));
  const auto tool = qq::Json::parse(R"({"role":"assistant","tool_calls":[{"id":"call:1","name":"evidence_inspect","arguments":{"memory_id":"m:1"}}]})");
  REQUIRE(std::holds_alternative<std::monostate>(qq::validate_contract("ModelMessage", tool)));
  REQUIRE(qq::Json(tool.get<qq::ModelMessage>()) == tool);
  REQUIRE(std::holds_alternative<qq::Error>(qq::validate_contract("ModelMessage", qq::Json{{"role", "tool"}, {"content", "result"}})));
}
TEST_CASE("nested memory scopes reject cross-account aliases", "[foundation]") {
  const auto valid = qq::Json::parse(R"({"memory_id":"m:1","revision":"2","scope":{"account_id":"onebot11:42","scene_id":"onebot11:42:group:7"},"status":"deleted","deleted_at":"2026-11-28T00:00:00.000Z"})");
  REQUIRE(std::holds_alternative<std::monostate>(qq::validate_contract("MemoryTombstone", valid)));
  auto alias = valid;
  alias["scope"]["scene_id"] = "onebot11:43:group:7";
  REQUIRE(std::holds_alternative<qq::Error>(qq::validate_contract("MemoryTombstone", alias)));
}
TEST_CASE("nested budget validation preserves foreground concurrency", "[foundation]") {
  const auto valid = qq::Json::parse(R"({"revision":"1","model_concurrency":4,"foreground_reserve":2,"foreground_queue":64,"background_queue":32,"per_scene_queue":16,"foreground":{"max_model_calls":1,"max_input_tokens":2,"max_output_tokens":2,"max_tool_attempts":0,"max_children":0,"max_depth":0,"max_wall_ms":1},"deep":{"max_model_calls":1,"max_input_tokens":2,"max_output_tokens":2,"max_tool_attempts":0,"max_children":0,"max_depth":0,"max_wall_ms":1},"background":{"max_model_calls":1,"max_input_tokens":2,"max_output_tokens":2,"max_tool_attempts":0,"max_children":0,"max_depth":0,"max_wall_ms":1}})");
  REQUIRE(std::holds_alternative<std::monostate>(qq::validate_contract("BudgetConfiguration", valid)));
  auto unsafe = valid;
  unsafe["foreground_reserve"] = 5;
  REQUIRE(std::holds_alternative<qq::Error>(qq::validate_contract("BudgetConfiguration", unsafe)));
}
TEST_CASE("JSON ingress bounds reject nonfinite invalid UTF8 and excess depth", "[foundation]") {
  for (const auto text : {"NaN", "Infinity", "1e999", "{\"a\":1,\"a\":2}"}) REQUIRE(std::holds_alternative<qq::Error>(qq::parse_document(text)));
  const std::string invalid_utf8{'\"', static_cast<char>(0xff), '\"'};
  REQUIRE(std::holds_alternative<qq::Error>(qq::parse_document(invalid_utf8)));
  REQUIRE(std::holds_alternative<qq::Error>(qq::parse_document(std::string(33, '[') + "0" + std::string(33, ']'))));
  REQUIRE(std::holds_alternative<qq::Error>(qq::parse_document(std::string(1048577, ' '))));
}
