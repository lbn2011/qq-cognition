#include "qq/core/identity.hpp"
#include <catch2/catch_test_macros.hpp>
using namespace qq;
namespace {
IngressEvent event() {
  IngressEvent e;
  e.platform="onebot11"; e.account_id="onebot11:10001";
  e.scope={e.account_id,"onebot11:10001:group:42"};
  e.event_kind="message"; e.transport_id="-7"; e.identity_strength="strong";
  e.scene_kind="group"; e.author_id="person:qq:onebot11:10001:7";
  e.occurred_at=Instant{std::chrono::seconds{1700000000}}; e.received_at=e.occurred_at;
  e.segments={{"text","hello",{}, {}}};
  return e;
}
}
// Mutation guarded: removing length prefixes aliases embedded delimiter values.
TEST_CASE("canonical tuple hashing has an independent SHA256 oracle", "[identity]") {
  const std::vector<std::string> none;
  CHECK(core::tuple_sha256(none)=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  const std::vector<std::string> a={"a\nb","c"}, b={"a","b\nc"};
  CHECK(core::tuple_sha256(a)!=core::tuple_sha256(b));
}
TEST_CASE("event identity binds account scene kind and signed transport ID", "[identity]") {
  auto a=event(); auto b=a;
  CHECK(core::event_identity(a).size()==64);
  b.account_id="onebot11:20002"; b.scope={b.account_id,"onebot11:20002:group:42"};
  CHECK(core::event_identity(a)!=core::event_identity(b));
  b=a; b.scope.scene_id="onebot11:10001:private:42";
  CHECK(core::event_identity(a)!=core::event_identity(b));
  b=a; b.event_kind="message_recalled";
  CHECK(core::event_identity(a)!=core::event_identity(b));
  b=a; b.transport_id="7";
  CHECK(core::event_identity(a)!=core::event_identity(b));
}
TEST_CASE("replay payload excludes receive time but binds immutable content", "[identity]") {
  auto a=event(); auto b=a;
  b.received_at+=std::chrono::hours{1};
  CHECK(core::immutable_payload_hash(a)==core::immutable_payload_hash(b));
  b.segments[0].text="changed";
  CHECK(core::immutable_payload_hash(a)!=core::immutable_payload_hash(b));
  b=a; b.author_id="person:qq:onebot11:10001:8";
  CHECK(core::immutable_payload_hash(a)!=core::immutable_payload_hash(b));
}
TEST_CASE("ingress rejects forged identity and hash before persistence", "[identity]") {
  auto e=event(); e.event_id=core::event_identity(e); e.payload_sha256=core::immutable_payload_hash(e);
  CHECK(std::holds_alternative<std::monostate>(core::validate_ingress(e)));
  e.event_id="forged";
  CHECK(std::holds_alternative<Error>(core::validate_ingress(e)));
}
