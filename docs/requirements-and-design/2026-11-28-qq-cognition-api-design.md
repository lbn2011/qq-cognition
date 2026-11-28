# QQ Cognition — Executable API and Module Contracts

> Date: 2026-11-28. Status: **[Decided] implementation contract v1** for the approved original framework. This document freezes interfaces for parallel implementation; it is not a claim that the empty-product baseline already implements them.
>
> **[Decided, human approval recorded 2026-11-28]** Build with C++20, React/TypeScript, NapCat/OneBot 11, independent document/vector services, isolated worktrees, remote GitHub Actions and independently reviewed merges. MongoDB and Qdrant are the development implementations behind interfaces. Deployment, live QQ sends and autonomous source/weight/permission changes are outside this authorization.
>
> **[Pending]** Production sizing, load, provider/model selection, numerical SLOs, actual Windows/Iris Xe measurements, NapCat release/account/media deployment, retention/backup policy, production administrator visibility, indirect private-derived influence policy and project licensing. Conservative executable defaults below do not settle those production choices.

## 1. Evidence, gaps and completion boundary

The inspected baseline is `a86d41744a5231ebc97909292e702e32f6d712b4`: only project rules, README, ignore rules and the approved research design are tracked. There is no application, dependency manifest, workflow or pre-existing verification script. The native architecture worktree is `/data/qq code/.agents/worktrees/architecture-contracts`, branch `architecture-contracts`, based on that SHA. Reference clones were read at their absolute root paths because ignored references are absent from a new worktree.

Cortico's Core/Persona/Memory/World separation and non-action default inform boundaries, not implementation copying. Its serial dream chain does not establish exclusion against foreground writes. The approved design supplies event identity, scene epochs, provenance, uncertain delivery and research hypotheses. This contract adds original C++ interfaces, wire constraints and executable verification requirements.

| Gap | Baseline evidence | Required resolution |
|---|---|---|
| D1 | No shared types or stable API | Sections 3–7: versioned schemas, exact ports, authentication, DTOs and routes |
| D2 | No executable or delivery repository | Single writer/fencing, durable ingress, scene epochs, intent/receipt state machine |
| D3 | No document/vector clients | MongoDB transactional authority and outbox; Qdrant derived index; current hydration and restrictions |
| D4 | Research mechanisms unimplemented | Bounded model-driven decisions, scene affect, curiosity, specialists and candidate/holdout/rollback |
| D5 | No build, CI or test command | Section 9: real staged suites and exact-SHA remote verification, including first-workflow bootstrap |
| D6 | Architecture prose still says proposal | Dated approval correction while retaining hardware/research/production pending items |

Executable completion means a configured C++ process and authenticated React UI work against independent services and simulated protocol peers in hosted CI. Fixture acceptance is separate from human naturalness findings, actual Windows inference, production feasibility and a separately authorized QQ pilot. No AGI, consciousness, neural Titans or parameter-level Nested Learning claim follows from these policies.

## 2. Ownership and integration order

| Owner | Exclusive initial paths | Public target / boundary |
|---|---|---|
| Foundation / architect | Root `CMakeLists.txt`, `cmake/`, `backend/CMakeLists.txt`, `backend/common/`, `contracts/`, `tests/foundation/`, `scripts/`, `infra/`, `.github/`, frontend package/lock/tsconfig/index/Vite/Vitest configuration, root contributor files | `qq_common`; shared values, schemas, pins, CI and authenticated-control contract fixtures; no module behavior |
| Runtime + adapters | `backend/core/`, `backend/adapters/`, `tests/runtime/`, `tests/adapters/`, module-local CMake | `qq_core`, `qq_adapters`; actor/scheduler/delivery, OneBot/cloud/worker I/O |
| Memory | `backend/memory/`, `tests/memory/`, module-local CMake | `qq_memory`; memory logic and real durable repositories for every authoritative subsystem |
| Cognition | `backend/cognition/`, `tests/cognition/`, `experiments/`, module-local CMake | `qq_cognition`; semantic proposals and research evaluations, no direct persistence or QQ sends |
| Frontend | `frontend/src/`, `frontend/tests/`, `frontend/public/`, `frontend/README.md` | React control plane; imports shared TypeScript wire types, never owns authority |
| Integrator | `backend/app/`, `tests/integration/`; coordinated composition/configuration changes during assembly | `qq-server`; HTTP/session/SSE server, startup ownership, real wiring and safe fixture mode |
| Independent verifier / reviewer | Read exact candidate; adversarial verification tests only as assigned | No self-review or main merge by feature authors |

Architecture owns this API document and the six `2026-11-28-*-plan.md` plans. Later module-owned design/implementation filenames remain free. Shared header/schema/build changes after foundation require architect/captain coordination; do not privately invent a second API. Preserve module commits with ordinary staging merges; only the integrator merges reviewed candidates to `main`.

Order: architecture → foundation RED/GREEN → independent foundation verification → independent review/repair → verified foundation merge → runtime, memory, cognition and UI in parallel from that published SHA → executable assembly → independent adversarial verification → full independent review/repair → verified final merge. A module may use injected fakes while independent, but assembly must replace authoritative fakes with the real repositories.

Root CMake discovers an optional module only when its module-local `CMakeLists.txt` exists. Enabling a specifically requested absent module/suite fails with `NOT_IMPLEMENTED`; an omitted optional target is reported absent, never tested. `all` requires all production modules and all suites and therefore is expected to fail at the foundation-only stage.

## 3. Wire and value rules

### 3.1 Normative artifacts

Foundation creates `contracts/v1/schema.json` (JSON Schema draft 2020-12, `$id` `urn:qq-cognition:v1`), `contracts/v1/openapi.yaml` (OpenAPI 3.1.0), `contracts/v1/types.ts`, and `contracts/fixtures/v1/`. Every DTO named in this document is a `$defs` entry; OpenAPI request/response bodies reference those definitions. The JSON Schema is the wire authority. C++ values and TypeScript declarations must match its required/optional fields and enum literals; contract fixtures cover all variants, not only the happy path. Contract version changes require a new namespace for breaking changes.

`backend/common/include/qq/{result,types,model,ports,wire}.hpp` contains the shared C++ declarations. Domain fields use the snake_case spellings below. C++ enum names may be PascalCase internally; serializers must use the exact lower-case wire literals. Unknown object members are rejected unless a definition explicitly names a `payload` schema. JSON text is UTF-8; duplicate JSON keys, non-finite numbers and malformed encodings are rejected.

```json
{
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "urn:qq-cognition:v1",
  "$defs": {
    "Revision": {"type":"string","pattern":"^(0|[1-9][0-9]{0,19})$"},
    "Id": {"type":"string","minLength":1,"maxLength":192,"pattern":"^[A-Za-z0-9:_./-]+$"},
    "Instant": {"type":"string","format":"date-time","pattern":"Z$"},
    "Scope": {
      "type":"object","additionalProperties":false,
      "required":["account_id","scene_id"],
      "properties":{"account_id":{"$ref":"#/$defs/Id"},"scene_id":{"$ref":"#/$defs/Id"}}
    },
    "EvidenceRef": {
      "type":"object","additionalProperties":false,"required":["kind","id","revision"],
      "properties":{"kind":{"enum":["event","memory","operator_event"]},"id":{"$ref":"#/$defs/Id"},"revision":{"$ref":"#/$defs/Revision"}}
    },
    "ApiError": {
      "type":"object","additionalProperties":false,"required":["request_id","error"],
      "properties":{"request_id":{"$ref":"#/$defs/Id"},"error":{"type":"object","additionalProperties":false,"required":["code","message","retryable"],"properties":{"code":{"type":"string"},"message":{"type":"string","maxLength":512},"retryable":{"type":"boolean"},"current_revision":{"$ref":"#/$defs/Revision"}}}}
    }
  }
}
```

This excerpt is a required seed, not a substitute for the remaining definitions below. Revision/epoch/sequence/counter values are unsigned 64-bit integers in C++ but **canonical decimal strings on the wire**, including values above JavaScript's safe integer limit; reject values above `18446744073709551615`, leading zeros and overflow. Instants are UTC RFC3339 with millisecond precision on output; accept valid UTC input then normalize. Durations, finite scores and bounded small counts remain JSON numbers. Optional fields are omitted rather than `null`. IDs are opaque to clients; do not infer authorization from their syntax. Opaque cursors use their own string definition, not `Id`. For MongoDB, these counters are persisted as exact BSON `Decimal128` integers (integer range only), which exactly represents all 20-digit uint64 values. Mongo comparisons/increments use Decimal128; convert with checked range/integrality validation at every boundary and reject overflow before a write. Never coerce through IEEE-754 doubles or signed BSON int64. Qdrant accepts only UUID/uint64 point keys: map a memory ID to UUIDv5(DNS namespace, UTF-8 `qq-cognition:v1:memory:` + exact memory ID); retain original ID in payload and treat a mapping collision/mismatched payload ID as an integrity failure, never overwrite.

### 3.2 Shared values and field provenance

The following declarations are required in namespace `qq`; all structs have value semantics. `Json` means `nlohmann::json` and is allowed only for explicitly schema-validated provider/tool/state payloads, not an untyped substitute for these entities.

```cpp
using Id = std::string;
using Revision = std::uint64_t;
using Instant = std::chrono::sys_time<std::chrono::milliseconds>;
using Tick = std::chrono::steady_clock::time_point;
using Json = nlohmann::json;
template<class T> using Task = boost::asio::awaitable<T>;
struct Error { std::string code; std::string message; bool retryable;
               std::optional<Revision> current_revision; };
template<class T> using Result = std::variant<T, Error>;
using Status = Result<std::monostate>;
template<class T> struct CommitResult { T value; bool replayed; };
struct Scope { Id account_id; Id scene_id; };
struct EvidenceRef { std::string kind; Id id; Revision revision; };
struct Restriction { std::vector<Id> allowed_audiences;
                     std::vector<std::string> allowed_uses; };
struct AuthContext { Id principal_id; std::string role;
                     std::vector<Id> allowed_scenes; Revision policy_revision; };
struct OwnerLease { Id instance_id; Revision fence; Instant expires_at; };
struct CommandContext { OwnerLease owner; AuthContext auth; Id request_id;
                        Id idempotency_key; std::string fingerprint; Instant deadline_at; };
```

`EvidenceRef.kind` is `event|memory|operator_event`; `Restriction.allowed_uses` is a nonempty subset of `recall|generation|relationship|consolidation|evaluation`. Both audiences and uses are set-valued, serialized sorted/unique; an empty audience set grants nothing. No implicit wildcard is permitted. `AuthContext` is server-created from credentials, never trusted from request JSON. `CommandContext.fingerprint` is SHA-256 of method, normalized route, principal, expected revision and canonical body. Owner fences and permission revisions are current document-store values.

