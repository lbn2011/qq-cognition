#include "qq/core/runtime.hpp"
#include "support/fake_cognition.hpp"
#include <catch2/catch_test_macros.hpp>
using namespace qq;
namespace {
struct Fixture {
  boost::asio::io_context io; test::FakeClock clock; test::FakeRepository repository{clock}; test::FakeState state{clock}; test::FakeMemory memory{clock};
  test::FakeCognition cognition{io.get_executor(),clock}; test::FakeSender sender; core::Scheduler scheduler{io.get_executor(),clock}; core::BudgetLedger ledger{clock};
  core::RuntimeOptions options; std::unique_ptr<core::Runtime> runtime; std::stop_source stop; std::future<Status> startup;
  Fixture() {
    options.auth=test::context(repository).auth; options.maintenance_interval=std::chrono::milliseconds{10};
    runtime=std::make_unique<core::Runtime>(io.get_executor(),repository,state,memory,cognition,sender,clock,scheduler,ledger,options);
    startup=boost::asio::co_spawn(io,runtime->start(stop.get_token()),boost::asio::use_future); pump();
  }
  ~Fixture(){stop.request_stop(); cognition.release(); io.restart(); io.run();}
  void pump(){io.restart(); io.poll();}
  template<class T> T finish(Task<T> task) {
    auto result=boost::asio::co_spawn(io,std::move(task),boost::asio::use_future); pump();
    REQUIRE(result.wait_for(std::chrono::milliseconds{0})==std::future_status::ready); return result.get();
  }
  IngressEvent event(std::string raw="-7",std::string scene="42") {
    IngressEvent e; e.platform="onebot11"; e.account_id="onebot11:10001"; e.scope={e.account_id,e.account_id+":group:"+scene};
    e.scene_kind="group"; e.event_kind="message"; e.identity_strength="strong"; e.transport_id=std::move(raw); e.author_id="person:qq:onebot11:10001:7";
    e.occurred_at=clock.now_utc(); e.received_at=clock.now_utc(); e.segments={{"text","hello",{},{}}};
    e.event_id=core::event_identity(e); e.payload_sha256=core::immutable_payload_hash(e); return e;
  }
};
}
TEST_CASE("persisted replay advances epoch and foreground cognition exactly once", "[actor]") {
  Fixture f; REQUIRE(f.runtime->ready()); auto e=f.event();
  auto inserted=f.finish(f.runtime->ingest(e)); REQUIRE(std::holds_alternative<AppendEventResult>(inserted)); f.pump();
  e.received_at+=std::chrono::hours{1}; auto duplicate=f.finish(f.runtime->ingest(e));
  REQUIRE(std::holds_alternative<AppendEventResult>(duplicate)); CHECK(std::get<AppendEventResult>(duplicate).disposition=="duplicate");
  CHECK(f.repository.scene(e.scope).epoch==1); CHECK(f.cognition.contexts.size()==1); CHECK(f.sender.requests.size()==1);
  e.segments[0].text="changed"; e.payload_sha256=core::immutable_payload_hash(e); auto conflict=f.finish(f.runtime->ingest(e));
  REQUIRE(std::holds_alternative<AppendEventResult>(conflict)); CHECK(std::get<AppendEventResult>(conflict).disposition=="conflict"); CHECK(f.cognition.contexts.size()==1);
}
TEST_CASE("suspended scene A cannot block independent scene B", "[actor]") {
  Fixture f; REQUIRE(f.runtime->ready()); f.cognition.block_scene="onebot11:10001:group:42";
  REQUIRE(std::holds_alternative<AppendEventResult>(f.finish(f.runtime->ingest(f.event())))); f.pump();
  REQUIRE(std::holds_alternative<AppendEventResult>(f.finish(f.runtime->ingest(f.event("-8","43"))))); f.pump();
  REQUIRE(f.sender.requests.size()==1); CHECK(f.sender.requests[0].scope.scene_id=="onebot11:10001:group:43");
  f.cognition.release(); f.pump(); CHECK(f.sender.requests.size()==2);
}
TEST_CASE("new epoch discards delayed old draft even when cognition ignores cancellation", "[actor]") {
  Fixture f; REQUIRE(f.runtime->ready()); f.cognition.block_scene="onebot11:10001:group:42"; f.cognition.ignore_cancel=true;
  f.finish(f.runtime->ingest(f.event("-7"))); f.pump(); f.finish(f.runtime->ingest(f.event("-8"))); f.pump();
  f.cognition.release(); f.pump(); REQUIRE(f.sender.requests.size()==1);
  REQUIRE(f.repository.deliveries.size()==1); CHECK(f.repository.deliveries.begin()->second.draft.scene_epoch==2);
  CHECK(f.repository.scene(f.event().scope).watermark==2);
}
TEST_CASE("weak identity can be observed but cannot send or propose learning", "[actor]") {
  Fixture f; REQUIRE(f.runtime->ready()); auto e=f.event(); e.identity_strength="weak"; e.transport_id="weak:c1:1";
  e.event_id=core::event_identity(e); e.payload_sha256=core::immutable_payload_hash(e);
  REQUIRE(std::holds_alternative<AppendEventResult>(f.finish(f.runtime->ingest(e)))); f.pump();
  CHECK(f.sender.requests.empty()); CHECK(f.memory.proposals==0); CHECK(f.cognition.contexts.empty()); CHECK(f.repository.scene(e.scope).watermark==1);
}
TEST_CASE("owner fence loss blocks late proposal and fresh ingress", "[actor]") {
  Fixture f; REQUIRE(f.runtime->ready()); f.cognition.block_scene="onebot11:10001:group:42"; f.cognition.ignore_cancel=true;
  f.finish(f.runtime->ingest(f.event())); f.pump(); ++f.repository.owner.fence; f.cognition.release(); f.pump();
  CHECK(f.sender.requests.empty()); CHECK(std::holds_alternative<Error>(f.finish(f.runtime->ingest(f.event("-8")))));
}
