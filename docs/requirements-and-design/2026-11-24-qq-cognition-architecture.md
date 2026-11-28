# QQ Cognition — Research Architecture

> Date: 2026-11-24. Updated: 2026-11-28. Status: **approved research architecture; implementation authorized**. Exact executable contracts are in [the November 28 API design](2026-11-28-qq-cognition-api-design.md).
>
> **[Decided, approval note 2026-11-28]** The human approved construction and explicitly started development, including isolated branches/worktrees, GitHub Actions and independently reviewed main merges. This supersedes obsolete proposal/second-approval wording below. Deployment, live QQ sends, host database installation and autonomous code/weight/permission changes are not authorized.
>
> **[Decided, user confirmed 2026-11-24]** C++ backend; React + TypeScript frontend; group friends and private conversation; participation driven by interest and context; cloud model APIs plus local small models; backend and databases on a server, local inference on Windows 10 22H2, i5-1135G7 / Iris Xe / 16 GB RAM; unified personality and person recognition with scene-scoped experiences. The user requested a fusion of the three presented architecture routes.
>
> **[Decided 2026-11-28]** C++20/React TypeScript fusion, NapCat/OneBot 11, MongoDB + Qdrant development implementations behind replaceable interfaces, bounded low-risk artifact evolution and authenticated control API. **[Pending]** Production hosting/sizing, gateway release/account/media policy, provider/models, numeric SLOs, actual Windows hardware measurements, retention/backups/admin visibility, indirect private-derived influence and project licensing. No performance or model compatibility measurements have been run.

## 1. Intent and completion criteria

Build a research framework for a socially situated QQ participant: it can observe, remain silent, join a conversation, remember an experience, revise an incorrect belief, pursue an unresolved question and maintain a recognizable personality. Fast conversational responses and deeper reasoning must coexist without every message invoking a committee or every thought becoming a public message.

This document delivers an evidence-backed architecture and falsifiable experiments. It does not claim AGI, consciousness, faithful neural Nested Learning, or proven long-term personality growth. Executable implementation acceptance uses hosted tests and independent review. Actual hardware fit and longitudinal research findings remain separate follow-ups; they do not revoke development authorization.

Anti-formulaic behavior means responses depend on the actual conversation and remembered evidence. The supplied negative examples show repeated emotional affirmations, stock metaphors and roleplay narration; a banned-word list alone would merely move the repetition elsewhere. Evaluate longitudinal repetition, relevance, proportionate affect, grounded recollection and natural silence. Do not reward arbitrary variation at the expense of correctness.

## 2. Reference state and evidence

Cloned reference snapshots:

| Project | Commit | Relevant contribution | Limitation |
|---|---|---|---|
| Cortico | cba606f6aa9f5d56af033529cfc652fda9918709 | Neutral event/runtime core; Persona/Memory/World separation; persistent main-session identity; handoff and background dreams | TypeScript implementation; file-based memory tiers do not establish vector memory or parameter learning |
| MaiBot | edf42446f123149c57fc79765dd5a8b004b8524c | Participation scheduling, interruptible planning, reply generation and delivery receipts, proactive intents | Static source review does not establish exactly-once delivery or performance |
| AstrBot | 841295fa938d2cd028b9e0cb832f293c5c5c0d4b | Platform adapters, pipeline stages, runtime/session handles, tools and temporary knowledge injection | Plugin/runtime paths do not all share the same isolation guarantees |

Cortico's `Dream.schedule(snapshot)` serializes dream jobs; its dream fork trims context and produces an emergence result. Serial dreams alone do not prove exclusion against main-session memory writes. Resident files enter context fully, active files contribute names, archived files contribute a count. These are useful attention tiers, distinct from episodic/semantic memory types.

MaiBot's path is receive gateway → chat receive → stored message and registration → scene scheduler → interruptible planner → reply generator → platform send → receipt and memory writeback. Entering a planner does not guarantee speaking. AstrBot's path is adapter → EventBus → wake/policy/process stages → agent runtime → renderer/send. Native session locks must not be generalized to arbitrary plugin handlers.

