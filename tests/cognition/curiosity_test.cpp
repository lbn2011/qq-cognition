#include "support.hpp"
using namespace fixture;
TEST_CASE("Useful information gap proposes bounded revisioned curiosity only when investigation is relevant", "[cognition][curiosity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto answer=turn("investigate");
  answer["gap"]={{"question","Which compiler version introduced this parse rule?"},{"permitted_observation","evidence_search"},{"stop_condition","answered"},{"max_observations",2}};
  model.responses.push_back(response(answer)); auto r=run(service.decide(context(),{})); REQUIRE(std::holds_alternative<CognitionResult>(r));
  const auto& value=std::get<CognitionResult>(r); REQUIRE(value.followups.size()==1); CHECK_FALSE(value.draft);
  CHECK(value.followups[0].kind=="curiosity"); REQUIRE(value.followups[0].curiosity_gap);
  CHECK(value.followups[0].parent_id=="job-1"); CHECK(value.followups[0].scene_epoch==7);
  CHECK(value.followups[0].curiosity_gap->max_observations==2);
}
TEST_CASE("Random novelty cannot distract a committed task or create a committee", "[cognition][curiosity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context("Build the compiler");
  c.events[0].segments={{"text","nonce 8g93x random novelty",{}, {}}}; auto answer=turn("investigate");
  answer["relevance"]=.05; answer["interest"]=.1; answer["interruption"]=.9;
  answer["gap"]={{"question","What does 8g93x mean?"},{"permitted_observation","evidence_search"},{"stop_condition","observations_exhausted"},{"max_observations",4}};
  model.responses.push_back(response(answer)); auto r=run(service.decide(c,{})); REQUIRE(std::holds_alternative<CognitionResult>(r));
  CHECK(std::get<CognitionResult>(r).followups.empty()); CHECK(std::get<CognitionResult>(r).decision.action=="observe");
}
TEST_CASE("Curiosity without gap or with disallowed observation is rejected", "[cognition][curiosity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); c.job.spec.kind="curiosity";
  auto r=run(service.execute(c.job,c,{})); REQUIRE(std::holds_alternative<Error>(r)); CHECK(model.requests.empty());
  c.job.spec.curiosity_gap=CuriosityGap{"Open random URL","shell","answered",2};
  r=run(service.execute(c.job,c,{})); REQUIRE(std::holds_alternative<Error>(r)); CHECK(model.requests.empty());
}
TEST_CASE("Resolved curiosity terminates with proposal result and no new branch", "[cognition][curiosity]") {
  Model model; Memory memory; Clock clock; Service service(model,memory,clock); auto c=context(); c.job.spec.kind="curiosity";
  c.job.spec.curiosity_gap=CuriosityGap{"Which compiler?","evidence_search","answered",2};
  model.responses.push_back(response({{"summary","Answered from evidence."},{"evidence_refs",Json::array()},{"memory_proposals",Json::array()},{"followups",Json::array()}}));
  auto r=run(service.execute(c.job,c,{})); REQUIRE(std::holds_alternative<JobResult>(r));
  CHECK(std::get<JobResult>(r).followups.empty()); CHECK(model.requests.size()==1);
}
