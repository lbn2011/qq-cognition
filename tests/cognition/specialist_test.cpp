#include "support.hpp"
using namespace fixture;
TEST_CASE("cognition.specialist tool transcript injects authorized scene and preserves call ids", "[cognition][specialists]") {
  Clock clock; Memory memory; Model model; auto c=context(); c.job.spec.kind="recall";
  auto evidence=item(); memory.records[evidence.memory.memory_id]=evidence.memory; memory.bundle.items={evidence};
  ModelResponse call; call.tool_calls={{"call-1","evidence_search",{{"text","compiler"},{"limit",4},{"echo_depth",2},{"echo_items",16}}}};
  model.responses.push_back(call); model.responses.push_back(response({{"summary","Retrieved current compiler evidence."},{"evidence_refs",Json::array({Json(EvidenceRef{"memory","memory-1",1})})},{"memory_proposals",Json::array()},{"followups",Json::array()}}));
  Config config; std::vector<Id> debited; config.before_tool=[&](const Id& id)->Status { debited.push_back(id); return std::monostate{}; };
  Service service(model,memory,clock,config); auto result=run(service.execute(c.job,c,{}));
  REQUIRE(std::holds_alternative<JobResult>(result)); REQUIRE(model.requests.size()==2); REQUIRE(memory.queries.size()==1);
  CHECK(memory.queries.front().scope.scene_id==c.scene.scope.scene_id); CHECK(memory.queries.front().use==MemoryUse::recall);
  const auto& history=model.requests.back().messages; REQUIRE(history.size()>=4);
  CHECK(history[history.size()-2].role=="assistant"); REQUIRE(history[history.size()-2].tool_calls);
  CHECK(history[history.size()-2].tool_calls->front().id=="call-1"); CHECK(history.back().role=="tool"); CHECK(history.back().tool_call_id=="call-1");
  CHECK(history.back().content->find("Compiler errors")!=std::string::npos);
  CHECK(model.requests.front().tools.front().name=="evidence_search");
}
TEST_CASE("cognition.specialist rejected tool attempts consume budget and cannot choose scope", "[cognition][specialists]") {
  Clock clock; Memory memory; Model model; auto c=context(); c.job.spec.kind="research"; c.job.spec.budget.max_tool_attempts=1;
  ModelResponse call; call.tool_calls={{"bad-1","evidence_search",{{"text","compiler"},{"limit",4},{"echo_depth",0},{"echo_items",0},{"scope","private"}}},{"bad-2","shell",{{"command","echo unsafe"}}}};
  model.responses.push_back(call); Config config; unsigned attempts=0;
  config.before_tool=[&](const Id& id)->Status { CHECK(id==c.job.job_id); if(++attempts>1) return Error{"BUDGET_EXHAUSTED","Root tool limit",false,{}}; return std::monostate{}; };
  Service service(model,memory,clock,config); auto result=run(service.execute(c.job,c,{}));
  CHECK(std::holds_alternative<Error>(result)); CHECK(memory.queries.empty()); CHECK(model.requests.size()==1); CHECK(attempts==2);
}
TEST_CASE("cognition.specialist never emits a direct draft or accepts hidden terminal keys", "[cognition][specialists]") {
  Clock clock; Memory memory; Model model; auto c=context(); c.job.spec.kind="critique";
  model.responses.push_back(response({{"summary","Review complete."},{"evidence_refs",Json::array()},{"memory_proposals",Json::array()},{"followups",Json::array()},{"draft","send now"}}));
  Service service(model,memory,clock); CHECK(std::holds_alternative<Error>(run(service.execute(c.job,c,{}))));
}
TEST_CASE("cognition.echo roots are deduplicated and hypotheses remain attributed", "[cognition][echo]") {
  Clock clock; Memory memory; Model model; auto c=context();
  auto first=item(); add(c,memory,first); auto reflection=item("reflection-1","A tentative explanation of compiler failures.");
  reflection.memory.kind=MemoryKind::reflection; reflection.memory.inferred=true; reflection.association="echo";
  reflection.memory.confidence=.6; reflection.memory.source_refs={{"memory","memory-1",1}}; add(c,memory,reflection);
  auto again=reflection; again.memory.memory_id="reflection-2"; add(c,memory,again);
  model.responses.push_back(response(turn())); Service service(model,memory,clock);
  REQUIRE(std::holds_alternative<CognitionResult>(run(service.decide(c,{})))); REQUIRE(model.requests.size()==1);
  auto prompt=model.requests.front().messages.back().content.value();
  CHECK(prompt.find("\"independent_root_count\":1")!=std::string::npos); CHECK(prompt.find("hypothesis")!=std::string::npos);
  CHECK(prompt.find("\"effective_confidence\":0.3")!=std::string::npos);
}
