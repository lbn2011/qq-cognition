#include "qq/adapters/onebot_gateway.hpp"
#include "support/ws_fixture.hpp"
#include "../runtime/support/fixture.hpp"
using namespace qq;
namespace {
struct IngressRecorder final:IRuntime {
  test::FakeRepository& repository;std::vector<IngressEvent> received;
  explicit IngressRecorder(test::FakeRepository& value):repository(value){}
  Task<Result<AppendEventResult>> ingest(const IngressEvent& event)override{received.push_back(event);co_return co_await repository.append_event(test::context(repository),event);}
  Task<Result<Job>> submit(const AuthContext&,const CreateJobRequest&,const Id&,const Id&)override{co_return Error{"NOT_READY","Not exercised",false,{}};}
  Task<Result<Job>> cancel(const AuthContext&,const Id&,Revision,const Id&,const Id&)override{co_return Error{"NOT_READY","Not exercised",false,{}};}
  Task<Status> start(std::stop_token)override{co_return std::monostate{};}
};
struct GatewayFixture {
  boost::asio::io_context io;test::FakeClock clock;test::FakeRepository repository{clock};IngressRecorder runtime{repository};
  adapters::OneBotGateway gateway{io.get_executor(),clock,runtime,{{},"10001","fixture-token","/onebot/v11",std::chrono::milliseconds{300}}};
  std::stop_source stop;std::future<Status> running;
  GatewayFixture(){running=boost::asio::co_spawn(io,gateway.run(stop.get_token()),boost::asio::use_future);}
  Task<void> guarded(Task<void> task){try{co_await std::move(task);}catch(...){stop.request_stop();throw;}stop.request_stop();}
  void exercise(Task<void> task){auto result=boost::asio::co_spawn(io,guarded(std::move(task)),boost::asio::use_future);io.run();result.get();CHECK(std::holds_alternative<std::monostate>(running.get()));}
  SendRequest request(std::string id="attempt-1"){
    SendRequest value;value.intent_id="intent-1";value.attempt_id=std::move(id);value.scope={"onebot11:10001","onebot11:10001:group:42"};value.deadline_at=clock.now_utc()+std::chrono::seconds{2};
    value.message.segments={{"reply","",Id{"-7"},{}},{"mention","",Id{"7"},{}},{"text","hi",{},{}}};return value;
  }
};
Json event(){return Json::parse(R"({"post_type":"message","message_type":"group","self_id":10001,"group_id":42,"user_id":7,"message_id":-7,"time":1700000000,"message":[{"type":"text","data":{"text":"hi"}}]})");}
Task<void> auth_cases(GatewayFixture& f){
  for(int variant=0;variant<4;++variant){test::WsProbe peer{f.io.get_executor()};auto status=co_await peer.connect(f.gateway.port(),variant==3?"/wrong":"/onebot/v11",variant==0?"wrong":"fixture-token",variant==1?"10002":"10001",variant==2?"API":"Universal");CHECK(status!=101);CHECK_FALSE(f.gateway.connected());}
  test::WsProbe peer{f.io.get_executor()};CHECK(co_await peer.connect(f.gateway.port())==101);co_await test::until([&]{return f.gateway.connected();});co_await peer.write(event());co_await test::until([&]{return f.runtime.received.size()==1;});CHECK(f.runtime.received[0].scope.account_id=="onebot11:10001");
}
Task<void> echo_case(GatewayFixture& f){
  test::WsProbe peer{f.io.get_executor()};REQUIRE(co_await peer.connect(f.gateway.port())==101);auto sending=test::launch(f.io,f.gateway.send(f.request(),{}));auto command=co_await peer.read();
  CHECK(command["action"]=="send_group_msg");CHECK(command["params"]["message"].size()==3);CHECK(command["echo"]=="attempt-1");
  co_await peer.write(Json{{"echo","other"},{"status","ok"},{"retcode",0},{"data",{{"message_id",-9}}}});
  CHECK_FALSE(sending->value.has_value());co_await peer.write(Json{{"echo","attempt-1"},{"status","ok"},{"retcode",0},{"data",{{"message_id",-8}}}});
  auto result=co_await test::completed(sending);REQUIRE(std::holds_alternative<SendOutcome>(result));CHECK(std::get<SendOutcome>(result).state=="accepted");CHECK(std::get<SendOutcome>(result).transport_message_id==Id{"-8"});
}
Task<void> out_of_order(GatewayFixture& f){
  test::WsProbe peer{f.io.get_executor()};REQUIRE(co_await peer.connect(f.gateway.port())==101);auto first=test::launch(f.io,f.gateway.send(f.request("a"),{}));auto second=test::launch(f.io,f.gateway.send(f.request("b"),{}));
  const auto a=co_await peer.read(),b=co_await peer.read();CHECK(a["echo"]!=b["echo"]);
  co_await peer.write(Json{{"echo","b"},{"status","failed"},{"retcode",100},{"data",nullptr}});co_await peer.write(Json{{"echo","a"},{"status","ok"},{"retcode",0},{"data",{{"message_id",-8}}}});
  auto ra=co_await test::completed(first),rb=co_await test::completed(second);REQUIRE(std::holds_alternative<SendOutcome>(ra));REQUIRE(std::holds_alternative<SendOutcome>(rb));CHECK(std::get<SendOutcome>(ra).state=="accepted");CHECK(std::get<SendOutcome>(rb).state=="rejected");
}
Task<void> reconnect(GatewayFixture& f){
  test::WsProbe first{f.io.get_executor()};REQUIRE(co_await first.connect(f.gateway.port())==101);auto sending=test::launch(f.io,f.gateway.send(f.request(),{}));CHECK((co_await first.read())["echo"]=="attempt-1");first.abort();
  auto result=co_await test::completed(sending);REQUIRE(std::holds_alternative<SendOutcome>(result));CHECK(std::get<SendOutcome>(result).state=="unknown");
  test::WsProbe second{f.io.get_executor()};REQUIRE(co_await second.connect(f.gateway.port())==101);auto next=test::launch(f.io,f.gateway.send(f.request("attempt-2"),{}));CHECK((co_await second.read())["echo"]=="attempt-2");
  co_await second.write(Json{{"echo","attempt-2"},{"status","ok"},{"retcode",0},{"data",{{"message_id",-9}}}});auto final=co_await test::completed(next);REQUIRE(std::holds_alternative<SendOutcome>(final));CHECK(std::get<SendOutcome>(final).state=="accepted");
}
Task<void> forged_event(GatewayFixture& f){
  test::WsProbe peer{f.io.get_executor()};REQUIRE(co_await peer.connect(f.gateway.port())==101);auto forged=event();forged["self_id"]=10002;co_await peer.write(forged);co_await test::until([&]{return !f.gateway.connected();});CHECK(f.runtime.received.empty());
}
Task<void> pre_cancel(GatewayFixture& f){
  test::WsProbe peer{f.io.get_executor()};REQUIRE(co_await peer.connect(f.gateway.port())==101);std::stop_source stopped;stopped.request_stop();auto cancelled=co_await f.gateway.send(f.request(),stopped.get_token());
  REQUIRE(std::holds_alternative<SendOutcome>(cancelled));CHECK(std::get<SendOutcome>(cancelled).state=="cancelled");auto next=test::launch(f.io,f.gateway.send(f.request("next"),{}));CHECK((co_await peer.read())["echo"]=="next");
  co_await peer.write(Json{{"echo","next"},{"status","ok"},{"retcode",0},{"data",{{"message_id",-8}}}});auto result=co_await test::completed(next);CHECK(std::holds_alternative<SendOutcome>(result));
}
}
TEST_CASE("real OneBot reverse WS authenticates token self and Universal role", "[onebot][ws][auth]"){GatewayFixture f;REQUIRE(f.gateway.port()>0);f.exercise(auth_cases(f));}
TEST_CASE("real OneBot sends one ordered message array and correlates echo", "[onebot][ws]"){GatewayFixture f;REQUIRE(f.gateway.port()>0);f.exercise(echo_case(f));}
TEST_CASE("real OneBot concurrent commands accept out-of-order replies", "[onebot][ws]"){GatewayFixture f;REQUIRE(f.gateway.port()>0);f.exercise(out_of_order(f));}
TEST_CASE("OneBot written disconnect is unknown and new session never replays it", "[onebot][ws][recovery]"){GatewayFixture f;REQUIRE(f.gateway.port()>0);f.exercise(reconnect(f));}
TEST_CASE("OneBot account-spoofed frame closes connection without ingest", "[onebot][ws][auth]"){GatewayFixture f;REQUIRE(f.gateway.port()>0);f.exercise(forged_event(f));}
TEST_CASE("OneBot pre-write cancellation has no platform action", "[onebot][ws][cancel]"){GatewayFixture f;REQUIRE(f.gateway.port()>0);f.exercise(pre_cancel(f));}