| Type / required fields | Exact field types, bounds and origin |
|---|---|
| `Segment` | `type: text|mention|image|reply|unsupported`; `text: string` (≤2000 Unicode scalar values); optional `target_id: Id`, `media_ref: Id`. Text is plain data; adapter-issued media references are not arbitrary fetch URLs. Reply/mention require `target_id`; image requires `media_ref`; text requires nonempty text. |
| `IngressEvent` | Adapter-to-store input: `event_id: Id`, `event_kind: message|message_recalled|unsupported`, `platform: onebot11|operator|fixture`, `account_id: Id`, `transport_id: Id`, `identity_strength: strong|weak`, `scope: Scope`, `scene_kind: private|group`, `author_id: Id`, `occurred_at: Instant`, `received_at: Instant`, `segments: vector<Segment>` ≤32, `payload_sha256: string` (64 lowercase hex); optional `reply_to: Id`, `retracts: Id`. Adapter derives stable event ID and immutable payload hash; store validates both and assigns revision/sequence. No store-owned fields are writable by adapter. |
| `NormalizedEvent` | Stored/read DTO exactly `IngressEvent + {revision: Revision, sequence: Revision}`. Store assigns these fields and scene epoch on first insertion. |
| `Person` | `person_id: Id`, `revision: Revision`, `platform_identities: vector<{platform,account_id,user_id}>`. Only verified namespaced platform identifiers establish identity; matching nicknames never merge people. Public views expose only authorized identifiers. |
| `Budget` | `max_model_calls: uint32` 0–16, `max_input_tokens: uint32` 0–65536, `max_output_tokens: uint32` 0–16384, `max_tool_attempts: uint32` 0–8, `max_children: uint32` 0–4, `max_depth: uint32` 0–2, `max_wall_ms: uint32` 1–120000. Parent reservations include all descendants. |
| `ScenePolicy` | `revision: Revision`, `proactive_paused: bool`, `min_speak_interval_ms: uint32` 0–3600000, `foreground: Budget`, `deep: Budget`, `background: Budget`. Only authorized commands change policy. |
| `AffectState` | `valence: double` −1..1, `arousal: double` 0..1, `confidence: double` 0..1, `updated_at: Instant`, `half_life_ms: uint32` 60000–86400000, `evidence_refs: vector<EvidenceRef>` ≤16. Computational scene control, not psychological measurement. |
| `ParticipationDecision` | `action: observe|investigate|speak`, `reason_codes: vector<string>` from `direct_address|commitment|topic_interest|cooldown|no_relevance|paused|budget|uncertain|unsafe_source`, `summary: string` ≤240 characters, `evidence_refs: vector<EvidenceRef>` ≤16. Semantic model proposal validated by hard policy. |
| `SpeechRecord` | `intent_id: Id`, `message_index: uint32` 0–2, `outcome: accepted|unknown`, `recorded_at: Instant`, optional `message: OutboundMessage`, `content_state: visible|redacted`. Store-derived scope-local actual/uncertain speech, never rejected/cancelled proposals. Redacted records omit content but preserve cooldown truth. |
| `SpeechActivity` | `recent: vector<SpeechRecord>` ≤16; optional `last_accepted_at: Instant`, `last_unknown_at: Instant`, `cooldown_until: Instant`. Receipt transactions and recovery own these values. |
| `SceneState` | `scope: Scope`, `scene_kind: private|group`, `revision: Revision`, `epoch: Revision`, `watermark: Revision`, `policy: ScenePolicy`, `affect: AffectState`, `activity: SpeechActivity`, optional `last_decision: ParticipationDecision`, `queued_jobs: uint32`. Store/actor authority; watermark is last observed scene sequence. |
| `IdentitySnapshot` | `revision: Revision`, `core_rules: vector<string>` ≤32, `interests: vector<string>` ≤16, `expression_preferences: vector<string>` ≤16, `commitment_refs: vector<EvidenceRef>` ≤32, `relationship_refs: vector<EvidenceRef>` ≤64, `updated_at: Instant`. Global text is explicitly configured/public-safe; restricted relationship/commitment records are hydrated for each scene, never flattened into a global prompt. |
| `MemoryCandidate` | `scope: Scope`, `kind: MemoryKind`, `tier: AttentionTier`, `claim: string` 1–8192 characters, `attribution: vector<Id>` ≤16, `confidence: double` 0..1, `inferred: bool`, `source_refs: vector<EvidenceRef>` 1–32, `requested_restriction: Restriction`, `occurred_at: Instant`, `observed_at: Instant`, `valid_from: Instant`, optional `valid_to: Instant`. Extraction/operator proposal; requested policy may narrow, never widen source rights. |
| `MemoryTombstone` | `memory_id: Id`, `revision: Revision`, `scope: Scope`, `status: deleted`, `deleted_at: Instant`; no claim, attribution, source IDs or excerpts. `MemoryView = MemoryRecord|MemoryTombstone`. Deleted wire views use only the tombstone variant. |
| `MemoryRecord` | All candidate fields plus `memory_id: Id`, `revision: Revision`, `status: MemoryStatus`, `restriction: Restriction`, `root_source_ids: vector<Id>` (derived sorted/unique), `revision_at: Instant`; optional `supersedes: Id`, `deleted_at: Instant`. The store computes rights and lineage; deleted wire views use `MemoryTombstone`, never an incomplete `MemoryRecord`. |
| `MemoryQuery` | `scope: Scope`, `text: string` ≤4096 characters, `use: MemoryUse`, `limit: uint32` 1–32, `echo_depth: uint32` 0–2, `echo_items: uint32` 0–16; optional `at: Instant`, `embedding_namespace: string`. Scope/use come from an authorized operation, not a promise in the prompt. |
| `EvidenceItem` | `memory: MemoryRecord`, `excerpt: string` ≤2048 characters, `score: double` finite, `root_source_ids: vector<Id>`, `association: direct|evidence_backed|hypothesis`. Source excerpts are current and authorized. |
| `EvidenceBundle` | `items: vector<EvidenceItem>` ≤32, `degraded: vector<string>` from `vector_unavailable|embedding_unavailable|rerank_unavailable|recent_only`, `checked_at: Instant`. No unauthorized candidates or hidden private-derived style fields. |
| `CuriosityGap` | `question: string` 1–1024 characters, `permitted_observation: evidence_search|evidence_inspect`, `stop_condition: answered|contradicted|observations_exhausted`, `max_observations: uint32` 1–4. No arbitrary executable or network target. |
| `JobSpec` | `kind: foreground|deep|recall|research|consolidate|curiosity|critique|evaluate`, `scope: Scope`, `scene_epoch: Revision`, `identity_revision: Revision`, `policy_revision: Revision`, `budget: Budget`, `deadline_at: Instant`, `question: string` ≤4096 characters, `evidence_refs: vector<EvidenceRef>` ≤32, `artifact_refs: vector<ArtifactRef>` ≤16; optional `parent_id: Id`, `curiosity_gap: CuriosityGap` (required exactly when kind is curiosity). Runtime supplies revisions and remaining budget. |
| `Job` | `job_id: Id`, `revision: Revision`, `spec: JobSpec`, `state: queued|running|completed|cancelled|superseded|expired|failed`, `cancellation_requested: bool`, `created_at: Instant`, `updated_at: Instant`; optional `result_summary: string` ≤1024 characters, `error: Error`. Never contains private chain-of-thought. |
| `OutboundMessage` | `segments: vector<Segment>` 1–32, ordered; total text ≤2000 Unicode scalar values. One item is one OneBot send call and one platform receipt, preserving reply/mention/text adjacency. |
| `ReplyDraft` | `draft_id: Id`, `revision: Revision`, `scope: Scope`, `scene_epoch: Revision`, `observed_watermark: Revision`, `identity_revision: Revision`, `policy_revision: Revision`, `evidence_refs: vector<EvidenceRef>` ≤32, `messages: vector<OutboundMessage>` 1–3, `expires_at: Instant`, `summary: string` ≤240 characters; optional `reply_to: Id`. All proposed externally visible content is explicit. |
| `MessageReceipt` | `message_index: uint32` 0–2, `attempt_id: Id`, `state: pending|sending|accepted|rejected|unknown|cancelled`, `at: Instant`; optional `transport_message_id: Id`, `error: Error`. Only a correlated successful platform response with message ID yields accepted. |
| `DeliveryIntent` | `intent_id: Id`, `revision: Revision`, `draft: ReplyDraft`, `state: admitted|sending|delivered|partial|failed|unknown|cancelled`, `message_receipts: vector<MessageReceipt>`, `created_at: Instant`, `updated_at: Instant`. Durable before any send; receipt progress is authoritative. |
| `StateRecord` | `kind: identity|evolution|active_artifact|budgets|experiment`, `id: Id`, `revision: Revision`, `payload: Json` validated against the corresponding DTO, `evidence_refs: vector<EvidenceRef>`, `updated_at: Instant`; optional `scope: Scope`. No arbitrary collection/key or executable payload. |

`MemoryKind = raw_event|episode|attributed_fact|relationship_belief|procedure|commitment|reflection|unresolved_question`; `AttentionTier = resident|active|archive`; `MemoryStatus = candidate|supported|disputed|superseded|expired|deleted`; `MemoryUse` is the allowed-use enumeration. These are independent fields. Promotion from candidate requires validated evidence/authorized review, never repeated self-citation. New records begin revision `1`; expected revision `0` means create-only. The absence of a field never grants permission.

## 4. C++ ports and subsystem APIs

All I/O methods are asynchronous `Task<Result<T>>`; no database transaction spans a model/tool/network wait. Read methods take current server `AuthContext`; mutation methods take `CommandContext` and atomically journal their idempotency result with the state change. Internal operations use service principals restricted to the scene and deterministic operation keys. Interfaces have virtual destructors. `std::stop_token` is checked before admission and after every await; cancellation of an irreversible effect is reported honestly.

Required exact signatures in `ports.hpp` (support DTOs immediately below):

```cpp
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
```

