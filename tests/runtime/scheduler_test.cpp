#include "qq/core/scheduler.hpp"
#include "support/fake_clock.hpp"
#include <boost/asio/io_context.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/use_future.hpp>
#include <catch2/catch_test_macros.hpp>
using namespace qq;
namespace {
bool success(const Status& s){return std::holds_alternative<std::monostate>(s);}
Budget allowance(){return {2,1000,100,2,2,1,5000};}
Job job(std::string id,std::string kind,const test::FakeClock& c,std::string scene="onebot11:10001:group:42") {
  Job j; j.job_id=std::move(id); j.state="queued"; j.revision=1; j.spec.kind=std::move(kind);
  j.spec.scope={"onebot11:10001",std::move(scene)}; j.spec.budget=allowance(); j.spec.deadline_at=c.now_utc()+std::chrono::minutes{2}; return j;
}
}
TEST_CASE("child attempts and token reservations debit a single root", "[scheduler]") {
  test::FakeClock clock; core::BudgetLedger ledger{clock}; auto budget=allowance(); auto end=clock.now_utc()+std::chrono::seconds{5};
  REQUIRE(success(ledger.root("root",budget,end)));
  REQUIRE(success(ledger.child("root","a",budget,end))); REQUIRE(success(ledger.child("root","b",budget,end)));
  CHECK(success(ledger.call("a",400,40))); CHECK(success(ledger.call("b",400,40)));
  CHECK_FALSE(success(ledger.call("root",1,1))); CHECK(ledger.usage("root").calls==2);
  CHECK(ledger.usage("root").input_tokens==800); CHECK_FALSE(success(ledger.child("root","c",budget,end)));
}
TEST_CASE("root token tool and depth limits cannot be minted by descendants", "[scheduler]") {
  test::FakeClock clock; core::BudgetLedger ledger{clock}; auto b=allowance(); auto end=clock.now_utc()+std::chrono::minutes{1};
  REQUIRE(success(ledger.root("r",b,end))); REQUIRE(success(ledger.child("r","a",b,end)));
  CHECK_FALSE(success(ledger.child("a","too-deep",b,end)));
  CHECK(success(ledger.call("a",900,90))); CHECK_FALSE(success(ledger.call("r",101,1))); CHECK_FALSE(success(ledger.call("r",1,11)));
  CHECK(success(ledger.tool("a"))); CHECK(success(ledger.tool("r"))); CHECK_FALSE(success(ledger.tool("a")));
}
TEST_CASE("UTC rollback never extends the captured monotonic deadline", "[scheduler]") {
  test::FakeClock c; core::BudgetLedger ledger{c}; REQUIRE(success(ledger.root("r",allowance(),c.now_utc()+std::chrono::seconds{2})));
  c.tick+=std::chrono::seconds{3}; c.utc-=std::chrono::hours{1}; CHECK_FALSE(success(ledger.check("r")));
}
TEST_CASE("cancelling a root stops all descendants and rejects unknown ledgers", "[scheduler]") {
  test::FakeClock c; core::BudgetLedger ledger{c}; auto end=c.now_utc()+std::chrono::seconds{5};
  REQUIRE(success(ledger.root("r",allowance(),end))); REQUIRE(success(ledger.child("r","a",allowance(),end)));
  ledger.cancel("r"); CHECK_FALSE(success(ledger.call("a",1,1))); CHECK_FALSE(success(ledger.call("unknown",1,1)));
}
TEST_CASE("background saturation preserves a foreground slot", "[scheduler]") {
  boost::asio::io_context io; test::FakeClock c; core::Scheduler s{io.get_executor(),c};
  REQUIRE(success(s.enqueue(job("b1","consolidate",c)))); REQUIRE(success(s.enqueue(job("b2","consolidate",c))));
  REQUIRE(s.try_take().has_value()); CHECK_FALSE(s.try_take().has_value());
  REQUIRE(success(s.enqueue(job("f","foreground",c)))); auto fg=s.try_take(); REQUIRE(fg.has_value()); CHECK(fg->job_id=="f");
  s.finish("b1"); auto bg=s.try_take(); REQUIRE(bg.has_value()); CHECK(bg->job_id=="b2");
}
TEST_CASE("scene queue 17 is rejected while another scene remains admissible", "[scheduler]") {
  boost::asio::io_context io; test::FakeClock c; core::Scheduler s{io.get_executor(),c};
  for(int i=0;i<16;++i) REQUIRE(success(s.enqueue(job("f"+std::to_string(i),"foreground",c))));
  CHECK_FALSE(success(s.enqueue(job("f17","foreground",c)))); CHECK(s.queued()==16);
  CHECK(success(s.enqueue(job("other","foreground",c,"onebot11:10001:group:43"))));
}
TEST_CASE("aged background gets a bounded turn ahead of newer foreground", "[scheduler]") {
  boost::asio::io_context io; test::FakeClock c; core::Scheduler s{io.get_executor(),c};
  REQUIRE(success(s.enqueue(job("old","consolidate",c)))); c.advance(std::chrono::seconds{31});
  REQUIRE(success(s.enqueue(job("new","foreground",c)))); auto first=s.try_take(); REQUIRE(first.has_value()); CHECK(first->job_id=="old");
}
TEST_CASE("empty scheduler suspends and wakes on actual enqueue", "[scheduler]") {
  boost::asio::io_context io; test::FakeClock c; core::Scheduler s{io.get_executor(),c}; std::stop_source stop;
  auto future=boost::asio::co_spawn(io,s.wait(stop.get_token()),boost::asio::use_future);
  io.poll(); CHECK(future.wait_for(std::chrono::milliseconds{0})==std::future_status::timeout);
  REQUIRE(success(s.enqueue(job("f","foreground",c)))); io.restart(); io.run();
  auto out=future.get(); REQUIRE(std::holds_alternative<Job>(out)); CHECK(std::get<Job>(out).job_id=="f");
}
TEST_CASE("cancel wakes an empty scheduler without a polling loop", "[scheduler]") {
  boost::asio::io_context io; test::FakeClock c; core::Scheduler s{io.get_executor(),c}; std::stop_source stop;
  auto future=boost::asio::co_spawn(io,s.wait(stop.get_token()),boost::asio::use_future); io.poll();
  stop.request_stop(); io.restart(); io.run(); auto out=future.get(); REQUIRE(std::holds_alternative<Error>(out)); CHECK(std::get<Error>(out).code=="CANCELLED");
}