The supplied historical document index is a discovery aid, not a specification for this new project. Historical scope and control-direction decisions are not inherited automatically.

### 2.1 Gaps

| ID | Evidence / existing pattern | New requirement |
|---|---|---|
| D1 | Main-session continuity and handoff | Unified identity across concurrently active scenes without one globally blocking chat session |
| D2 | Interruptible planning and receipts | Bounded fast/deep execution, stale-result rejection and explicit delivery uncertainty |
| D3 | File tiers, vector retrieval, temporary RAG | Composable memory types, provenance, temporal correction and scene-safe associations |
| D4 | Scheduled dreams and proactive intents | Continuous but bounded curiosity, background reflection and measurable learning |
| D5 | Plugins and agent tools | Selective multi-agent collaboration with one authoritative state owner |
| D6 | General model-generated social language | Evidence-based, longitudinal evaluation of naturalness and personality continuity |
| D7 | External model calls | Remote Windows inference worker with capability negotiation and offline fallback |

## 3. Fusion architecture — approved for implementation

```mermaid
flowchart TD
    QQ[QQ adapter] --> Ingress[Normalize and persist events]
    Ingress --> Scene[Per-scene actor and participation]
    Scene --> Foreground[Foreground cognition]
    Foreground --> Draft[Reply draft]
    Draft --> Commit[Delivery gate and outbox]
    Commit --> QQ
    Identity[Versioned identity and relationship state] --> Foreground
    Memory[Memory query and evidence service] --> Foreground
    Foreground --> Jobs[Bounded cognitive job scheduler]
    Jobs --> Specialists[Research / recall / reflection specialists]
    Specialists --> Candidates[Candidate results with provenance]
    Candidates --> Validate[Validate and commit]
    Validate --> Identity
    Validate --> Memory
    Cloud[Model API adapters] --- Foreground
    Cloud --- Specialists
    Local[Windows inference worker] --- Memory
    Local --- Scene
    UI[React TS control and observability] --- Control[Command API and event projections]
    Control --- Jobs
    Control --- Memory
```

### 3.1 One identity, multiple scene workspaces (D1/D5)

A logical main mind owns identity policy, relationships and commitments. This is not one mutable LLM transcript shared by all groups. Each scene has an actor-owned working context and monotonically increasing turn epoch. Shared identity is read as a versioned snapshot; proposed changes go through a separate serialized commit service. Slow reasoning must not hold a global identity lock.

Stable personality commitments change slowly; relationship beliefs change with evidence; transient affect may change quickly. Scene-specific affect is separated from global mood to avoid one hostile group mechanically contaminating every private conversation. Personality is not only prompt adjectives: it includes recurring interests, expression preferences, commitments, uncertainty and learned interaction strategies.

Workers return proposals. They cannot overwrite identity, write authoritative facts directly or send QQ messages. A principal decision owner chooses actions. At most one delivery path externalizes an accepted draft.

### 3.2 Foreground, deep work and background (D2/D4)

The foreground receives a batch of recent events and a compact, permission-filtered context. Participation considers direct address, relevance to ongoing commitments, social opportunity, topic interest, recent speaking frequency and estimated interruption cost. Rules enforce budgets; models supply semantic judgments. Observation, investigation and speaking are different actions.

A simple exchange can use one cloud generation after inexpensive retrieval. A complex question can wait for a deeper run; do not require empty acknowledgments or premature answers. New messages may supersede a draft or supplement its context. Meaningful, already-delivered content cannot be rolled back by cancellation.

Background jobs include memory consolidation, contradiction investigation, curiosity research and due commitments. Jobs carry priority, deadline, token/call budget, scope and identity revision. Reserve foreground provider capacity. Age queued jobs fairly, expire irrelevant jobs and bound fan-out. “Continuous” means event/timer-driven bounded work, not an infinite busy loop.

