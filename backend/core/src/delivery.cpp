#include "qq/core/delivery.hpp"
namespace qq::core {
Result<std::string> delivery_state(std::span<const MessageReceipt>){return Error{"INVALID_STATE","Delivery not implemented",false,{}};}
DeliveryEngine::DeliveryEngine(IRuntimeRepository& r,IPlatformSender& s,IClock& c):repository_(r),sender_(s),clock_(c){}
Task<Result<DeliveryIntent>> DeliveryEngine::deliver(const CommandContext&,const ReplyDraft&,std::stop_token){(void)repository_; (void)sender_; (void)clock_; co_return Error{"INVALID_STATE","Delivery not implemented",false,{}};}
Task<Status> DeliveryEngine::recover(const CommandContext&){co_return Error{"INVALID_STATE","Recovery not implemented",false,{}};}
}
