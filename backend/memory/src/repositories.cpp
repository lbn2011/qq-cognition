#include "qq/memory/repositories.hpp"

namespace qq::memory {
namespace {

template <class T>
Task<Result<T>> not_implemented() {
  co_return Error{"NOT_IMPLEMENTED", "Mongo repository operation is not implemented", false, std::nullopt};
}

class RuntimeRepository final : public IRuntimeRepository {
 public:
  Task<Result<OwnerLease>> acquire_owner(Id, Instant) override { return not_implemented<OwnerLease>(); }
  Task<Result<OwnerLease>> renew_owner(const OwnerLease&, Instant) override { return not_implemented<OwnerLease>(); }
  Task<Result<AppendEventResult>> append_event(const CommandContext&, const IngressEvent&) override { return not_implemented<AppendEventResult>(); }
  Task<Result<SceneState>> get_scene(const AuthContext&, const Scope&) override { return not_implemented<SceneState>(); }
  Task<Result<std::vector<NormalizedEvent>>> pending_events(const AuthContext&, std::uint32_t) override { return not_implemented<std::vector<NormalizedEvent>>(); }
  Task<Result<CommitResult<SceneState>>> observe(const CommandContext&, const Scope&, Revision, Revision, const ParticipationDecision&, const AffectState&) override { return not_implemented<CommitResult<SceneState>>(); }
  Task<Result<CommitResult<SceneState>>> change_policy(const CommandContext&, const Scope&, Revision, const ScenePolicyPatch&) override { return not_implemented<CommitResult<SceneState>>(); }
  Task<Result<CommitResult<Job>>> create_job(const CommandContext&, const JobSpec&) override { return not_implemented<CommitResult<Job>>(); }
  Task<Result<Job>> get_job(const AuthContext&, const Id&) override { return not_implemented<Job>(); }
  Task<Result<CommitResult<Job>>> transition_job(const CommandContext&, const Id&, Revision, std::string) override { return not_implemented<CommitResult<Job>>(); }
  Task<Result<CommitResult<DeliveryIntent>>> admit_delivery(const CommandContext&, const ReplyDraft&) override { return not_implemented<CommitResult<DeliveryIntent>>(); }
  Task<Result<CommitResult<DeliveryIntent>>> mark_sending(const CommandContext&, const Id&, Revision, std::uint32_t, const Id&) override { return not_implemented<CommitResult<DeliveryIntent>>(); }
  Task<Result<CommitResult<DeliveryIntent>>> record_receipt(const CommandContext&, const Id&, Revision, const MessageReceipt&) override { return not_implemented<CommitResult<DeliveryIntent>>(); }
  Task<Result<DeliveryIntent>> get_delivery(const AuthContext&, const Id&) override { return not_implemented<DeliveryIntent>(); }
  Task<Result<std::vector<DeliveryIntent>>> pending_deliveries(const AuthContext&, std::uint32_t) override { return not_implemented<std::vector<DeliveryIntent>>(); }
};
}

std::shared_ptr<IRuntimeRepository> make_runtime_repository(MongoConfig) {
  return std::make_shared<RuntimeRepository>();
}
}
