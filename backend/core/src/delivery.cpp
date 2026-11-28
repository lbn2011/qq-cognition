#include "qq/core/delivery.hpp"
#include "qq/core/identity.hpp"
#include <algorithm>
#include <array>

namespace qq::core {
namespace {
CommandContext operation(const CommandContext& base,IClock& clock,std::string verb,const Id& id,const Json& payload,bool receipt=false) {
  auto result=base;
  const std::array<std::string,3> key={std::move(verb),id,base.auth.principal_id};
  result.idempotency_key="delivery-"+tuple_sha256(key);
  const std::array<std::string,1> fingerprint={payload.dump()};
  result.fingerprint=tuple_sha256(fingerprint);
  if(receipt) result.deadline_at=std::min(base.owner.expires_at,clock.now_utc()+std::chrono::seconds{5});
  return result;
}
Task<Result<DeliveryIntent>> persist(IRuntimeRepository& repository,IClock& clock,const CommandContext& context,DeliveryIntent intent,MessageReceipt receipt) {
  auto command=operation(context,clock,"receipt",intent.intent_id+":"+std::to_string(receipt.message_index)+":"+receipt.attempt_id+":"+receipt.state,Json{receipt},true);
  for(int attempt=0;attempt<2;++attempt) {
    auto result=co_await repository.record_receipt(command,intent.intent_id,intent.revision,receipt);
    if(auto* committed=std::get_if<CommitResult<DeliveryIntent>>(&result)) co_return committed->value;
    auto error=std::get<Error>(result);
    if(error.code!="REVISION_CONFLICT"||attempt==1) co_return error;
    auto current=co_await repository.get_delivery(context.auth,intent.intent_id);
    if(auto* failed=std::get_if<Error>(&current)) co_return *failed;
    intent=std::get<DeliveryIntent>(std::move(current));
    if(receipt.message_index>=intent.message_receipts.size()) co_return Error{"INVALID_STATE","Invalid receipt index",false,{}};
    const auto& previous=intent.message_receipts[receipt.message_index];
    if(previous.state!="pending"&&previous.state!="sending") co_return intent;
    if(previous.attempt_id!=receipt.attempt_id) co_return Error{"INVALID_STATE","Receipt attempt changed",false,{}};
  }
  co_return Error{"INVALID_STATE","Receipt could not be journaled",false,{}};
}
}
Result<std::string> delivery_state(std::span<const MessageReceipt> receipts) {
  if(receipts.empty()) return Error{"INVALID_STATE","Empty delivery receipts",false,{}};
  std::size_t accepted=0,rejected=0,pending=0,sending=0,unknown=0,cancelled=0;
  for(const auto& receipt:receipts) {
    accepted+=receipt.state=="accepted"; rejected+=receipt.state=="rejected";
    pending+=receipt.state=="pending"; sending+=receipt.state=="sending";
    unknown+=receipt.state=="unknown"; cancelled+=receipt.state=="cancelled";
  }
  if(accepted+rejected+pending+sending+unknown+cancelled!=receipts.size()) return Error{"INVALID_STATE","Unrecognized receipt state",false,{}};
  if(unknown) return std::string{"unknown"};
  if(sending) return std::string{"sending"};
  if(pending) return std::string{"admitted"};
  if(accepted==receipts.size()) return std::string{"delivered"};
  if(accepted) return std::string{"partial"};
  if(rejected) return std::string{"failed"};
  return std::string{"cancelled"};
}
DeliveryEngine::DeliveryEngine(IRuntimeRepository& r,IPlatformSender& s,IClock& c):repository_(r),sender_(s),clock_(c){}
Task<Result<DeliveryIntent>> DeliveryEngine::deliver(const CommandContext& context,const ReplyDraft& draft,std::stop_token stop) {
  if(stop.stop_requested()) co_return Error{"CANCELLED","Delivery cancelled before admission",false,{}};
  const auto duration=std::min(context.deadline_at,draft.expires_at)-clock_.now_utc();
  if(duration<=std::chrono::milliseconds{0}) co_return Error{"DEADLINE_EXCEEDED","Delivery expired before admission",false,{}};
  const auto deadline=clock_.now_tick()+duration;
  Json document;
  try { document=draft; } catch(const std::exception&) { co_return Error{"VALIDATION_ERROR","Invalid reply draft",false,{}}; }
  auto admission=operation(context,clock_,"admit",draft.draft_id,document);
  auto result=co_await repository_.admit_delivery(admission,draft);
  if(auto* error=std::get_if<Error>(&result)) co_return *error;
  auto committed=std::get<CommitResult<DeliveryIntent>>(std::move(result));
  DeliveryIntent intent=std::move(committed.value);
  // An existing intent is never replayed through a second transport attempt.
  if(committed.replayed) co_return intent;
  bool suppress=false;
  for(std::uint32_t i=0;i<intent.message_receipts.size();++i) {
    auto previous=intent.message_receipts[i];
    if(previous.state!="pending") { suppress=true; continue; }
    suppress=suppress||stop.stop_requested()||clock_.now_tick()>=deadline;
    if(!suppress) {
      auto current=co_await repository_.get_scene(context.auth,intent.draft.scope);
      if(auto* scene=std::get_if<SceneState>(&current)) suppress=scene->epoch!=draft.scene_epoch||scene->watermark!=draft.observed_watermark||scene->policy.revision!=draft.policy_revision;
      else suppress=true;
      suppress=suppress||stop.stop_requested()||clock_.now_tick()>=deadline;
    }
    if(suppress) {
      MessageReceipt receipt{i,previous.attempt_id,"cancelled",clock_.now_utc(),{}, {}};
      auto recorded=co_await persist(repository_,clock_,context,intent,receipt);
      if(auto* error=std::get_if<Error>(&recorded)) co_return *error;
      intent=std::get<DeliveryIntent>(std::move(recorded));
      continue;
    }
    const std::array<std::string,2> key={intent.intent_id,std::to_string(i)};
    const Id attempt_id="attempt-"+tuple_sha256(key);
    auto marker=operation(context,clock_,"sending",attempt_id,Json{{"intent",intent.intent_id},{"index",i},{"attempt",attempt_id}});
    auto marked=co_await repository_.mark_sending(marker,intent.intent_id,intent.revision,i,attempt_id);
    if(auto* error=std::get_if<Error>(&marked)) co_return *error;
    intent=std::get<CommitResult<DeliveryIntent>>(std::move(marked)).value;
    SendOutcome outcome{"unknown",{},Error{"PROVIDER_UNAVAILABLE","Delivery result is uncertain",false,{}}};
    if(stop.stop_requested()||clock_.now_tick()>=deadline) outcome={"cancelled",{}, {}};
    else {
      try {
        SendRequest request{intent.intent_id,attempt_id,draft.scope,i,draft.messages.at(i),std::min(context.deadline_at,draft.expires_at),draft.reply_to};
        auto sent=co_await sender_.send(request,stop);
        if(auto* factual=std::get_if<SendOutcome>(&sent)) {
          // Validate untrusted adapter output; a malformed success remains unknown.
          Json checked=*factual; (void)checked;
          outcome=*factual;
        }
      } catch(const std::exception&) { /* persisted sending is conservatively unknown */ }
    }
    MessageReceipt receipt{i,attempt_id,outcome.state,clock_.now_utc(),outcome.transport_message_id,outcome.error};
    // Factual receipts intentionally survive cancellation, stale epochs and elapsed job deadlines.
    auto recorded=co_await persist(repository_,clock_,context,intent,receipt);
    if(auto* error=std::get_if<Error>(&recorded)) co_return *error;
    intent=std::get<DeliveryIntent>(std::move(recorded));
    suppress=outcome.state!="accepted";
  }
  co_return intent;
}
Task<Status> DeliveryEngine::recover(const CommandContext& context) {
  for(int batch=0;batch<32;++batch) {
    auto result=co_await repository_.pending_deliveries(context.auth,128);
    if(auto* error=std::get_if<Error>(&result)) co_return *error;
    auto intents=std::get<std::vector<DeliveryIntent>>(std::move(result));
    if(intents.empty()) co_return std::monostate{};
    for(auto intent:intents) {
      for(std::uint32_t i=0;i<intent.message_receipts.size();++i) {
        auto receipt=intent.message_receipts[i];
        if(receipt.state!="pending"&&receipt.state!="sending") continue;
        receipt.state=receipt.state=="sending"?"unknown":"cancelled";
        receipt.at=clock_.now_utc(); receipt.transport_message_id.reset();
        if(receipt.state=="unknown") receipt.error=Error{"PROVIDER_UNAVAILABLE","Recovered send has no confirmed receipt",false,{}};
        auto recorded=co_await persist(repository_,clock_,context,intent,receipt);
        if(auto* error=std::get_if<Error>(&recorded)) co_return *error;
        intent=std::get<DeliveryIntent>(std::move(recorded));
      }
    }
  }
  co_return Error{"QUEUE_FULL","Recovery batch bound reached; admission remains closed",true,{}};
}
}