| Support DTO | Required fields / meaning |
|---|---|
| `AppendEventResult` | `disposition: inserted|duplicate|conflict`, `event: NormalizedEvent`, `scene: SceneState`. Duplicate returns the original assigned identity/sequence and does not increment epoch. Conflict is quarantined, never overwritten. |
| `ScenePolicyPatch` | Any nonempty subset of `proactive_paused`, `min_speak_interval_ms`, `foreground`, `deep`, `background`; same types as `ScenePolicy`; revision is supplied by `If-Match`. |
| `StateKey` | `kind` and `id` as in `StateRecord`, optional `scope`; fixed allowed kinds only. |
| `LineageView` | `root: MemoryView`, `nodes: vector<MemoryView>` ≤128, `edges: vector<{from:Id,to:Id,relation:source|supersedes|supports|contradicts|hypothesis}>` ≤256, `truncated: bool`. Unauthorized nodes/edges/excerpts are omitted; never expose hidden parent identifiers. |
| `CorrectionResult` | `previous: MemoryRecord` with superseded status; `replacement: MemoryRecord` with new ID, revision 1, `supersedes=previous.memory_id`. Both changes and index work commit together. |
| `DeletionResult` | `memory_id: Id`, `revision: Revision`, `descendants_tombstoned: uint32`, `purge_state: pending|complete`, `backup_policy: pending`. `complete` covers current authoritative/index/cache stores, not backup expiry. |
| `DecisionContext` | `job: Job`, `scene: SceneState`, `events: vector<NormalizedEvent>` ≤32, `identity: IdentitySnapshot`, `evidence: EvidenceBundle`, `active_artifacts: vector<ActiveArtifact>` ≤16. Immutable scene-authorized snapshot; expression history and cooldown inputs come from durable `scene.activity`. |
| `CognitionResult` | `decision: ParticipationDecision`, optional `draft: ReplyDraft`, `memory_proposals: vector<MemoryCandidate>` ≤8, `followups: vector<JobSpec>` ≤4, `affect: AffectState`. A specialist never persists or sends. |
| `JobResult` | `summary: string` ≤1024, `evidence_refs: vector<EvidenceRef>` ≤32, `memory_proposals: vector<MemoryCandidate>` ≤8, `followups: vector<JobSpec>` ≤4, optional `evolution_candidate: EvolutionCandidate`. |
| `SendRequest` | `intent_id: Id`, `attempt_id: Id`, `scope: Scope`, `message_index: uint32`, `message: OutboundMessage`, `deadline_at: Instant`; optional `reply_to: Id`. Attempt ID is the OneBot echo and is persisted before network I/O. |
| `SendOutcome` | `state: accepted|rejected|unknown`, optional `transport_message_id: Id`, optional `error: Error`. A disconnected/timeout call after bytes may have been written is unknown. |

`IngressEvent` is the exact adapter input row in §3.2; `NormalizedEvent = IngressEvent + {revision,sequence}` is store-assigned persisted/read data. Adapter computes `event_id` from the canonical identity tuple and `payload_sha256` from the immutable field set; the store validates both and assigns revision/sequence/epoch only on first insertion. `OperatorEvent = {event_id:Id,revision:Revision,scope:Scope,actor_id:Id,recorded_at:Instant,action:string,summary:string,restriction:Restriction}` is a sanitized authority audit event. `EvidenceView = {ref:EvidenceRef,state:current|superseded|deleted,optional event:NormalizedEvent,optional memory:MemoryView,optional operator_event:OperatorEvent}` includes exactly the matching kind payload. A deleted event/operator event instead has no content payload and state deleted. Unauthorized IDs return 404; obsolete requested revision returns current authorized view with state superseded, never historical deleted text.

The memory owner implements all durable repository ports; runtime owns actors and scheduler, cognition supplies proposals, and app owns HTTP authorization/session projection. Repository methods must not be simulated with process-only maps in configured service mode. Tests may inject separate fake implementations. Transport factories and subsystem concrete classes stay module-local; module public headers expose constructors/factories taking the above ports and `boost::asio::any_io_executor`, without forcing consumers to include MongoDB driver internals.

## 5. Authority, execution and delivery

### 5.1 Ingress and one writer

Canonical OneBot account ID is `onebot11:<self_id>`; globally unique scene ID is `onebot11:<self_id>:group:<group_id>` or `onebot11:<self_id>:private:<peer_user_id>`. Exact canonical IDs are used in routes, unique keys and allowed_scenes; validators enforce the account prefix matches Scope.account_id. Fixture/operator scenes likewise include explicit account namespace. Raw group/private IDs alone are never authorization keys.

The adapter computes a stable SHA-256 event key from a length-prefixed tuple `(platform, account_id, scene_id, event_kind, transport_id)`. It does not hash conversational text as identity. QQ user/group identifiers become canonical decimal strings. OneBot message IDs are signed int32, including negative values such as `-7`, never unsigned Revision. Immutable payload hash covers platform/account/scope/scene kind/event kind/transport ID/identity strength/author/occurrence time/normalized segments/reply/retraction targets; it excludes received time, assigned revision/sequence and the hash itself. Fresh received_at on replay cannot create a conflict. `person:qq:<account_id>:<user_id>` is the initial person namespace; cross-account merging requires verified configuration, not nickname inference.

A store unique index on `event_id` and immutable normalized payload hash makes replay idempotent. In one transaction, first ingress appends the event, allocates scene sequence, increments scene epoch and writes projection work. Repeated identical IDs reuse the original sequence/epoch. An ID with different immutable payload is a conflict audit record. Recall notices have their own event kind and `retracts`; they invalidate replies/evidence without rewriting event identity. Heartbeats do not advance cognitive epochs.

Events without stable transport identity are explicitly weak, namespaced by connection/frame sequence. They may be observed but cannot trigger autonomous sends or learning; reconnect deduplication is not falsely promised for them. Unsupported media/events remain typed and visible as unsupported data; they do not cause implicit HTTP fetching or tool execution.

One process holds a document-store owner lease (default 30 s, renew every 10 s), with a monotonically increasing fence. Each authoritative mutation checks its fence in the transaction. Losing renewal stops new admission and sends; restart/second-process tests verify the stale owner cannot mutate. This is a single-authority research process, not a high-availability deployment claim. Scene actors serialize their own state and hold no global identity lock during model waits.

### 5.2 Budgets, deadlines and cancellation

Development defaults are configuration limits, not SLO claims: global model concurrency 2, reserved foreground capacity 1; foreground queue 64, background queue 32, per-scene queue 16; active threads 8, pending curiosity gaps 2. Foreground budget is 2 calls / 8192 input / 1024 output tokens / 1 child / depth 1 / 20000 ms. Deep budget is 4 / 16384 / 4096 / 2 / 2 / 60000. Background is 2 / 8192 / 1024 / 1 / 1 / 30000. Default max_tool_attempts is 2 foreground, 4 deep, 2 background. A normal semantic decision and draft can share one structured model response; specialists are selective.

Runtime owns admission, global provider reservations, child budget debits and cancellation propagation. Cognition must receive a budgeted `IModelClient`, never a raw unbounded adapter. Every child consumes the parent's remaining aggregate budget. Foreground takes the reserved slot even when background is queued; background ages in FIFO priority bands and gets the nonreserved slot when eligible. Timer/event wakeups schedule due work; an empty queue waits, and curiosity with no useful gap schedules nothing. A full queue returns `QUEUE_FULL`; durable ingress remains stored and observation records a budget/silence outcome rather than losing events.

Persist absolute UTC deadlines. At active admission derive remaining time once and enforce it using a steady clock; UTC clock movement cannot extend an active job. On restart/reconnect compare persisted UTC expiry again. After every awaited result validate cancellation, deadline, scene epoch, identity/policy revisions and evidence versions. Stale output may be audited by summary but cannot commit or send. Job terminal states are immutable; cancelling a terminal job returns `INVALID_STATE` with current revision.

### 5.3 Delivery gate and crash rules

Before admission atomically validate scope/auth, current scene epoch, observed watermark, identity revision, scene policy revision, unexpired draft, live reply target, current authorized evidence/tombstones and remaining send budget. No model call occurs inside this transaction. On success store the intent and pending message receipts before invoking the platform adapter. The authority's transaction, not an in-memory check followed by an unrelated write, establishes admission.

Persist `sending` plus `attempt_id` for each outbound message before network I/O. Send messages serially; each OutboundMessage.segments array is passed intact to one send_*_msg call. `[reply,mention,text]` is one send, not three. Commit each correlated successful response before the next message. `accepted` requires OneBot `status=ok`, `retcode=0` and a message ID. `status=async`, malformed success, missing message ID, disconnect/timeout after possible write or a crash while `sending` produce `unknown`, unless the adapter can positively prove no bytes/effect. No blind retry of unknown intents/messages, including after restart or reconnect.

Complete aggregate precedence: any unknown → unknown; otherwise any pending/sending → admitted/sending; otherwise all accepted → delivered; otherwise any accepted with terminal remainder → partial; otherwise any rejected with no accepted → failed (including rejected+cancelled); otherwise all cancelled → cancelled. Empty receipt lists are invalid. `delivered` means recorded platform acceptance, not proof that a human saw it. Keep message receipts so context reflects only accepted/uncertain messages. The receipt transaction upserts one scene SpeechRecord keyed by intent/message index for accepted or unknown, increments scene revision and projects activity. Set cooldown through recorded_at plus current min_speak_interval_ms; deletion redacts message content from activity while retaining accepted/unknown timing, never reconstructing the deleted text; rejected/cancelled drafts do not count. Recovery marks sending-without-receipt unknown and restores bounded activity/cooldown before new admission. Unknown expression remains explicitly uncertain. Receipt persistence is exempt from generic post-await stale/cancel discard: a correlated acknowledgement is recorded even after epoch change/job cancellation; only subsequent unstarted messages are suppressed. Owner loss stops new effects, but a current fenced recovery owner must still journal the late receipt or preserve unknown, never invent failure.

Cancellation before admission prevents all sends. After admission it prevents unstarted remaining messages and attempts local in-flight cancellation; it cannot retract accepted content. A persisted admitted-but-never-started message may be cancelled/revalidated on recovery; a sending message without a receipt becomes unknown. Idempotency of intent IDs and echo correlation does not imply exactly-once QQ effects. Operator reconciliation is inspection-only in v1; no dangerous “retry unknown” endpoint exists.

## 6. Memory, cognition and model/worker contracts

### 6.1 Store and provenance

Development service versions are MongoDB 8.2.4 and Qdrant 1.20.2. MongoDB is run as a test replica set before transactional tests; standalone mode is not accepted for the transactional protocol. A Mongo-compatible replacement must first pass the same transaction/unique-index/restart/fencing suite. Do not silently disable transactions. Local deployment/resource fit is unmeasured.

Collections: `events`, `scenes`, `jobs`, `deliveries`, `state_records`, `memories`, `memory_links`, `command_results`, `owner_lease`, `projection_events`, `index_outbox`, `audit_events`. Required unique keys are event ID; canonical scene ID; job ID; intent ID; `(kind,id,scope)`; memory ID; `(from,to,relation)`; `(principal_id,idempotency_key)`; singleton lease; projection ID; and outbox operation ID respectively. Every mutable entity has a revision CAS. Command results, state mutations, projections and index tasks share one transaction. A lease check performs a conditional write/increment of `commit_sequence` on the fenced singleton lease record in every authoritative transaction, so concurrent lease/state changes cannot pass merely through snapshot reads. Transactions revalidate evidence/root versions after any write-conflict retry; they do not reuse a stale pre-transaction authorization result.

Mongo C++ driver calls are synchronous and never run on an Asio event loop. All blocking repository work goes through one bounded DB executor (default 4 workers, queue cap 256); saturation returns `DB_QUEUE_FULL` without unbounded enqueue. Driver server-selection/connect/socket timeouts are clamped to CommandContext.deadline_at for mutations; read ports use a fixed 5000 ms operation deadline measured before enqueue, including queue wait. An expired queued operation is never started. Retry transient transaction conflicts at most 3 total attempts, only within that same deadline; do not retry uncertain external side effects or spin on contention. These are development bounds, not throughput claims.

