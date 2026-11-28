#include "support.hpp"
#include <catch2/catch_approx.hpp>
using namespace fixture;
TEST_CASE("Affect is scene-local and half-life decay is driven by injected time", "[cognition][identity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context();
  c.scene.affect={-.8,.6,.8,at(40000),60000,{}}; c.job.spec.budget.max_model_calls=0;
  auto result=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(result));
  CHECK(std::get<CognitionResult>(result).affect.valence==Catch::Approx(-.4));
  CHECK(std::get<CognitionResult>(result).affect.arousal==Catch::Approx(.3));
  CHECK(c.identity.core_rules==std::vector<std::string>{"Admit uncertainty."});
}
TEST_CASE("Private-derived relationship style and evidence cannot affect public context", "[cognition][identity]") {
  Model a,b; Memory ma,mb; Clock clock; Service sa(a,ma,clock),sb(b,mb,clock); auto ca=context(),cb=context();
  auto secret=item("private-1","Secret dislike of user X and private emotional style.");
  secret.memory.scope.scene_id="onebot11:100:private:1"; secret.memory.restriction.allowed_audiences={secret.memory.scope.scene_id};
  secret.memory.kind=MemoryKind::relationship_belief; add(cb,mb,secret);
  cb.identity.relationship_refs={{"memory","private-1",1}};
  cb.identity.commitment_refs={{"memory","private-1",1}};
  a.responses.push_back(response(turn())); b.responses.push_back(response(turn()));
  auto ra=run(sa.decide(ca,{})),rb=run(sb.decide(cb,{}));
  REQUIRE(std::holds_alternative<CognitionResult>(ra)); REQUIRE(std::holds_alternative<CognitionResult>(rb));
  REQUIRE(a.requests.size()==1); REQUIRE(b.requests.size()==1);
  CHECK(a.requests[0].messages.back().content==b.requests[0].messages.back().content);
  CHECK(Json(std::get<CognitionResult>(ra))==Json(std::get<CognitionResult>(rb)));
}
TEST_CASE("Hydration omits deleted evidence and never reuses its old excerpt", "[cognition][identity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); auto e=item(); add(c,memory,e);
  memory.records["memory-1"]=MemoryTombstone{"memory-1",2,c.scene.scope,"deleted",at(99000)};
  model.responses.push_back(response(turn())); auto result=run(service.decide(c,{}));
  REQUIRE(std::holds_alternative<CognitionResult>(result)); REQUIRE(model.requests.size()==1);
  CHECK(model.requests[0].messages.back().content->find("Compiler errors are reported at parse time.")==std::string::npos);
  CHECK(model.requests[0].messages.back().content->find("memory-1")==std::string::npos);
}
TEST_CASE("Durable expression history includes accepted and uncertain speech but omits redactions", "[cognition][identity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); c.scene.policy.min_speak_interval_ms=0;
  c.scene.activity.recent={{"intent-1",0,"accepted",at(1),OutboundMessage{{{"text","Specific compiler evidence.",{}, {}}}},"visible"},
    {"intent-2",0,"unknown",at(2),OutboundMessage{{{"text","Possibly visible reminder.",{}, {}}}},"visible"},
    {"intent-3",0,"accepted",at(3),{},"redacted"}};
  model.responses.push_back(response(turn())); auto r=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(r));
  REQUIRE(model.requests.size()==1); auto prompt=model.requests[0].messages.back().content.value();
  CHECK(prompt.find("Specific compiler evidence.")!=std::string::npos);
  CHECK(prompt.find("Possibly visible reminder.")!=std::string::npos); CHECK(prompt.find("unknown")!=std::string::npos);
}
TEST_CASE("Permission revocation after generation discards the proposal", "[cognition][identity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); add(c,memory,item());
  auto answer=turn(); answer["evidence_refs"]=Json::array({Json(EvidenceRef{"memory","memory-1",1})});
  model.responses.push_back(response(answer)); model.after_call=[&]{memory.denied=true;};
  auto r=run(service.decide(c,{})); REQUIRE(std::holds_alternative<Error>(r));
}
