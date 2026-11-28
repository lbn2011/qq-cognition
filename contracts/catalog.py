"""Original v1 contract source. Generate artifacts with scripts/contracts/generate.py.
Only explicit provider/tool/state payloads use Json; every domain DTO is closed.
"""
from copy import deepcopy

DEFS = {}

def ref(name):
    return {"$ref": "#/$defs/" + name}

def string(maximum=4096, minimum=0, **extra):
    return {"type": "string", "minLength": minimum, "maxLength": maximum, **extra}

def enum(values):
    return {"type": "string", "enum": values.split("|")}

def integer(maximum=4294967295, minimum=0):
    return {"type": "integer", "minimum": minimum, "maximum": maximum}

def number(minimum=None, maximum=None):
    return {"type": "number", **({"minimum": minimum} if minimum is not None else {}), **({"maximum": maximum} if maximum is not None else {})}

def array(item, maximum=128, minimum=0, unique=False):
    return {"type": "array", "items": item, "minItems": minimum, "maxItems": maximum, **({"uniqueItems": True} if unique else {})}

def obj(fields, optional=()):
    return {"type": "object", "additionalProperties": False, "properties": fields, "required": [key for key in fields if key not in optional]}

def define(name, fields, optional=(), **extra):
    DEFS[name] = {**obj(fields, optional), **extra}
    return ref(name)

def extend(name, base, fields, optional=()):
    value = deepcopy(DEFS[base])
    value["properties"].update(fields)
    value["required"] += [key for key in fields if key not in optional]
    DEFS[name] = value
    return ref(name)

ID = ref("Id")
REV = ref("Revision")
TIME = ref("Instant")
BOOL = {"type": "boolean"}
SHA = string(64, 64, pattern="^[0-9a-f]{64}$")
OPAQUE = string(4096, 1)
DEFS["Id"] = string(192, 1, pattern=r"^[A-Za-z0-9:_./-]+$")
# 20-digit numbers are bounded lexicographically as well as by canonical syntax.
DEFS["Revision"] = {"type": "string", "pattern": r"^(0|[1-9][0-9]{0,19})$", "maxLength": 20, "format": "uint64"}
DEFS["Instant"] = {"type": "string", "format": "date-time", "pattern": "Z$"}
DEFS["MemoryKind"] = enum("raw_event|episode|attributed_fact|relationship_belief|procedure|commitment|reflection|unresolved_question")
DEFS["AttentionTier"] = enum("resident|active|archive")
DEFS["MemoryStatus"] = enum("candidate|supported|disputed|superseded|expired|deleted")
DEFS["MemoryUse"] = enum("recall|generation|relationship|consolidation|evaluation")
define("Error", {"code": string(64, 1), "message": string(512), "retryable": BOOL, "current_revision": REV}, ["current_revision"])
define("ApiError", {"request_id": ID, "error": ref("Error")})
define("Scope", {"account_id": ID, "scene_id": ID}, format="qq-scope")
define("EvidenceRef", {"kind": enum("event|memory|operator_event"), "id": ID, "revision": REV})
REFS = array(ref("EvidenceRef"), 32)
define("Restriction", {"allowed_audiences": array(ID, 128, unique=True), "allowed_uses": array(ref("MemoryUse"), 5, 1, True)})
define("AuthContext", {"principal_id": ID, "role": enum("viewer|operator|admin"), "allowed_scenes": array(ID, 1024, unique=True), "policy_revision": REV})
define("OwnerLease", {"instance_id": ID, "fence": REV, "expires_at": TIME})
define("CommandContext", {"owner": ref("OwnerLease"), "auth": ref("AuthContext"), "request_id": ID, "idempotency_key": ID, "fingerprint": SHA, "deadline_at": TIME})
define("Segment", {"type": enum("text|mention|image|reply|unsupported"), "text": string(2000), "target_id": ID, "media_ref": ID}, ["target_id", "media_ref"], allOf=[
    {"if": {"properties": {"type": {"const": "text"}}}, "then": {"properties": {"text": {"minLength": 1}}}},
    {"if": {"properties": {"type": {"enum": ["mention", "reply"]}}}, "then": {"required": ["target_id"]}},
    {"if": {"properties": {"type": {"const": "image"}}}, "then": {"required": ["media_ref"]}}])