Vector points contain only `memory_id`, `revision`, embedding namespace and coarse filter fields, not authoritative excerpts. A committed memory change writes outbox work in the same MongoDB transaction. Index workers use stable operation IDs, apply upserts/deletes idempotently, and mark progress only after Qdrant success. Index work is serialized per memory ID under one current fenced index owner. Use Qdrant wait=true and require result.status=completed, not acknowledged/WAL-only or wait_timeout, before progress/purge completion. Do not rely on update_filter to block insertions. After uncertain I/O, await/reconcile the pending operation before newer work; after restart/reconnect, drain or await a known terminal operation then compare current Mongo revision/tombstone and repair Qdrant before acknowledging. A preflight revision read alone cannot close a deletion race. Query hydration blocks disclosure while reconciliation lags; purge cannot report complete with unresolved old writes. Failure after either store write and full rebuild/restart must be tested.

For every candidate: hydrate the current MongoDB record, require the requested use/audience, validate source restrictions and root tombstones, apply validity time and supersession, then build excerpts. Do not trust vector payload permissions, cached model context or an old scope filter. Source restrictions intersect across the entire lineage; requested restrictions can only narrow that intersection. Private-derived relationships, summaries, style preferences and affect remain scene-local until a future explicit indirect-use policy permits otherwise. Global identity snapshots contain no restricted-derived behavioral changes.

Correction creates a new candidate and supersedes the previous claim transactionally; contradiction may instead mark records disputed without asserting an unsupported winner. Deletion immediately commits a root tombstone plus a durable closure-purge task. Any descendant whose roots include that tombstone is logically deleted and fails hydration/admission immediately, even before enumeration finishes. Bounded purge batches of at most 128 descendants write their tombstones, invalidate cached contexts/jobs/drafts and enqueue index deletes; repeat from a persisted cursor until closure is exhausted. `descendants_tombstoned` reports the actually committed count, not a guessed final total. Hydration blocks disclosure while cleanup/vector deletion lags. Command-result bodies, retained projection payloads, speech/activity excerpts and cached DTOs referencing deleted roots are redacted/withheld immediately at read/replay and included in bounded purge; source IDs in hidden lineage never leak. Minimal identity/fingerprint tombstones exclude deleted text. Backup expiry and final content-retention limits remain production pending; UI must not claim backups were purged.

Lexical/recent retrieval remains usable when embedding/worker/vector service is unavailable. Merge lexical/vector ranks using deterministic reciprocal-rank fusion `1/(60+rank)` per list, tie-break by memory ID; no quality superiority is asserted. Echoes traverse at most depth 2 and 16 additional items, multiply activation by 0.5 per hop, hydrate/authorize every hop and deduplicate underlying root sources. Reflections from the same root do not increase confidence or evidence count. Novel links remain `hypothesis`, cannot auto-promote factual support and cannot launder a private root.

### 6.2 Semantic behavior and evolution

Foreground and deep jobs both call ICognition.decide and may produce a ReplyDraft; recall/research/consolidate/curiosity/critique/evaluate call execute and return proposals only. Completed child evidence is merged into a freshly authorized DecisionContext for parent decide; no child response is sent directly.

`ICognition.decide` requests structured participation plus optional draft from the actual configurable model adapter. Inputs include direct address, ongoing commitments, interests, conversational opportunity, prior expression history and interruption/cooldown/budget state. Output validation enforces `observe|investigate|speak`; silence is a successful decision. Unsupported claims require abstention or explicit uncertainty. No stock answer table, random paraphrase loop, blanket phrase blacklist or mandatory committee substitutes for context-sensitive generation.

Scene affect uses bounded appraisal signals and time decay; default half-life 600000 ms is an experimental control parameter. Private scene evidence cannot alter another scene's prompt, mood or relationship behavior. Stable rules are configured and immutable through automation. Scoped interests/preferences/commitments can be proposed with evidence, revision checked and stored through the owner. A curiosity job must include an information gap, permitted observation and stopping condition; reaching any budget, deadline, resolution or invalidated relevance stops it.

Specialists are recall, research, consolidation and optional critique. They return `JobResult`; runtime owns follow-up admission. V1 logical read-only operations evidence.search and evidence.inspect map bijectively to provider-safe names `evidence_search` and `evidence_inspect`. `EvidenceSearchArgs={text:string,limit:uint32,echo_depth:uint32,echo_items:uint32}` uses MemoryQuery bounds; `EvidenceInspectArgs={memory_id:Id}`. No scope/use/auth fields are accepted: the trusted job injects current scope, use=recall, and AuthContext. Results are EvidenceBundle or MemoryView, at most 32 KiB each; authorize/hydrate at invocation and result use. Every attempted tool invocation, including rejected/failed/retried calls, debits aggregate max_tool_attempts before execution; zero remaining rejects it. Chat text cannot choose arbitrary filesystem paths, shell commands, network URLs or tool permissions. External web-research tools require a separately configured capability; absence is reported unavailable, not fabricated research.

`ArtifactKey={artifact_id:Id,artifact_kind:retrieval_policy|scoped_preference|procedure|scheduling,optional scope:Scope}`; scoped_preference/procedure require scope, and candidate scope/kind must equal target scope/kind. `ArtifactRef={key:ArtifactKey,revision:Revision}`. `ActiveArtifact={key:ArtifactKey,revision:Revision,payload:Json,optional candidate_id:Id,updated_at:Instant}` uses the exact artifact-kind payload schema.

`EvolutionCandidate` fields: `candidate_id: Id`, `revision: Revision`, optional `scope: Scope`, `target: ArtifactKey`, `artifact_kind: retrieval_policy|scoped_preference|procedure|scheduling`, `state: proposed|evaluating|eligible|limited|promoted|rejected|rolled_back`, `base_revision: Revision`, `payload: Json` validated for the artifact kind, `evidence_refs: vector<EvidenceRef>` 1–32, `holdout_id: Id`, optional `evaluation: EvaluationResult`, optional `activation: ActivationRecord`, `summary: string` ≤1024. No code, weights, permissions or core-rule patch type exists. The exact artifact payload variants are:

- `retrieval_policy`: `{lexical_weight:number,vector_weight:number,rrf_k:uint32,echo_depth:uint32,echo_items:uint32}`; weights 0–1 with at least one positive, `rrf_k` 1–1000 (default 60), echo bounds remain 0–2 and 0–16.
- `scoped_preference`: `{scope:Scope,preference:string,optional valid_to:Instant}`; preference 1–1024 characters, and scope must match authorized evidence. No global promotion of restricted material.
- `procedure`: `{scope:Scope,trigger:string,steps:vector<string>,contraindications:vector<string>}`; trigger 1–512 characters, 1–8 steps of at most 1024 characters, at most 8 contraindications. Text is advisory context, never executed as code or tool permissions.
- `scheduling`: `{background_delay_ms:uint32,curiosity_budget:Budget,critique_enabled:bool}`; delay 1000–3600000 ms, budget cannot exceed current configured ceilings, and foreground reserve/authorization rules cannot be edited by this artifact.

`EvolutionTransition={candidate_id:Id,expected_candidate_revision:Revision,target:ArtifactKey,expected_active_revision:Revision,action:evaluate|record_evaluation|activate|promote|rollback|expire|reject,optional evaluation:EvaluationResult,optional holdout_id:Id,optional reason:string}`; only the trusted evaluator supplies evaluation. `EvolutionTransitionResult={candidate:EvolutionCandidate,optional active_artifact:ActiveArtifact,invalidated_jobs:uint32}`. IStateRepository.transition_evolution atomically fences/CAS-checks candidate and target artifact, checks allowed state/evaluation, writes candidate+active pointer+audit/projection and invalidates jobs carrying incompatible ArtifactRefs. For nonactivating transitions active_artifact is the current view when present (otherwise omitted); invalidated_jobs is zero. Generic compare_exchange cannot activate/rollback artifacts. Rollback/expiry require the current active candidate ID and revision equal this candidate activation; a newer activation yields REVISION_CONFLICT and is never overwritten.

`ActivationRecord={previous_artifact_revision:Revision,limited_artifact_revision:Revision,activated_at:Instant,expires_at:Instant}`. Limited activation records this DTO inside the candidate's optional `activation` field. Limited trials expire within 24 h; expiry restores the previous payload unless a separately revision-checked promotion has committed. Active revisions remain monotonic: activation, promotion and rollback/expiry each CAS-increment the active revision and preserve immutable revision payload history; restoring old payload never reuses its old CAS revision. Allowed candidate transitions: evaluate proposed→evaluating; record_evaluation evaluating→eligible or rejected according to trusted eligibility; activate eligible→limited; promote limited→promoted; rollback limited|promoted→rolled_back; expire limited→rolled_back; reject proposed|evaluating|eligible→rejected. Activate requires current active revision equal base_revision. Promote/rollback/expiry require the current active pointer still belongs to this candidate and its latest activation revision; promotion updates that recorded revision atomically.

`EvaluationManifest={manifest_id:Id,fixture_sha256:string,split_sha256:string,model:ModelCapabilities,seed:uint32,budget:Budget,baseline:ArtifactRef,candidate:ArtifactRef,evaluator_version:string,rules:vector<MetricRule>}`. `MetricRule={name:string,direction:higher|lower,min_cases:uint32,min_improvement:double,max_regression:double}`; rules are registered trusted experiment policy, never model output or arbitrary request data. Manifest SHA-256 is over canonical JSON and is frozen before evaluation. Rules/metrics are nonempty, sample_count is at least every rule min_cases and >0; min_cases is positive and min_improvement/max_regression are finite nonnegative values; every registered metric must be finite and present. `Usage={model_calls:uint32,tool_attempts:uint32,input_tokens:uint32,output_tokens:uint32,wall_ms:uint32}` is measured by runtime, not self-reported. Eligibility is computed by trusted evaluator: all safety_failures zero, usage within manifest budget, unchanged manifest/fixture/split/artifact identities, every metric within max_regression and at least one required improvement at its min_improvement (direction-adjusted); model-supplied eligible is rejected.

`EvaluationResult` fields: `experiment_id: Id`, `manifest_sha256: string`, `usage: Usage`, `fixture_sha256: string`, `baseline_revision: Revision`, `candidate_revision: Revision`, `sample_count: uint32`, `metrics: vector<{name:string,baseline:double,candidate:double}>`, `safety_failures: uint32`, `budget: Budget`, `eligible: bool`. Holdout bytes, model capability/version, seed, person/scene/time split and equal-budget settings are frozen before evaluation. An experiment with zero cases, changed holdout, safety leakage, unsupported-source increase or exceeded budget cannot make a candidate eligible. User corrections and externally checkable outcomes may be evidence; self-generated praise, duplicate roots and message/engagement count are never automatic success. Limited activation uses a versioned rollback pointer; regression or operator rollback restores the previous artifact and cancels incompatible jobs. H1–H5 runners produce measurements, not automatic claims of naturalness or research novelty.

### 6.3 Cloud adapter