C++ implementation decision: C++20, asynchronous I/O executor, per-scene strand/actor mailboxes, explicit stop_token propagation and bounded queues. The November 28 API design freezes pinned Boost.Asio/Beast, JSON and MongoDB driver dependencies with hosted compatibility verification. Do not hold database transactions across model calls.

### 3.3 Delivery and cancellation contract (D2)

Lifecycle: queued → observing → reasoning → draft → admitted → sending → delivered / partial / failed / unknown. Superseded or cancelled applies before delivery admission, and where a provider/tool supports cancellation. Every draft carries scene epoch, reply target, observed event watermark and policy revision. The delivery gate revalidates all of them immediately before admission.

Persist a delivery intent before invoking the adapter. Persist individual segment receipts afterward. A crash after platform acceptance but before recording the receipt produces `unknown`; never label that failure and blindly resend. Reconcile through adapter capabilities or surface uncertainty. Exactly-once external delivery is not promised when the QQ transport lacks idempotency/reconciliation.

Cancellation after admission may prevent remaining segments but cannot retract accepted ones. Record what actually became visible and use it in future context. Tools declare whether cancellation is supported and whether effects are externally irreversible.

### 3.4 Selective collaboration (D5)

Initial specialist roles: evidence recall, complex research, memory consolidation and optional reply critique. Dispatch on task need, not on every incoming message. Each job receives minimal scoped evidence, expected output schema, deadline and a parent budget. Child jobs cannot recursively expand without an explicit remaining budget.

Emotion and curiosity begin as state and decision mechanisms, not mandatory standalone agents. Compare a specialist against a single-model baseline before adding it permanently. Independent source gathering can run concurrently; dependent synthesis waits for results or a specified partial-result deadline.

## 4. Compositional memory and data ownership (D3)

Separate orthogonal dimensions:

- Content type: raw event, episode, attributed fact, relationship belief, procedure, commitment, reflection or unresolved question.
- Attention tier: resident, active or archive.
- Validity: candidate, supported, disputed, superseded, expired or deleted.
- Visibility: source scene and explicit allowed audience/use policy.
- Time: occurrence time, observation time, valid interval and revision time.

This allows a relationship belief to be active and disputed, or a procedural lesson to be archived and supported. Moving tiers does not change truth status or disclosure rights.

### 4.1 Store roles

**[Decided]** Independent MongoDB or compatible service plus a vector database is required. **[Decided 2026-11-28, development]** MongoDB for authoritative documents/event records and Qdrant for rebuildable vector indexes, behind interfaces and tested with a MongoDB replica set. Production service placement and resource feasibility remain pending. Do not assume every Mongo-compatible server supports the same transactions, indexes or drivers. An embedded SQLite substitute was explicitly declined. The current 2-CPU / 3.83-GiB server has only approximately 0.94 GiB available RAM at observation time; this design is not a claim that both databases fit alongside existing services.

The document store owns provenance, revisions, authorization and deletion state. Vector payloads contain memory IDs, revision, embedding model/version and filterable scope metadata. Retrieval always hydrates and rechecks current authoritative records; a stale vector filter never authorizes disclosure.

Use a transactional outbox where the chosen document store supports it. A commit writes the authoritative change and index work together; idempotent workers apply vector changes and record progress. Without such transactions, select and document an equivalent recoverable journal protocol before implementation. Never dual-write both stores and call the operation atomic.

### 4.2 Entity contracts and field sources

