# Scene Runtime, Delivery and Protocol Adapters Implementation Plan

> For agentic workers: REQUIRED SUB-SKILL: use `subagent-driven-development` where permitted or `executing-plans` directly. Follow TDD and the frozen shared contracts; no new approval/start gate is required.

**Goal:** Implement the real asynchronous scene/scheduler/delivery engine and configurable OneBot/cloud/outbound-worker protocols with deterministic race and network fixture tests.

**Architecture:** Scene actors own execution state; repository ports own durability; cognition returns proposals; one fenced owner admits sends. Network adapters know protocols but do not decide social behavior. Shared budgets wrap the provider before cognition receives it.

**Tech Stack:** C++20, Boost.Asio/Beast 1.92.0, OpenSSL 3.5.9, JSON 3.12.0, Catch2 3.16.1; exact toolchain/CI from the reviewed foundation.

**Spec:** [API sections 3–7 and 9](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md). Use `IRuntime`, `IRuntimeRepository`, `IPlatformSender`, `IModelClient`, `IWorkerBroker` exactly; memory supplies real repository implementations at assembly.

**Global constraints:** Native `runtime-adapters` worktree from published reviewed foundation SHA. Own only `backend/core/`, `backend/adapters/`, `tests/runtime/`, `tests/adapters/` plus assigned module docs. No shared header/root workflow/frontend edits without coordination. Hosted CI only; no live QQ/model keys/Windows requirement, local builds/installs/services, license selection or source translation.

**Review Focus (top 5):**

1. Event replay never creates a second epoch/contribution: `event_scene_test.cpp`.
2. A late/cancelled draft never bypasses the persisted gate: `delivery_test.cpp`.
3. Acceptance-before-crash stays unknown and never auto-retries: `delivery_recovery_test.cpp`.
4. Foreground reserve and total child budgets cannot be bypassed: `scheduler_test.cpp`.
5. True protocol I/O rejects bad auth/echo/dimensions/expired generations: `onebot_test.cpp`, `model_test.cpp`, `worker_test.cpp`.

## Files

Create `backend/core/CMakeLists.txt`, public `backend/core/include/qq/core/{runtime,scheduler,delivery}.hpp`, implementation `backend/core/src/{runtime,scene_actor,scheduler,delivery}.cpp`; create `backend/adapters/CMakeLists.txt`, public `backend/adapters/include/qq/adapters/{onebot,model,worker}.hpp`, implementation `backend/adapters/src/{onebot,model,worker_broker,worker_client}.cpp` and portable `qq-worker` entry under that module.

Create `tests/runtime/{CMakeLists.txt,event_scene_test.cpp,scheduler_test.cpp,delivery_test.cpp,delivery_recovery_test.cpp}`, `tests/runtime/support/{fake_clock,fake_repository,fake_cognition}.hpp`, `tests/adapters/{CMakeLists.txt,onebot_test.cpp,model_test.cpp,worker_test.cpp}`, and bounded loopback fixture peers in `tests/adapters/support/`. All register the `runtime` CTest label; no no-op tests. Concrete factories remain module-local public APIs and take shared ports/executor, not Mongo driver headers.

## Task 1 — Durable ingress and independent scene actors

- [ ] Step 1: Write tests for private/group normalization, array segments and namespaced identity: equal message ID in different account/scene is distinct; replay of message_id=-7 after a new received_at/connection is one event/epoch; changed immutable content with that ID conflicts; recall of -7 is distinct and links retracts; nickname equality does not merge people; recall has a separate kind/target; weak identity cannot send/learn.
- [ ] Step 2: Implement minimal compilable runtime/adapter stubs returning typed errors so tests reach named assertions. Commit/push RED and run `python3 scripts/ci/verify.py --suite runtime --expect failure`; preserve the exact failing test/run SHA, not a missing module error.
- [ ] Step 3: Implement canonical numeric-to-string IDs, length-prefixed tuple hashing, payload hash and strict size/segment validation. No text-similarity dedup or arbitrary URL fetch. `IRuntime::ingest` delegates atomic insert/sequence/epoch to `IRuntimeRepository::append_event` and schedules only inserted events.
- [ ] Step 4: Implement actor-per-scene strands with immutable snapshots. Advance epoch only from repository state; a slow fake model in scene A must not block scene B. Store durable inbox before bounded queue admission; overflow records a budget/silence outcome without losing ingress.
- [ ] Step 5: Push GREEN and run `python3 scripts/ci/verify.py --suite runtime`; inspect event/scene assertions and sanitizer logs. Commit scoped runtime/adapter paths.

## Task 2 — Bounded scheduler, deadlines and cancellation

- [ ] Step 1: Add RED tests using a manual clock and suspended fake calls: foreground uses its reserved slot under background saturation; aggregate child calls/tokens/depth cannot exceed root; queue 17 in a 16 scene queue is rejected; due background ages; empty scheduler awaits instead of polling; UTC rollback cannot extend an active steady deadline.
- [ ] Step 2: Push RED and run the runtime helper with `--expect failure`. Assert the named budget/fairness/deadline test fails while the test executable starts normally.
- [ ] Step 3: Implement bounded priority/FIFO queues, timer/event wakeup, foreground reservation and provider wrapper. Every model invocation is admitted through the shared limiter and reserves/debits the same root budget. The adapter cannot mint retries or children outside it.
- [ ] Step 4: Propagate stop tokens through actor, model, tools and worker; recheck epoch/revisions/deadline after each await. Terminal job state cannot be rewritten. Paused proactive work still permits authorized foreground jobs.
- [ ] Step 5: Push GREEN and verify runtime; record test counts and timing metrics as measurements only, not performance guarantees. Commit scheduler tests/implementation together after preserved RED history.

