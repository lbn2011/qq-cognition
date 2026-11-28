#pragma once
#include "fake_repository.hpp"
#include <boost/asio/io_context.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/use_future.hpp>
namespace qq::test {
template<class T> T run(Task<T> task) {
  boost::asio::io_context io; auto future=boost::asio::co_spawn(io,std::move(task),boost::asio::use_future); io.run(); return future.get();
}
inline CommandContext context(FakeRepository& repo) {
  CommandContext c; c.owner=repo.owner; c.auth={"fixture-owner","owner",{"onebot11:10001:group:42","onebot11:10001:group:43"},1};
  c.request_id="request-1"; c.idempotency_key="operation-1"; c.fingerprint=std::string(64,'a'); c.deadline_at=repo.clock.now_utc()+std::chrono::seconds{30}; return c;
}
inline ReplyDraft draft(FakeRepository& repo,std::size_t messages=1) {
  ReplyDraft d; d.draft_id="draft-1"; d.revision=1; d.scope={"onebot11:10001","onebot11:10001:group:42"};
  auto& s=repo.scene(d.scope); d.scene_epoch=s.epoch; d.observed_watermark=s.watermark; d.identity_revision=1; d.policy_revision=s.policy.revision;
  d.expires_at=repo.clock.now_utc()+std::chrono::seconds{20}; d.summary="Fixture delivery";
  for(std::size_t i=0;i<messages;++i) d.messages.push_back({{{"text","message-"+std::to_string(i),{},{}}}});
  return d;
}
struct FakeSender final : IPlatformSender {
  std::vector<SendRequest> requests; std::vector<SendOutcome> outcomes; std::function<void(const SendRequest&)> before_ack;
  FakeRepository* repository{}; bool intent_existed=true;
  Task<Result<SendOutcome>> send(const SendRequest& r,std::stop_token) override {
    if(repository) intent_existed=intent_existed && repository->deliveries.contains(r.intent_id) && repository->deliveries.at(r.intent_id).message_receipts.at(r.message_index).state=="sending";
    requests.push_back(r); if(before_ack) before_ack(r);
    if(outcomes.size()>=requests.size()) co_return outcomes.at(requests.size()-1);
    co_return SendOutcome{"accepted",Id{"-8"},{}};
  }
};
}
