#include "qq/core/delivery.hpp"
#include "support/fixture.hpp"
#include <catch2/catch_test_macros.hpp>
using namespace qq;
TEST_CASE("platform acceptance with missing receipt recovers unknown and never resends", "[delivery][recovery]") {
  test::FakeClock c; test::FakeRepository durable{c}; test::FakeSender sender; core::DeliveryEngine first{durable,sender,c};
  durable.fail_receipt=true; auto ctx=test::context(durable); auto d=test::draft(durable);
  auto result=test::run(first.deliver(ctx,d,{})); CHECK(std::holds_alternative<Error>(result)); REQUIRE(sender.requests.size()==1);
  REQUIRE(durable.deliveries.size()==1); CHECK(durable.deliveries.begin()->second.message_receipts.at(0).state=="sending");
  durable.fail_receipt=false; test::FakeSender after_restart; core::DeliveryEngine second{durable,after_restart,c};
  auto recovery=test::run(second.recover(ctx)); CHECK(std::holds_alternative<std::monostate>(recovery)); CHECK(after_restart.requests.empty());
  auto& recovered=durable.deliveries.begin()->second; CHECK(recovered.message_receipts.at(0).state=="unknown");
  CHECK(std::holds_alternative<std::monostate>(test::run(second.recover(ctx)))); CHECK(after_restart.requests.empty());
  REQUIRE(durable.scene(d.scope).activity.recent.size()==1); CHECK(durable.scene(d.scope).activity.last_unknown_at==c.now_utc());
}
TEST_CASE("ambiguous send cancels remaining messages and survives independent runtime object", "[delivery][recovery]") {
  test::FakeClock c; test::FakeRepository durable{c}; test::FakeSender sender; sender.outcomes={{"unknown",{},Error{"TRANSPORT_LOST","Unknown",false,{}}}};
  core::DeliveryEngine engine{durable,sender,c}; auto d=test::draft(durable,3); auto result=test::run(engine.deliver(test::context(durable),d,{}));
  REQUIRE(std::holds_alternative<DeliveryIntent>(result)); auto intent=std::get<DeliveryIntent>(result); CHECK(intent.state=="unknown");
  CHECK(sender.requests.size()==1); CHECK(intent.message_receipts.at(1).state=="cancelled");
  core::DeliveryEngine restarted{durable,sender,c}; CHECK(std::holds_alternative<std::monostate>(test::run(restarted.recover(test::context(durable))))); CHECK(sender.requests.size()==1);
}
