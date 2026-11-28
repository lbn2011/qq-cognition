#pragma once
#include "qq/core/identity.hpp"
namespace qq::adapters {
class OneBotCodec {
 public:
  explicit OneBotCodec(Id self_id) : self_id_(std::move(self_id)) {}
  Result<std::optional<IngressEvent>> normalize(const Json&, Instant received_at,
                                               const Id& connection_id, Revision frame_sequence) const;
  Result<Json> command(const SendRequest&) const;
  Result<std::optional<SendOutcome>> response(const Json&, const Id& expected_echo) const;
 private:
  Id self_id_;
};
}
