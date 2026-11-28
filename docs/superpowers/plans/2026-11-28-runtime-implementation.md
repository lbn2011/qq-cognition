# Runtime Implementation Execution Ledger

> Plan: docs/superpowers/plans/2026-11-28-scene-adapter-plan.md (frozen t1).
> [Decided, 2026-11-28] Execute t6 immediately under the captain's scheduling addendum, from provisional c3306568aeba978bebde91e0025ed53feb9c3356. Native isolated worktree: runtime-adapters. Completion requires reconciliation onto actual reviewed t5 main and a fresh exact-SHA runtime GREEN. This file records execution, not a replacement shared contract.

## 1. Scope and interfaces

Own backend/core, backend/adapters, tests/runtime, tests/adapters, this ledger and the assigned runtime design document. The common DTOs/ports, CI helper, schemas and root build configuration remain owned by foundation. Repository implementations belong to memory; semantic decisions belong to cognition. No subdelegation is available (member quota 0).

Pre-flight: IngressEvent -> IRuntimeRepository::append_event; inserted events only -> scene actors. ReplyDraft.messages -> serial IPlatformSender::send -> one MessageReceipt per OutboundMessage. IModelClient must be wrapped by root budget/global capacity before cognition receives it. Worker namespaces use trusted provider configuration and authenticated generation/session matching. No interface substitutions.

Ruling: Use this assigned plan path as the durable ledger rather than creating out-of-scope .superpowers files — t6 explicitly limits writable paths — risk is losing helper-specific convenience, not behavior or evidence.
Ruling: Split Task 1's first RED into normalization/identity and then actor/persistence tests — both remain mandatory, each needs executable assertion failure — risk is an incomplete intermediate checkpoint, never a completion claim.

## 2. Execution checkpoints

- 2026-11-28: native runtime-adapters created at c3306568aeba978bebde91e0025ed53feb9c3356. Read AGENTS, frozen scene-adapter plan, API sections 3–6, generated DTOs and ports, CMake module registration, actual CI/helper rules.
- RED ingress checkpoint 2648dc9414a249f013ef1415369498b6dbc76497: 11 named identity/OneBot tests plus typed compilable error-returning stubs; pushed isolated branch. Actions run https://github.com/lbn2011/qq-cognition/actions/runs/46162650900. Result pending, not claimed passed or meaningful RED yet.
- Executed python3 scripts/ci/verify.py --suite runtime --expect failure; exit 1 with `Artifact was not produced for the requested suite`. Before workflow reaches main, helper bootstrap has requested_suite=foundation compatibility limited to foundation; push matrix itself does run ready runtime paths. Reported this to captain. Downloaded runtime/result.json confirms configure exit 0, build exit 0, CTest exit 8, all 11 named tests failed their behavioral assertions at the exact pushed SHA. This is behavioral RED, not a successful helper gate. Require unchanged helper after reviewed-base reconciliation.
- 2026-11-29: architect explicitly clarified canonical reply_to event identity versus raw Segment.target_id (team reply received 00:06 +08 to request 092b4fd2-3a0e-4531-98d5-3b32df1d9bdb). Corrected the pre-implementation test's previously underspecified raw reply_to expectation; retained raw target assertion. No shared signature change.

- GREEN normalization checkpoint b15b61e6a08bf02096c8c910f4fe0c9ebfc97f00, https://github.com/lbn2011/qq-cognition/actions/runs/46164384176: raw runtime/job.json binds exact head SHA; runtime/result.json passed, 11 CTest cases + the same 11 ASan/UBSan cases, zero failures/skips, all six configure/build/test commands exit 0. Unchanged helper still exits 1 on bootstrap requested_suite mismatch. This is normalization-only evidence, not final runtime acceptance.

- Scheduler/delivery attempted RED eea14b7, run https://github.com/lbn2011/qq-cognition/actions/runs/46165428524: configure succeeded; compile failed on Clang -Wunused-private-field in typed stubs (ledger/scheduler/clock and repository/sender/clock). This is NOT behavioral RED. Fix only unused-field references, keep typed-error behavior, then rerun with actor readiness/isolation tests. No scheduler/delivery behavior implemented before valid RED.

- Valid scheduler/delivery/actor RED cd5877fee745ea7380ed97f58001403121165512, https://github.com/lbn2011/qq-cognition/actions/runs/46166330464: configure/build exit 0; 33 named CTest cases executed, 20 assertion failures, 0 skipped, CTest exit 8. No scheduler/delivery/actor behavior implemented before this run. Raw report retained; bootstrap helper mismatch remains independent.
- First core implementation: ancestor-debited budget reservations/settlement and monotonic expiry; bounded lane/scene queues and timer wakeups; persisted serial delivery and recovery; strand-owned scene actors with per-scene asynchronous commit gates, fenced lease, stale-output rejection, strong-event-only cognition and bounded follow-ups. This source checkpoint is unverified until hosted results. before_tool is injected by application as ledger.tool; physical model wrapper still stub pending dedicated RED.
- Memory confirmed mark_sending revalidates stored draft freshness/evidence atomically without self-cooldown; factual receipts bypass stale/cancel discard. Cognition confirmed compact local terminal schema feature set and per-request native-strict fallback arrangement, no empty-schema validation bypass.

