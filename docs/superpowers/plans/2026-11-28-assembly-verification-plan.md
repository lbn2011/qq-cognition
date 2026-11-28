# Executable Assembly and Independent Verification Plan

> For agentic workers: REQUIRED SUB-SKILL: `subagent-driven-development` where permitted, otherwise `executing-plans`. Integrator alone merges reviewed branches; independent verifier/reviewer remain separate from authors.

**Goal:** Assemble the real C++ server and React UI, prove cross-service safety with simulated external peers, then integrate the independently reviewed exact candidate.

**Architecture:** `qq-server` composes fenced Mongo repositories, memory/Qdrant outbox, scene runtime, budgeted cloud adapters/cognition, worker broker and same-origin session/HTTP/SSE control plane. Fixture mode changes external protocol peers, never replaces durable authority with process maps.

**Tech Stack:** Published module targets/common contracts, Boost.Beast HTTP/WS, pinned MongoDB/Qdrant services and Playwright. [API specification](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md) is normative for routes/types/auth/projections/CI.

**Spec:** [Frozen API design](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md), sections 1–10; shared ports and DTOs may change only through an explicit coordinated amendment.

**Global constraints:** Native staging worktree from reviewed foundation; merge module commits ordinarily, never force rewrite. Own `backend/app/`, `tests/integration/` and coordinated assembly configuration only. All builds/installs/services/browser tests run in Actions; no deployment/live QQ/provider key/host DB. No new project license or private data artifacts.

**Review Focus (top 5):** Real persistence wiring (`composition_test.cpp`); transactional command/delivery races (`command_delivery_test.cpp`); cross-scene privacy/delete invalidation (`memory_flow_test.cpp`); session/SSE/browser semantics (`control_plane.spec.ts`); exact candidate/count/digest evidence (`verification.json` inspection).

## Files and boundaries

Create `backend/app/{CMakeLists.txt,main.cpp,config.hpp,config.cpp,server.hpp,server.cpp,control.hpp,control.cpp}`, `tests/integration/{CMakeLists.txt,composition_test.cpp,command_delivery_test.cpp,memory_flow_test.cpp}`, synthetic fixture peers under `tests/integration/fixtures/`, and browser scenarios under `frontend/tests/e2e/control_plane.spec.ts` with frontend owner coordination. Target is `qq-server`; tests label `integration`.

HTTP handlers validate shared DTOs, create server AuthContext/CommandContext and call existing runtime/memory/state ports. App orchestrates evolution/experiment commands through cognition evaluation and state CAS; it does not create a competing semantic engine. If a needed public operation is absent from the frozen ports, request an explicit contract amendment before implementation.

## Task 1 — Compose real modules and first executable

- [ ] Inspect each module SHA, independent evidence and exact factory/target contract; merge into isolated staging branch. Resolve only coordinated conflicts; never edit another member's tree or assume green evidence from an old SHA applies to the merge.
- [ ] Add a compilable app/config skeleton and RED composition test: configured service mode appends an event, stops/restarts server, reloads same event/scene from real MongoDB and exercises Qdrant outbox. A process-only map must fail persistence assertions.
- [ ] Push and run `python3 scripts/ci/verify.py --suite integration --expect failure`; record a named behavioral failure after services/executable start.
- [ ] Wire config/environment validation, owner lease lifecycle, repository implementations, runtime, memory, cognition, adapter capability gates and safe shutdown. Missing required authority/config fails startup; optional worker/model capability absence is explicitly degraded.
- [ ] Push GREEN and run integration suite; verify the executable and real services were used, not only isolated module fixtures.

## Task 2 — Authenticated HTTP and projection server

- [ ] Add RED tests for session cookie flags, CSRF/origin, role/scene denial, revision preconditions, atomic idempotency replay/conflict, malformed/oversized inputs and no raw secret/reasoning leakage.
- [ ] Implement the exact route table and validated DTO/error mapping. Bootstrap/operator tokens are configured server-side. Session commands remain same-origin; OneBot/worker endpoints use separate bearer credentials.
- [ ] Add snapshot/cursor RED: concurrent commit at snapshot boundary is neither lost nor duplicated; revocation closes stream; cursor expiry/slow consumer requires resync; hidden private event counts are absent. Implement permission-bound opaque cursors and bounded SSE buffers.
- [ ] Push observed RED/GREEN with integration helper. Frontend tests against mocks are not this gate.

## Task 3 — Full behavior and crash adversaries

- [ ] Add full-flow RED: fixture OneBot event → real durable identity/scene → semantic fixture model → draft → persisted intent → OneBot receipt → UI projection. Unrelated context remains silent; worker outage returns lexical fallback.
- [ ] Inject crash after platform acceptance/before receipt commit; restart must mark unknown and send no duplicate. Add partial message/cancel-after-acceptance, late stale draft, two scenes concurrent, lease loss and provider timeout/budget starvation.
- [ ] Add restricted-derived memory/group query, stale vector hit, deletion during model wait and >128-descendant purge/restart cases. No private evidence may reach provider request, delivery or UI after invalidation.
- [ ] Add low-risk evolution frozen-holdout/limited/rollback API flow and actual browser commands. Run `npm run test:e2e` in hosted frontend job over the real server. Inspect screenshots/reports for uncertainty/conflict handling and escaped text.
- [ ] Push GREEN, run `python3 scripts/ci/verify.py --suite integration`, then `python3 scripts/ci/verify.py --suite all`. Require all modules/tests/security/sanitizers and positive counts; absent/skipped/no-test mandatory suite fails.

## Task 4 — Independent verification, review and reviewed merge

- [ ] Freeze staging SHA and give independent verifier exact branch/SHA, RED/GREEN URLs, artifact digests, service versions and reproduction command. They rerun all and adversarial assertions without implementation self-approval.
- [ ] Give independent reviewer actual diff/contracts/evidence. Blocking findings require repair plus fresh verification/review on the changed SHA; mail is not a formal review pass.
- [ ] Integrator merges the approved candidate to main only after formal gates pass. Verify the resulting main SHA with `python3 scripts/ci/verify.py --suite all --ref main --sha <merged-sha>`; a different merge SHA needs its own observed evidence.
- [ ] Report source/merge SHAs, run URLs/digests/test counts, safe launch/config instructions and remaining hardware/production/research/live-QQ follow-ups. Do not deploy or send real messages.

## Plan self-check

Every assembled subsystem is real behind its interface, external peers are explicitly fixtures, and persistence/cancellation/privacy/auth are exercised across boundaries. Main integration remains independent and exact-SHA verified. Hardware fit, provider quality/SLOs and an authorized live pilot remain follow-ups, not fabricated completion evidence.

## Scoped commit checkpoint

- [ ] For each RED/GREEN checkpoint, inspect the diff and stage only owned paths: `git add backend/app/ tests/integration/ frontend/tests/e2e/control_plane.spec.ts`. Add only this module's separately assigned design/implementation document paths when actually changed. Commit and push the isolated checkpoint, then await the named run for that exact SHA. Report SHA/run URL/artifact digest only after observing its result; a commit does not authorize an unreviewed main merge.