| Entity / fields | Source and meaning |
|---|---|
| Event: event_id, platform, account_id, transport_id, scene_id, author_id | Normalized adapter identity; namespaced transport identifier, not text similarity |
| Event: occurred_at, received_at, payload_ref | Platform timestamp when reliable, server reception clock, retained source content |
| Person: person_id, platform_identities | Platform identity mapping; identical nicknames never establish identity |
| Memory: memory_id, kind, revision, status | Commit-service assigned ID and version; explicit type and validity |
| Memory: source_event_ids, parent_memory_ids | Evidence lineage; inference cannot replace its supporting sources |
| Memory: claim, attribution, confidence, valid_from, valid_to | Extraction candidate with speaker attribution; confidence is not a factual guarantee |
| Memory: source_scope, allowed_uses, allowed_audiences | Policy derived from all source evidence; default conservative intersection |
| Job: job_id, parent_id, scope, epoch, input_revision, budget, deadline | Scheduler-issued execution contract |
| Delivery: intent_id, scene_id, draft_revision, segment_receipts | Delivery service record and platform acknowledgments |

If a transport lacks a stable message ID, mark identity strength explicitly and scope any heuristic deduplication narrowly; do not silently treat similar text as the same event. Identity survives changes in memory visibility so moving scopes does not ingest an event twice.

### 4.3 Retrieval, echoes and permission propagation

Query → authorized lexical/vector candidates → current-record hydration → temporal and contradiction checks → optional reranking → budgeted evidence bundle. Preserve source excerpts even when indexing summaries; compression is lossy.

An echo is bounded associative activation across evidence-backed links. Cap depth and total activated items, decay scores, deduplicate by underlying source and require usefulness to the current task. Novel associations are hypotheses. Multiple reflections derived from one event are not independent corroboration.

Private memories may not enter group generation merely because the generator is told to keep them secret. Build the group's context from information authorized for that use. Shared person identity does not imply shared disclosure. A derived summary inherits restrictions from its sources; an inferred relationship update derived from private material also needs an explicit policy before it can influence group-visible behavior. This indirect-use policy remains pending; conservative default is scene-local use for restricted derivations.

Corrections supersede claims with traceable revisions. Deletion must propagate to derived memories, indexes and caches and define backup retention. An immutable event identity does not require retaining deleted message content forever. Keep minimal tombstones where permitted, not undeletable sensitive payloads.

## 5. Personality, curiosity and evolution (D4/D6)

Affect proposal: track event appraisal (relevance, novelty, goal congruence, social valence), confidence and decaying state. These are computational controls, not claims of felt emotion. Avoid exact emotional arithmetic presented as psychological truth. Personality constrains typical behavior while allowing context-dependent deviations and genuine correction.

Attention proposal: retain a small set of current interests and unresolved threads. Permit a bounded exploratory branch when expected information value exceeds cost and interruption risk. A curiosity task names an information gap, a possible observation and a stopping condition. Novelty alone invites noise chasing.

Evolution cycle: observed outcome → evidence-linked lesson candidate → offline comparison on frozen holdouts → limited activation → monitored rollback or promotion. User correction is stronger evidence than the bot's self-praise. Distinguish task success from user engagement and engagement from wellbeing. Do not optimize number of messages or emotional dependence as a proxy for good conversation.

First-stage mutable artifacts: retrieval policies, scoped preferences, procedural lessons and scheduling parameters. Stable personality rules, source code, model weights and tool permissions are not automatically self-modified. Their authorization and review policy must be decided separately.

## 6. Model placement and remote worker (D7)

Server: core orchestration, databases, QQ adapter, API calls and control plane. Windows worker: evaluate embedding first, then lightweight reranking/classification. A local generative model is an optional benchmark candidate, not a dependency of the reply path. Iris Xe shares the 16 GB system RAM; the reported 7 GB is not assumed dedicated memory.

Worker contract: authenticated connection with capability advertisement (model ID, embedding dimensions, supported operations, concurrency, maximum input, readiness), request ID, deadline, cancellation and bounded output. Prefer an outbound authenticated connection from Windows to avoid requiring public inbound ports. The development protocol is an authenticated outbound WebSocket to the server; production networking and TLS placement remain pending.

