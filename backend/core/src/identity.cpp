#include "qq/core/identity.hpp"
#include <openssl/evp.h>
#include <array>
#include <charconv>
#include <limits>
namespace qq::core {
std::string tuple_sha256(std::span<const std::string> fields) {
  std::string bytes;
  for(const auto& field:fields) { bytes+=std::to_string(field.size()); bytes+=':'; bytes+=field; }
  std::array<unsigned char,EVP_MAX_MD_SIZE> digest{};
  unsigned int length=0;
  if(EVP_Digest(bytes.data(),bytes.size(),digest.data(),&length,EVP_sha256(),nullptr)!=1 || length!=32)
    throw std::runtime_error("SHA256 unavailable");
  constexpr char hex[]="0123456789abcdef";
  std::string out; out.reserve(64);
  for(unsigned int i=0;i<length;++i) { out+=hex[digest[i]>>4]; out+=hex[digest[i]&15]; }
  return out;
}
Id event_identity(const IngressEvent& e) {
  const std::array<std::string,5> tuple{e.platform,e.account_id,e.scope.scene_id,e.event_kind,e.transport_id};
  return tuple_sha256(tuple);
}
std::string immutable_payload_hash(const IngressEvent& e) {
  // Ordered object serialization fixes field order. No receive time, sequence, revision or connection identity.
  Json j={{"platform",e.platform},{"account_id",e.account_id},{"scope",e.scope},{"event_kind",e.event_kind},
          {"transport_id",e.transport_id},{"identity_strength",e.identity_strength},{"scene_kind",e.scene_kind},
          {"author_id",e.author_id},{"occurred_at",format_instant(e.occurred_at)},{"segments",e.segments}};
  if(e.reply_to) j["reply_to"]=*e.reply_to;
  if(e.retracts) j["retracts"]=*e.retracts;
  const std::array<std::string,1> payload{j.dump()};
  return tuple_sha256(payload);
}
Status validate_ingress(const IngressEvent& e) {
  try {
    const Json checked=e; (void)checked;
    if(e.account_id!=e.scope.account_id || !e.scope.scene_id.starts_with(e.account_id+":"+e.scene_kind+":"))
      return Error{"INVALID_EVENT","Event scope does not bind its account and scene kind",false,{}};
    if(e.event_id!=event_identity(e) || e.payload_sha256!=immutable_payload_hash(e))
      return Error{"INVALID_EVENT","Event immutable identity or payload hash mismatch",false,{}};
    if(e.platform=="onebot11" && e.identity_strength=="strong") {
      std::int64_t id{}; const auto& text=e.transport_id;
      auto [end,ec]=std::from_chars(text.data(),text.data()+text.size(),id);
      if(ec!=std::errc{} || end!=text.data()+text.size() || std::to_string(id)!=text || id<std::numeric_limits<std::int32_t>::min() || id>std::numeric_limits<std::int32_t>::max())
        return Error{"INVALID_EVENT","OneBot message identity must be a canonical signed int32",false,{}};
    }
    return std::monostate{};
  } catch(const std::exception&) { return Error{"INVALID_EVENT","Event contract validation failed",false,{}}; }
}
}