- Core GREEN 582e91e67dc7850d4e8399c6f93ede452b1a9c16, https://github.com/lbn2011/qq-cognition/actions/runs/46169606695: job.json exact SHA; 33 normal + 33 ASan/UBSan cases, all 6 commands exit 0, 0 failed/0 skipped. Covers actor replay/isolation/staleness/weak/fence plus scheduler and durable-boundary fake tests. Does not claim real Mongo/QQ/provider integration or final helper acceptance.
- Cloud network RED source: real HTTP fixture, byte-fragmented SSE, tool history, schema fallback/mismatch, sanitized 401, 429 bounded retry/root calls, Retry-After expiry and in-flight cancel. Cloud and physical-budget wrapper remain error stubs before hosted assertion failure.

- Cloud attempted RED f28e21e, https://github.com/lbn2011/qq-cognition/actions/runs/46170468085: configure 0, compile 1, test count 0. Catch2 rejects unparenthesized logical AND inside assertions. Only wrap that expression; retain behavior and rerun with OneBot WS readiness/protocol fixtures. Not behavioral RED.

- Cloud/OneBot attempted RED 597a502, https://github.com/lbn2011/qq-cognition/actions/runs/46171229794: compile 1/test count 0. Static inspection already identified stale submit/cancel signatures in the new test recorder; update to exact frozen IRuntime methods, no production/shared change. Rerun together with worker typed stubs and ten protocol fixtures.
- Architect clarified worker infer generation in team messages received 2026-11-29 01:39 and 01:41 +08: caller generation is non-authoritative (zero is a recommendation only); broker validates namespace against trusted registration, stamps actual authenticated session generation immediately before write, returns that stamped result. Do not reject solely for a different caller generation; do not misuse WorkerView.revision. Tests cover 0 and 999 placeholders. No shared signature change.

- Valid transport RED 08143ff0549cf2887c29244cd9a5d10fdbc3c72f, https://github.com/lbn2011/qq-cognition/actions/runs/46171933371: configure/build exit0, CTest exit8, all60 named cases executed,27 assertion failures,0 skipped. HTTP/SSE, physical root retry, authenticated reverse WS, worker namespace/output and client engine cases fail as intended against typed stubs. This establishes behavioral RED before transport implementation; final helper mismatch remains independent.

- Cloud implementation checkpoint f90e8214e65bb2abe3943bfc11660187eb5a907d, https://github.com/lbn2011/qq-cognition/actions/runs/46174121900: configure/build exit0, 60 named cases executed,21 failures,0 skipped. Prior33 core cases and6 cloud negative cases passed; five structured-result cloud positives failed and16 OneBot/worker stubs still failed. No sanitizer stage after normal failures. Added error-code diagnostics without weakening positive assertions; preserved frozen DTO serialization gate. Known common null-type bug remains outside runtime ownership; obtain repaired-base run before assigning sole cause.
- New source checkpoint (awaiting hosted compile/test): bounded authenticated plain-loopback/TLS WebSocket session/listener/client, OneBot single-array send/echo/session-bound unknown outcomes, WorkerBroker typed-output/namespace/generation validation, WorkerClient forwarding to a real HTTP inference endpoint, and portable qq-worker environment-configured executable. This is source completion only, not network GREEN or independent approval.

- Transport checkpoint 1d797bf7dd3d28e6dae7f4541850ec957958f010, https://github.com/lbn2011/qq-cognition/actions/runs/46175818537: configure/build exit0;60 normal cases,55 pass,5fail,0skip. All6 OneBot WS and10 worker cases pass. The five structured Cloud positives explicitly report CONTRACT_REJECTED at the preserved common DTO gate (02-ctest.log38,71,98,125,158). No sanitizer stage after normal failure. The success-mode helper exits1 before download; historical failure-mode extraction was preflight-blocked by new uncommitted tests, so raw reports were downloaded with gh solely for diagnosis. Neither is final helper acceptance.
- Architect confirmed static null-type cause and forwarded evidence to t22. Repair commit2aeed62d75e0d6b36d5759978b0493bc043b0356 is not a reviewed baseline. Await t22→t23→t4→t5 and reconcile only the actual approved main result.
- Additional RED source: terminal worker request-ID reuse within one authenticated session must return DUPLICATE_REQUEST rather than accept old result correlation; trusted TLS positive plus unknown-CA/wrong-host negatives use process-local generated private keys and public-only temporary CA files; qq-worker --help is a native executable smoke case. These new cases await hosted execution; no reuse guard was added before observing their result.

## 3. Remaining gates

- [ ] Identity/normalization RED -> GREEN, durable scene actor RED -> GREEN.
- [ ] Scheduler/deadline/cancel/root aggregate budget RED -> GREEN.
- [ ] Delivery admission, serial receipts, unknown/recovery/late acknowledgement RED -> GREEN.
- [ ] Authenticated OneBot WS and cloud HTTP/SSE loopback RED -> GREEN.
- [ ] Worker broker/client authenticated loopback and shape/generation RED -> GREEN.
- [ ] Reconcile reviewed t5 baseline including common fixes; unchanged runtime verifier fresh GREEN.
- [ ] Record public constructor examples, exact SHAs/run URLs/artifact digests; independent verification/review remains another team task.

## 4. Boundaries

All builds, installation, sanitizer and network fixture servers run hosted. No local service, real QQ account, real provider key, Windows hardware inference, deployment or main merge. Fixture success never claims those boundaries.
