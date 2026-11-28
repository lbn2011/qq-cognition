#include "qq/adapters/onebot.hpp"
#include <catch2/catch_test_macros.hpp>
using namespace qq;
using qq::adapters::OneBotCodec;
namespace {
Json group() {
  return Json::parse(R"({"post_type":"message","message_type":"group","self_id":10001,"group_id":42,"user_id":7,"message_id":-7,"time":1700000000,"message":[{"type":"reply","data":{"id":"-8"}},{"type":"at","data":{"qq":"7"}},{"type":"text","data":{"text":"hi"}}]})");
}
IngressEvent normalized(const Json& j, Instant at=Instant{std::chrono::seconds{1700000010}}, const Id& connection="c1", Revision frame=1) {
  auto result=OneBotCodec{"10001"}.normalize(j,at,connection,frame);
  REQUIRE(std::holds_alternative<std::optional<IngressEvent>>(result));
  auto item=std::get<std::optional<IngressEvent>>(result); REQUIRE(item.has_value()); return *item;
}
SendRequest send_request() {
  SendRequest r; r.intent_id="intent-1"; r.attempt_id="attempt-1";
  r.scope={"onebot11:10001","onebot11:10001:group:42"};
  r.deadline_at=Instant{std::chrono::seconds{1700000100}};
  r.message.segments={{"reply","",Id{"-7"},{}},{"mention","",Id{"7"},{}},{"text","hi",{},{}}};
  return r;
}
}
TEST_CASE("OneBot group normalization preserves ordered typed segments and signed ID", "[onebot]") {
  auto e=normalized(group());
  CHECK(e.account_id=="onebot11:10001"); CHECK(e.scope.scene_id=="onebot11:10001:group:42");
  CHECK(e.author_id=="person:qq:onebot11:10001:7"); CHECK(e.transport_id=="-7");
  CHECK(format_instant(e.occurred_at)=="2023-11-14T22:13:20.000Z");
  REQUIRE(e.segments.size()==3); CHECK(e.segments[0].type=="reply"); CHECK(e.segments[1].type=="mention");
  CHECK(e.segments[2].text=="hi");
  auto target=e; target.transport_id="-8"; target.event_kind="message";
  CHECK(e.reply_to==core::event_identity(target)); CHECK(e.segments[0].target_id==Id{"-8"});
  CHECK(e.identity_strength=="strong"); CHECK(e.event_id==core::event_identity(e));
}
TEST_CASE("OneBot replay across reconnect retains identity and immutable hash", "[onebot]") {
  auto a=normalized(group()), b=normalized(group(),Instant{std::chrono::seconds{1700000099}},"c2",99);
  CHECK(a.event_id==b.event_id); CHECK(a.payload_sha256==b.payload_sha256);
  auto j=group(); j["message"][2]["data"]["text"]="different"; auto c=normalized(j);
  CHECK(a.event_id==c.event_id); CHECK(a.payload_sha256!=c.payload_sha256);
}
TEST_CASE("private identity and recall never alias group message", "[onebot]") {
  auto j=group(); j["message_type"]="private"; j.erase("group_id"); auto p=normalized(j);
  CHECK(p.scope.scene_id=="onebot11:10001:private:7");
  CHECK(p.event_id!=normalized(group()).event_id);
  auto recall=Json::parse(R"({"post_type":"notice","notice_type":"group_recall","self_id":10001,"group_id":42,"user_id":7,"operator_id":9,"message_id":-7,"time":1700000001})");
  auto r=normalized(recall); CHECK(r.event_kind=="message_recalled");
  CHECK(r.retracts==normalized(group()).event_id); CHECK(r.event_id!=*r.retracts);
}
TEST_CASE("heartbeat is noncognitive and missing message identity is explicitly weak", "[onebot]") {
  auto hb=OneBotCodec{"10001"}.normalize(Json{{"self_id",10001},{"post_type","meta_event"},{"meta_event_type","heartbeat"}},Instant{},"c",1);
  REQUIRE(std::holds_alternative<std::optional<IngressEvent>>(hb));
  CHECK_FALSE(std::get<std::optional<IngressEvent>>(hb).has_value());
  auto j=group(); j.erase("message_id"); auto a=normalized(j), b=normalized(j,Instant{},"c2",1);
  CHECK(a.identity_strength=="weak"); CHECK(a.event_id!=b.event_id);
}
TEST_CASE("OneBot rejects account mismatch and int32 overflow", "[onebot]") {
  auto j=group(); j["self_id"]=10002;
  CHECK(std::holds_alternative<Error>(OneBotCodec{"10001"}.normalize(j,Instant{},"c",1)));
  for (auto id : {std::int64_t{-2147483648LL},std::int64_t{2147483647LL}}) { j=group(); j["message_id"]=id; CHECK(normalized(j).transport_id==std::to_string(id)); }
  j=group(); j["message_id"]=2147483648LL;
  CHECK(std::holds_alternative<Error>(OneBotCodec{"10001"}.normalize(j,Instant{},"c",1)));
}
TEST_CASE("reply mention and text serialize into one OneBot action", "[onebot]") {
  auto result=OneBotCodec{"10001"}.command(send_request()); REQUIRE(std::holds_alternative<Json>(result));
  auto command=std::get<Json>(result);
  CHECK(command==Json::parse(R"({"action":"send_group_msg","params":{"group_id":42,"message":[{"type":"reply","data":{"id":"-7"}},{"type":"at","data":{"qq":"7"}},{"type":"text","data":{"text":"hi"}}]},"echo":"attempt-1"})"));
}
TEST_CASE("OneBot acceptance requires matching echo ok zero and signed message ID", "[onebot]") {
  auto response=Json::parse(R"({"status":"ok","retcode":0,"data":{"message_id":-8},"echo":"attempt-1"})");
  auto parse=[&](){ auto result=OneBotCodec{"10001"}.response(response,"attempt-1"); REQUIRE(std::holds_alternative<std::optional<SendOutcome>>(result)); return std::get<std::optional<SendOutcome>>(result); };
  auto ok=parse(); REQUIRE(ok.has_value()); CHECK(ok->state=="accepted"); CHECK(ok->transport_message_id==Id{"-8"});
  response["echo"]="other"; CHECK_FALSE(parse().has_value()); response["echo"]="attempt-1";
  response["status"]="async"; response["retcode"]=1; REQUIRE(parse().has_value()); CHECK(parse()->state=="unknown");
  response["status"]="ok"; response["retcode"]=0; response["data"]=Json::object(); CHECK(parse()->state=="unknown");
  response["status"]="failed"; response["retcode"]=100; CHECK(parse()->state=="rejected");
}
