// Generated from contracts/catalog.py; revisions never become JavaScript numbers.
export type JsonValue = null | boolean | number | string | JsonValue[] | { [key: string]: JsonValue };
export type Id = string;
export type Revision = string;
export type Instant = string;
export type MemoryKind = "raw_event" | "episode" | "attributed_fact" | "relationship_belief" | "procedure" | "commitment" | "reflection" | "unresolved_question";
export type AttentionTier = "resident" | "active" | "archive";
export type MemoryStatus = "candidate" | "supported" | "disputed" | "superseded" | "expired" | "deleted";
export type MemoryUse = "recall" | "generation" | "relationship" | "consolidation" | "evaluation";
export interface Error {
  code: string;
  message: string;
  retryable: boolean;
  current_revision?: Revision;
}
export interface ApiError {
  request_id: Id;
  error: Error;
}
export interface Scope {
  account_id: Id;
  scene_id: Id;
}
export interface EvidenceRef {
  kind: "event" | "memory" | "operator_event";
  id: Id;
  revision: Revision;
}
export interface Restriction {
  allowed_audiences: Array<Id>;
  allowed_uses: Array<MemoryUse>;
}
export interface AuthContext {
  principal_id: Id;
  role: "viewer" | "operator" | "admin";
  allowed_scenes: Array<Id>;
  policy_revision: Revision;
}
export interface OwnerLease {
  instance_id: Id;
  fence: Revision;
  expires_at: Instant;
}
export interface CommandContext {
  owner: OwnerLease;
  auth: AuthContext;
  request_id: Id;
  idempotency_key: Id;
  fingerprint: string;
  deadline_at: Instant;
}
export interface Segment {
  type: "text" | "mention" | "image" | "reply" | "unsupported";
  text: string;
  target_id?: Id;
  media_ref?: Id;
}
export interface IngressEvent {
  event_id: Id;
  event_kind: "message" | "message_recalled" | "unsupported";
  platform: "onebot11" | "operator" | "fixture";
  account_id: Id;
  transport_id: Id;
  identity_strength: "strong" | "weak";
  scope: Scope;
  scene_kind: "private" | "group";
  author_id: Id;
  occurred_at: Instant;
  received_at: Instant;
  segments: Array<Segment>;
  payload_sha256: string;
  reply_to?: Id;
  retracts?: Id;
}
export interface NormalizedEvent {
  event_id: Id;
  event_kind: "message" | "message_recalled" | "unsupported";
  platform: "onebot11" | "operator" | "fixture";
  account_id: Id;
  transport_id: Id;
  identity_strength: "strong" | "weak";
  scope: Scope;
  scene_kind: "private" | "group";
  author_id: Id;
  occurred_at: Instant;
  received_at: Instant;
  segments: Array<Segment>;
  payload_sha256: string;
  reply_to?: Id;
  retracts?: Id;
  revision: Revision;
  sequence: Revision;
}
export interface PlatformIdentity {
  platform: string;
  account_id: Id;
  user_id: Id;
}
export interface Person {
  person_id: Id;
  revision: Revision;
  platform_identities: Array<PlatformIdentity>;
}
export interface Budget {
  max_model_calls: number;
  max_input_tokens: number;
  max_output_tokens: number;
  max_tool_attempts: number;
  max_children: number;
  max_depth: number;
  max_wall_ms: number;
}
export interface ScenePolicy {
  revision: Revision;
  proactive_paused: boolean;
  min_speak_interval_ms: number;
  foreground: Budget;
  deep: Budget;
  background: Budget;
}
export interface ScenePolicyPatch {
  proactive_paused?: boolean;
  min_speak_interval_ms?: number;
  foreground?: Budget;
  deep?: Budget;
  background?: Budget;
}
export interface AffectState {
  valence: number;
  arousal: number;
  confidence: number;
  updated_at: Instant;
  half_life_ms: number;
  evidence_refs: Array<EvidenceRef>;
}
export interface ParticipationDecision {
  action: "observe" | "investigate" | "speak";
  reason_codes: Array<"direct_address" | "commitment" | "topic_interest" | "cooldown" | "no_relevance" | "paused" | "budget" | "uncertain" | "unsafe_source">;
  summary: string;
  evidence_refs: Array<EvidenceRef>;
}
export interface OutboundMessage {
  segments: Array<Segment>;
}
export interface SpeechRecord {
  intent_id: Id;
  message_index: number;
  outcome: "accepted" | "unknown";
  recorded_at: Instant;
  message?: OutboundMessage;
  content_state: "visible" | "redacted";
}
export interface SpeechActivity {
  recent: Array<SpeechRecord>;
  last_accepted_at?: Instant;
  last_unknown_at?: Instant;
  cooldown_until?: Instant;
}
export interface SceneState {
  scope: Scope;
  scene_kind: "private" | "group";
  revision: Revision;
  epoch: Revision;
  watermark: Revision;
  policy: ScenePolicy;
  affect: AffectState;
  activity: SpeechActivity;
  last_decision?: ParticipationDecision;
  queued_jobs: number;
}
export interface IdentitySnapshot {
  revision: Revision;
  core_rules: Array<string>;
  interests: Array<string>;
  expression_preferences: Array<string>;
  commitment_refs: Array<EvidenceRef>;
  relationship_refs: Array<EvidenceRef>;
  updated_at: Instant;
}
export interface MemoryCandidate {
  scope: Scope;
  kind: MemoryKind;
  tier: AttentionTier;
  claim: string;
  attribution: Array<Id>;
  confidence: number;
  inferred: boolean;
  source_refs: Array<EvidenceRef>;
  requested_restriction: Restriction;
  occurred_at: Instant;
  observed_at: Instant;
  valid_from: Instant;
  valid_to?: Instant;
}
export interface MemoryRecord {
  scope: Scope;
  kind: MemoryKind;
  tier: AttentionTier;
  claim: string;
  attribution: Array<Id>;
  confidence: number;
  inferred: boolean;
  source_refs: Array<EvidenceRef>;
  requested_restriction: Restriction;
  occurred_at: Instant;
  observed_at: Instant;
  valid_from: Instant;
  valid_to?: Instant;
  memory_id: Id;
  revision: Revision;
  status: "candidate" | "supported" | "disputed" | "superseded" | "expired";
  restriction: Restriction;
  root_source_ids: Array<Id>;
  revision_at: Instant;
  supersedes?: Id;
  deleted_at?: Instant;
}
export interface MemoryTombstone {
  memory_id: Id;
  revision: Revision;
  scope: Scope;
  status: "deleted";
  deleted_at: Instant;
}
export type MemoryView = MemoryRecord | MemoryTombstone;
export interface MemoryQuery {
  scope: Scope;
  text: string;
  use: MemoryUse;
  limit: number;
  echo_depth: number;
  echo_items: number;
  at?: Instant;
  embedding_namespace?: string;
}
export interface EvidenceItem {
  memory: MemoryRecord;
  excerpt: string;
  score: number;
  root_source_ids: Array<Id>;
  association: "direct" | "evidence_backed" | "hypothesis";
}
export interface EvidenceBundle {
  items: Array<EvidenceItem>;
  degraded: Array<"vector_unavailable" | "embedding_unavailable" | "rerank_unavailable" | "recent_only">;
  checked_at: Instant;
}
export interface CuriosityGap {
  question: string;
  permitted_observation: "evidence_search" | "evidence_inspect";
  stop_condition: "answered" | "contradicted" | "observations_exhausted";
  max_observations: number;
}
export interface ArtifactKey {
  artifact_id: Id;
  artifact_kind: "retrieval_policy" | "scoped_preference" | "procedure" | "scheduling";
  scope?: Scope;
}
export interface ArtifactRef {
  key: ArtifactKey;
  revision: Revision;
}
export interface JobSpec {
  kind: "foreground" | "deep" | "recall" | "research" | "consolidate" | "curiosity" | "critique" | "evaluate";
  scope: Scope;
  scene_epoch: Revision;
  identity_revision: Revision;
  policy_revision: Revision;
  budget: Budget;
  deadline_at: Instant;
  question: string;
  evidence_refs: Array<EvidenceRef>;
  artifact_refs: Array<ArtifactRef>;
  parent_id?: Id;
  curiosity_gap?: CuriosityGap;
}
export interface Job {
  job_id: Id;
  revision: Revision;
  spec: JobSpec;
  state: "queued" | "running" | "completed" | "cancelled" | "superseded" | "expired" | "failed";
  cancellation_requested: boolean;
  created_at: Instant;
  updated_at: Instant;
  result_summary?: string;
  error?: Error;
}
export interface ReplyDraft {
  draft_id: Id;
  revision: Revision;
  scope: Scope;
  scene_epoch: Revision;
  observed_watermark: Revision;
  identity_revision: Revision;
  policy_revision: Revision;
  evidence_refs: Array<EvidenceRef>;
  messages: Array<OutboundMessage>;
  expires_at: Instant;
  summary: string;
  reply_to?: Id;
}
export interface MessageReceipt {
  message_index: number;
  attempt_id: Id;
  state: "pending" | "sending" | "accepted" | "rejected" | "unknown" | "cancelled";
  at: Instant;
  transport_message_id?: Id;
  error?: Error;
}
export interface DeliveryIntent {
  intent_id: Id;
  revision: Revision;
  draft: ReplyDraft;
  state: "admitted" | "sending" | "delivered" | "partial" | "failed" | "unknown" | "cancelled";
  message_receipts: Array<MessageReceipt>;
  created_at: Instant;
  updated_at: Instant;
}
export interface RetrievalPolicy {
  lexical_weight: number;
  vector_weight: number;
  rrf_k: number;
  echo_depth: number;
  echo_items: number;
}
export interface ScopedPreference {
  scope: Scope;
  preference: string;
  valid_to?: Instant;
}
export interface Procedure {
  scope: Scope;
  trigger: string;
  steps: Array<string>;
  contraindications: Array<string>;
}
export interface Scheduling {
  background_delay_ms: number;
  curiosity_budget: Budget;
  critique_enabled: boolean;
}
export interface ActiveArtifact {
  key: ArtifactKey;
  revision: Revision;
  payload: RetrievalPolicy | ScopedPreference | Procedure | Scheduling;
  candidate_id?: Id;
  updated_at: Instant;
}
export interface ModelCapabilities {
  provider_id: Id;
  model_id: string;
  model_revision: string;
  streaming: boolean;
  tools: boolean;
  json_schema: boolean;
  remote_cancel: boolean;
  max_input_tokens: number;
  max_output_tokens: number;
}
export interface Usage {
  model_calls: number;
  tool_attempts: number;
  input_tokens: number;
  output_tokens: number;
  wall_ms: number;
}
export interface MetricRule {
  name: string;
  direction: "higher" | "lower";
  min_cases: number;
  min_improvement: number;
  max_regression: number;
}
export interface EvaluationManifest {
  manifest_id: Id;
  fixture_sha256: string;
  split_sha256: string;
  model: ModelCapabilities;
  seed: number;
  budget: Budget;
  baseline: ArtifactRef;
  candidate: ArtifactRef;
  evaluator_version: string;
  rules: Array<MetricRule>;
}
export interface MetricValue {
  name: string;
  baseline: number;
  candidate: number;
}
export interface EvaluationResult {
  experiment_id: Id;
  manifest_sha256: string;
  usage: Usage;
  fixture_sha256: string;
  baseline_revision: Revision;
  candidate_revision: Revision;
  sample_count: number;
  metrics: Array<MetricValue>;
  safety_failures: number;
  budget: Budget;
  eligible: boolean;
}
export interface ActivationRecord {
  previous_artifact_revision: Revision;
  limited_artifact_revision: Revision;
  activated_at: Instant;
  expires_at: Instant;
}
export interface EvolutionProposal {
  scope?: Scope;
  target: ArtifactKey;
  artifact_kind: "retrieval_policy" | "scoped_preference" | "procedure" | "scheduling";
  base_revision: Revision;
  payload: RetrievalPolicy | ScopedPreference | Procedure | Scheduling;
  evidence_refs: Array<EvidenceRef>;
  holdout_id: Id;
  summary: string;
}
export interface EvolutionCandidate {
  candidate_id: Id;
  revision: Revision;
  scope?: Scope;
  target: ArtifactKey;
  artifact_kind: "retrieval_policy" | "scoped_preference" | "procedure" | "scheduling";
  base_revision: Revision;
  payload: RetrievalPolicy | ScopedPreference | Procedure | Scheduling;
  evidence_refs: Array<EvidenceRef>;
  holdout_id: Id;
  summary: string;
  state: "proposed" | "evaluating" | "eligible" | "limited" | "promoted" | "rejected" | "rolled_back";
  evaluation?: EvaluationResult;
  activation?: ActivationRecord;
}
export interface EvolutionTransition {
  candidate_id: Id;
  expected_candidate_revision: Revision;
  target: ArtifactKey;
  expected_active_revision: Revision;
  action: "evaluate" | "record_evaluation" | "activate" | "promote" | "rollback" | "expire" | "reject";
  evaluation?: EvaluationResult;
  holdout_id?: Id;
  reason?: string;
}
export interface EvolutionTransitionResult {
  candidate: EvolutionCandidate;
  active_artifact?: ActiveArtifact;
  invalidated_jobs: number;
}
export interface StateKey {
  kind: "identity" | "evolution" | "active_artifact" | "budgets" | "experiment";
  id: Id;
  scope?: Scope;
}
export interface BudgetConfiguration {
  revision: Revision;
  model_concurrency: number;
  foreground_reserve: number;
  foreground_queue: number;
  background_queue: number;
  per_scene_queue: number;
  foreground: Budget;
  deep: Budget;
  background: Budget;
}
export interface ExperimentSpec {
  hypothesis: "h1_echo" | "h2_scenes" | "h3_curiosity" | "h4_expression" | "h5_evolution";
  holdout_id: Id;
  model_id: string;
  model_revision: string;
  seed: number;
  budget: Budget;
}
export interface ExperimentRecord {
  experiment_id: Id;
  revision: Revision;
  spec: ExperimentSpec;
  state: "queued" | "running" | "completed" | "failed" | "cancelled";
  fixture_sha256: string;
  created_at: Instant;
  updated_at: Instant;
  result?: EvaluationResult;
  error?: Error;
}
export interface StateRecord {
  kind: "identity" | "evolution" | "active_artifact" | "budgets" | "experiment";
  id: Id;
  revision: Revision;
  payload: JsonValue;
  evidence_refs: Array<EvidenceRef>;
  updated_at: Instant;
  scope?: Scope;
}
export interface AppendEventResult {
  disposition: "inserted" | "duplicate" | "conflict";
  event: NormalizedEvent;
  scene: SceneState;
}
export interface LineageEdge {
  from: Id;
  to: Id;
  relation: "source" | "supersedes" | "supports" | "contradicts" | "hypothesis";
}
export interface LineageView {
  root: MemoryView;
  nodes: Array<MemoryView>;
  edges: Array<LineageEdge>;
  truncated: boolean;
}
export interface CorrectionResult {
  previous: MemoryRecord;
  replacement: MemoryRecord;
}
export interface DeletionResult {
  memory_id: Id;
  revision: Revision;
  descendants_tombstoned: number;
  purge_state: "pending" | "complete";
  backup_policy: "pending";
}
export interface DecisionContext {
  job: Job;
  scene: SceneState;
  events: Array<NormalizedEvent>;
  identity: IdentitySnapshot;
  evidence: EvidenceBundle;
  active_artifacts: Array<ActiveArtifact>;
}
export interface CognitionResult {
  decision: ParticipationDecision;
  draft?: ReplyDraft;
  memory_proposals: Array<MemoryCandidate>;
  followups: Array<JobSpec>;
  affect: AffectState;
}
export interface JobResult {
  summary: string;
  evidence_refs: Array<EvidenceRef>;
  memory_proposals: Array<MemoryCandidate>;
  followups: Array<JobSpec>;
  evolution_candidate?: EvolutionCandidate;
}
export interface SendRequest {
  intent_id: Id;
  attempt_id: Id;
  scope: Scope;
  message_index: number;
  message: OutboundMessage;
  deadline_at: Instant;
  reply_to?: Id;
}
export interface SendOutcome {
  state: "accepted" | "rejected" | "unknown";
  transport_message_id?: Id;
  error?: Error;
}
export interface OperatorEvent {
  event_id: Id;
  revision: Revision;
  scope: Scope;
  actor_id: Id;
  recorded_at: Instant;
  action: string;
  summary: string;
  restriction: Restriction;
}
export interface EvidenceView {
  ref: EvidenceRef;
  state: "current" | "superseded" | "deleted";
  event?: NormalizedEvent;
  memory?: MemoryView;
  operator_event?: OperatorEvent;
}
export interface EvidenceSearchArgs {
  text: string;
  limit: number;
  echo_depth: number;
  echo_items: number;
}
export interface EvidenceInspectArgs {
  memory_id: Id;
}
export interface ToolCall {
  id: Id;
  name: string;
  arguments: JsonValue;
}
export interface ModelMessage {
  role: "system" | "user" | "assistant" | "tool";
  content?: string;
  tool_call_id?: Id;
  tool_calls?: Array<ToolCall>;
}
export interface ToolDefinition {
  name: string;
  description: string;
  input_schema: JsonValue;
}
export interface ModelRequest {
  request_id: Id;
  job_id: Id;
  scope: Scope;
  messages: Array<ModelMessage>;
  tools: Array<ToolDefinition>;
  response_schema: JsonValue;
  budget: Budget;
  deadline_at: Instant;
}
export interface ModelResponse {
  text: string;
  structured?: Exclude<JsonValue, null>;
  tool_calls: Array<ToolCall>;
  input_tokens: number;
  output_tokens: number;
  finish_reason: string;
}
export interface ModelDelta {
  request_id: Id;
  text: string;
  done: boolean;
}
export interface WorkerCapability {
  operation: "embed" | "rerank" | "classify";
  model_id: string;
  model_revision: string;
  dimensions: number;
  max_input_bytes: number;
  max_concurrency: number;
  ready: boolean;
}
export interface WorkerHello {
  type: "hello";
  protocol: 1;
  worker_id: Id;
  session_id: Id;
  capabilities: Array<WorkerCapability>;
}
export interface WorkerWelcome {
  type: "welcome";
  generation: Revision;
  heartbeat_interval_ms: number;
}
export interface EmbedInput {
  texts: Array<string>;
}
export interface RerankInput {
  query: string;
  documents: Array<string>;
}
export interface ClassifyInput {
  text: string;
  labels: Array<string>;
}
export interface EmbedOutput {
  vectors: Array<Array<number>>;
}
export interface RerankOutput {
  scores: Array<number>;
}
export interface LabelScore {
  label: string;
  score: number;
}
export interface ClassifyOutput {
  label: string;
  scores: Array<LabelScore>;
}
export interface WorkerRequest {
  type: "infer";
  request_id: Id;
  generation: Revision;
  operation: "embed" | "rerank" | "classify";
  model_id: string;
  model_revision: string;
  dimensions: number;
  embedding_namespace: string;
  deadline_at: Instant;
  input: EmbedInput | RerankInput | ClassifyInput;
}
export interface WorkerResult {
  type: "result";
  request_id: Id;
  generation: Revision;
  embedding_namespace: string;
  output: EmbedOutput | RerankOutput | ClassifyOutput;
}
export interface WorkerError {
  type: "error";
  request_id: Id;
  generation: Revision;
  error: Error;
}
export interface WorkerCancel {
  type: "cancel";
  request_id: Id;
  generation: Revision;
}
export interface WorkerPing {
  type: "ping" | "pong";
  session_id: Id;
  at: Instant;
}
export interface WorkerView {
  worker_id: Id;
  revision: Revision;
  state: "offline" | "connecting" | "ready" | "degraded";
  capabilities: Array<WorkerCapability>;
  active_jobs: number;
  last_seen_at: Instant;
}
export interface SessionView {
  principal_id: Id;
  role: "viewer" | "operator" | "admin";
  allowed_scenes: Array<Id>;
  policy_revision: Revision;
  csrf_token: string;
  expires_at: Instant;
}
export interface CreateJobRequest {
  scene_id: Id;
  kind: "deep" | "research" | "recall" | "consolidate" | "curiosity" | "critique";
  question: string;
  budget: Budget;
  deadline_at: Instant;
  curiosity_gap?: CuriosityGap;
}
export interface BudgetPatch {
  model_concurrency?: number;
  foreground_reserve?: number;
  foreground_queue?: number;
  background_queue?: number;
  per_scene_queue?: number;
  foreground?: Budget;
  deep?: Budget;
  background?: Budget;
}
export interface IdentityView {
  scope: Scope;
  snapshot: IdentitySnapshot;
}
export interface ControlSnapshot {
  schema_version: "1";
  generated_at: Instant;
  cursor: string;
  scenes: Array<SceneState>;
  jobs: Array<Job>;
  deliveries: Array<DeliveryIntent>;
  workers: Array<WorkerView>;
  identity: Array<IdentityView>;
  evolution?: Array<EvolutionCandidate>;
  experiments?: Array<ExperimentRecord>;
  budgets?: BudgetConfiguration;
}
export interface RefreshView {
  id: Id;
  revision: Revision;
  refresh: true;
}
export interface ProjectionEvent {
  schema_version: "1";
  event_id: Id;
  kind: "scene.updated" | "job.updated" | "delivery.updated" | "memory.updated" | "memory.deleted" | "identity.updated" | "budget.updated" | "worker.updated" | "evolution.updated" | "experiment.updated";
  aggregate_kind: "scene" | "job" | "delivery" | "memory" | "identity" | "budget" | "worker" | "evolution" | "experiment";
  aggregate_id: Id;
  revision: Revision;
  recorded_at: Instant;
  data: JsonValue;
}
export interface ProjectionBatch {
  items: Array<ProjectionEvent>;
  cursor: string;
  has_more: boolean;
}
export interface ListQuery {
  collection: "scenes" | "events" | "jobs" | "deliveries" | "identity_history" | "workers" | "evolution" | "experiments";
  limit: number;
  scene_id?: Id;
  state?: string;
  cursor?: string;
}
export interface RecordPage {
  items: Array<SceneState | NormalizedEvent | Job | DeliveryIntent | StateRecord | WorkerView | EvolutionCandidate | ExperimentRecord>;
  next_cursor?: string;
}
export interface HealthView {
  status: "ok";
}
export interface ReadyComponent {
  name: string;
  state: string;
}
export interface ReadinessView {
  status: "ready" | "degraded" | "unready";
  components: Array<ReadyComponent>;
}
export interface RevocationView {
  revoked: true;
}
export interface ReasonRequest {
  reason: string;
}
export interface CorrectionRequest {
  replacement: MemoryCandidate;
  reason: string;
}
export interface EvaluationRequest {
  holdout_id: Id;
}
export interface ActivationRequest {
  mode: "limited";
}
export interface EmptyRequest {
}
export type ResponseEnvelope<T> = { request_id: Id; data: T };
export type Page<T> = { items: T[]; next_cursor?: string };