## Task 3 — Delivery gate, partial outcomes and crash recovery

- [ ] Step 1: Write RED tests for every admission field: stale epoch, watermark, identity/policy/evidence revision, deleted reply target, expiry and unauthorized scope each reject before sender invocation. Assert repository admission is called once and intent exists before a send.
- [ ] Step 2: Add crash/race tests: accepted message then missing receipt → unknown; restart does not send again; first message accepted/second definitively rejected → partial; pending remainder cancellation cannot erase accepted receipt; cancel before admission sends zero; sending timeout without proof is unknown; duplicate echoed response does not increment receipts/revision twice; [rejected,cancelled] is failed; late correlated acceptance after cancel/epoch change is still journaled; accepted/unknown activity and cooldown survive restart independently of inbound context.
- [ ] Step 3: Push RED and run `python3 scripts/ci/verify.py --suite runtime --expect failure`; preserve the acceptance-before-crash failure evidence.
- [ ] Step 4: Implement `admit_delivery`, `mark_sending`, serial outbound-message sending and `record_receipt` orchestration through shared repository ports. The repository must revalidate atomically; runtime prechecks are only early rejection. Use persisted attempt IDs as echo values; never retry unknown effects.
- [ ] Step 5: Implement recovery of pending intents: admitted/unstarted may be cancelled or revalidated; sending without receipt becomes unknown. Aggregate states follow the exact precedence in API 5.3. Do not offer a retry-unknown API.
- [ ] Step 6: Push GREEN and run runtime; coordinate with memory/integrator that fake-repository tests are not persistence acceptance. Commit scoped delivery files.

## Task 4 — Real OneBot and cloud HTTP/SSE adapters

- [ ] Step 1: Write loopback network tests, not direct serializer-only mocks. OneBot fixture performs upgrade with bearer, X-Self-ID and Universal role, pushes private/group/recall/malformed/oversized frames and echoes successful, failed, async and missing-ID replies. Wrong auth/role/self ID must fail before cognitive ingress.
- [ ] Step 2: Write HTTP model fixture assertions for configured OpenAI/DeepSeek paths, bearer header, JSON schema/tool capability inclusion, chunked SSE/data/[DONE], malformed UTF-8/JSON, output bounds, 429 Retry-After, cancelled/late response and discarded reasoning fields. Fixture validates actual bytes and counts attempts; [reply,mention,text] stays one send with one receipt. Tool continuation preserves assistant.tool_calls and matching results, accepts tool-only assistant content, maps dotted logical names to evidence_search/evidence_inspect, and validates the final schema only for terminal replies.
- [ ] Step 3: Push RED and verify runtime failure on a named network assertion; no real account/key/model endpoint is contacted.
- [ ] Step 4: Implement Beast connections, TLS hostname/certificate verification, bounded frame parser, correlation maps, disconnect handling and strict DTO validation. String/CQ content is treated as untrusted data unless explicitly supported; unsupported media does not execute effects.
- [ ] Step 5: Implement cloud capability-dependent request/stream/tool parsing with at most two total attempts inside root budget/deadline. Do not assume remote cancellation, tools or schema support. Expose only concise summaries/text/progress allowed by policy, never private reasoning or bearer keys.
- [ ] Step 6: Push GREEN and verify runtime including ASan/UBSan and network fixture counts. Commit and report tested protocol boundary separately from live QQ/provider acceptance.

## Task 5 — Outbound worker broker and portable protocol client

- [ ] Step 1: Add RED WS tests for worker bearer, hello/welcome readiness, allowlisted operations/model/revision/dimensions, frame limits, cancellation, reconnect generation, expired jobs, output namespace mismatch and offline lexical/recent degradation signal; exact embed/rerank/classify cardinality/finite/label checks, wrong session/request/generation, duplicate terminal results, and newline-collision tuples using length-prefixed namespace encoding.
- [ ] Step 2: Push RED and run runtime helper. Confirm wrong dimension/generation output is rejected before memory ingestion.
- [ ] Step 3: Implement `IWorkerBroker::infer` and capability-aware bounded admission. Namespace includes provider/model/revision/dimensions/metric; new generation discards old results and never replays expired work. Queue/reassignment remains bounded and deadline aware.
- [ ] Step 4: Implement portable `qq-worker` outbound client, forwarding to explicitly configured local HTTP inference engine or test-only deterministic fixture engine. Never advertise ready for an unavailable engine. Add Linux client/server round-trip tests; coordinate optional hosted Windows compilation without claiming hardware inference.
- [ ] Step 5: Push GREEN and run `python3 scripts/ci/verify.py --suite runtime`. Return branch/base/SHA, RED/GREEN URLs/artifact digests, constructor examples, required repository/cognition injection and remaining actual Windows/NapCat/provider checks. Do not merge main.

## Plan self-check

Every owned behavior has an observed RED/GREEN path; network fixtures exercise I/O, race tests exercise admission ordering, and fake durability is explicitly deferred to real memory/integration suites. All public types come from the frozen API. The portable worker is executable protocol plumbing while hardware quality/latency stays pending.

## Scoped commit checkpoint

- [ ] For each RED/GREEN checkpoint, inspect the diff and stage only owned paths: `git add backend/core/ backend/adapters/ tests/runtime/ tests/adapters/`. Add only this module's separately assigned design/implementation document paths when actually changed. Commit and push the isolated checkpoint, then await the named run for that exact SHA. Report SHA/run URL/artifact digest only after observing its result; a commit does not authorize an unreviewed main merge.
