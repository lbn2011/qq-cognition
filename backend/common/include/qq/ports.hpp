#pragma once
#include "qq/model.hpp"
#include <stop_token>
namespace qq {
class IClock {
 public:
  virtual ~IClock() = default;
  virtual Instant now_utc() const noexcept = 0;
  virtual Tick now_tick() const noexcept = 0;
};
class IRuntimeRepository {
 public:
  virtual ~IRuntimeRepository() = default;
  virtual Task<Result<OwnerLease>> acquire_owner(Id instance_id, Instant expires_at) = 0;
  virtual Task<Result<OwnerLease>> renew_owner(const OwnerLease&, Instant expires_at) = 0;
  virtual Task<Result<AppendEventResult>> append_event(const CommandContext&, const IngressEvent&) = 0;
  virtual Task<Result<SceneState>> get_scene(const AuthContext&, const Scope&) = 0;
  virtual Task<Result<std::vector<NormalizedEvent>>> pending_events(const AuthContext&, std::uint32_t limit) = 0;
  virtual Task<Result<CommitResult<SceneState>>> observe(const CommandContext&, const Scope&, Revision epoch, Revision watermark, const ParticipationDecision&, const AffectState&) = 0;
  virtual Task<Result<CommitResult<SceneState>>> change_policy(const CommandContext&, const Scope&, Revision expected, const ScenePolicyPatch&) = 0;
  virtual Task<Result<CommitResult<Job>>> create_job(const CommandContext&, const JobSpec&) = 0;
  virtual Task<Result<Job>> get_job(const AuthContext&, const Id&) = 0;
  virtual Task<Result<CommitResult<Job>>> transition_job(const CommandContext&, const Id&, Revision expected, std::string next_state) = 0;
  virtual Task<Result<CommitResult<DeliveryIntent>>> admit_delivery(const CommandContext&, const ReplyDraft&) = 0;
  virtual Task<Result<CommitResult<DeliveryIntent>>> mark_sending(const CommandContext&, const Id&, Revision expected, std::uint32_t index, const Id& attempt_id) = 0;
  virtual Task<Result<CommitResult<DeliveryIntent>>> record_receipt(const CommandContext&, const Id&, Revision expected, const MessageReceipt&) = 0;
  virtual Task<Result<DeliveryIntent>> get_delivery(const AuthContext&, const Id&) = 0;
  virtual Task<Result<std::vector<DeliveryIntent>>> pending_deliveries(const AuthContext&, std::uint32_t limit) = 0;
};
class IMemoryService {
 public:
  virtual ~IMemoryService() = default;
  virtual Task<Result<EvidenceBundle>> query(const AuthContext&, const MemoryQuery&, std::stop_token) = 0;
  virtual Task<Result<MemoryView>> get(const AuthContext&, const Id&) = 0;
  virtual Task<Result<LineageView>> lineage(const AuthContext&, const Id&) = 0;
  virtual Task<Result<CommitResult<MemoryRecord>>> propose(const CommandContext&, const MemoryCandidate&) = 0;
  virtual Task<Result<CommitResult<CorrectionResult>>> correct(const CommandContext&, const Id&, Revision expected, const MemoryCandidate&, std::string reason) = 0;
  virtual Task<Result<CommitResult<DeletionResult>>> erase(const CommandContext&, const Id&, Revision expected, std::string reason) = 0;
  virtual Task<Status> validate_evidence(const AuthContext&, const Scope&, const std::vector<EvidenceRef>&, std::string use) = 0;
};
class IStateRepository {
 public:
  virtual ~IStateRepository() = default;
  virtual Task<Result<StateRecord>> get(const AuthContext&, const StateKey&) = 0;
  virtual Task<Result<CommitResult<StateRecord>>> compare_exchange(const CommandContext&, const StateKey&, Revision expected, const Json& payload, const std::vector<EvidenceRef>&) = 0;
  virtual Task<Result<CommitResult<EvolutionTransitionResult>>> transition_evolution(const CommandContext&, const EvolutionTransition&) = 0;
};
class IProjectionRepository {
 public:
  virtual ~IProjectionRepository() = default;
  virtual Task<Result<ControlSnapshot>> snapshot(const AuthContext&) = 0;
  virtual Task<Result<ProjectionBatch>> events(const AuthContext&, std::optional<std::string> cursor, std::uint32_t limit) = 0;
  virtual Task<Result<RecordPage>> list(const AuthContext&, const ListQuery&) = 0;
  virtual Task<Result<EvidenceView>> resolve_evidence(const AuthContext&, const EvidenceRef&) = 0;
};
class IModelClient {
 public:
  virtual ~IModelClient() = default;
  virtual ModelCapabilities capabilities() const = 0;
  virtual Task<Result<ModelResponse>> generate(const ModelRequest&, const DeltaSink&, std::stop_token) = 0;
};
class IPlatformSender {
 public:
  virtual ~IPlatformSender() = default;
  virtual Task<Result<SendOutcome>> send(const SendRequest&, std::stop_token) = 0;
};
class IWorkerBroker {
 public:
  virtual ~IWorkerBroker() = default;
  virtual Task<Result<WorkerResult>> infer(const WorkerRequest&, std::stop_token) = 0;
  virtual std::vector<WorkerView> snapshot(const AuthContext&) const = 0;
};
class ICognition {
 public:
  virtual ~ICognition() = default;
  virtual Task<Result<CognitionResult>> decide(const DecisionContext&, std::stop_token) = 0;
  virtual Task<Result<JobResult>> execute(const Job&, const DecisionContext&, std::stop_token) = 0;
};
class IRuntime {
 public:
  virtual ~IRuntime() = default;
  virtual Task<Result<AppendEventResult>> ingest(const IngressEvent&) = 0;
  virtual Task<Result<Job>> submit(const AuthContext&, const CreateJobRequest&, const Id& request_id, const Id& idempotency_key) = 0;
  virtual Task<Result<Job>> cancel(const AuthContext&, const Id&, Revision expected, const Id& request_id, const Id& idempotency_key) = 0;
  virtual Task<Status> start(std::stop_token) = 0;
};
}
