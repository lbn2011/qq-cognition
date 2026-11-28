#include <catch2/catch_test_macros.hpp>
#include "qq/wire.hpp"
#include "qq/validation.hpp"
#include "qq/ports.hpp"
#include <limits>
#include <fstream>
#include <array>
#include <string_view>
namespace {
template <typename T>
void check_wire_case(std::string_view name, const qq::Json& value, bool expected) {
  INFO(name << ": " << value.dump());
  const bool valid = std::holds_alternative<std::monostate>(qq::validate_contract(name, value));
  CHECK(valid == expected);
  if (expected) {
    CHECK_NOTHROW(value.get<T>());
    if (valid) CHECK(qq::Json(value.get<T>()) == value);
  } else {
    CHECK_THROWS_AS(value.get<T>(), std::invalid_argument);
  }
}
qq::Json positive_fixture(std::string_view name) {
  std::ifstream input(QQ_FIXTURE_FILE);
  for (const auto& fixture : qq::Json::parse(input)) {
    if (fixture.at("dto") == name && fixture.at("valid") == true) return fixture.at("value");
  }
  throw std::runtime_error("Missing surrounding DTO fixture");
}
}
TEST_CASE("committed Python Schema fixtures agree with C++ contract validation", "[foundation]") {
  std::ifstream input(QQ_FIXTURE_FILE);
  REQUIRE(input.good());
  const auto cases = qq::Json::parse(input);
  REQUIRE(cases.size() > 121);
  for (const auto& fixture : cases) {
    INFO(fixture.at("name").get<std::string>());
    const auto result = qq::validate_contract(fixture.at("dto").get<std::string>(), fixture.at("value"));
    CHECK(std::holds_alternative<std::monostate>(result) == fixture.at("valid").get<bool>());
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
TEST_CASE("model structured values preserve omission non-null JSON and null rejection", "[foundation]") {
  auto response = qq::Json::parse(R"({"text":"","tool_calls":[],"input_tokens":0,"output_tokens":0,"finish_reason":"stop"})");
  check_wire_case<qq::ModelResponse>("ModelResponse", response, true);
  for (const auto& structured : qq::Json::parse(R"([{}, {"answer":"ok"}, [], [1,false], "ok", 0, false])")) {
    response["structured"] = structured;
    check_wire_case<qq::ModelResponse>("ModelResponse", response, true);
  }
  response["structured"] = nullptr;
  check_wire_case<qq::ModelResponse>("ModelResponse", response, false);
}
TEST_CASE("evidence state and kind prohibit deleted event content and preserve tombstones", "[foundation]") {
  const auto event = qq::Json::parse(R"({"event_id":"event:1","event_kind":"message","platform":"fixture","account_id":"onebot11:123","transport_id":"message:1","identity_strength":"strong","scope":{"account_id":"onebot11:123","scene_id":"onebot11:123:private:456"},"scene_kind":"private","author_id":"person:1","occurred_at":"2026-11-28T00:00:00.000Z","received_at":"2026-11-28T00:00:00.000Z","segments":[{"type":"text","text":"private content"}],"payload_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","revision":"1","sequence":"1"})");
  const auto audit = qq::Json::parse(R"({"event_id":"audit:1","revision":"1","scope":{"account_id":"onebot11:123","scene_id":"onebot11:123:private:456"},"actor_id":"operator:1","recorded_at":"2026-11-28T00:00:00.000Z","action":"correct","summary":"private audit content","restriction":{"allowed_audiences":[],"allowed_uses":["recall"]}})");
  const auto tombstone = qq::Json::parse(R"({"memory_id":"memory:1","revision":"2","scope":{"account_id":"onebot11:123","scene_id":"onebot11:123:private:456"},"status":"deleted","deleted_at":"2026-11-28T00:00:00.000Z"})");
  const std::array<std::string_view, 3> kinds{"event", "operator_event", "memory"};
  const std::array<qq::Json, 3> payloads{event, audit, tombstone};
  for (std::size_t index = 0; index < kinds.size(); ++index) {
    for (const auto state : {"current", "superseded", "deleted"}) {
      qq::Json view{{"ref", {{"kind", kinds[index]}, {"id", "evidence:1"}, {"revision", "1"}}}, {"state", state}};
      const bool content_free = std::string_view{state} == "deleted" && kinds[index] != "memory";
      if (!content_free) view[std::string{kinds[index]}] = payloads[index];
      check_wire_case<qq::EvidenceView>("EvidenceView", view, true);
      auto missing = view;
      missing.erase(std::string{kinds[index]});
      check_wire_case<qq::EvidenceView>("EvidenceView", missing, content_free);
      for (std::size_t other = 0; other < kinds.size(); ++other) {
        auto added = view;
        added[std::string{kinds[other]}] = payloads[other];
        check_wire_case<qq::EvidenceView>("EvidenceView", added, !content_free && other == index);
        auto replaced = missing;
        replaced[std::string{kinds[other]}] = payloads[other];
        check_wire_case<qq::EvidenceView>("EvidenceView", replaced, !content_free && other == index);
      }
    }
  }
}
TEST_CASE("active artifact kind binds every payload pair through nested consumers", "[foundation]") {
  const std::array<std::string_view, 4> kinds{"retrieval_policy", "scoped_preference", "procedure", "scheduling"};
  const auto payloads = qq::Json::parse(R"([
    {"lexical_weight":0.5,"vector_weight":0.5,"rrf_k":60,"echo_depth":1,"echo_items":4},
    {"scope":{"account_id":"onebot11:123","scene_id":"onebot11:123:private:456"},"preference":"brief replies"},
    {"scope":{"account_id":"onebot11:123","scene_id":"onebot11:123:private:456"},"trigger":"direct question","steps":["check evidence"],"contraindications":[]},
    {"background_delay_ms":1000,"curiosity_budget":{"max_model_calls":1,"max_input_tokens":16,"max_output_tokens":16,"max_tool_attempts":0,"max_children":0,"max_depth":0,"max_wall_ms":100},"critique_enabled":false}
  ])");
  for (std::size_t key_index = 0; key_index < kinds.size(); ++key_index) {
    for (std::size_t payload_index = 0; payload_index < kinds.size(); ++payload_index) {
      const bool expected = key_index == payload_index;
      qq::Json key{{"artifact_id", "artifact:1"}, {"artifact_kind", kinds[key_index]}};
      if (key_index == 1 || key_index == 2) key["scope"] = payloads[1].at("scope");
      const qq::Json artifact{{"key", key}, {"revision", "1"}, {"payload", payloads[payload_index]}, {"updated_at", "2026-11-28T00:00:00.000Z"}};
      check_wire_case<qq::ActiveArtifact>("ActiveArtifact", artifact, expected);
      const qq::Json state{{"kind", "active_artifact"}, {"id", "state:1"}, {"revision", "1"}, {"payload", artifact}, {"evidence_refs", qq::Json::array()}, {"updated_at", "2026-11-28T00:00:00.000Z"}};
      check_wire_case<qq::StateRecord>("StateRecord", state, expected);
      auto decision = positive_fixture("DecisionContext");
      decision["active_artifacts"] = qq::Json::array({artifact});
      check_wire_case<qq::DecisionContext>("DecisionContext", decision, expected);
      auto transition = positive_fixture("EvolutionTransitionResult");
      transition["active_artifact"] = artifact;
      check_wire_case<qq::EvolutionTransitionResult>("EvolutionTransitionResult", transition, expected);
    }
  }
}
