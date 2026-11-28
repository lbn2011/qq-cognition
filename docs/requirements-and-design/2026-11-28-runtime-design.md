# Runtime, Delivery and Adapter Design

> Task archive date: 2026-11-28. Execution update: 2026-11-29. Status: implementation in progress, not an independent review.
>
> **[Decided, 2026-11-28]** Implement the frozen C++20 ports with one fenced state owner, immutable scene snapshots, bounded foreground/background work, persisted intent before transport, and one receipt per outbound platform message. The approved scheduling addendum permits source work from provisional `c3306568aeba978bebde91e0025ed53feb9c3356`; final completion requires reconciliation with reviewed t5 main and fresh exact-SHA hosted verification.
>
> **[Decided, 2026-11-29]** Canonical `reply_to` is a normalized message event ID; only a reply segment's `target_id` is the signed raw OneBot message ID. Worker request generation is advisory at the caller boundary: the broker stamps the selected authenticated generation before dispatch. These architect clarifications do not change shared signatures.

## 1. Objective and authority

Provide executable orchestration around the shared contracts rather than put semantic policy into transports. Cognition returns proposals; the runtime and transactional repositories admit authoritative changes. QQ ingress is untrusted data. HTTP/WS fixtures run in hosted CI; they do not establish live QQ, real provider, GPU, Windows hardware or production persistence acceptance.

The shared API design and `backend/common/include/qq/ports.hpp` remain authoritative. This document describes owned implementations under `backend/core` and `backend/adapters`, with fixtures under `tests/runtime` and `tests/adapters`. Repository transactions, memory retrieval and semantic decision implementations remain their respective modules' responsibilities.

## 2. Evidence-backed current state

### 2.1 Implemented core call chain

```text
IRuntime::ingest
  -> Runtime::ingest / strand dispatch                 backend/core/src/runtime.cpp:370
  -> validate immutable identity + repository append  backend/core/src/runtime.cpp:185
  -> per-scene actor / bounded Scheduler
  -> immutable DecisionContext / ICognition
  -> freshness + evidence + observe transaction       backend/core/src/runtime.cpp:269
  -> DeliveryEngine::deliver                          backend/core/src/delivery.cpp:53
  -> admit_delivery / mark_sending                     backend/core/src/delivery.cpp:88
  -> IPlatformSender::send / record factual receipt
```

`BudgetLedger::root` captures a monotonic expiry once (`backend/core/src/scheduler.cpp:46`). `BudgetLedger::call` debits the child and all ancestors (`backend/core/src/scheduler.cpp:72`). `Scheduler::try_take` enforces physical lane capacity and `Scheduler::wait` suspends on timer notifications (`backend/core/src/scheduler.cpp:168`, `:183`). `DeliveryEngine::recover` resolves abandoned sending/pending markers without resending (`backend/core/src/delivery.cpp:113`).

Core checkpoint `582e91e67dc7850d4e8399c6f93ede452b1a9c16` has 33 normal and 33 ASan/UBSan hosted case executions, all passing with zero skips. Its actor/repository boundaries use explicit durable test doubles, not MongoDB acceptance. See the execution ledger for exact RED/GREEN URLs and report limitations.

### 2.2 Transport state at this update

`OneBotCodec` is implemented and normalization-tested. Executable transport RED `08143ff0549cf2887c29244cd9a5d10fdbc3c72f` compiled and ran all 60 cases: 27 expected assertion failures and zero skips. `CloudModelClient`, its bounded HTTP/TLS/SSE transport and physical budget wrapper now have implementation source awaiting hosted verification. `OneBotGateway`, `WorkerBroker` and `WorkerClient` still have typed error stubs. Preliminary fixture compilation failures are excluded from behavioral RED evidence.

## 3. Gaps and closure plan