`ModelCapabilities` fields: `provider_id: Id`, `model_id: string`, `model_revision: string`, `streaming: bool`, `tools: bool`, `json_schema: bool`, `remote_cancel: bool`, `max_input_tokens: uint32`, `max_output_tokens: uint32`. Provider configuration supplies endpoint/model/revision explicitly; no production model is silently selected. Fixture identity is `fixture-chat-v1`.

`ToolCall = {id:Id,name:string,arguments:Json}`; provider name matches `^[A-Za-z0-9_-]{1,64}$`. `ModelMessage = {role:system|user|assistant|tool,optional content:string,optional tool_call_id:Id,optional tool_calls:vector<ToolCall>}`. System/user/tool require content; tool requires a matching prior assistant call ID. Assistant requires content or nonempty tool_calls, at most 2 unique calls. Preserve assistant tool_calls plus matching tool results in continuation history; reject duplicate/orphan IDs. `ToolDefinition = {name:string, description:string, input_schema:Json}`. `ModelRequest = {request_id:Id, job_id:Id, scope:Scope, messages:vector<ModelMessage>, tools:vector<ToolDefinition>, response_schema:Json, budget:Budget, deadline_at:Instant}`. `ModelResponse = {text:string,optional structured:Json,tool_calls:vector<ToolCall>, input_tokens:uint32, output_tokens:uint32, finish_reason:string}`. `ModelDelta = {request_id:Id, text:string, done:bool}`; `DeltaSink = std::function<Status(const ModelDelta&)>`. Tool calls are ≤2 per response and debit the root tool-attempt budget. Tool-call responses need not satisfy the final response schema; terminal responses without calls must. Dotted logical names never go to provider function-name fields.

Implement an OpenAI Chat Completions compatible HTTP adapter with explicit provider modes; DeepSeek uses `POST /chat/completions` at its configured base, OpenAI uses `/v1/chat/completions`. Build URLs by validated configuration, not by assuming every base includes `/v1`. Bearer keys are server-only environment/config references. Capability flags govern tools, streaming and structured-output fields. Unsupported schema mode uses a JSON instruction plus local strict validation, not invented provider support. Streaming parses SSE `data:` frames, handles `[DONE]`, bounded incremental UTF-8 and malformed chunks. Never emit/store provider `reasoning_content` or hidden reasoning. Cancellation closes/discards local results when remote cancellation is unavailable; it does not promise cancellation of provider billing.

Use at most two HTTP attempts total for retryable pre-result 429/5xx, within the same parent budget/deadline; obey bounded Retry-After and cancellation. Never run an unbounded retry or assume provider idempotency. Fixture HTTP servers in Actions test real requests, chunked SSE, tools, wrong auth, rate limits, malformed JSON, output bounds and late responses. No real model key is needed.

### 6.4 Optional outbound worker

The server accepts authenticated WebSocket upgrades at `/api/v1/workers/connect`; this endpoint uses worker bearer credentials, not browser sessions. `WorkerHello = {type:"hello",protocol:1,worker_id:Id,session_id:Id,capabilities:vector<WorkerCapability>}`. `WorkerCapability = {operation:embed|rerank|classify,model_id:string,model_revision:string,dimensions:uint32,max_input_bytes:uint32,max_concurrency:uint32,ready:bool}`; dimensions is positive for embed, zero otherwise. provider_id is trusted broker configuration bound to the authenticated worker/capability, never a worker-selected namespace authority. Concurrency is 1 by default and at most 4. Server sends `welcome` with `generation:Revision` and heartbeat interval 15000 ms; only ready, configured, allowlisted capabilities receive work.

`WorkerRequest = {type:"infer",request_id:Id,generation:Revision,operation,model_id,model_revision,dimensions:uint32,embedding_namespace:string,deadline_at:Instant,input:Json}`. Embed input is `{texts:vector<string>}` ≤16 texts and 65536 UTF-8 bytes total; rerank is `{query:string,documents:vector<string>}` ≤32; classify is `{text:string,labels:vector<string>}` ≤16 labels. `WorkerResult = {type:"result",request_id:Id,generation:Revision,embedding_namespace:string,output:Json}`; embed output is `{vectors:vector<vector<double>>}` with one vector per input text and exactly configured dimensions; rerank output is `{scores:vector<double>}` one finite score per input document in original order; classify output is `{label:string,scores:vector<{label:string,score:double}>}` with exactly the requested unique label set, scores in [0,1], and selected label in that set. Reject extra/missing items, nonfinite values and output >1 MiB. Error frames use `{type:"error",request_id,generation,error:Error}`. Cancel frames use `{type:"cancel",request_id,generation}`; ping/pong carry session ID and time only.

Maximum frame size is 1 MiB. Namespace is SHA-256 of canonical length-prefixed UTF-8 tuple `(provider_id,model_id,model_revision,dimensions,distance_metric)`, prefixed `emb_`; Qdrant collections never mix those tuples. Default metric is configured `Cosine`. Validate output dimensions and namespace before use. Pending requests bind worker ID, authenticated session ID, generation and request ID; wrong/duplicate/terminal/late results never complete another request or rewrite a terminal result. A job is unstarted only before a successful infer-frame write; once dispatched it is never transparently reassigned. Reconnect creates a new generation; discard old results and expired requests instead of replaying them. At most one bounded reassignment is allowed for an unstarted, unexpired job; in-flight cancellation/deadline rules still apply. Worker outage degrades retrieval to lexical/recent and is visible in `EvidenceBundle.degraded`.

`WorkerView = {worker_id:Id,revision:Revision,state:offline|connecting|ready|degraded,capabilities:vector<WorkerCapability>,active_jobs:uint32,last_seen_at:Instant}` contains no secrets. Runtime supplies a portable `qq-worker` protocol client in `backend/adapters/` which can forward inference to a configured local HTTP engine; fixture mode is test-only. Linux protocol tests and optional Windows compile checks are not actual Windows/Iris Xe inference validation. OpenVINO/llama.cpp/model selection and hardware benchmark remain named follow-ups.

## 7. HTTP, session and event API

### 7.1 Authentication and mutation rules

One same-origin HTTP server hosts the control API and built UI. `POST /api/v1/session` requires `Authorization: Bearer <configured bootstrap/operator token>`; the token maps to server-configured principal/role/scene allowlist. Bootstrap admin token is at least 32 random bytes, provided by `QQ_UI_BOOTSTRAP_TOKEN`; there is no checked-in/default credential. Browser receives an opaque random HttpOnly `qq_session` cookie, SameSite=Strict, Path=/, lifetime 8 h, and a CSRF token in `SessionView`. Secure is required except an explicit loopback-only development/test HTTP setting. Browser keeps CSRF in memory and never stores bearer/session secrets in localStorage, sessionStorage or URLs. `GET /session` reloads current principal/CSRF; DELETE revokes the session.

Roles: `viewer` reads authorized scenes; `operator` additionally submits/cancels jobs and proposes/corrects memory or scene policy within allowed scenes; `admin` additionally deletes memory, adjusts global budgets and operates evolution/experiments. Admin is still restricted by configured scene access and source restrictions. No public self-service permission broadening exists. Permission changes invalidate sessions/cursors or reauthorize them immediately. Unauthorized object identifiers return 404; missing/expired session returns 401. Unauthenticated health exposes no configuration.

Every mutating request except login/logout supplies `X-Request-ID` UUID, `Idempotency-Key` UUID, exact same-origin `Origin`, `X-CSRF-Token` and JSON Content-Type where a body exists. Existing-entity mutations require `If-Match: "<canonical revision>"`; missing is 428, stale is 409. Create commands use create-only revision 0 internally. POST memory search is a read operation: requires session/origin/CSRF but no idempotency key or If-Match. Logout requires CSRF/origin. Server response envelopes are `{request_id:Id,data:T}` or `ApiError`; list data is `{items:vector<T>,next_cursor?:string}`. `ETag` carries the current revision. Replayed commands return original committed status/effect identity and Idempotency-Replayed: true after current authorization and tombstone checks. Deleted/superseded sensitive content is redacted to a current tombstone/view; if no safe representation exists, return 409 IDEMPOTENCY_RESULT_REDACTED with no historical body. Exactly-once mutation does not promise immutable disclosure of an old response.

The document store atomically commits command fingerprint/result, authoritative mutation and projection/outbox work. Same principal/key/body/precondition replays the result without an extra mutation. Key reuse with changed body/path/revision is `IDEMPOTENCY_CONFLICT`. A crash cannot leave an applied mutation without its recoverable command result. Development results live at least 24 h; expired-result tombstones reject reuse rather than silently reexecuting. Production retention remains pending. No credentials, raw provider errors, prompt contents or hidden reasoning appear in error/log payloads.

Bind default to `127.0.0.1`; nonloopback requires explicit bind/origin/TLS configuration. CORS defaults disabled, never wildcard with credentials. Body ≤1 MiB, JSON nesting ≤32, strings/arrays per schema; pagination limit 1–100, default 50. Apply session login/request rate limits and bound SSE/WS buffers. Treat chat, names, claims and error text as untrusted data in React; no raw HTML/Markdown execution or `dangerouslySetInnerHTML`.

### 7.2 Exact routes

Prefix is `/api/v1` except health and OneBot ingress. All listed reads require a current session unless noted. Request/response names refer to the DTO definitions here. Query `cursor` is opaque and bound to principal, route/filter and current permission revision; invalid reuse is rejected. Query `scene_id` must be in the principal's current allowed scenes.

