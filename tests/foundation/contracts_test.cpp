#include <catch2/catch_test_macros.hpp>
#include "qq/wire.hpp"
#include "qq/validation.hpp"
#include <limits>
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
