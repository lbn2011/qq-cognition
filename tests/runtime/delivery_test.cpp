#include "qq/core/delivery.hpp"
#include "support/fixture.hpp"
#include <catch2/catch_test_macros.hpp>
using namespace qq;
TEST_CASE("delivery aggregate terminates all 39 terminal combinations", "[delivery]") {
  const std::vector<std::string> states={"accepted","rejected","cancelled"};
  std::size_t checked=0;
  for(int n=1;n<=3;++n) {
    int count=1; for(int i=0;i<n;++i) count*=3;
    for(int mask=0;mask<count;++mask) {
      int digits=mask,accepted=0,rejected=0; std::vector<MessageReceipt> receipts;
      for(int i=0;i<n;++i) { auto state=states.at(static_cast<std::size_t>(digits%3)); digits/=3; accepted+=state=="accepted"; rejected+=state=="rejected"; receipts.push_back({static_cast<std::uint32_t>(i),"a",state,Instant{},{},{}}); }
      auto state=core::delivery_state(receipts); REQUIRE(std::holds_alternative<std::string>(state));
      CHECK(std::get<std::string>(state)==(accepted==n?"delivered":accepted?"partial":rejected?"failed":"cancelled")); ++checked;
    }
  }
  CHECK(checked==39); CHECK(std::holds_alternative<Error>(core::delivery_state({})));
  std::vector<MessageReceipt> mixed={{0,"a","unknown",Instant{},{},{}},{1,"b","pending",Instant{},{},{}}};
  REQUIRE(std::holds_alternative<std::string>(core::delivery_state(mixed))); CHECK(std::get<std::string>(core::delivery_state(mixed))=="unknown");
}
TEST_CASE("delivery admission persists intent and sending marker before transport", "[delivery]") {
  test::FakeClock c; test::FakeRepository repo{c}; test::FakeSender sender; sender.repository=&repo; core::DeliveryEngine engine{repo,sender,c};
  auto result=test::run(engine.deliver(test::context(repo),test::draft(repo),{})); REQUIRE(std::holds_alternative<DeliveryIntent>(result));
  CHECK(sender.intent_existed); REQUIRE(sender.requests.size()==1); CHECK(std::get<DeliveryIntent>(result).state=="delivered");
  CHECK(repo.journal.front().starts_with("admit:")); CHECK(repo.journal.at(1).starts_with("sending:")); CHECK(repo.journal.at(2)=="receipt:accepted");
}
TEST_CASE("every stale admission variant rejects before invoking sender", "[delivery]") {
  for(int variant=0;variant<8;++variant) {
    test::FakeClock c; test::FakeRepository repo{c}; test::FakeSender sender; core::DeliveryEngine engine{repo,sender,c}; auto d=test::draft(repo); auto ctx=test::context(repo);
    switch(variant) {
      case 0: ++d.scene_epoch; break; case 1: ++d.observed_watermark; break; case 2: ++d.identity_revision; break;
      case 3: ++d.policy_revision; break; case 4: d.expires_at=c.now_utc(); break;
      case 5: d.reply_to="deleted"; repo.deleted.insert("deleted"); break;
      case 6: d.evidence_refs.push_back({"event","deleted",1}); repo.deleted.insert("deleted"); break;
      case 7: ctx.auth.allowed_scenes.clear(); break;
    }
    CHECK(std::holds_alternative<Error>(test::run(engine.deliver(ctx,d,{})))); CHECK(sender.requests.empty());
  }
}
TEST_CASE("first accepted second rejected is partial and remainder is cancelled", "[delivery]") {
  test::FakeClock c; test::FakeRepository repo{c}; test::FakeSender sender; sender.outcomes={{"accepted",Id{"-8"},{}},{"rejected",{},Error{"PLATFORM_REJECTED","Rejected",false,{}}}};
  core::DeliveryEngine engine{repo,sender,c}; auto result=test::run(engine.deliver(test::context(repo),test::draft(repo,3),{}));
  REQUIRE(std::holds_alternative<DeliveryIntent>(result)); const auto& d=std::get<DeliveryIntent>(result);
  CHECK(d.state=="partial"); REQUIRE(d.message_receipts.size()==3); CHECK(d.message_receipts.at(2).state=="cancelled"); CHECK(sender.requests.size()==2);
}
TEST_CASE("cancel before admission sends zero and creates no intent", "[delivery]") {
  test::FakeClock c; test::FakeRepository repo{c}; test::FakeSender sender; core::DeliveryEngine engine{repo,sender,c}; std::stop_source stop; stop.request_stop();
  CHECK(std::holds_alternative<Error>(test::run(engine.deliver(test::context(repo),test::draft(repo),stop.get_token())))); CHECK(sender.requests.empty()); CHECK(repo.deliveries.empty());
}
TEST_CASE("late acceptance is factual after cancellation and newer epoch", "[delivery]") {
  test::FakeClock c; test::FakeRepository repo{c}; test::FakeSender sender; core::DeliveryEngine engine{repo,sender,c}; std::stop_source stop;
  sender.before_ack=[&](const SendRequest& r){stop.request_stop(); ++repo.scene(r.scope).epoch;};
  auto result=test::run(engine.deliver(test::context(repo),test::draft(repo,2),stop.get_token())); REQUIRE(std::holds_alternative<DeliveryIntent>(result));
  const auto& d=std::get<DeliveryIntent>(result); CHECK(d.state=="partial"); CHECK(d.message_receipts.at(0).state=="accepted"); CHECK(d.message_receipts.at(1).state=="cancelled");
  auto& activity=repo.scene(d.draft.scope).activity; REQUIRE(activity.recent.size()==1); CHECK(activity.last_accepted_at==c.now_utc()); CHECK(activity.cooldown_until>c.now_utc());
}