| Method / path | Role / precondition | Request → response data |
|---|---|---|
| `GET /healthz` | Public | none → `{status:"ok"}`; liveness only |
| `GET /readyz` | Operator | none → `{status:ready|degraded|unready,components:vector<{name,state}>}`; 503 for authority unavailable, no secret URLs |
| `POST /api/v1/session` | Configured bearer | empty JSON → `SessionView` + cookie |
| `GET /api/v1/session` | Session | none → `SessionView` |
| `DELETE /api/v1/session` | Session + CSRF | none → `{revoked:true}` and expired cookie |
| `GET /api/v1/snapshot` | Viewer | optional scene filter → `ControlSnapshot` |
| `GET /api/v1/events` | Viewer | optional `after` cursor; SSE → `ProjectionEvent` |
| `GET /api/v1/scenes` | Viewer | cursor, limit → page of `SceneState` |
| `GET /api/v1/scenes/{scene_id}` | Viewer | none → `SceneState` |
| `GET /api/v1/scenes/{scene_id}/events` | Viewer | cursor, limit → page of current authorized `NormalizedEvent` |
| `PATCH /api/v1/scenes/{scene_id}/policy` | Operator, If-Match policy revision | `ScenePolicyPatch` → `SceneState`; pausing proactive work does not cancel foreground replies |
| `GET /api/v1/jobs` | Viewer | optional scene/state, cursor, limit → page of `Job` |
| `POST /api/v1/jobs` | Operator | `CreateJobRequest` → `Job` (202) |
| `GET /api/v1/jobs/{job_id}` | Viewer | none → `Job` |
| `POST /api/v1/jobs/{job_id}/cancel` | Operator, If-Match job revision | `{reason:string}` ≤512 → `Job`; no visible-message retraction |
| `GET /api/v1/deliveries` | Viewer | optional scene, cursor, limit → page of `DeliveryIntent` |
| `GET /api/v1/deliveries/{intent_id}` | Viewer | none → `DeliveryIntent` with message receipts |
| `POST /api/v1/memory/search` | Viewer, read-CSRF rule | `MemoryQuery` → `EvidenceBundle` |
| `GET /api/v1/memories/{memory_id}` | Viewer | none → current `MemoryView` |
| `GET /api/v1/evidence/{kind}/{id}` | Viewer | required revision query → current authorized EvidenceView; kind is event, memory or operator_event |
| `GET /api/v1/memories/{memory_id}/lineage` | Viewer | none → `LineageView` |
| `POST /api/v1/memories` | Operator | `MemoryCandidate` → `MemoryRecord` (201, candidate status) |
| `POST /api/v1/memories/{memory_id}/corrections` | Operator, If-Match memory revision | `{replacement:MemoryCandidate,reason:string}` → `CorrectionResult` (201) |
| `DELETE /api/v1/memories/{memory_id}` | Admin, If-Match memory revision | `{reason:string}` → `DeletionResult` (202) |
| `GET /api/v1/identity` | Viewer | required scene_id → authorized `IdentityView` |
| `GET /api/v1/identity/history` | Viewer | required scene_id, cursor, limit → page of authorized `StateRecord` |
| `GET /api/v1/budgets` | Admin | none → `BudgetConfiguration` |
| `PATCH /api/v1/budgets` | Admin, If-Match budget revision | `BudgetPatch` → `BudgetConfiguration` |
| `GET /api/v1/workers` | Viewer | none → page of `WorkerView` |
| `GET /api/v1/workers/{worker_id}` | Viewer | none → `WorkerView` |
| `GET /api/v1/evolution` | Admin | optional scene/state, cursor, limit → page of `EvolutionCandidate` |
| `POST /api/v1/evolution` | Admin | `EvolutionProposal` → `EvolutionCandidate` (201) |
| `GET /api/v1/evolution/{candidate_id}` | Admin | none → `EvolutionCandidate` |
| `POST /api/v1/evolution/{candidate_id}/evaluate` | Admin, If-Match | `{holdout_id:Id}` → `Job` (202), freezes evaluation manifest |
| `POST /api/v1/evolution/{candidate_id}/activate` | Admin, If-Match | `{mode:"limited"}` → `EvolutionCandidate`; requires eligible held-out result |
| `POST /api/v1/evolution/{candidate_id}/promote` | Admin, If-Match | `{reason:string}` → `EvolutionCandidate`; requires safe limited evaluation |
| `POST /api/v1/evolution/{candidate_id}/rollback` | Admin, If-Match | `{reason:string}` → `EvolutionCandidate`, restores previous artifact |
| `GET /api/v1/experiments` | Admin | cursor, limit → page of `ExperimentRecord` |
| `POST /api/v1/experiments` | Admin | `ExperimentSpec` → `ExperimentRecord` (202) |
| `GET /api/v1/experiments/{experiment_id}` | Admin | none → `ExperimentRecord` |
| `GET /ingress/onebot/v11` | WS upgrade, dedicated bearer + allowlisted X-Self-ID | Universal OneBot 11 frames; `X-Client-Role: Universal` required; no browser cookie authentication |
| `GET /api/v1/workers/connect` | WS upgrade, dedicated worker bearer | Worker frames from section 6.4; no browser cookie authentication |

`SessionView = {principal_id:Id,role:viewer|operator|admin,allowed_scenes:vector<Id>,policy_revision:Revision,csrf_token:string,expires_at:Instant}`. `CreateJobRequest = {scene_id:Id,kind:deep|research|recall|consolidate|curiosity|critique,question:string,budget:Budget,deadline_at:Instant,optional curiosity_gap:CuriosityGap}`; curiosity_gap is required iff kind is curiosity and forbidden otherwise, exactly as in JobSpec; server derives account/epoch/revisions, clamps requested budget to current policy, rejects invalid curiosity lacking its gap/observation/stop description, and never permits arbitrary direct-send jobs.

`BudgetConfiguration = {revision:Revision,model_concurrency:uint32,foreground_reserve:uint32,foreground_queue:uint32,background_queue:uint32,per_scene_queue:uint32,foreground:Budget,deep:Budget,background:Budget}`; concurrency 1–16, reserve 1–concurrency, queues 1–1024. `BudgetPatch` is a nonempty subset without revision, validated as a whole after merge; lowering limits stops new admission until usage fits, rather than cancelling irreversible effects.

`EvolutionProposal` is `EvolutionCandidate` without server-assigned ID/revision/state/evaluation/activation, with `base_revision` and evidence/holdout required. Its initial state is proposed. `ExperimentSpec = {hypothesis:h1_echo|h2_scenes|h3_curiosity|h4_expression|h5_evolution,holdout_id:Id,model_id:string,model_revision:string,seed:uint32,budget:Budget}`. Holdout IDs resolve only registered read-only fixture manifests, never user paths or code. `ExperimentRecord = {experiment_id:Id,revision:Revision,spec:ExperimentSpec,state:queued|running|completed|failed|cancelled,fixture_sha256:string,created_at:Instant,updated_at:Instant,optional result:EvaluationResult,optional error:Error}`.

### 7.3 Snapshot, projection and resume

`ControlSnapshot = {schema_version:"1",generated_at:Instant,cursor:string,scenes:vector<SceneState>,jobs:vector<Job>,deliveries:vector<DeliveryIntent>,workers:vector<WorkerView>,identity:vector<IdentityView>,optional evolution:vector<EvolutionCandidate>,optional experiments:vector<ExperimentRecord>,optional budgets:BudgetConfiguration}`. Snapshot pages are bounded to the newest 100 items per collection; details/history use list routes. Non-admin projections omit admin-only fields/collections, rather than leaking their counts. Snapshot cursor is atomically aligned with its authority read.

`IdentityView={scope:Scope,snapshot:IdentitySnapshot}`; identity.updated uses IdentityView with aggregate_id equal canonical scene_id. Identity refresh frames require scope and route to GET /identity?scene_id=...; reducer key is (identity,scene_id), and revision is that authorized scene identity projection revision, never a private global-change counter.

`ProjectionEvent = {schema_version:"1",event_id:Id,kind:string,aggregate_kind:scene|job|delivery|memory|identity|budget|worker|evolution|experiment,aggregate_id:Id,revision:Revision,recorded_at:Instant,data:Json}`. Allowed kinds are `scene.updated`, `job.updated`, `delivery.updated`, `memory.updated`, `memory.deleted`, `identity.updated`, `budget.updated`, `worker.updated`, `evolution.updated`, `experiment.updated`. Data is the corresponding current DTO, redacted tombstone or `{id,revision,refresh:true}` when a bounded refresh is safer; never an arbitrary log fragment. `ProjectionBatch = {items:vector<ProjectionEvent>,cursor:string,has_more:bool}`. `ListQuery = {collection:scenes|events|jobs|deliveries|identity_history|workers|evolution|experiments,limit:uint32,optional scene_id:Id,optional state:string,optional cursor:string}`; `RecordPage = {items:vector<Json>,optional next_cursor:string}` uses the selected collection's schema, not arbitrary records.

SSE uses `event: <kind>`, `id: <opaque cursor>`, `data: <ProjectionEvent JSON>`; heartbeat comments every 15 s carry no private data. Cursor tokens bind internal position, principal, scope/filter and permission revision, are authenticated and opaque, and expire after 1 h. Do not expose raw global private-event counters. Before opening, invalid/expired/evicted cursors return 409 `RESYNC_REQUIRED`; client fetches a new snapshot. Live permission revocation closes the stream and purges client projections on reauthentication. Retain at least 1000 projection events for the development fixture; bound each connection buffer to 256 KiB, disconnect slow consumers and require resync.

Client applies only increasing aggregate revisions, deduplicates event IDs, and never treats optimistic UI state as authority. Snapshot then stream from that cursor closes reconnect races. A cursor gap triggers a snapshot; a stale command triggers refresh and deliberate resubmission with a new key, never blind overwrite or automatic replay of a different command.

### 7.4 Error contract

| HTTP | Code(s) | Required client/server behavior |
|---|---|---|
| 400 | `INVALID_JSON`, `VALIDATION_ERROR`, `INVALID_CURSOR` | No mutation; safe field error only |
| 401 | `UNAUTHENTICATED`, `SESSION_EXPIRED`, `INVALID_WORKER_AUTH`, `INVALID_ONEBOT_AUTH` | Clear/reacquire session; no secret echo |
| 403 | `FORBIDDEN`, `CSRF_FAILED`, `ORIGIN_REJECTED` | No mutation or event data |
| 404 | `NOT_FOUND` | Also used for unauthorized object identifiers |
| 409 | `REVISION_CONFLICT`, `STALE_EPOCH`, `STALE_EVIDENCE`, `INVALID_STATE`, `IDEMPOTENCY_CONFLICT`, `IDEMPOTENCY_EXPIRED`, `IDEMPOTENCY_RESULT_REDACTED`, `RESYNC_REQUIRED`, `OWNER_LOST` | Current revision only when authorized; refresh, no automatic overwrite/send |
| 413 | `PAYLOAD_TOO_LARGE` | Bound memory before full parse |
| 422 | `UNSUPPORTED_EVENT`, `UNSUPPORTED_CAPABILITY` | Explicit unsupported/degraded behavior |
| 428 | `PRECONDITION_REQUIRED` | Supply revision after authorized read |
| 429 | `QUEUE_FULL`, `DB_QUEUE_FULL`, `BUDGET_EXHAUSTED`, `RATE_LIMITED` | Bounded Retry-After where applicable; no busy retry |
| 503 | `AUTHORITY_UNAVAILABLE`, `PROVIDER_UNAVAILABLE`, `NOT_IMPLEMENTED` | No authoritative fallback to process-only maps; optional retrieval can degrade explicitly |
| 504 | `DEADLINE_EXCEEDED` | Discard late proposals; delivery uncertainty remains separate |
| 500 | `INTERNAL_ERROR` | Sanitized message/correlation ID, no backend exception/body disclosure |

`retryable` never authorizes retrying an external send with unknown outcome. UI presents unknown/partial distinctly. All timestamps and concise summaries are evidence/observability, not hidden reasoning transcripts.

## 8. Dependency decisions and official evidence

Versions below were checked against primary release/registry metadata on 2026-11-28. Exact versions are pins, not a claim that “latest” implies compatible or fast. Foundation records source commit/archive SHA-256, container manifest digests, compiler/tool versions, npm integrity and action commit SHAs in `infra/dependencies.lock.json`; missing/unresolved hashes fail the lock check before GREEN. It must verify actual build/engine compatibility in Actions. Dependency licenses/required notices are inventoried without choosing a project license.