define("IngressEvent", {"event_id": ID, "event_kind": enum("message|message_recalled|unsupported"), "platform": enum("onebot11|operator|fixture"), "account_id": ID, "transport_id": ID, "identity_strength": enum("strong|weak"), "scope": ref("Scope"), "scene_kind": enum("private|group"), "author_id": ID, "occurred_at": TIME, "received_at": TIME, "segments": array(ref("Segment"), 32), "payload_sha256": SHA, "reply_to": ID, "retracts": ID}, ["reply_to", "retracts"])
extend("NormalizedEvent", "IngressEvent", {"revision": REV, "sequence": REV})
define("PlatformIdentity", {"platform": string(32, 1), "account_id": ID, "user_id": ID})
define("Person", {"person_id": ID, "revision": REV, "platform_identities": array(ref("PlatformIdentity"), 128)})
define("Budget", {"max_model_calls": integer(16), "max_input_tokens": integer(65536), "max_output_tokens": integer(16384), "max_tool_attempts": integer(8), "max_children": integer(4), "max_depth": integer(2), "max_wall_ms": integer(120000, 1)})
POLICY = {"proactive_paused": BOOL, "min_speak_interval_ms": integer(3600000), "foreground": ref("Budget"), "deep": ref("Budget"), "background": ref("Budget")}
define("ScenePolicy", {"revision": REV, **POLICY})
define("ScenePolicyPatch", POLICY, POLICY.keys(), minProperties=1)
define("AffectState", {"valence": number(-1, 1), "arousal": number(0, 1), "confidence": number(0, 1), "updated_at": TIME, "half_life_ms": integer(86400000, 60000), "evidence_refs": array(ref("EvidenceRef"), 16)})
define("ParticipationDecision", {"action": enum("observe|investigate|speak"), "reason_codes": array(enum("direct_address|commitment|topic_interest|cooldown|no_relevance|paused|budget|uncertain|unsafe_source"), 16), "summary": string(240), "evidence_refs": array(ref("EvidenceRef"), 16)})
define("OutboundMessage", {"segments": array(ref("Segment"), 32, 1)})
define("SpeechRecord", {"intent_id": ID, "message_index": integer(2), "outcome": enum("accepted|unknown"), "recorded_at": TIME, "message": ref("OutboundMessage"), "content_state": enum("visible|redacted")}, ["message"], allOf=[{"if": {"properties": {"content_state": {"const": "redacted"}}}, "then": {"not": {"required": ["message"]}}, "else": {"required": ["message"]}}])
define("SpeechActivity", {"recent": array(ref("SpeechRecord"), 16), "last_accepted_at": TIME, "last_unknown_at": TIME, "cooldown_until": TIME}, ["last_accepted_at", "last_unknown_at", "cooldown_until"])
define("SceneState", {"scope": ref("Scope"), "scene_kind": enum("private|group"), "revision": REV, "epoch": REV, "watermark": REV, "policy": ref("ScenePolicy"), "affect": ref("AffectState"), "activity": ref("SpeechActivity"), "last_decision": ref("ParticipationDecision"), "queued_jobs": integer()}, ["last_decision"])
define("IdentitySnapshot", {"revision": REV, "core_rules": array(string(), 32), "interests": array(string(), 16), "expression_preferences": array(string(), 16), "commitment_refs": REFS, "relationship_refs": array(ref("EvidenceRef"), 64), "updated_at": TIME})
define("MemoryCandidate", {"scope": ref("Scope"), "kind": ref("MemoryKind"), "tier": ref("AttentionTier"), "claim": string(8192, 1), "attribution": array(ID, 16), "confidence": number(0, 1), "inferred": BOOL, "source_refs": array(ref("EvidenceRef"), 32, 1), "requested_restriction": ref("Restriction"), "occurred_at": TIME, "observed_at": TIME, "valid_from": TIME, "valid_to": TIME}, ["valid_to"])
extend("MemoryRecord", "MemoryCandidate", {"memory_id": ID, "revision": REV, "status": {**enum("candidate|supported|disputed|superseded|expired"), "x-cpp-type": "MemoryStatus"}, "restriction": ref("Restriction"), "root_source_ids": array(ID, 1024, unique=True), "revision_at": TIME, "supersedes": ID, "deleted_at": TIME}, ["supersedes", "deleted_at"])
define("MemoryTombstone", {"memory_id": ID, "revision": REV, "scope": ref("Scope"), "status": {"const": "deleted", "type": "string"}, "deleted_at": TIME})
DEFS["MemoryView"] = {"oneOf": [ref("MemoryRecord"), ref("MemoryTombstone")]}
define("MemoryQuery", {"scope": ref("Scope"), "text": string(4096), "use": ref("MemoryUse"), "limit": integer(32, 1), "echo_depth": integer(2), "echo_items": integer(16), "at": TIME, "embedding_namespace": string(128, 1)}, ["at", "embedding_namespace"])
define("EvidenceItem", {"memory": ref("MemoryRecord"), "excerpt": string(2048), "score": number(), "root_source_ids": array(ID, 1024, unique=True), "association": enum("direct|evidence_backed|hypothesis")})
define("EvidenceBundle", {"items": array(ref("EvidenceItem"), 32), "degraded": array(enum("vector_unavailable|embedding_unavailable|rerank_unavailable|recent_only"), 4, unique=True), "checked_at": TIME})
define("CuriosityGap", {"question": string(1024, 1), "permitted_observation": enum("evidence_search|evidence_inspect"), "stop_condition": enum("answered|contradicted|observations_exhausted"), "max_observations": integer(4, 1)})
define("ArtifactKey", {"artifact_id": ID, "artifact_kind": enum("retrieval_policy|scoped_preference|procedure|scheduling"), "scope": ref("Scope")}, ["scope"], allOf=[{"if": {"properties": {"artifact_kind": {"enum": ["scoped_preference", "procedure"]}}}, "then": {"required": ["scope"]}}])
define("ArtifactRef", {"key": ref("ArtifactKey"), "revision": REV})
ARTIFACTS = array(ref("ArtifactRef"), 16)
CURIOSITY = [{"if": {"properties": {"kind": {"const": "curiosity"}}}, "then": {"required": ["curiosity_gap"]}, "else": {"not": {"required": ["curiosity_gap"]}}}]
define("JobSpec", {"kind": enum("foreground|deep|recall|research|consolidate|curiosity|critique|evaluate"), "scope": ref("Scope"), "scene_epoch": REV, "identity_revision": REV, "policy_revision": REV, "budget": ref("Budget"), "deadline_at": TIME, "question": string(4096), "evidence_refs": REFS, "artifact_refs": ARTIFACTS, "parent_id": ID, "curiosity_gap": ref("CuriosityGap")}, ["parent_id", "curiosity_gap"], allOf=CURIOSITY)
define("Job", {"job_id": ID, "revision": REV, "spec": ref("JobSpec"), "state": enum("queued|running|completed|cancelled|superseded|expired|failed"), "cancellation_requested": BOOL, "created_at": TIME, "updated_at": TIME, "result_summary": string(1024), "error": ref("Error")}, ["result_summary", "error"])
define("ReplyDraft", {"draft_id": ID, "revision": REV, "scope": ref("Scope"), "scene_epoch": REV, "observed_watermark": REV, "identity_revision": REV, "policy_revision": REV, "evidence_refs": REFS, "messages": array(ref("OutboundMessage"), 3, 1), "expires_at": TIME, "summary": string(240), "reply_to": ID}, ["reply_to"])
define("MessageReceipt", {"message_index": integer(2), "attempt_id": ID, "state": enum("pending|sending|accepted|rejected|unknown|cancelled"), "at": TIME, "transport_message_id": ID, "error": ref("Error")}, ["transport_message_id", "error"], allOf=[{"if": {"properties": {"state": {"const": "accepted"}}}, "then": {"required": ["transport_message_id"]}}])
define("DeliveryIntent", {"intent_id": ID, "revision": REV, "draft": ref("ReplyDraft"), "state": enum("admitted|sending|delivered|partial|failed|unknown|cancelled"), "message_receipts": array(ref("MessageReceipt"), 3, 1), "created_at": TIME, "updated_at": TIME})
define("RetrievalPolicy", {"lexical_weight": number(0, 1), "vector_weight": number(0, 1), "rrf_k": integer(1000, 1), "echo_depth": integer(2), "echo_items": integer(16)}, anyOf=[{"properties": {"lexical_weight": {"exclusiveMinimum": 0}}}, {"properties": {"vector_weight": {"exclusiveMinimum": 0}}}])
define("ScopedPreference", {"scope": ref("Scope"), "preference": string(1024, 1), "valid_to": TIME}, ["valid_to"])
define("Procedure", {"scope": ref("Scope"), "trigger": string(512, 1), "steps": array(string(1024, 1), 8, 1), "contraindications": array(string(1024), 8)})
define("Scheduling", {"background_delay_ms": integer(3600000, 1000), "curiosity_budget": ref("Budget"), "critique_enabled": BOOL})
ARTIFACT_TYPES = {"retrieval_policy": "RetrievalPolicy", "scoped_preference": "ScopedPreference", "procedure": "Procedure", "scheduling": "Scheduling"}
PAYLOAD = {"oneOf": [ref(n) for n in ARTIFACT_TYPES.values()], "x-cpp-type": "Json"}
define("ActiveArtifact", {"key": ref("ArtifactKey"), "revision": REV, "payload": PAYLOAD, "candidate_id": ID, "updated_at": TIME}, ["candidate_id"])
define("ModelCapabilities", {"provider_id": ID, "model_id": string(256, 1), "model_revision": string(256, 1), "streaming": BOOL, "tools": BOOL, "json_schema": BOOL, "remote_cancel": BOOL, "max_input_tokens": integer(), "max_output_tokens": integer()})
define("Usage", {"model_calls": integer(), "tool_attempts": integer(), "input_tokens": integer(), "output_tokens": integer(), "wall_ms": integer()})
define("MetricRule", {"name": string(128, 1), "direction": enum("higher|lower"), "min_cases": integer(4294967295, 1), "min_improvement": number(0), "max_regression": number(0)})
define("EvaluationManifest", {"manifest_id": ID, "fixture_sha256": SHA, "split_sha256": SHA, "model": ref("ModelCapabilities"), "seed": integer(), "budget": ref("Budget"), "baseline": ref("ArtifactRef"), "candidate": ref("ArtifactRef"), "evaluator_version": string(128, 1), "rules": array(ref("MetricRule"), 128, 1)})
define("MetricValue", {"name": string(128, 1), "baseline": number(), "candidate": number()})
define("EvaluationResult", {"experiment_id": ID, "manifest_sha256": SHA, "usage": ref("Usage"), "fixture_sha256": SHA, "baseline_revision": REV, "candidate_revision": REV, "sample_count": integer(4294967295, 1), "metrics": array(ref("MetricValue"), 128, 1), "safety_failures": integer(), "budget": ref("Budget"), "eligible": BOOL})
define("ActivationRecord", {"previous_artifact_revision": REV, "limited_artifact_revision": REV, "activated_at": TIME, "expires_at": TIME})
CANDIDATE = {"scope": ref("Scope"), "target": ref("ArtifactKey"), "artifact_kind": enum("retrieval_policy|scoped_preference|procedure|scheduling"), "base_revision": REV, "payload": PAYLOAD, "evidence_refs": array(ref("EvidenceRef"), 32, 1), "holdout_id": ID, "summary": string(1024)}
define("EvolutionProposal", CANDIDATE, ["scope"])
define("EvolutionCandidate", {"candidate_id": ID, "revision": REV, **CANDIDATE, "state": enum("proposed|evaluating|eligible|limited|promoted|rejected|rolled_back"), "evaluation": ref("EvaluationResult"), "activation": ref("ActivationRecord")}, ["scope", "evaluation", "activation"])
define("EvolutionTransition", {"candidate_id": ID, "expected_candidate_revision": REV, "target": ref("ArtifactKey"), "expected_active_revision": REV, "action": enum("evaluate|record_evaluation|activate|promote|rollback|expire|reject"), "evaluation": ref("EvaluationResult"), "holdout_id": ID, "reason": string(512)}, ["evaluation", "holdout_id", "reason"])
define("EvolutionTransitionResult", {"candidate": ref("EvolutionCandidate"), "active_artifact": ref("ActiveArtifact"), "invalidated_jobs": integer()}, ["active_artifact"])
STATEKINDS = enum("identity|evolution|active_artifact|budgets|experiment")
define("StateKey", {"kind": STATEKINDS, "id": ID, "scope": ref("Scope")}, ["scope"])
define("StateRecord", {"kind": STATEKINDS, "id": ID, "revision": REV, "payload": {"x-cpp-type": "Json"}, "evidence_refs": REFS, "updated_at": TIME, "scope": ref("Scope")}, ["scope"])
define("AppendEventResult", {"disposition": enum("inserted|duplicate|conflict"), "event": ref("NormalizedEvent"), "scene": ref("SceneState")})
define("LineageEdge", {"from": ID, "to": ID, "relation": enum("source|supersedes|supports|contradicts|hypothesis")})
define("LineageView", {"root": ref("MemoryView"), "nodes": array(ref("MemoryView"), 128), "edges": array(ref("LineageEdge"), 256), "truncated": BOOL})
define("CorrectionResult", {"previous": ref("MemoryRecord"), "replacement": ref("MemoryRecord")})
define("DeletionResult", {"memory_id": ID, "revision": REV, "descendants_tombstoned": integer(), "purge_state": enum("pending|complete"), "backup_policy": enum("pending")})
define("DecisionContext", {"job": ref("Job"), "scene": ref("SceneState"), "events": array(ref("NormalizedEvent"), 32), "identity": ref("IdentitySnapshot"), "evidence": ref("EvidenceBundle"), "active_artifacts": array(ref("ActiveArtifact"), 16)})
define("CognitionResult", {"decision": ref("ParticipationDecision"), "draft": ref("ReplyDraft"), "memory_proposals": array(ref("MemoryCandidate"), 8), "followups": array(ref("JobSpec"), 4), "affect": ref("AffectState")}, ["draft"])
define("JobResult", {"summary": string(1024), "evidence_refs": REFS, "memory_proposals": array(ref("MemoryCandidate"), 8), "followups": array(ref("JobSpec"), 4), "evolution_candidate": ref("EvolutionCandidate")}, ["evolution_candidate"])
define("SendRequest", {"intent_id": ID, "attempt_id": ID, "scope": ref("Scope"), "message_index": integer(2), "message": ref("OutboundMessage"), "deadline_at": TIME, "reply_to": ID}, ["reply_to"])
define("SendOutcome", {"state": enum("accepted|rejected|unknown"), "transport_message_id": ID, "error": ref("Error")}, ["transport_message_id", "error"], allOf=[{"if": {"properties": {"state": {"const": "accepted"}}}, "then": {"required": ["transport_message_id"]}}])
define("OperatorEvent", {"event_id": ID, "revision": REV, "scope": ref("Scope"), "actor_id": ID, "recorded_at": TIME, "action": string(128), "summary": string(1024), "restriction": ref("Restriction")})
define("EvidenceView", {"ref": ref("EvidenceRef"), "state": enum("current|superseded|deleted"), "event": ref("NormalizedEvent"), "memory": ref("MemoryView"), "operator_event": ref("OperatorEvent")}, ["event", "memory", "operator_event"])
# Provider payloads remain bounded by parse_document plus the explicit call schemas.
JSON = {"x-cpp-type": "Json"}
define("EvidenceSearchArgs", {"text": string(4096), "limit": integer(32, 1), "echo_depth": integer(2), "echo_items": integer(16)})
define("EvidenceInspectArgs", {"memory_id": ID})
define("ToolCall", {"id": ID, "name": string(64, 1, pattern=r"^[A-Za-z0-9_-]{1,64}$"), "arguments": JSON})
define("ModelMessage", {"role": enum("system|user|assistant|tool"), "content": string(1048576), "tool_call_id": ID, "tool_calls": array(ref("ToolCall"), 2, 1)}, ["content", "tool_call_id", "tool_calls"], allOf=[{"if": {"properties": {"role": {"const": "assistant"}}}, "then": {"anyOf": [{"required": ["content"]}, {"required": ["tool_calls"]}]}, "else": {"required": ["content"]}}, {"if": {"properties": {"role": {"const": "tool"}}}, "then": {"required": ["tool_call_id"]}, "else": {"not": {"required": ["tool_call_id"]}}}])
define("ToolDefinition", {"name": string(64, 1, pattern=r"^[A-Za-z0-9_-]{1,64}$"), "description": string(4096), "input_schema": JSON})
define("ModelRequest", {"request_id": ID, "job_id": ID, "scope": ref("Scope"), "messages": array(ref("ModelMessage"), 128, 1), "tools": array(ref("ToolDefinition"), 2), "response_schema": JSON, "budget": ref("Budget"), "deadline_at": TIME})
define("ModelResponse", {"text": string(1048576), "structured": {"x-cpp-type": "Json", "not": {"type": "null"}}, "tool_calls": array(ref("ToolCall"), 2), "input_tokens": integer(), "output_tokens": integer(), "finish_reason": string(128)}, ["structured"])
define("ModelDelta", {"request_id": ID, "text": string(1048576), "done": BOOL})
define("WorkerCapability", {"operation": enum("embed|rerank|classify"), "model_id": string(256, 1), "model_revision": string(256, 1), "dimensions": integer(65536), "max_input_bytes": integer(65536, 1), "max_concurrency": integer(4, 1), "ready": BOOL}, allOf=[{"if": {"properties": {"operation": {"const": "embed"}}}, "then": {"properties": {"dimensions": {"minimum": 1}}}, "else": {"properties": {"dimensions": {"const": 0}}}}])
define("WorkerHello", {"type": enum("hello"), "protocol": {"type": "integer", "const": 1}, "worker_id": ID, "session_id": ID, "capabilities": array(ref("WorkerCapability"), 16)})
define("WorkerWelcome", {"type": enum("welcome"), "generation": REV, "heartbeat_interval_ms": integer(15000, 15000)})
define("EmbedInput", {"texts": array(string(65536), 16, 1)})
define("RerankInput", {"query": string(65536), "documents": array(string(65536), 32, 1)})
define("ClassifyInput", {"text": string(65536), "labels": array(string(256, 1), 16, 1, True)})
define("EmbedOutput", {"vectors": array(array(number(), 65536, 1), 16, 1)})
define("RerankOutput", {"scores": array(number(), 32, 1)})
define("LabelScore", {"label": string(256, 1), "score": number(0, 1)})
define("ClassifyOutput", {"label": string(256, 1), "scores": array(ref("LabelScore"), 16, 1)})
define("WorkerRequest", {"type": enum("infer"), "request_id": ID, "generation": REV, "operation": enum("embed|rerank|classify"), "model_id": string(256, 1), "model_revision": string(256, 1), "dimensions": integer(65536), "embedding_namespace": string(68, 68, pattern="^emb_[0-9a-f]{64}$"), "deadline_at": TIME, "input": {"oneOf": [ref("EmbedInput"), ref("RerankInput"), ref("ClassifyInput")], "x-cpp-type": "Json"}})
define("WorkerResult", {"type": enum("result"), "request_id": ID, "generation": REV, "embedding_namespace": string(68, 68, pattern="^emb_[0-9a-f]{64}$"), "output": {"oneOf": [ref("EmbedOutput"), ref("RerankOutput"), ref("ClassifyOutput")], "x-cpp-type": "Json"}})
define("WorkerError", {"type": enum("error"), "request_id": ID, "generation": REV, "error": ref("Error")})
define("WorkerCancel", {"type": enum("cancel"), "request_id": ID, "generation": REV})
define("WorkerPing", {"type": enum("ping|pong"), "session_id": ID, "at": TIME})
define("WorkerView", {"worker_id": ID, "revision": REV, "state": enum("offline|connecting|ready|degraded"), "capabilities": array(ref("WorkerCapability"), 16), "active_jobs": integer(), "last_seen_at": TIME})
define("SessionView", {"principal_id": ID, "role": enum("viewer|operator|admin"), "allowed_scenes": array(ID, 1024, unique=True), "policy_revision": REV, "csrf_token": string(256, 32), "expires_at": TIME})
define("CreateJobRequest", {"scene_id": ID, "kind": enum("deep|research|recall|consolidate|curiosity|critique"), "question": string(4096), "budget": ref("Budget"), "deadline_at": TIME, "curiosity_gap": ref("CuriosityGap")}, ["curiosity_gap"], allOf=CURIOSITY)
BUDGETCONFIG = {"model_concurrency": integer(16, 1), "foreground_reserve": integer(16, 1), "foreground_queue": integer(1024, 1), "background_queue": integer(1024, 1), "per_scene_queue": integer(1024, 1), "foreground": ref("Budget"), "deep": ref("Budget"), "background": ref("Budget")}
define("BudgetConfiguration", {"revision": REV, **BUDGETCONFIG}, format="qq-budget")
define("BudgetPatch", BUDGETCONFIG, BUDGETCONFIG.keys(), minProperties=1, format="qq-budget")
define("ExperimentSpec", {"hypothesis": enum("h1_echo|h2_scenes|h3_curiosity|h4_expression|h5_evolution"), "holdout_id": ID, "model_id": string(256, 1), "model_revision": string(256, 1), "seed": integer(), "budget": ref("Budget")})
define("ExperimentRecord", {"experiment_id": ID, "revision": REV, "spec": ref("ExperimentSpec"), "state": enum("queued|running|completed|failed|cancelled"), "fixture_sha256": SHA, "created_at": TIME, "updated_at": TIME, "result": ref("EvaluationResult"), "error": ref("Error")}, ["result", "error"])
define("IdentityView", {"scope": ref("Scope"), "snapshot": ref("IdentitySnapshot")})
define("ControlSnapshot", {"schema_version": enum("1"), "generated_at": TIME, "cursor": OPAQUE, "scenes": array(ref("SceneState"), 100), "jobs": array(ref("Job"), 100), "deliveries": array(ref("DeliveryIntent"), 100), "workers": array(ref("WorkerView"), 100), "identity": array(ref("IdentityView"), 100), "evolution": array(ref("EvolutionCandidate"), 100), "experiments": array(ref("ExperimentRecord"), 100), "budgets": ref("BudgetConfiguration")}, ["evolution", "experiments", "budgets"])
define("RefreshView", {"id": ID, "revision": REV, "refresh": {"type": "boolean", "const": True}})
PROJECTIONS = {"scene": "SceneState", "job": "Job", "delivery": "DeliveryIntent", "memory": "MemoryView", "identity": "IdentityView", "budget": "BudgetConfiguration", "worker": "WorkerView", "evolution": "EvolutionCandidate", "experiment": "ExperimentRecord"}
define("ProjectionEvent", {"schema_version": enum("1"), "event_id": ID, "kind": enum("scene.updated|job.updated|delivery.updated|memory.updated|memory.deleted|identity.updated|budget.updated|worker.updated|evolution.updated|experiment.updated"), "aggregate_kind": enum("|".join(PROJECTIONS)), "aggregate_id": ID, "revision": REV, "recorded_at": TIME, "data": {"x-cpp-type": "Json"}})
define("ProjectionBatch", {"items": array(ref("ProjectionEvent"), 100), "cursor": OPAQUE, "has_more": BOOL})
define("ListQuery", {"collection": enum("scenes|events|jobs|deliveries|identity_history|workers|evolution|experiments"), "limit": integer(100, 1), "scene_id": ID, "state": string(64), "cursor": OPAQUE}, ["scene_id", "state", "cursor"])
define("RecordPage", {"items": array({"oneOf": [ref(n) for n in ["SceneState", "NormalizedEvent", "Job", "DeliveryIntent", "StateRecord", "WorkerView", "EvolutionCandidate", "ExperimentRecord"]], "x-cpp-type": "Json"}, 100), "next_cursor": OPAQUE}, ["next_cursor"])
define("HealthView", {"status": enum("ok")})
define("ReadyComponent", {"name": string(128), "state": string(64)})
define("ReadinessView", {"status": enum("ready|degraded|unready"), "components": array(ref("ReadyComponent"), 32)})
define("RevocationView", {"revoked": {"type": "boolean", "const": True}})
define("ReasonRequest", {"reason": string(512)})
define("CorrectionRequest", {"replacement": ref("MemoryCandidate"), "reason": string(512)})
define("EvaluationRequest", {"holdout_id": ID})
define("ActivationRequest", {"mode": enum("limited")})
define("EmptyRequest", {})
# Cross-field variants are also expressed in the schema, not only C++ checks.
for kind, dto in PROJECTIONS.items():
    DEFS["ProjectionEvent"].setdefault("allOf", []).append({"if": {"properties": {"aggregate_kind": {"const": kind}}}, "then": {"properties": {"data": {"oneOf": [ref(dto), ref("RefreshView")]}, "kind": {"enum": [kind + ".updated"] + (["memory.deleted"] if kind == "memory" else [])}}}})
