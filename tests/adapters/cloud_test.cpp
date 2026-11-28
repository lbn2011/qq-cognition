#include "qq/adapters/cloud.hpp"
#include "qq/core/clock.hpp"
#include "qq/core/scheduler.hpp"
#include "support/http_fixture.hpp"
#include "support/tls_fixture.hpp"
#include <boost/asio/use_future.hpp>
#include <catch2/catch_test_macros.hpp>
using namespace qq;
namespace {
ModelRequest request(IClock& clock){
  ModelRequest r;r.request_id="request-1";r.job_id="job-1";r.scope={"onebot11:10001","onebot11:10001:group:42"};
  r.messages={{"user",std::string{"hello"},{},{}}};r.budget={2,8192,128,2,1,1,5000};r.deadline_at=clock.now_utc()+std::chrono::seconds{5};
  r.response_schema={{"type","object"},{"additionalProperties",false},{"properties",{{"value",{{"type","string"},{"maxLength",128}}}}},{"required",Json::array({"value"})}};return r;
}
adapters::CloudOptions options(const test::HttpFixture& server){return {server.url(),"fixture-secret",{"fixture-provider","fixture-model","v1",true,true,true,false,8192,1024},1048576,std::chrono::seconds{5},{}};}
template<class T>T finish(boost::asio::io_context& io,Task<T> task){auto future=boost::asio::co_spawn(io,std::move(task),boost::asio::use_future);io.run();return future.get();}
}
TEST_CASE("cloud trusted TLS verifies hostname before authenticated request", "[cloud][tls]"){
  test::TlsHttpFixture server;boost::asio::io_context io;core::SystemClock clock;
  adapters::CloudOptions opts{server.url(),"fixture-secret",{"fixture-provider","fixture-model","v1",true,true,true,false,8192,1024},1048576,std::chrono::seconds{5},server.ca_file()};
  adapters::CloudModelClient client{io.get_executor(),clock,std::move(opts)};auto result=finish(io,client.generate(request(clock),{},{}));auto seen=server.requests();REQUIRE(seen.size()==1);CHECK(seen[0][test::http::field::authorization]=="Bearer fixture-secret");
  INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));CHECK(std::get<ModelResponse>(result).structured==Json{{"value","ok"}});
}
TEST_CASE("cloud unknown CA and mismatched TLS hostname never send bearer request", "[cloud][tls][auth]"){
  for(int variant=0;variant<2;++variant){
    test::TlsHttpFixture server{variant==0?"localhost":"different.invalid"};boost::asio::io_context io;core::SystemClock clock;
    adapters::CloudOptions opts{server.url(),"fixture-secret",{"fixture-provider","fixture-model","v1",true,true,true,false,8192,1024},1048576,std::chrono::seconds{5},variant==0?std::string{}:server.ca_file()};
    adapters::CloudModelClient client{io.get_executor(),clock,std::move(opts)};auto result=finish(io,client.generate(request(clock),{},{}));REQUIRE(std::holds_alternative<Error>(result));CHECK_FALSE(std::get<Error>(result).retryable);CHECK(server.requests().empty());CHECK(std::get<Error>(result).message.find("fixture-secret")==std::string::npos);
  }
}
TEST_CASE("cloud performs real authenticated HTTP with native strict schema", "[cloud][http]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.body=test::completion().dump();return reply;}};
  boost::asio::io_context io;core::SystemClock clock;adapters::CloudModelClient client{io.get_executor(),clock,options(server)};
  auto result=finish(io,client.generate(request(clock),{},{}));INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code+": "+std::get<Error>(result).message:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));
  CHECK(std::get<ModelResponse>(result).structured==Json{{"value","ok"}});auto seen=server.requests();REQUIRE(seen.size()==1);
  CHECK(seen[0][test::http::field::authorization]=="Bearer fixture-secret");CHECK(seen[0].target()=="/v1/chat/completions");
  auto body=Json::parse(seen[0].body());CHECK(body["response_format"]["type"]=="json_schema");CHECK(body["response_format"]["json_schema"]["strict"]==true);server.rethrow();
}
TEST_CASE("cloud SSE accepts byte split UTF8 CRLF usage-only tail and DONE", "[cloud][sse]"){
  std::string bytes=": heartbeat\r\n\r\n";
  bytes+=test::sse(Json{{"choices",Json::array({{{"index",0},{"delta",{{"reasoning_content","PRIVATE_TRACE"},{"content","{\"value\":\"你\"}"}}},{"finish_reason",nullptr}}})}});
  bytes+=test::sse(Json{{"choices",Json::array({{{"index",0},{"delta",Json::object()},{"finish_reason","stop"}}})}});
  bytes+=test::sse(Json{{"choices",Json::array()},{"usage",{{"prompt_tokens",12},{"completion_tokens",8}}}});bytes+="data: [DONE]\r\n\r\n";
  test::HttpFixture server{[&](const auto&,std::size_t){test::HttpReply reply;reply.content_type="text/event-stream";reply.fragments=test::byte_fragments(bytes);return reply;}};
  boost::asio::io_context io;core::SystemClock clock;adapters::CloudModelClient client{io.get_executor(),clock,options(server)};std::string deltas;int done=0;
  auto result=finish(io,client.generate(request(clock),[&](const ModelDelta& delta)->Status{deltas+=delta.text;done+=delta.done;return std::monostate{};},{}));
  INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code+": "+std::get<Error>(result).message:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));const auto& output=std::get<ModelResponse>(result);CHECK(output.structured==Json{{"value","你"}});
  CHECK(output.input_tokens==12);CHECK(output.output_tokens==8);CHECK(deltas.find("PRIVATE_TRACE")==std::string::npos);CHECK(done==1);server.rethrow();
}
TEST_CASE("cloud preserves assistant tool call history and paired tool result", "[cloud][tools]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.body=test::completion().dump();return reply;}};
  boost::asio::io_context io;core::SystemClock clock;auto r=request(clock);r.tools={{"evidence_search","Search authorized evidence",{{"type","object"},{"properties",{{"text",{{"type","string"}}}}},{"required",Json::array({"text"})},{"additionalProperties",false}}}};
  r.messages.push_back({"assistant",{}, {},std::vector<ToolCall>{{"call-1","evidence_search",Json{{"text","x"}}}}});r.messages.push_back({"tool",std::string{"{\"items\":[]}"},Id{"call-1"},{}});
  adapters::CloudModelClient client{io.get_executor(),clock,options(server)};auto result=finish(io,client.generate(r,{},{}));INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code+": "+std::get<Error>(result).message:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));
  auto seen=server.requests();REQUIRE(seen.size()==1);auto body=Json::parse(seen[0].body());auto call=body["messages"][1]["tool_calls"][0];
  CHECK(call["id"]=="call-1");CHECK(call["type"]=="function");CHECK(call["function"]["name"]=="evidence_search");CHECK(Json::parse(call["function"]["arguments"].get<std::string>())==Json{{"text","x"}});CHECK(body["messages"][2]["tool_call_id"]=="call-1");
}
TEST_CASE("cloud accumulates fragmented tool name and JSON arguments", "[cloud][sse][tools]"){
  std::string bytes=test::sse(Json{{"choices",Json::array({{{"index",0},{"delta",{{"tool_calls",Json::array({{{"index",0},{"id","call-1"},{"type","function"},{"function",{{"name","evidence_"},{"arguments","{\"text\":"}}}}})}}},{"finish_reason",nullptr}}})}});
  bytes+=test::sse(Json{{"choices",Json::array({{{"index",0},{"delta",{{"tool_calls",Json::array({{{"index",0},{"function",{{"name","search"},{"arguments","\"x\"}"}}}}})}}},{"finish_reason","tool_calls"}}})}});bytes+="data: [DONE]\n\n";
  test::HttpFixture server{[&](const auto&,std::size_t){test::HttpReply reply;reply.content_type="text/event-stream";reply.fragments=test::byte_fragments(bytes);return reply;}};
  boost::asio::io_context io;core::SystemClock clock;auto r=request(clock);r.tools={{"evidence_search","Search",{{"type","object"},{"properties",{{"text",{{"type","string"}}}}},{"required",Json::array({"text"})},{"additionalProperties",false}}}};
  adapters::CloudModelClient client{io.get_executor(),clock,options(server)};auto result=finish(io,client.generate(r,{},{}));INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code+": "+std::get<Error>(result).message:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));
  const auto& output=std::get<ModelResponse>(result);REQUIRE(output.tool_calls.size()==1);CHECK(output.tool_calls[0].name=="evidence_search");CHECK(output.tool_calls[0].arguments==Json{{"text","x"}});CHECK_FALSE(output.structured.has_value());
}
TEST_CASE("cloud optional-field schema uses instructions with strict local validation", "[cloud][schema]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.body=test::completion().dump();return reply;}};
  boost::asio::io_context io;core::SystemClock clock;auto r=request(clock);r.response_schema["properties"]["optional"]={{"type","boolean"}};
  adapters::CloudModelClient client{io.get_executor(),clock,options(server)};auto result=finish(io,client.generate(r,{},{}));INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code+": "+std::get<Error>(result).message:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));
  auto seen=server.requests();REQUIRE(seen.size()==1);auto body=Json::parse(seen[0].body());CHECK_FALSE((body.contains("response_format")&&body["response_format"]["type"]=="json_schema"));CHECK(body["messages"].dump().find("optional")!=std::string::npos);
}
TEST_CASE("cloud rejects malformed schema mismatch unfinished or truncated output", "[cloud][bounds]"){
  for(int variant=0;variant<5;++variant){
    test::HttpFixture server{[&](const auto&,std::size_t){test::HttpReply reply;
      if(variant==0)reply.body="{bad";
      if(variant==1)reply.body=test::completion("{\"value\":42}").dump();
      if(variant==2){auto body=test::completion();body["choices"][0]["finish_reason"]="length";reply.body=body.dump();}
      if(variant==3){reply.content_type="text/event-stream";reply.body=test::sse(Json{{"choices",Json::array({{{"index",0},{"delta",{{"content","{\"value\":\"ok\"}"}}},{"finish_reason",nullptr}}})}});}
      if(variant==4){reply.body=test::completion().dump();reply.truncate=true;}return reply;}};
    boost::asio::io_context io;core::SystemClock clock;adapters::CloudModelClient client{io.get_executor(),clock,options(server)};auto result=finish(io,client.generate(request(clock),{},{}));
    REQUIRE(std::holds_alternative<Error>(result));CHECK_FALSE(std::get<Error>(result).retryable);CHECK(server.requests().size()==1);
  }
}
TEST_CASE("cloud auth failure is sanitized and never retried", "[cloud][auth]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.status=401;reply.body="fixture-secret should never be reflected";return reply;}};
  boost::asio::io_context io;core::SystemClock clock;adapters::CloudModelClient client{io.get_executor(),clock,options(server)};auto result=finish(io,client.generate(request(clock),{},{}));
  REQUIRE(std::holds_alternative<Error>(result));CHECK_FALSE(std::get<Error>(result).retryable);CHECK(std::get<Error>(result).message.find("fixture-secret")==std::string::npos);CHECK(server.requests().size()==1);
}
TEST_CASE("physical HTTP retries debit the same root and stop after two attempts", "[cloud][budget]"){
  test::HttpFixture server{[](const auto&,std::size_t index){test::HttpReply reply;if(index==0){reply.status=429;reply.headers["Retry-After"]="0";reply.body="rate limited";}else reply.body=test::completion().dump();return reply;}};
  boost::asio::io_context io;core::SystemClock clock;auto r=request(clock);core::BudgetLedger ledger{clock};core::Scheduler capacity{io.get_executor(),clock};
  REQUIRE(std::holds_alternative<std::monostate>(ledger.root(r.job_id,r.budget,r.deadline_at)));
  adapters::CloudModelClient raw{io.get_executor(),clock,options(server)};core::BudgetedModelClient client{raw,ledger,capacity,clock};auto result=finish(io,client.generate(r,{},{}));
  INFO((std::holds_alternative<Error>(result)?std::get<Error>(result).code+": "+std::get<Error>(result).message:std::string{"model response"}));REQUIRE(std::holds_alternative<ModelResponse>(result));CHECK(server.requests().size()==2);CHECK(ledger.usage(r.job_id).calls==2);CHECK(ledger.usage(r.job_id).input_tokens==12);CHECK(ledger.usage(r.job_id).output_tokens==8);
}
TEST_CASE("one remaining root attempt cannot be replenished by HTTP retry", "[cloud][budget]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.status=429;reply.headers["Retry-After"]="0";return reply;}};
  boost::asio::io_context io;core::SystemClock clock;auto r=request(clock);r.budget.max_model_calls=1;core::BudgetLedger ledger{clock};core::Scheduler capacity{io.get_executor(),clock};
  REQUIRE(std::holds_alternative<std::monostate>(ledger.root(r.job_id,r.budget,r.deadline_at)));adapters::CloudModelClient raw{io.get_executor(),clock,options(server)};core::BudgetedModelClient client{raw,ledger,capacity,clock};
  auto result=finish(io,client.generate(r,{},{}));REQUIRE(std::holds_alternative<Error>(result));CHECK(server.requests().size()==1);CHECK(ledger.usage(r.job_id).calls==1);
}
TEST_CASE("Retry-After beyond remaining deadline never starts a second HTTP request", "[cloud][deadline]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.status=429;reply.headers["Retry-After"]="3600";return reply;}};
  boost::asio::io_context io;core::SystemClock clock;auto r=request(clock);r.deadline_at=clock.now_utc()+std::chrono::milliseconds{100};core::BudgetLedger ledger{clock};core::Scheduler capacity{io.get_executor(),clock};
  REQUIRE(std::holds_alternative<std::monostate>(ledger.root(r.job_id,r.budget,r.deadline_at)));adapters::CloudModelClient raw{io.get_executor(),clock,options(server)};core::BudgetedModelClient client{raw,ledger,capacity,clock};
  auto result=finish(io,client.generate(r,{},{}));REQUIRE(std::holds_alternative<Error>(result));CHECK(server.requests().size()==1);CHECK(ledger.usage(r.job_id).calls==1);
}
TEST_CASE("cloud cancellation aborts in-flight HTTP without a deliverable result", "[cloud][cancel]"){
  test::HttpFixture server{[](const auto&,std::size_t){test::HttpReply reply;reply.delay=std::chrono::seconds{1};reply.body=test::completion().dump();return reply;}};
  boost::asio::io_context io;core::SystemClock clock;adapters::CloudModelClient client{io.get_executor(),clock,options(server)};std::stop_source stop;boost::asio::steady_timer timer{io,std::chrono::milliseconds{25}};
  timer.async_wait([&](boost::system::error_code){stop.request_stop();});auto result=finish(io,client.generate(request(clock),{},stop.get_token()));REQUIRE(std::holds_alternative<Error>(result));CHECK(std::get<Error>(result).code=="CANCELLED");CHECK(server.requests().size()==1);
}
