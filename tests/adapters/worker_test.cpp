#include "qq/adapters/worker.hpp"
#include "qq/core/clock.hpp"
#include "support/ws_fixture.hpp"
#include "support/http_fixture.hpp"
#include <limits>
using namespace qq;
namespace {
constexpr const char* name_space="emb_0fbd17d033a8547cfad7cc76cb7113086b47e68aa80b554b5c32e446558852da";
WorkerCapability capability(){return {"embed","fixture-embed","v1",3,65536,1,true};}
WorkerRequest request(IClock& clock,std::string id="infer-1") {return {"infer",std::move(id),0,"embed","fixture-embed","v1",3,name_space,clock.now_utc()+std::chrono::seconds{2},Json{{"texts",Json::array({"x"})}}};}
WorkerResult output(const WorkerRequest& request){return {"result",request.request_id,request.generation,request.embedding_namespace,Json{{"vectors",Json::array({Json::array({1.0,0.0,0.0})})}}};}
struct WorkerFixture {
  boost::asio::io_context io;core::SystemClock clock;
  adapters::WorkerBroker broker{io.get_executor(),clock,{{},{{"w1","fixture-worker","local",{capability()},"Cosine"}}}};
  AuthContext auth{"operator","admin",{"onebot11:10001:group:42"},1};std::stop_source stop;std::future<Status> running;
  WorkerFixture(){running=boost::asio::co_spawn(io,broker.run(stop.get_token()),boost::asio::use_future);}
  Task<void> guarded(Task<void> task){try{co_await std::move(task);}catch(...){stop.request_stop();throw;}stop.request_stop();}
  void exercise(Task<void> task){auto result=boost::asio::co_spawn(io,guarded(std::move(task)),boost::asio::use_future);io.run();result.get();CHECK(std::holds_alternative<std::monostate>(running.get()));}
  Task<Revision> hello(test::WsProbe& peer,std::string session="s1"){
    REQUIRE(co_await peer.connect(broker.port(),"/api/v1/workers/connect","fixture-worker")==101);
    co_await peer.write(Json(WorkerHello{"hello",1,"w1",std::move(session),{capability()}}));auto welcome=(co_await peer.read()).get<WorkerWelcome>();CHECK(welcome.type=="welcome");CHECK(welcome.heartbeat_interval_ms==15000);co_return welcome.generation;
  }
};
Task<void> real_infer(WorkerFixture& f){
  test::WsProbe peer{f.io.get_executor()};const auto generation=co_await f.hello(peer);REQUIRE(generation>0);auto requested=request(f.clock);requested.generation=999;auto pending=test::launch(f.io,f.broker.infer(requested,{}));auto wire=(co_await peer.read()).get<WorkerRequest>();CHECK(wire.generation==generation);CHECK(wire.embedding_namespace==name_space);
  co_await peer.write(Json(output(wire)));auto result=co_await test::completed(pending);REQUIRE(std::holds_alternative<WorkerResult>(result));CHECK(std::get<WorkerResult>(result).generation==generation);CHECK(std::get<WorkerResult>(result).output==output(wire).output);
  auto views=f.broker.snapshot(f.auth);REQUIRE(views.size()==1);CHECK(views[0].state=="ready");CHECK(views[0].active_jobs==0);CHECK(Json(views[0]).dump().find("fixture-worker")==std::string::npos);
}
Task<void> wrong_generation(WorkerFixture& f){
  test::WsProbe peer{f.io.get_executor()};const auto generation=co_await f.hello(peer);auto pending=test::launch(f.io,f.broker.infer(request(f.clock),{}));auto wire=(co_await peer.read()).get<WorkerRequest>();auto wrong=output(wire);wrong.generation=generation+1;co_await peer.write(Json(wrong));
  CHECK_FALSE(pending->value.has_value());co_await peer.write(Json(output(wire)));auto result=co_await test::completed(pending);CHECK(std::holds_alternative<WorkerResult>(result));
}
Task<void> malformed_output(WorkerFixture& f){
  test::WsProbe peer{f.io.get_executor()};co_await f.hello(peer);auto pending=test::launch(f.io,f.broker.infer(request(f.clock),{}));auto wire=(co_await peer.read()).get<WorkerRequest>();auto wrong=output(wire);wrong.output["vectors"][0]=Json::array({1.0,0.0});co_await peer.write(Json(wrong));
  auto result=co_await test::completed(pending);REQUIRE(std::holds_alternative<Error>(result));CHECK_FALSE(std::get<Error>(result).retryable);
}
Task<void> cancelled(WorkerFixture& f){
  test::WsProbe peer{f.io.get_executor()};co_await f.hello(peer);std::stop_source stop;auto pending=test::launch(f.io,f.broker.infer(request(f.clock),stop.get_token()));auto wire=(co_await peer.read()).get<WorkerRequest>();stop.request_stop();auto frame=(co_await peer.read()).get<WorkerCancel>();CHECK(frame.request_id==wire.request_id);CHECK(frame.generation==wire.generation);
  auto result=co_await test::completed(pending);REQUIRE(std::holds_alternative<Error>(result));CHECK(std::get<Error>(result).code=="CANCELLED");co_await peer.write(Json(output(wire)));
}
Task<void> reconnected(WorkerFixture& f){
  test::WsProbe first{f.io.get_executor()};auto old=co_await f.hello(first);auto pending=test::launch(f.io,f.broker.infer(request(f.clock),{}));const auto dispatched=(co_await first.read()).get<WorkerRequest>();first.abort();auto lost=co_await test::completed(pending);REQUIRE(std::holds_alternative<Error>(lost));CHECK_FALSE(std::get<Error>(lost).retryable);
  test::WsProbe next{f.io.get_executor()};auto fresh=co_await f.hello(next,"s2");CHECK(fresh>old);auto fresh_request=request(f.clock,"infer-2");auto waiting=test::launch(f.io,f.broker.infer(fresh_request,{}));auto wire=(co_await next.read()).get<WorkerRequest>();CHECK(wire.request_id=="infer-2");auto stale=output(wire);stale.generation=dispatched.generation;co_await next.write(Json(stale));CHECK_FALSE(waiting->value.has_value());co_await next.write(Json(output(wire)));CHECK(std::holds_alternative<WorkerResult>(co_await test::completed(waiting)));
}
Task<void> terminal_id_reuse(WorkerFixture& f){
  test::WsProbe peer{f.io.get_executor()};co_await f.hello(peer);auto original=request(f.clock,"completed-id");auto first=test::launch(f.io,f.broker.infer(original,{}));auto wire=(co_await peer.read()).get<WorkerRequest>();co_await peer.write(Json(output(wire)));REQUIRE(std::holds_alternative<WorkerResult>(co_await test::completed(first)));
  original.deadline_at=f.clock.now_utc()+std::chrono::seconds{2};auto reused=test::launch(f.io,f.broker.infer(original,{}));co_await test::until([&]{return reused->value.has_value();});auto result=co_await test::completed(reused);REQUIRE(std::holds_alternative<Error>(result));CHECK(std::get<Error>(result).code=="DUPLICATE_REQUEST");
}
Task<void> expired_not_replayed(WorkerFixture& f){
  test::WsProbe peer{f.io.get_executor()};co_await f.hello(peer);auto expired=request(f.clock);expired.deadline_at=f.clock.now_utc()-std::chrono::milliseconds{1};auto failed=co_await f.broker.infer(expired,{});REQUIRE(std::holds_alternative<Error>(failed));CHECK(std::get<Error>(failed).code=="DEADLINE_EXCEEDED");
  auto waiting=test::launch(f.io,f.broker.infer(request(f.clock,"fresh"),{}));auto wire=(co_await peer.read()).get<WorkerRequest>();CHECK(wire.request_id=="fresh");co_await peer.write(Json(output(wire)));CHECK(std::holds_alternative<WorkerResult>(co_await test::completed(waiting)));
}
Task<void> auth_case(WorkerFixture& f){test::WsProbe peer{f.io.get_executor()};CHECK(co_await peer.connect(f.broker.port(),"/api/v1/workers/connect","wrong")!=101);CHECK(f.broker.snapshot(f.auth).empty());}
Task<void> engine_roundtrip(WorkerFixture& f,test::HttpFixture& engine){
  adapters::WorkerClient client{f.io.get_executor(),f.clock,{"ws://127.0.0.1:"+std::to_string(f.broker.port())+"/api/v1/workers/connect","fixture-worker","w1",{capability()},engine.url(),{},{},std::chrono::milliseconds{10}}};
  auto running=boost::asio::co_spawn(f.io,client.run(f.stop.get_token()),boost::asio::use_future);co_await test::until([&]{return client.connected();});
  auto result=co_await f.broker.infer(request(f.clock),{});REQUIRE(std::holds_alternative<WorkerResult>(result));CHECK(std::get<WorkerResult>(result).output==output(request(f.clock)).output);
  auto seen=engine.requests();REQUIRE(seen.size()==1);auto body=Json::parse(seen[0].body());CHECK(body["operation"]=="embed");CHECK(body["input"]["texts"]==Json::array({"x"}));engine.rethrow();
  f.stop.request_stop();co_await test::until([&]{return running.wait_for(std::chrono::seconds{0})==std::future_status::ready;});CHECK(std::holds_alternative<std::monostate>(running.get()));
}
}
TEST_CASE("worker namespace has independent golden encoding and unambiguous tuples", "[worker][namespace]"){
  CHECK(adapters::embedding_namespace("local","fixture-embed","v1",3)==name_space);
  CHECK(adapters::embedding_namespace("local","a\nb","c",3)!=adapters::embedding_namespace("local","a","b\nc",3));
}
TEST_CASE("worker output validates cardinality dimension finite and exact label set", "[worker][validation]"){
  core::SystemClock clock;auto r=request(clock);r.generation=1;auto out=output(r);CHECK(std::holds_alternative<std::monostate>(adapters::validate_worker_output(r,out)));
  for(int bad=0;bad<4;++bad){auto value=out;if(bad==0)value.output["vectors"][0]=Json::array({1.0,0.0});if(bad==1)value.output["vectors"].push_back(Json::array({1.0,0.0,0.0}));if(bad==2)value.output["vectors"][0][0]=std::numeric_limits<double>::quiet_NaN();if(bad==3)value.embedding_namespace="emb_"+std::string(64,'0');CHECK(std::holds_alternative<Error>(adapters::validate_worker_output(r,value)));}
  r.operation="rerank";r.dimensions=0;r.input={{"query","x"},{"documents",Json::array({"a","b"})}};out=output(r);out.output={{"scores",Json::array({0.1,0.2})}};CHECK(std::holds_alternative<std::monostate>(adapters::validate_worker_output(r,out)));out.output["scores"].push_back(0.3);CHECK(std::holds_alternative<Error>(adapters::validate_worker_output(r,out)));
  r.operation="classify";r.input={{"text","x"},{"labels",Json::array({"a","b"})}};out=output(r);out.output={{"label","a"},{"scores",Json::array({{{"label","a"},{"score",0.7}},{{"label","b"},{"score",0.3}}})}};CHECK(std::holds_alternative<std::monostate>(adapters::validate_worker_output(r,out)));out.output["label"]="c";CHECK(std::holds_alternative<Error>(adapters::validate_worker_output(r,out)));
}
TEST_CASE("worker real WS authenticates before hello", "[worker][ws][auth]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(auth_case(f));}
TEST_CASE("worker real WS stamps session generation and returns typed vectors", "[worker][ws]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(real_infer(f));}
TEST_CASE("worker wrong generation cannot complete live request", "[worker][ws]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(wrong_generation(f));}
TEST_CASE("worker wrong dimensions fail without retry", "[worker][ws]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(malformed_output(f));}
TEST_CASE("worker cancellation sends scoped frame and rejects late result", "[worker][ws][cancel]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(cancelled(f));}
TEST_CASE("worker reconnect never reassigns written request or accepts old generation", "[worker][ws][recovery]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(reconnected(f));}
TEST_CASE("worker completed identifier cannot be reused within the same authenticated session", "[worker][ws][duplicate]"){WorkerFixture f;f.exercise(terminal_id_reuse(f));}
TEST_CASE("worker expired job is never dispatched or replayed", "[worker][ws][deadline]"){WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(expired_not_replayed(f));}
TEST_CASE("portable worker client forwards real inference to configured HTTP engine", "[worker][ws][http]"){
  test::HttpFixture engine{[](const auto&,std::size_t){test::HttpReply reply;reply.body=Json{{"vectors",Json::array({Json::array({1.0,0.0,0.0})})}}.dump();return reply;}};
  WorkerFixture f;REQUIRE(f.broker.port()>0);f.exercise(engine_roundtrip(f,engine));
}
