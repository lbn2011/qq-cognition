#include "support.hpp"
using namespace fixture;
TEST_CASE("Direct addressed relevant question produces model-derived versioned speak draft", "[cognition][participation]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock);
  auto c=context(); auto e=item(); add(c,memory,e);
  auto answer=turn("speak","A compiler builds a syntax tree; your parse error precedes generation.");
  answer["evidence_refs"]=Json::array({Json(EvidenceRef{"memory","memory-1",1})});
  model.responses.push_back(response(answer));
  auto result=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(result));
  const auto& value=std::get<CognitionResult>(result);
  REQUIRE(value.decision.action=="speak"); REQUIRE(value.draft.has_value());
  CHECK(value.draft->messages[0].segments[0].text=="A compiler builds a syntax tree; your parse error precedes generation.");
  CHECK(value.draft->scene_epoch==7); CHECK(value.draft->observed_watermark==1);
  CHECK(value.draft->identity_revision==2); CHECK(value.draft->policy_revision==3);
  REQUIRE(model.requests.size()==1); CHECK(model.requests[0].job_id=="job-1");
  auto prompt=model.requests[0].messages.back().content.value();
  CHECK(prompt.find("Compiler errors are reported at parse time.")!=std::string::npos);
  CHECK(prompt.find("Admit uncertainty.")!=std::string::npos);
  CHECK_FALSE(memory.validated_uses.empty());
  CHECK_NOTHROW(Json(value));
}
TEST_CASE("Unrelated conversation can remain silent without a draft or committee", "[cognition][participation]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context("Lunch at noon?");
  c.events[0].segments={{"text","Lunch at noon?",{}, {}}};
  auto proposal=turn("speak","Stock unsolicited affirmation"); proposal["relevance"]=.1; proposal["interest"]=.1;
  model.responses.push_back(response(proposal));
  auto result=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(result));
  const auto& value=std::get<CognitionResult>(result); CHECK(value.decision.action=="observe");
  CHECK_FALSE(value.draft); CHECK(value.followups.empty());
}
TEST_CASE("Pause suppresses autonomous participation but direct foreground is evaluated", "[cognition][participation]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); c.scene.policy.proactive_paused=true;
  model.responses.push_back(response(turn())); auto direct=run(service.decide(c,{}));
  REQUIRE(std::holds_alternative<CognitionResult>(direct)); CHECK(std::get<CognitionResult>(direct).draft.has_value());
  c.events[0].segments={{"text","compilers",{}, {}}};
  auto autonomous=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(autonomous));
  CHECK(std::get<CognitionResult>(autonomous).decision.action=="observe"); CHECK(model.requests.size()==1);
}
TEST_CASE("Durable accepted and unknown speech cooldown survive new service instance", "[cognition][participation]") {
  for (bool unknown : {false,true}) {
    Model model; Memory memory; Clock clock; auto c=context();
    if (unknown) c.scene.activity.last_unknown_at=at(95000); else c.scene.activity.last_accepted_at=at(95000);
    Service restarted(model,memory,clock); auto result=run(restarted.decide(c,{}));
    REQUIRE(std::holds_alternative<CognitionResult>(result)); CHECK_FALSE(std::get<CognitionResult>(result).draft);
    CHECK(std::get<CognitionResult>(result).decision.reason_codes==std::vector<std::string>{"cooldown"}); CHECK(model.requests.empty());
  }
}
TEST_CASE("Stale identity scene or expired input is rejected before model use", "[cognition][participation]") {
  for (int variant=0;variant<3;++variant) {
    Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context();
    if (variant==0) ++c.identity.revision;
    if (variant==1) ++c.scene.epoch;
    if (variant==2) clock.now=at(110000);
    auto result=run(service.decide(c,{})); REQUIRE(std::holds_alternative<Error>(result)); CHECK(model.requests.empty());
  }
}
TEST_CASE("Cancellation and deadline after model wait discard a drafted response", "[cognition][participation]") {
  for (bool cancel : {false,true}) {
    Model model; Memory memory; Clock clock; Service service(model,memory,clock); std::stop_source stop;
    model.responses.push_back(response(turn())); model.after_call=[&] { if(cancel) stop.request_stop(); else clock.now=at(111000); };
    auto result=run(service.decide(context(),stop.get_token())); REQUIRE(std::holds_alternative<Error>(result));
    CHECK(std::get<Error>(result).code==(cancel ? "CANCELLED" : "DEADLINE_EXCEEDED"));
  }
}
TEST_CASE("Malformed unknown-field and invented-evidence model results fail closed", "[cognition][participation]") {
  for (int variant=0;variant<3;++variant) {
    Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto answer=turn();
    if(variant==0) answer["hidden_reasoning"]="never surface this";
    if(variant==1) answer["confidence"]=3;
    if(variant==2) answer["evidence_refs"]=Json::array({Json(EvidenceRef{"memory","invented",1})});
    model.responses.push_back(response(answer)); auto result=run(service.decide(context(),{})); REQUIRE(std::holds_alternative<Error>(result));
  }
}
TEST_CASE("Zero model budget yields quiet observation with no provider work", "[cognition][participation]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); c.job.spec.budget.max_model_calls=0;
  auto result=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(result));
  CHECK(std::get<CognitionResult>(result).decision.reason_codes==std::vector<std::string>{"budget"}); CHECK(model.requests.empty());
}