Never silently replace one embedding model with another in the same vector namespace. Use model-version namespaces and explicit migration/reindexing. Offline options: retain lexical retrieval, use a compatible available embedding endpoint, or degrade to recent context; report degradation in trace. Reconnection must not replay expired inference jobs.

Candidate runtimes such as OpenVINO or llama.cpp require actual Windows/Iris Xe validation. No runtime compatibility, model size, latency or training feasibility is asserted here. Benchmark CPU fallback as well as GPU paths; shared memory contention may change results.

## 7. React + TypeScript control plane

Provide scene activity and delivery status; participation causes and silence decisions; memory provenance, disputes and scope; identity/relationship revision history; background queue and budgets; local-worker health; experiment comparisons and rollback controls.

Use authenticated command APIs with revision preconditions and request IDs; expose a resumable event stream for UI projections. A browser reconnect fetches a snapshot plus subsequent events. UI state is not runtime authority. The November 28 API design freezes submit/cancel jobs, memory lineage/proposal/correction/deletion, budgets, proactive pause, delivery receipts, evolution and experiments, with exact routes, revision/idempotency rules and scoped event projections.

Show concise decision summaries and evidence references, not private model chain-of-thought. Access to private-chat traces is itself permission-controlled. Render untrusted message content as data, including in memory inspection views.

## 8. Research evidence and experiments

All experiments below are proposed and unrun. Use paired samples, fixed model/version and comparable token, call, write and latency budgets; separate development data from held-out evaluation by person, scene and time. Report confidence intervals and failures, not only aggregate preference wins.

