#include <catch2/catch_test_macros.hpp>
#include "qq/wire.hpp"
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
