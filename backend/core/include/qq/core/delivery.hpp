#pragma once
#include "qq/ports.hpp"
#include <span>
namespace qq::core {
Result<std::string> delivery_state(std::span<const MessageReceipt>);
class DeliveryEngine {
 public:
  DeliveryEngine(IRuntimeRepository&,IPlatformSender&,IClock&);
  Task<Result<DeliveryIntent>> deliver(const CommandContext&,const ReplyDraft&,std::stop_token);
  Task<Status> recover(const CommandContext&);
 private:
  IRuntimeRepository& repository_; IPlatformSender& sender_; IClock& clock_;
};
}