| Source | Supported inspiration | Boundary / experiment |
|---|---|---|
| [Generative Agents](https://arxiv.org/abs/2304.03442) | Retrieval, evidence-linked reflection and planning | Small simulated society does not prove long-term QQ behavior; compare no reflection, summaries and sourced reflection |
| [LongMemEval](https://arxiv.org/abs/2410.10813) | Separate indexing, retrieval and reading; temporal updates and abstention | Compare turn-level original evidence against summary-only memory; measure retrieval and answer accuracy separately |
| [LoCoMo](https://arxiv.org/abs/2402.17753) | Long conversational evaluation | Add Chinese multiparty cases, nickname changes, corrections and interleaved topics |
| [Reflexion](https://arxiv.org/abs/2303.11366) | Language feedback stored for later attempts without weight updates | Compare equal-budget retry against reflection and externally validated reflection |
| [Titans](https://arxiv.org/abs/2501.00663) | Surprise-gated memory and forgetting | API-level novelty policies are not neural Titans; test useful rare-fact retention versus noise |
| [Nested Learning](https://arxiv.org/abs/2512.24695) | Different update timescales and memory consolidation | External multi-rate scheduling is not Hope/parameter-level NL; compare single-rate vs multi-rate retention/adaptation |
| [Agentopia](https://arxiv.org/abs/2606.07513) | Goals, relationships and periodic review | Reported 15.6% improvement involves rejection-sampling fine-tuning, not API-only memory; isolate review-only effects |
| [Curiosity-driven Exploration](https://arxiv.org/abs/1705.05363) | Information acquisition and prediction error | Dialogue information-gap policy is an analogy, not trained ICM; test noise temptation and interruption cost |

Primary arXiv abstracts were retrieved read-only with HTTP 200 by the research agent. `web_fetch` was blocked by provider-selection configuration; it was not a successful retrieval method. Local full-text extracts supplemented Generative Agents, LongMemEval and Agentopia. No model experiments were run.

### 8.1 Proposed novel combinations, not priority claims

H1: Evidence-constrained echoes improve recall of socially relevant rare episodes without increasing invented recollections. Ablate association links, provenance constraints and activation budget; measure useful recall, unsupported claims and scope leakage.

H2: Separate fast scene state and slow identity updates preserve both responsiveness and continuity. Compare one growing session, isolated scenes and the fused design; measure contradictions, commitment completion and latency under concurrent scenes.

H3: Information-gap curiosity yields more useful discoveries than novelty seeking at the same question budget. Measure resolved unknowns, corrections, unwanted prompts and distraction by random content.

H4: A longitudinal expression memory plus selective critique reduces stock phrasing without erasing personality. Blindly evaluate held-out conversation sequences; measure repeated constructions, response specificity, human preference and added latency. Use the supplied examples as development negatives, not the entire test set.

H5: Candidate-first, versioned evolution transfers useful lessons while limiting erroneous self-reinforcement. Track holdout gains, regressions, rollback frequency and contamination from self-generated feedback.

## 9. Performance, failure tests and staged validation

Do not equate provider time-to-first-token with a visible QQ reply. Measure reception→participation, retrieval, provider queue, first token, draft ready, delivery admission and actual platform receipt separately; report p50/p95/p99, concurrency and payload distribution.

[Pending] Numeric targets follow server sizing, API providers and acceptable reply delay. Suggested benchmark workloads: ordinary short chat, rapidly interleaved group discussion, cross-scene concurrency, deep research, local-worker outage and model rate limiting. No arbitrary latency number is a verified capability.

Stages:

1. Event replay and deterministic clock tests: actor ordering, epoch changes, bounded queues and reproducible participation traces.
2. Memory fixtures: corrections, conflicting sources, cross-scene non-disclosure, deletion of derivatives, stale index and embedding migration.
3. Fake transport fault injection: partial sends, acceptance-before-crash, unknown receipts and cancellation races. These do not constitute real QQ acceptance.
4. Frozen offline research comparisons: baselines and ablations above, including multiple seeds where sampling applies.
5. Hardware benchmark on the actual Windows machine and target server with explicit resource caps.
6. Separately authorized real QQ pilot, human feedback and operational observation. Real send success requires platform evidence; SDK acknowledgments alone may be insufficient.

## 10. Risks and mitigations

| Risk | Mitigation |
|---|---|
| Background work starves replies | Reserved foreground capacity, bounded fan-out, deadlines and scheduler admission |
| Personality diverges between agents | One versioned identity owner and explicit proposal/commit boundaries |
| Private-derived summary leaks | Propagated source restrictions, authorized retrieval before generation and adversarial scope tests |
| Reflections become fabricated facts | Evidence lineage, inferred status and no confidence gain from repeated self-citation |
| Local worker unavailable | Capability health, deadlines, circuit breaker and documented retrieval fallback |
| Vector/document inconsistency | Authoritative hydration, versioned indexes, durable outbox and rebuild/reconciliation |
| Evaluation optimizes canned warmth | Multi-turn blind comparisons and content-specificity checks, not generic sentiment reward |
| Dependency/license ambiguity | Independent implementation; check licenses before copying or translating code |

MaiBot root is GPLv3; its A_memorix subtree is AGPLv3 with a MaiBot-context-specific GPL permission, not a general grant for this project. AstrBot root is AGPLv3; its dashboard template MIT notice does not establish a blanket license for all UI changes. Cortico README reports MIT; verify the exact license before reuse. Architecture references do not authorize wholesale code translation.

## 11. Pending decisions and recommended lean

1. [Decided] The current server is the deployment target. Read-only observation on 2026-11-24: Debian 13, 2 visible logical CPUs, 3.83 GiB total RAM, approximately 0.94 GiB available RAM, 5 GiB swap with approximately 2.54 GiB already used, and 5.73 GiB free on the workspace filesystem. These are a point-in-time observation, not a reserved budget. Workload scale remains pending. No database installation or benchmark has been performed.
2. [Decided] QQ integration uses NapCat / OneBot 11. Normalize private/group events and message segments into the adapter contract. [Pending] NapCat version, gateway deployment location, account count and media requirements. Verify actual event IDs, echo correlation, API errors, disconnect recovery and receipt capabilities against that version; a successful WebSocket write is not proof of QQ delivery. Keep transport reconnect and authentication separate from cognitive state. The Web UI may stream model output; QQ rendering sends complete or segmented messages and does not assume token-wise edits.
3. Desired ordinary/deep reply delays and proactive frequency: define in user-visible terms before numeric SLOs.
4. [Decided] Independent MongoDB or compatible database service plus a vector database is a user requirement; an embedded SQLite substitute is not accepted. [Decided 2026-11-28] MongoDB + Qdrant are development choices behind replaceable interfaces. [Pending] Production resource fit and hosting. Current available RAM/disk does not establish feasibility. Before deployment, measure idle and representative peak working sets under explicit limits, reserve capacity for existing services and the OS, account for indexes/logs/backups, and determine whether additional resources or external database hosting are required. Do not stop existing services or install databases merely to test this assumption.
5. API models and endpoint features: capability-based adapters, no assumption that every API supports tools, cancellation or identical streaming.
6. Restricted private-derived state influencing group behavior: conservative scene-local use pending an explicit policy.
7. Evolution authority: automatic low-risk candidate evaluation; approval for identity-core changes, permissions and code/weight changes.
8. Retention, export/deletion and admin visibility: define data lifecycle and backup expiry before production use.
9. [Decided 2026-11-28] Human-approved fusion implementation and reviewed main integration are authorized. [Pending] Project license, production deployment/privacy/account policy and any live QQ pilot require their own decisions; no architecture rereview is a prerequisite to the authorized development.

## Appendix A. Source map

Paths below are workspace-relative unless absolute. Line numbers identify the reviewed snapshots and may drift on future updates.

| Evidence | File and context |
|---|---|
| Cortico boundaries | [PHILOSOPHY.md](../../references/Cortico/PHILOSOPHY.md) |
| Dream scheduling and fork | [subconscious/index.ts](../../references/Cortico/bots/corti-soulmate/persona/subconscious/index.ts), `Dream.schedule` line 80, `run` line 100 |
| Memory tiers | [memoTiers.ts](../../references/Cortico/bots/corti-soulmate/persona/memoTiers.ts), `MemoTiers` |
| Main persona assembly | [persona/index.ts](../../references/Cortico/bots/corti-soulmate/persona/index.ts), `CortiSoulmate` |
| MaiBot receive | [message_gateway.py](../../references/MaiBot/src/plugin_runtime/host/message_gateway.py), line 57, `receive_external_message` |
| MaiBot participation | [scheduler.py](../../references/MaiBot/src/maisaka/turn_trigger/scheduler.py), line 65, `_evaluate` |
| MaiBot interruption | [reasoning_engine.py](../../references/MaiBot/src/maisaka/reasoning_engine.py), line 198, `_run_interruptible_planner` |
| MaiBot send receipts | [send_service.py](../../references/MaiBot/src/services/send_service.py), line 920, platform send path |
| MaiBot special license | [LICENSE-MAIBOT-GPL.md](../../references/MaiBot/src/A_memorix/LICENSE-MAIBOT-GPL.md), line 12 |
| AstrBot event dispatch | [event_bus.py](../../references/AstrBot/astrbot/core/event_bus.py), line 55, `dispatch` |
| AstrBot stages | [stage_order.py](../../references/AstrBot/astrbot/core/pipeline/stage_order.py), line 3, `STAGES_ORDER` |
| AstrBot session scope | [session.py](../../references/AstrBot/astrbot/core/astr_agent_runtime/session.py), line 64, `_execution_scope` |
| AstrBot temporary knowledge | [knowledge_base.py](../../references/AstrBot/astrbot/core/astr_agent_runtime/main_agent/knowledge_base.py), line 17, `apply_knowledge_base` |
| User research index | [document and paper index](</data/AstrBot connects to MaiBot/docs/2026-11-24-文档与参考论文路径清单.md>) |

Research agents performed static review only. This document records the approved original synthesis; it does not attribute the new guarantees to upstream projects.