| ID | Current state | Required closure |
|---|---|---|
| D1 | Stable normalized identity and isolated actor tests pass | Re-run against reviewed common contracts and actual integrated repository |
| D2 | Root budgets and actor queues pass unit-level behavioral tests | Physical HTTP attempts, retries and global provider capacity must share those budgets |
| D3 | Intent, serial receipts and recovery pass durable-boundary tests | Real OneBot WS acceptance, ambiguous disconnect and out-of-order echo fixtures |
| D4 | Bounded HTTP/TLS/SSE, history mapping and local validation source written after RED | Hosted normal/sanitizer GREEN and extra security regressions |
| D5 | Worker fixtures are written; broker/client are stubs | Authenticated WS, typed output, trusted namespace, generation fencing, cancellation and real HTTP engine forwarding |
| D6 | Source is based on provisional foundation | Reconcile t5 reviewed main, run the unchanged verifier and record exact artifact identity |

## 4. Technical design

### 4.1 Ownership, identity and actor isolation — D1

The runtime owns a strand. Each scene has bounded events, one active turn and a short asynchronous commit gate around ingress append versus authoritative observe/learning commits. Model or platform I/O does not hold that gate. Distinct scenes can advance concurrently. Lease renewal uses the monotonic clock; owner loss closes admission and cancels active roots.

`event_identity` hashes the canonical decimal UTF-8-byte-length-prefixed tuple `(platform, account_id, scene_id, event_kind, transport_id)`. `immutable_payload_hash` includes immutable scope, author, content, occurrence and reference fields but excludes receive time, store sequence and revision. Repository append determines inserted/duplicate/conflict atomically. Only inserted strong message events trigger cognition. Recall, unsupported and weak events can update bounded observation state but cannot independently send or learn.

`reply_to` and `retracts` identify canonical scoped ingress events. Unknown referenced ingress retains its canonical ID without inventing content or liveness. A raw signed OneBot reply ID remains in the ordered reply segment. Repository admission validates reference scope and liveness.

### 4.2 Scheduling and shared budgets — D2

A root owns the aggregate limits for model calls, input/output tokens, tool attempts, children, depth and elapsed wall time. Children debit ancestors. Timeouts use a captured steady-clock deadline, so UTC rollback does not extend a job. Token reservations are settled against actual reported usage; an overrun fails the family closed.

Default job scheduling has two active slots, one foreground reserve, a global queue bound of 96, per-scene bound of 16, foreground queue bound of 64, background bound of 32 and 30-second aging. Aging grants background work access to nonreserved capacity; it does not consume the foreground reserve. Empty queues suspend on notifications.

Application wiring must allocate **separate Scheduler instances** for actor work and physical model requests. Reusing one would allow a running actor to hold the slot required for its own model call. Cognition receives `BudgetedModelClient`, never the raw cloud adapter. Inject `Config::before_tool = [&ledger](const Id& job_id) { return ledger.tool(job_id); };` into the cognition service. The hook charges every tool attempt, including invalid and duplicate attempts; omission disables evidence tools at that layer.

The cloud boundary performs exactly one physical request per `CloudModelClient::generate`. The budgeted wrapper owns at most two attempts total for eligible pre-result 429/5xx failures, each charged to the same root and physical scheduler. Retry delay must fit the remaining monotonic deadline. A pre-result 429 can release token reservations; an uncertain 5xx/network failure keeps them reserved, so a second attempt may be refused even below the two-call ceiling. Integer `Retry-After` is supported; unsupported HTTP-date values fail closed. Cancellation or a partial result never starts another attempt.

### 4.3 Delivery and recovery — D3

`ReplyDraft.messages` is the platform-message sequence. Each `OutboundMessage.segments` is one ordered OneBot array, including reply, mention and text segments. The engine persists intent, then a per-message sending marker, before invoking the sender. A deterministic attempt ID is the OneBot echo key. Messages are sent serially; the first rejected, cancelled or unknown result suppresses remaining messages.

Receipt aggregation order is `unknown`, active pending/sending, all accepted => delivered, accepted plus other terminal states => partial, no accepted plus any rejected => failed, all cancelled => cancelled. Empty receipt sets are invalid. All 39 terminal combinations of lengths one to three are exercised.

