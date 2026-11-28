#pragma once
#include "fixture.hpp"
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>
namespace qq::test {
struct FakeState final : IStateRepository {
  FakeClock& clock; Revision revision=1;
  explicit FakeState(FakeClock& c):clock(c){}
  Task<Result<StateRecord>> get(const AuthContext&,const StateKey& key) override {
    if(key.kind!="identity") co_return FakeRepository::error("NOT_FOUND");
    IdentitySnapshot identity; identity.revision=revision; identity.updated_at=clock.now_utc();
    co_return StateRecord{"identity",key.id,revision,Json(identity),{},clock.now_utc(),key.scope};
  }
  Task<Result<CommitResult<StateRecord>>> compare_exchange(const CommandContext&,const StateKey&,Revision,const Json&,const std::vector<EvidenceRef>&) override {co_return FakeRepository::error("UNAVAILABLE");}
  Task<Result<CommitResult<EvolutionTransitionResult>>> transition_evolution(const CommandContext&,const EvolutionTransition&) override {co_return FakeRepository::error("UNAVAILABLE");}
};
struct FakeMemory final : IMemoryService {
  FakeClock& clock; int proposals=0; bool evidence_valid=true;
  explicit FakeMemory(FakeClock& c):clock(c){}
  Task<Result<EvidenceBundle>> query(const AuthContext&,const MemoryQuery&,std::stop_token) override {co_return EvidenceBundle{{},{},clock.now_utc()};}
  Task<Result<MemoryView>> get(const AuthContext&,const Id&) override {co_return FakeRepository::error("NOT_FOUND");}
  Task<Result<LineageView>> lineage(const AuthContext&,const Id&) override {co_return FakeRepository::error("NOT_FOUND");}
  Task<Result<CommitResult<MemoryRecord>>> propose(const CommandContext&,const MemoryCandidate&) override {++proposals; co_return FakeRepository::error("UNAVAILABLE");}
  Task<Result<CommitResult<CorrectionResult>>> correct(const CommandContext&,const Id&,Revision,const MemoryCandidate&,std::string) override {co_return FakeRepository::error("UNAVAILABLE");}
  Task<Result<CommitResult<DeletionResult>>> erase(const CommandContext&,const Id&,Revision,std::string) override {co_return FakeRepository::error("UNAVAILABLE");}
  Task<Status> validate_evidence(const AuthContext&,const Scope&,const std::vector<EvidenceRef>&,std::string) override {if(evidence_valid) co_return std::monostate{}; co_return FakeRepository::error("SOURCE_DELETED");}
};
struct FakeCognition final : ICognition {
  boost::asio::any_io_executor executor; FakeClock& clock;
  std::vector<DecisionContext> contexts; std::string block_scene; bool released=false,ignore_cancel=false,speak=true;
  std::vector<std::shared_ptr<boost::asio::steady_timer>> gates;
  FakeCognition(boost::asio::any_io_executor e,FakeClock& c):executor(std::move(e)),clock(c){}
  void release() {released=true; for(const auto& gate:gates) gate->cancel();}
  Task<Result<CognitionResult>> decide(const DecisionContext& context,std::stop_token stop) override {
    contexts.push_back(context);
    if(context.scene.scope.scene_id==block_scene && !released) {
      auto gate=std::make_shared<boost::asio::steady_timer>(executor); gate->expires_at(std::chrono::steady_clock::time_point::max()); gates.push_back(gate);
      std::stop_callback callback(stop,[&,gate]{if(!ignore_cancel) gate->cancel();});
      boost::system::error_code ec; co_await gate->async_wait(boost::asio::redirect_error(boost::asio::use_awaitable,ec));
    }
    CognitionResult out; out.decision={speak?"speak":"observe",{speak?"direct_address":"no_relevance"},"Fixture decision",{}}; out.affect=context.scene.affect;
    if(speak) {
      ReplyDraft d; d.draft_id="draft-"+context.job.job_id; d.revision=1; d.scope=context.scene.scope; d.scene_epoch=context.scene.epoch;
      d.observed_watermark=context.scene.watermark; for(const auto& e:context.events) d.observed_watermark=std::max(d.observed_watermark,e.sequence);
      d.identity_revision=context.identity.revision; d.policy_revision=context.scene.policy.revision; d.expires_at=clock.now_utc()+std::chrono::seconds{10};
      d.summary="Fixture reply"; d.messages={{{{"text","reply",{},{}}}}}; out.draft=d;
    }
    co_return out;
  }
  Task<Result<JobResult>> execute(const Job&,const DecisionContext&,std::stop_token) override {co_return JobResult{"Fixture job",{},{},{},{}};}
};
}
