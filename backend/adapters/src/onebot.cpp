#include "qq/adapters/onebot.hpp"
#include <array>
#include <charconv>
#include <limits>
namespace qq::adapters {
namespace {
std::int64_t integer(const Json& value) {
  if(value.is_number_unsigned()) {
    auto n=value.get<std::uint64_t>();
    if(n>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) throw std::invalid_argument("integer overflow");
    return static_cast<std::int64_t>(n);
  }
  if(value.is_number_integer()) return value.get<std::int64_t>();
  if(!value.is_string()) throw std::invalid_argument("expected integer");
  auto text=value.get<std::string>(); std::int64_t n{};
  auto [end,ec]=std::from_chars(text.data(),text.data()+text.size(),n);
  if(ec!=std::errc{} || end!=text.data()+text.size() || std::to_string(n)!=text) throw std::invalid_argument("noncanonical integer");
  return n;
}
std::string positive(const Json& j) { auto n=integer(j); if(n<=0) throw std::invalid_argument("expected positive account id"); return std::to_string(n); }
std::string message_id(const Json& j) {
  auto n=integer(j);
  if(n<std::numeric_limits<std::int32_t>::min() || n>std::numeric_limits<std::int32_t>::max()) throw std::invalid_argument("message id overflow");
  return std::to_string(n);
}
Error invalid(std::string code,std::string message) { return {std::move(code),std::move(message),false,{}}; }
}
Result<std::optional<IngressEvent>> OneBotCodec::normalize(const Json& frame,Instant received,const Id& connection,Revision sequence) const {
  try {
    if(frame.dump().size()>1048576 || positive(frame.at("self_id"))!=self_id_) return invalid("INVALID_EVENT","OneBot frame/account mismatch");
    auto post=frame.at("post_type").get<std::string>();
    if(post=="meta_event") return std::optional<IngressEvent>{};
    const bool recall=post=="notice" && (frame.value("notice_type","")=="group_recall" || frame.value("notice_type","")=="friend_recall");
    const bool message=post=="message";
    if(!message && !recall) return std::optional<IngressEvent>{};
    IngressEvent e; e.platform="onebot11"; e.account_id="onebot11:"+self_id_;
    e.event_kind=recall?"message_recalled":"message";
    auto user=positive(frame.at("user_id"));
    if(message && user==self_id_) return std::optional<IngressEvent>{};
    e.scene_kind=(recall?frame.value("notice_type","")=="group_recall":frame.value("message_type","")=="group")?"group":"private";
    if(message && frame.value("message_type","")!="group" && frame.value("message_type","")!="private") return invalid("INVALID_EVENT","Unknown message scene kind");
    auto target=e.scene_kind=="group"?positive(frame.at("group_id")):user;
    e.scope={e.account_id,e.account_id+":"+e.scene_kind+":"+target};
    auto author=recall && frame.contains("operator_id")?positive(frame.at("operator_id")):user;
    e.author_id="person:qq:"+e.account_id+":"+author;
    const auto seconds=integer(frame.at("time"));
    if(seconds<0 || seconds>253402300799LL) return invalid("INVALID_EVENT","OneBot timestamp out of range");
    e.occurred_at=Instant{std::chrono::seconds{seconds}}; e.received_at=received;
    e.identity_strength=frame.contains("message_id")?"strong":"weak";
    if(e.identity_strength=="strong") e.transport_id=message_id(frame.at("message_id"));
    else {
      if(connection.empty() || sequence==0) return invalid("INVALID_EVENT","Weak event requires connection/frame identity");
      const std::array<std::string,2> key{connection,format_revision(sequence)};
      e.transport_id="weak:"+core::tuple_sha256(key);
    }
    if(recall && e.identity_strength=="strong") { auto referenced=e; referenced.event_kind="message"; e.retracts=core::event_identity(referenced); }
    if(message) {
      const auto& content=frame.at("message");
      if(content.is_string()) e.segments.push_back({"unsupported",content.get<std::string>(),{}, {}});
      else if(content.is_array() && content.size()<=32) {
        for(const auto& item:content) {
          const auto type=item.at("type").get<std::string>(); const auto& data=item.at("data");
          if(type=="text") e.segments.push_back({"text",data.at("text").get<std::string>(),{}, {}});
          else if(type=="at") {
            std::string qq=data.at("qq").is_string()?data.at("qq").get<std::string>():positive(data.at("qq"));
            if(qq!="all") qq=positive(Json(qq));
            e.segments.push_back({"mention","",qq,{}});
          } else if(type=="reply") {
            auto id=message_id(data.at("id")); e.segments.push_back({"reply","",id,{}});
            auto referenced=e; referenced.event_kind="message"; referenced.transport_id=id;
            if(e.reply_to) return invalid("INVALID_EVENT","Multiple reply targets");
            e.reply_to=core::event_identity(referenced);
          } else e.segments.push_back({"unsupported","[unsupported:"+type+"]",{}, {}});
        }
      } else return invalid("INVALID_EVENT","OneBot message array exceeds bound");
    }
    e.event_id=core::event_identity(e); e.payload_sha256=core::immutable_payload_hash(e);
    if(auto v=core::validate_ingress(e);std::holds_alternative<Error>(v)) return std::get<Error>(v);
    return std::optional<IngressEvent>{std::move(e)};
  } catch(const std::exception&) { return invalid("INVALID_EVENT","Malformed or oversized OneBot event"); }
}
Result<Json> OneBotCodec::command(const SendRequest& request) const {
  try {
    const Json checked=request; (void)checked;
    if(request.scope.account_id!="onebot11:"+self_id_) return invalid("INVALID_REQUEST","Send account mismatch");
    auto prefix=request.scope.account_id+":"; auto scene=request.scope.scene_id;
    bool group=scene.starts_with(prefix+"group:"); bool priv=scene.starts_with(prefix+"private:");
    if(!group && !priv) return invalid("INVALID_REQUEST","Send scene mismatch");
    auto target=scene.substr(prefix.size()+(group?6:8)); auto id=integer(Json(target));
    if(id<=0) return invalid("INVALID_REQUEST","Invalid send destination");
    Json message=Json::array();
    for(const auto& segment:request.message.segments) {
      if(segment.type=="text") message.push_back({{"type","text"},{"data",{{"text",segment.text}}}});
      else if(segment.type=="reply" && segment.target_id) message.push_back({{"type","reply"},{"data",{{"id",message_id(Json(*segment.target_id))}}}});
      else if(segment.type=="mention" && segment.target_id) {
        auto target_id=*segment.target_id=="all"?*segment.target_id:positive(Json(*segment.target_id));
        message.push_back({{"type","at"},{"data",{{"qq",target_id}}}});
      } else return invalid("UNSUPPORTED_SEGMENT","No configured safe renderer for segment");
    }
    // Canonical request.reply_to is admission metadata, never a raw platform id.
    Json params={{group?"group_id":"user_id",id},{"message",message}};
    return Json{{"action",group?"send_group_msg":"send_private_msg"},{"params",params},{"echo",request.attempt_id}};
  } catch(const std::exception&) { return invalid("INVALID_REQUEST","Invalid outbound OneBot message"); }
}
Result<std::optional<SendOutcome>> OneBotCodec::response(const Json& frame,const Id& echo) const {
  if(!frame.is_object() || !frame.contains("echo") || !frame.at("echo").is_string() || frame.at("echo").get<std::string>()!=echo) return std::optional<SendOutcome>{};
  SendOutcome out; out.state="unknown";
  try {
    const auto status=frame.at("status").get<std::string>(); const auto retcode=integer(frame.at("retcode"));
    if(status=="ok" && retcode==0) { out.transport_message_id=message_id(frame.at("data").at("message_id")); out.state="accepted"; }
    else if(status=="failed" && retcode!=0) { out.state="rejected"; out.error=invalid("PLATFORM_REJECTED","OneBot rejected send"); }
  } catch(const std::exception&) { out.error=invalid("INVALID_RESPONSE","Correlated response did not prove acceptance"); }
  return std::optional<SendOutcome>{std::move(out)};
}
}