Cancellation and a newer scene epoch suppress proposals, not facts. A late accepted platform acknowledgement is still journaled by a valid fenced owner and updates visible activity/cooldown. If acceptance may have happened and the receipt cannot be recorded, the intent remains unknown; it is never blindly resent. Recovery changes abandoned sending markers to unknown and untouched pending markers to cancelled, using no transport sends.

### 4.4 Cloud model boundary — D4

The planned adapter accepts an explicit full chat-completions URL and configured capabilities. HTTPS verifies both the peer certificate and hostname; plaintext is limited to explicit loopback fixture/local-engine addresses. Credentials must not enter errors, frames, snapshots or logs.

Each request preserves assistant tool calls, tool-call IDs and tool results. Shared tool names use reversible provider-safe names. A native strict response format is used only when the configured provider and the particular closed/all-required schema support it. Otherwise the full terminal schema remains in JSON instructions and is checked locally. Null, empty or unsupported schemas do not disable validation.

The bounded parser must handle CRLF, SSE comments, fragmented UTF-8 and JSON tool arguments, usage-only chunks and `[DONE]`; it must reject incomplete, filtered, malformed or schema-invalid terminal responses. Hidden reasoning is discarded. Partial text is never an admitted reply. Response bytes, tool count, message count and nesting have explicit bounds.

### 4.5 Worker broker and portable client — D5

Trusted registration binds a worker token to `worker_id`, `provider_id`, permitted model/revision/dimensions and a distance metric. The hello capability subset cannot grant itself a new provider or model namespace. Namespace derivation uses the same unambiguous byte-length-prefixed tuple and SHA-256.

The broker validates input bounds and expiry, selects an authenticated ready session, validates the requested namespace, copies the request, then stamps that session's generation immediately before dispatch. Results and cancellations use the actual stamped `(worker, session, generation, request)` tuple. Caller generation is not a session discovery API and a different supplied value alone is not a rejection reason. Old, duplicate, terminal and expired results do not overwrite current work.

Embed output has one finite vector per input text and exactly the requested dimensions. Rerank has one finite score per document in input order. Classification has the exact unique requested label set, finite scores in `[0,1]` and a selected label in that set. Frame size is at most 1 MiB; operation input/concurrency limits remain those in the frozen shared API. A reconnect creates a new generation. Successfully written inference is never replayed or reassigned. At most one unstarted, unexpired reassignment is permitted.

The portable client forwards infer payloads to a configured local HTTP engine. That engine is an explicit external integration point; the client does not claim to load a model or prove a particular accelerator. An unavailable optional worker must leave foreground chat available and return typed unavailable/timeout errors.

## 5. Field authority

| Field | Authority | Rule |
|---|---|---|
| `IngressEvent.event_id` | Canonical platform/account/scene/kind/raw ID tuple | Adapter computes; repository validates uniqueness and immutable hash |
| `NormalizedEvent.sequence/revision` | Document repository | Never guessed by adapter |
| `ReplyDraft.scene_epoch` | Captured scene snapshot | Repository rechecks before sending marker |
| `ReplyDraft.identity_revision/policy_revision` | Current identity and scene policy snapshots | Stale drafts fail closed |
| `SendRequest.reply_to` | Canonical event metadata | Never serialize it directly into `message[]` |
| `Segment.target_id` for reply | Signed raw OneBot message ID | Preserve inside the single ordered outbound message |
| `MessageReceipt` | Observed transport fact plus durable journal | Preserve after cancellation/staleness; uncertainty stays unknown |
| `WorkerRequest.generation` before dispatch | Caller advisory field | Broker overwrites with authenticated live generation |
| Worker embedding namespace | Trusted registration tuple | Worker hello/result cannot mint a new namespace |

## 6. Risks and mitigations