for kind, dto in {"identity": "IdentitySnapshot", "evolution": "EvolutionCandidate", "active_artifact": "ActiveArtifact", "budgets": "BudgetConfiguration", "experiment": "ExperimentRecord"}.items():
    DEFS["StateRecord"].setdefault("allOf", []).append({"if": {"properties": {"kind": {"const": kind}}}, "then": {"properties": {"payload": ref(dto)}}})
for name in ["EvolutionCandidate", "EvolutionProposal"]:
    for kind, dto in ARTIFACT_TYPES.items():
        DEFS[name].setdefault("allOf", []).append({"if": {"properties": {"artifact_kind": {"const": kind}}}, "then": {"properties": {"payload": ref(dto), "target": {"properties": {"artifact_kind": {"const": kind}}}}}})
for kind, dto in ARTIFACT_TYPES.items():
    DEFS["ActiveArtifact"].setdefault("allOf", []).append({"if": {"properties": {"key": {"properties": {"artifact_kind": {"const": kind}}}}}, "then": {"properties": {"payload": ref(dto)}}})
for operation, dto in {"embed": "EmbedInput", "rerank": "RerankInput", "classify": "ClassifyInput"}.items():
    DEFS["WorkerRequest"].setdefault("allOf", []).append({"if": {"properties": {"operation": {"const": operation}}}, "then": {"properties": {"input": ref(dto)}}})
for kind in ["event", "memory", "operator_event"]:
    matching = {"required": [kind], "not": {"anyOf": [{"required": [other]} for other in ["event", "memory", "operator_event"] if other != kind]}}
    alternatives = [matching]
    if kind != "memory":
        matching["properties"] = {"state": {"enum": ["current", "superseded"]}}
        alternatives.append({"properties": {"state": {"const": "deleted"}}, "not": {"anyOf": [{"required": [other]} for other in ["event", "memory", "operator_event"]]}})
    DEFS["EvidenceView"].setdefault("allOf", []).append({"if": {"properties": {"ref": {"properties": {"kind": {"const": kind}}}}}, "then": {"oneOf": alternatives}})

SCHEMA = {"$schema": "https://json-schema.org/draft/2020-12/schema", "$id": "urn:qq-cognition:v1", "$defs": DEFS}