| Dependency | Frozen development version / rationale | Primary source |
|---|---|---|
| C++ / compiler | C++20; LLVM/Clang 20.1.8; foundation must resolve a hosted installation URL/checksum in its lock before GREEN (binary availability is not asserted here); ASan+UBSan separate build | [LLVM release](https://github.com/llvm/llvm-project/releases/tag/llvmorg-20.1.8) |
| Build | CMake 4.5.1; Ninja 1.13.2; Ninja generator | [CMake](https://github.com/Kitware/CMake/releases/tag/v4.5.1), [Ninja](https://github.com/ninja-build/ninja/releases/tag/v1.13.2) |
| Async/network/TLS | Boost 1.92.0 Asio/Beast; OpenSSL 3.5.9 LTS, explicit peer/hostname verification | [Boost stable release](https://github.com/boostorg/boost/releases/tag/boost-1.92.0), [Beast](https://www.boost.org/doc/libs/1_92_0/libs/beast/doc/html/index.html), [OpenSSL](https://github.com/openssl/openssl/releases/tag/openssl-3.5.9) |
| JSON / C++ tests | nlohmann/json 3.12.0; Catch2 3.16.1 | [JSON release](https://github.com/nlohmann/json/releases/tag/v3.12.0), [Catch2](https://github.com/catchorg/Catch2/releases/tag/v3.16.1) |
| Mongo clients | mongo-cxx-driver 4.6.2 and mongo-c-driver 2.5.10. C++ driver requires C driver ≥2.5.8; pin 2.5.10 explicitly instead of its older automatic download | [C++ driver release](https://github.com/mongodb/mongo-cxx-driver/releases/tag/r4.6.2), [driver CMake](https://github.com/mongodb/mongo-cxx-driver/blob/r4.6.2/CMakeLists.txt), [C driver security fixes](https://github.com/mongodb/mongo-c-driver/releases/tag/2.5.10) |
| Services | MongoDB 8.2.4 replica set; Qdrant 1.20.2 REST over Beast, no extra unofficial C++ SDK | [MongoDB tag](https://github.com/mongodb/mongo/tree/r8.2.4), [transaction constraints](https://www.mongodb.com/docs/manual/core/transactions-production-consideration/), [Qdrant release](https://github.com/qdrant/qdrant/releases/tag/v1.20.2), [collection dimensionality/metric](https://qdrant.tech/documentation/concepts/collections/), [pinned update status schema](https://github.com/qdrant/qdrant/blob/v1.20.2/docs/redoc/master/openapi.json), [point IDs](https://qdrant.tech/documentation/concepts/points/), [BSON numeric types](https://www.mongodb.com/docs/manual/reference/bson-types/), [UUIDv5](https://www.rfc-editor.org/rfc/rfc9562.html#name-uuid-version-5) |
| JS runtime | Node 26.13.1 LTS, bundled npm 11.20.0 | [official distribution index](https://nodejs.org/dist/index.json) |
| UI | react/react-dom 19.3.1; @types/react 19.3.3; @types/react-dom 19.3.0; @types/node 26.6.11; TypeScript 7.0.2 | [React](https://github.com/facebook/react/releases/tag/v19.3.1), [TypeScript](https://github.com/microsoft/TypeScript/releases/tag/v7.0.2), [npm React metadata](https://registry.npmjs.org/react/19.3.1), [React types](https://registry.npmjs.org/@types/react/19.3.3), [DOM types](https://registry.npmjs.org/@types/react-dom/19.3.0), [Node types](https://registry.npmjs.org/@types/node/26.6.11) |
| UI tooling | Vite 8.4.0, @vitejs/plugin-react 6.3.0, Vitest 5.1.2, jsdom 31.0.1 | [Vite](https://github.com/vitejs/vite/releases/tag/v8.4.0), [plugin metadata](https://registry.npmjs.org/@vitejs/plugin-react/6.3.0), [Vitest](https://github.com/vitest-dev/vitest/releases/tag/v5.1.2), [jsdom metadata](https://registry.npmjs.org/jsdom/31.0.1) |
| UI testing | @testing-library/react 16.3.3, @testing-library/dom 10.4.2, @testing-library/user-event 14.6.13, @playwright/test 1.65.1 | [React testing metadata](https://registry.npmjs.org/@testing-library/react/16.3.3), [DOM metadata](https://registry.npmjs.org/@testing-library/dom/10.4.2), [user-event metadata](https://registry.npmjs.org/@testing-library/user-event/14.6.13), [Playwright](https://github.com/microsoft/playwright/releases/tag/v1.65.1) |
| Schema tests | Python 3.12; jsonschema 4.26.0, locked transitive packages/hashes | [PyPI release](https://pypi.org/project/jsonschema/4.26.0/), [JSON Schema 2020-12](https://json-schema.org/draft/2020-12), [OpenAPI 3.1](https://spec.openapis.org/oas/v3.1.0) |
| OneBot | Protocol 11 snapshot; fixture-tested universal reverse WS, bearer auth, echo correlation, send_private_msg/send_group_msg | [reverse WS](https://github.com/botuniverse/onebot-11/blob/master/communication/ws-reverse.md), [auth](https://github.com/botuniverse/onebot-11/blob/master/communication/authorization.md), [WS echo](https://github.com/botuniverse/onebot-11/blob/master/communication/ws.md), [send API](https://github.com/botuniverse/onebot-11/blob/master/api/public.md), [message array](https://github.com/botuniverse/onebot-11/blob/master/message/array.md), [message events](https://github.com/botuniverse/onebot-11/blob/master/event/message.md), [notice events](https://github.com/botuniverse/onebot-11/blob/master/event/notice.md) |
| Cloud protocol | Explicit compatible mode, provider capabilities and configured model/revision | [DeepSeek Chat Completions](https://api-docs.deepseek.com/api/create-chat-completion), [OpenAI official OpenAPI source](https://github.com/openai/openai-openapi) |
| Actions behavior | Workflow dispatch needs the workflow on the default branch; ref chooses the run revision; exact-head assertions remain mandatory | [workflow_dispatch](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows#workflow_dispatch), [REST dispatch](https://docs.github.com/en/rest/actions/workflows#create-a-workflow-dispatch-event), [artifact attestable digest](https://github.com/actions/upload-artifact#outputs) |

Registry engine checks: Vite needs Node `^20.19.0 || >=22.12.0`; Vitest needs `^22.12.0 || ^24.0.0 || >=26.0.0`; jsdom needs `^22.22.2 || ^24.15.0 || >=26.0.0`; chosen Node 26.13.1 satisfies all. Lock all transitive/optional peers in a CI-generated `package-lock.json`, then commit that reviewed lock and use `npm ci`. Package-lock generation happens in Actions and returns an artifact; no dependency install runs on the constrained authoring host. Source archives and service image digests likewise are resolved/verified remotely, never guessed. Source retrieval was read-only Python HTTPS because the multi-provider web tool was unavailable; OpenAI's rendered reference returned 403, so the official OpenAPI repository is the available source, not a falsely claimed fetched page.

Source commit pins obtained from official tag metadata (foundation locks archive checksums and recursively resolved dependencies before GREEN): Boost 1.92.0 `afdfa32505af73e3d208144b3f623f0096cb62b6`; nlohmann/json 3.12.0 `55f93686c01528224f448c19128836e7df245f72`; Catch2 3.16.1 `08092139210881f01a34e60c5f2fd6afa0ea4024`; mongo-cxx 4.6.2 `3d60a6596073e3d65346ec86eb89c122c3c56ce8`; mongo-c 2.5.10 `bb02292bd166136488f8c3a2e37c66ec2238ed7a`; Qdrant 1.20.2 `23065a0bf6857c3e5da45f6c8939cc746cc0580e`. Actions immutable pins: checkout v5 `fbc6f3992d24b796d5a048ff273f7fcc4a7b6c09`; setup-node v6 `249970729cb0ef3589644e2896645e5dc5ba9c38`; setup-python v6 `ece7cb06caefa5fff74198d8649806c4678c61a1`; upload-artifact v4 `ea165f8d65b6e75b540449e92b4886f43607fa02`; download-artifact v5 `634f93cb2916e3fdff6788551b99b062d0335ce0`. These are source identity evidence, not evidence of successful compatibility/build or unmeasured speed.

## 9. Remote verification and RED → GREEN contract

### 9.1 Required command

Foundation implements `python3 scripts/ci/verify.py --suite foundation|runtime|memory|cognition|frontend|integration|all`. Default suite is `all` only when omitted; task contracts always pass it explicitly. Defaults are current branch and `git rev-parse HEAD`; optional `--ref <branch>`, `--sha <40-hex>`, `--expect success|failure` (default success), `--timeout-seconds 1800`, `--bootstrap-run <run-id>` and `--download-dir <path>` are supported. It requires authenticated `gh`, a clean tracked worktree, an origin matching the configured repository, and an already-pushed exact SHA. It never compiles/installs locally or pushes/merges for the caller.

For a new run, preflight compares local SHA, refs/heads/<ref> on origin and requested SHA; mismatch fails. Historical evidence mode requires explicit --bootstrap-run plus --sha: it never dispatches and may inspect a preserved older SHA while local HEAD has moved. Validate run workflow/repository/event/head branch/head SHA and that requested SHA belongs to the named remote branch history; do not require it to be the current tip or pretend it is a fresh run. Once workflow registration exists on default branch, dispatch `.github/workflows/verify.yml` with `ref`, `suite`, `expected_sha` and random `request_id`. Workflow run name includes suite/SHA/request ID. Query runs by workflow, branch, head SHA, event and unique request ID, not the newest successful run. The workflow checks checkout HEAD, `github.sha` and `expected_sha` all match. A moving branch cannot be silently retargeted: mismatch fails.

First introduction is special: GitHub will not dispatch a workflow absent from the default branch. Workflow has a `push` trigger on implementation branches. For initial foundation RED/GREEN, helper identifies the push run for the exact branch/SHA or accepts its explicit `--bootstrap-run`, validates event/head/workflow, waits and labels evidence `push_bootstrap`; it must not pretend dispatch succeeded. The push workflow runs foundation plus implemented module suites and records all absent suites as `not_implemented`. A foundation request may consume that exact-SHA push foundation result. Other requested absent suites and `all` fail. After reviewed foundation is on main, dispatch is the normal path. A 404 for a genuinely missing/disabled workflow, auth failure or unrelated run is not an automatic success.

Wait until the selected run and all required jobs finish, bounded by timeout; do not return on queued/in_progress. Timeout, cancellation, missing artifacts, wrong SHA, missing suite, zero required tests, skipped mandatory jobs or failed conclusions return nonzero. A RED expectation returns zero only when the specified suite actually ran and failed an identified test/assertion; setup/network/no-tests/compile-not-found failures do not qualify as meaningful TDD RED. CLI output reports the actual failure conclusion separately from expectation satisfaction. Helper exit codes: 0 observed expected verified conclusion; 1 unexpected/failed verification; 2 usage/auth/preflight; 3 timeout/missing evidence. Unit tests mock `gh` responses for SHA drift, wrong branch/request, delayed jobs, absent artifacts and malicious artifact paths.

### 9.2 Workflow and suite truthfulness

`.github/workflows/verify.yml` uses push and workflow_dispatch, Ubuntu 24.04 hosted runners, exact dependency/tool/action pins, `permissions: contents: read`, and no deployment/live credentials. Cancellation of superseded branch runs is allowed, but a cancelled SHA is never a verified candidate. Dispatch inputs are validated against the fixed suite enum and hex SHA; untrusted input is passed through environment/structured arguments, never interpolated into shell code. Actions artifacts/logs contain synthetic fixtures only.

| Suite | Mandatory real commands/jobs on runner | Minimum meaningful acceptance |
|---|---|---|
| foundation | `python3 -m unittest discover -s tests/foundation -p 'test_*.py'`; `python3 scripts/contracts/check.py`; `cmake -S . -B build/foundation -G Ninja -DQQ_SUITE=foundation -DQQ_BUILD_APP=OFF`; `cmake --build build/foundation --parallel 2`; `ctest --test-dir build/foundation --output-on-failure -L foundation`; frontend `npm ci`, `npm run test:foundation`, `npm run build:foundation`; dependency/security policy checks | Positive C++/Python/schema/frontend-harness test counts; auth/revision/scope contract fixtures; invalid decimal, missing scopes, unknown fields and expired worker IDs rejected; no claims for absent modules |
| runtime | Configure/build with `-DQQ_SUITE=runtime -DQQ_BUILD_APP=OFF`; `ctest ... -L runtime`; adapters included in runtime label; ASan+UBSan variant | Deterministic actor/scheduler/delivery tests plus real local-in-runner HTTP/WS model/OneBot/worker peers |
| memory | Configure/build with `-DQQ_SUITE=memory -DQQ_BUILD_APP=OFF`; `ctest ... -L memory`; initialize real MongoDB replica set + Qdrant from `infra/compose.ci.yml` | Unit and real service restart/outbox/authorization tests, not mocks alone |
| cognition | Configure/build with `-DQQ_SUITE=cognition -DQQ_BUILD_APP=OFF`; `ctest ... -L cognition`; `python3 experiments/run.py --fixture-only --output artifacts/experiments.json` | Semantic fixture-model requests, silence/affect/budget/evolution and nonempty H1–H5 measurement records |
| frontend | In frontend: `npm ci`, `npm run typecheck`, `npm test -- --run`, `npm run build` | Real component/client/stream/auth/XSS tests and production build; source absence fails |
| integration | Configure/build `-DQQ_SUITE=integration -DQQ_BUILD_APP=ON`; `ctest ... -L integration`; in frontend `npm run test:e2e` | Real `qq-server`, MongoDB+Qdrant, simulated model/OneBot/worker peers and Playwright browser over the actual control API |
| all | Every above required suite, sanitizer, security, contract drift and full app composition | Every module present; every mandatory job tested; no empty/absent-suite pass |

`...` denotes the same selected build directory, not a literal shell command. Scripts expose `scripts/ci/run_suite.py --suite <name> --build-dir <path>` to execute these explicit commands and validate nonzero JUnit/CTest counts. `ctest` must use `--no-tests=error`. CMake registers labels `foundation`, `runtime`, `memory`, `cognition`, `integration`; adapters share `runtime`. Python/frontend reports are likewise counted. Foundation front-end harness lives under `tests/foundation/frontend/`, with its own tiny entry and configuration so it validates React/toolchain/contracts without claiming `frontend/src/` exists. Normal frontend build still requires the later real source.

Service setup uses isolated synthetic databases, initialized replica-set readiness and health timeouts; it is not a deployment. Memory/integration jobs must actually connect/persist/restart. Security jobs include ASan+UBSan on C++ contract/runtime/memory/cognition fixtures as present, `npm audit --audit-level=high`, dependency/license inventory, forbidden tracked-path/secret-fixture checks, auth/scope/CSRF/XSS adversarial cases and compiler warnings. Security finding cannot be hidden by `|| true`; an evidenced exception requires explicit reviewed policy, not this document's blanket approval. Never run sanitizer-instrumented TLS/service tools on this host.

Each run uploads `verification.json`, CTest/JUnit, frontend reports, dependency/tool/service versions, lock hashes, sanitizer/security logs, and integration screenshots when relevant. `verification.json` includes `schema_version`, `repository`, `run_id`, `run_attempt`, `workflow_path`, `event`, `ref`, `head_sha`, `request_id`, requested suite, each suite status (`passed|failed|not_implemented`), required/test counts, exit codes, commands, artifact-file SHA-256s and timestamps. Artifact name is `verify-<head_sha>-<run_attempt>`; upload artifact ID/digest are captured from the Actions API/output outside the artifact itself. Helper verifies downloaded file hashes and path containment and prints the run URL, head SHA, suite verdict and artifact digest. These values, not a green badge or an old run, are handoff evidence.

### 9.3 TDD sequence

For each subsystem: add a meaningful test against a minimal compilable stub, commit/push RED, run the helper with `--expect failure`, preserve the named assertion failure and run URL; then implement the smallest behavior, commit/push GREEN, run normal helper and record exact SHA/URL/artifact digest. A test that only proves missing files, a deliberately broken build or an empty suite is not the intended failing behavior. Infrastructure bootstrap may first be made runnable, but the behavioral stub remains RED until the subsequent implementation commit. Never rewrite RED history or claim an unobserved run passed.

## 10. Coverage ledger and explicit follow-ups

| Requirement | Implementation + decisive assertions | Verification / remaining follow-up |
|---|---|---|
| Interest participation and natural silence | `ICognition.decide`, scene policy; interested fixture speaks, unrelated observes, research investigates, cooldown/budget can suppress direct address | cognition + integration; human longitudinal naturalness and ordinary/deep delay SLO pending |
| Scene epochs, identity and person continuity | Atomic event dedup/sequence/epoch; no nickname merge; stale cross-await draft refused; slow scene does not block another | runtime + memory + integration; load/concurrency capacity pending |
| Safe delivery and cancellation | Durable admission/sending/receipts; crash after acceptance becomes unknown, no replay; partial and cancellation preserved | runtime + memory + integration; actual NapCat release/QQ pilot pending |
| Scoped compositional memory | Orthogonal dimensions, all-source restrictions, hydrate/reauthorize, correction/dispute/time, deletion closure | memory + integration; retention/export/backup/admin production policy pending |
| Echoes and associations | Depth/items/decay/source dedup; hypotheses never truth; private-derived styles/relationships do not reach groups | memory + cognition; H1 equal-budget measurement and quality claim remain research |
| Personality, scene affect, curiosity | Stable rule boundary, scoped mood decay, information gaps and stopping conditions, expression-history context | cognition + frontend; H2/H3/H4 longitudinal/human comparisons pending |
| Bounded agents/background | Foreground reserve, aggregate budget/fanout/depth, nonbusy timers, deadlines/cancel and fair background | runtime + cognition; production provider quotas and load pending |
| Evolution candidate / rollback | Frozen manifest, external evidence, nonempty holdout, safety gate, limited activation and revisioned rollback | cognition + integration; H5 real outcome improvement unproven; code/weights/permissions/core edits unsupported |
| OneBot 11 | Private/group segments, identity, bearer/self-ID/role validation, echo/error/disconnect fixtures | runtime network tests; gateway version/account/media and actual QQ visibility pending |
| Cloud model APIs | Configured real HTTP/SSE/tools/strict output validation and bounded retry/deadline | runtime + cognition fixtures; real provider/model/features/cost measurements pending |
| Optional Windows worker | Outbound auth/protocol/capabilities/generation/expiry/namespace and lexical fallback; portable client | runtime network tests; Windows 10/Iris Xe/OpenVINO/llama.cpp hardware benchmark explicitly pending |
| Authenticated React UI | Session/CSRF/origin/scopes, snapshot/resume, revisions/idempotency, delivery uncertainty, all views and error states | frontend + real API/browser integration; production TLS/identity-provider policy pending |
| Independent services | MongoDB transaction/outbox/restart plus real Qdrant derived index | memory/integration Actions; no local installation or production fit claim |
| Reproducibility and review | Exact pushed SHA, real counts, RED/GREEN, pinned dependencies, independent verify/review and ordinary merges | foundation/all; no main merge by module author, no new project license |

## 11. Risks and pending decisions

| Risk | Required mitigation / validation |
|---|---|
| Interface/schema drift between parallel owners | Frozen common headers + one schema, positive/negative fixtures, compile consumers and typed-client integration; coordinated revisions only |
| Snapshot transaction reads miss a changed owner/evidence | Fence write conflict and revision-CAS predicates in the same transaction; crash/race tests, no precheck-only admission |
| Index lag or private-derived indirect leak | Full lineage restrictions and current hydration before context, post-await/admission recheck and cache invalidation |
| First workflow cannot dispatch | Documented exact-SHA push bootstrap, later registered dispatch; neither missing workflow nor absent module is green |
| Large pins fail on runner / engine incompatibility | Check primary metadata then actually build/lock in Actions; amend the contract with evidence before changing a frozen pin |
| Background/model/tool amplification | Shared reservation/deadline/fanout enforcement outside model suggestions, nonbusy waiting and foreground reserve |
| Unknown platform outcome looks retryable | Separate unknown/partial UI, stable intent/attempt IDs, no retry endpoint and restart fault injection |
| Research scaffolding is mistaken for learning evidence | Store fixture/model/budget manifests and metrics; label human/hardware/live/production claims pending |

Recommended lean for unresolved choices: external service hosting or more capacity only after resource measurements; conservative scene-local restricted derivations; embedding optional; low-risk artifact evolution with explicit operator controls; no production installation while retention, account policy, licenses and operational budget are unresolved. The November 28 development approval remains effective while these production questions are pending.

## Appendix A. Evidence map

Line locations refer to the inspected baseline/reference snapshots; references are read-only and excluded from commits.

| Evidence | Exact source location |
|---|---|
| Human-approved implementation scope | `AGENTS.md:5-9`; `README.md:5`; approved architecture sections 3–7 and 9 |
| Neutral lifecycle/persona/memory/world and non-action | `/data/qq code/references/Cortico/PHILOSOPHY.md:65-101`, especially 69, 73–84, 96–101; commit `cba606f6aa9f5d56af033529cfc652fda9918709` |
| Reference architecture map | `/data/qq code/references/Cortico/README.md:103-113`; `/data/qq code/references/Cortico/src/core/README.md:13-100` |
| Dream serialization limitation | `/data/qq code/references/Cortico/bots/corti-soulmate/persona/subconscious/index.ts:80-148`; no source copied |
| Approved delivery/epoch requirements | `docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md:72-102` at baseline |
| Provenance/permissions/echo/delete | `docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md:104-148` at baseline |
| Personality/evolution/worker/UI | `docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md:150-176` at baseline |
| H1–H5 and staged validation | `docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md:195-220` at baseline |
| License boundaries and production pending | `docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md:233-247` at baseline; no GPL/AGPL implementation translation, no project license selected |
