#pragma once
#include "qq/cognition/service.hpp"
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/use_future.hpp>
#include <deque>
#include <functional>
#include <catch2/catch_test_macros.hpp>
namespace fixture {
using namespace qq;
using namespace qq::cognition;
inline Instant at(std::int64_t ms) { return Instant{std::chrono::milliseconds{ms}}; }
struct Clock final : IClock {
  Instant now{at(100000)};
  Instant now_utc() const noexcept override { return now; }
  Tick now_tick() const noexcept override { return Tick{now.time_since_epoch()}; }
};
template<class T> T run(Task<T> operation) {
  boost::asio::io_context io;
  auto value = boost::asio::co_spawn(io, std::move(operation), boost::asio::use_future);
  io.run();
  return value.get();
}
struct Model final : IModelClient {
  std::deque<Result<ModelResponse>> responses;
  std::vector<ModelRequest> requests;
  std::function<void()> after_call;
  ModelCapabilities caps{"fixture", "recording", "1", false, true, true, false, 65536, 16384};
  ModelCapabilities capabilities() const override { return caps; }
  Task<Result<ModelResponse>> generate(const ModelRequest& request, const DeltaSink&, std::stop_token) override {
    requests.push_back(request);
    if (after_call) after_call();
    if (responses.empty()) co_return Error{"FIXTURE_EXHAUSTED", "No scripted response", false, {}};
    auto result = responses.front(); responses.pop_front(); co_return result;
  }
};
struct Memory final : IMemoryService {
  EvidenceBundle bundle{{}, {}, at(100000)};
  std::map<Id, MemoryView> records;
  std::vector<MemoryQuery> queries;
  std::vector<std::string> validated_uses;
  bool denied{false};
  Task<Result<EvidenceBundle>> query(const AuthContext&, const MemoryQuery& query, std::stop_token) override { queries.push_back(query); co_return bundle; }
  Task<Result<MemoryView>> get(const AuthContext&, const Id& id) override {
    if (denied || !records.contains(id)) co_return Error{"NOT_FOUND", "Not available", false, {}};
    co_return records.at(id);
  }
  Task<Result<LineageView>> lineage(const AuthContext&, const Id&) override { co_return Error{"NOT_FOUND", "Not available", false, {}}; }
  Task<Result<CommitResult<MemoryRecord>>> propose(const CommandContext&, const MemoryCandidate&) override { co_return Error{"FORBIDDEN", "No cognition writes", false, {}}; }
  Task<Result<CommitResult<CorrectionResult>>> correct(const CommandContext&, const Id&, Revision, const MemoryCandidate&, std::string) override { co_return Error{"FORBIDDEN", "No cognition writes", false, {}}; }
  Task<Result<CommitResult<DeletionResult>>> erase(const CommandContext&, const Id&, Revision, std::string) override { co_return Error{"FORBIDDEN", "No cognition writes", false, {}}; }
  Task<Status> validate_evidence(const AuthContext&, const Scope&, const std::vector<EvidenceRef>&, std::string use) override {
    validated_uses.push_back(use);
    if (denied) co_return Error{"EVIDENCE_STALE", "No longer authorized", false, {}};
    co_return std::monostate{};
  }
};
inline DecisionContext context(std::string question = "How does the compiler parse this?") {
  DecisionContext c;
  c.scene.scope = {"onebot11:100", "onebot11:100:group:42"}; c.scene.scene_kind = "group";
  c.scene.revision = 1; c.scene.epoch = 7; c.scene.watermark = 1;
  Budget b{4, 32000, 4000, 4, 2, 2, 10000};
  c.scene.policy = {3, false, 60000, b, b, b};
  c.scene.affect = {0, 0, 0, at(100000), 60000, {}};
  c.identity = {2, {"Admit uncertainty."}, {"compilers"}, {"Be specific and concise."}, {}, {}, at(0)};
  c.job = {"job-1", 1, {}, "running", false, at(100000), at(100000), {}, {}};
  c.job.spec = {"foreground", c.scene.scope, 7, 2, 3, b, at(110000), question, {}, {}, {}, {}};
  NormalizedEvent e;
  e.event_id="event-1"; e.event_kind="message"; e.platform="fixture"; e.account_id=c.scene.scope.account_id;
  e.transport_id="transport-1"; e.identity_strength="strong"; e.scope=c.scene.scope;
  e.scene_kind="group"; e.author_id="user-1"; e.occurred_at=at(99900); e.received_at=at(100000);
  e.segments={{"mention", "", "bot", {}}, {"text", question, {}, {}}};
  e.payload_sha256=std::string(64,'a'); e.revision=1; e.sequence=1; c.events={e};
  c.evidence.checked_at=at(100000);
  return c;
}
inline Json turn(std::string action="speak", std::string text="Parsing checks the grammar before code generation.") {
  return {{"action", action}, {"summary", "Respond to the compiler question."},
    {"relevance",0.9}, {"interest",0.9}, {"commitment",0.0}, {"interruption",0.1},
    {"confidence",0.9}, {"uncertain",false}, {"valence",0.0}, {"arousal",0.1},
    {"evidence_refs",Json::array()}, {"messages", action=="speak" ? Json::array({Json{{"segments",Json::array({Json{{"type","text"},{"text",text}}})}}}) : Json::array()},
    {"followups",Json::array()}};
}
inline ModelResponse response(Json value) { return {value.dump(), {}, {}, 100, 40, "stop"}; }
inline EvidenceItem item(std::string id="memory-1", std::string claim="Compiler errors are reported at parse time.") {
  auto c=context(); MemoryRecord m;
  m.scope=c.scene.scope; m.kind=MemoryKind::attributed_fact; m.tier=AttentionTier::active;
  m.claim=claim; m.attribution={"user-1"}; m.confidence=.7; m.inferred=false;
  m.source_refs={{"event","external-1",1}}; m.requested_restriction={{c.scene.scope.scene_id},{MemoryUse::recall,MemoryUse::generation,MemoryUse::evaluation,MemoryUse::consolidation,MemoryUse::relationship}};
  m.restriction=m.requested_restriction; m.occurred_at=at(0); m.observed_at=at(0); m.valid_from=at(0);
  m.memory_id=id; m.revision=1; m.status=MemoryStatus::supported; m.root_source_ids={"external-1"}; m.revision_at=at(0);
  return {m, claim, .8, {"external-1"}, "direct"};
}
inline void add(DecisionContext& c, Memory& memory, EvidenceItem e) {
  memory.records[e.memory.memory_id]=e.memory; c.evidence.items.push_back(std::move(e));
}
}
