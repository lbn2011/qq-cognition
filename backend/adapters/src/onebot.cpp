#include "qq/adapters/onebot.hpp"
namespace qq::adapters {
Result<std::optional<IngressEvent>> OneBotCodec::normalize(const Json&, Instant, const Id&, Revision) const {
  return Error{"INVALID_EVENT", "Normalization not implemented", false, {}};
}
Result<Json> OneBotCodec::command(const SendRequest&) const {
  return Error{"INVALID_REQUEST", "Serialization not implemented", false, {}};
}
Result<std::optional<SendOutcome>> OneBotCodec::response(const Json&, const Id&) const {
  return Error{"INVALID_RESPONSE", "Correlation not implemented", false, {}};
}
}