| Risk | Mitigation |
|---|---|
| Store gate races after prechecks | Transactional repository append/observe/admit/mark_sending remains authoritative |
| Root holds actor capacity while awaiting physical model slot | Separate actor and provider schedulers, each with foreground reserve |
| Network cancellation after visible acceptance | Journal correlated factual acknowledgement; preserve unknown on ambiguity |
| Foundation bug makes a provisional test misleading | Do not weaken DTO validation; reconcile reviewed shared fixes and rerun exact-SHA helper |
| Credential or chat leakage in error text | Fixed sanitized errors, bounded payloads, no raw response/error-body logging |
| Worker reconnect replays expensive stale work | Stamp actual generation, cap unstarted reassignment, never replay after successful write |
| Fixture success mistaken for deployment or hardware validation | Record explicit fixture-only scope and defer those claims |

## 7. Pending verification and integration

- **[Pending] D2–D5 implementation and hosted GREEN:** complete actual transports after executable RED; extend malformed, timeout and concurrency cases when implementation reveals a concrete gap.
- **[Pending] D6 reviewed base:** use the actual t5 merge, including null-type and deleted-evidence contract fixes. Recommended course: preserve module commits, reconcile without editing shared files, then run `python3 scripts/ci/verify.py --suite runtime` unchanged.
- **[Pending] application composition:** wire repositories, cognition, budget wrapper and gateway in the integration task. The gateway needs a deferred ingress callback to avoid the runtime/sender constructor cycle; ingress must fail closed until the runtime is ready.
- **[Pending] independent review:** implementation author does not approve the module. The execution ledger records evidence, not a review verdict.
- **[Pending] release-specific live compatibility:** real NapCat release behavior, provider credentials and Windows/GPU inference remain outside this task's authorized execution.

## 8. Landing and verification record

Owned CMake targets are `qq_core` and `qq_adapters`; their executable Catch2 cases use the `runtime` and `adapters` labels. The final gate includes normal and ASan/UBSan hosted runs with no skipped required cases. The unchanged helper, exact commit, Actions URL and artifact digest must be recorded before t6 completion. See `docs/superpowers/plans/2026-11-28-runtime-implementation.md` for the current staged ledger.

## Appendix A. Source quick reference

| Context | Location |
|---|---|
| Public runtime constructor and exact frozen methods | `backend/core/include/qq/core/runtime.hpp:12` (`Runtime`) |
| Root/child budget and model wrapper API | `backend/core/include/qq/core/scheduler.hpp:7` (`BudgetLedger`), `:40` (`BudgetedModelClient`) |
| Delivery boundary | `backend/core/src/delivery.cpp:53` (`DeliveryEngine::deliver`), `:113` (`recover`) |
| Stable event and immutable-payload identity | `backend/core/src/identity.cpp` (`event_identity`, `immutable_payload_hash`) |
| Cloud one-attempt options | `backend/adapters/include/qq/adapters/cloud.hpp:6` (`CloudOptions`) |
| OneBot reverse-WS options | `backend/adapters/include/qq/adapters/onebot_gateway.hpp:6` (`OneBotOptions`) |
| Worker broker/client options and typed output validator | `backend/adapters/include/qq/adapters/worker.hpp:6` (`embedding_namespace`), `:15` (`WorkerBrokerOptions`), `:32` (`WorkerClientOptions`) |
| Stable identity, actor, scheduler and durable delivery fixtures | `tests/runtime` |
| Real hosted loopback HTTP/SSE, reverse-WS and worker fixtures | `tests/adapters` |

## Appendix B. Primary protocol references

- OneBot 11 array messages: https://github.com/botuniverse/onebot-11/blob/master/message/array.md
- OneBot 11 actions and response envelope: https://github.com/botuniverse/onebot-11/blob/master/api/public.md
- OneBot 11 reverse WebSocket headers: https://github.com/botuniverse/onebot-11/blob/master/communication/ws-reverse.md
- OneBot 11 authorization: https://github.com/botuniverse/onebot-11/blob/master/communication/authorization.md
- OpenAI chat-completion and streaming request/response reference: https://developers.openai.com/api/reference/resources/chat/subresources/completions/methods/create
- DeepSeek chat-completion reference: https://api-docs.deepseek.com/api/create-chat-completion/

These primary interfaces were checked during t14/current transport fixture preparation. No reference implementation source was copied or translated.
