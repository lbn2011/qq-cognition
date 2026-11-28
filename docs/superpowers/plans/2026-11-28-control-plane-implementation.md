# Authenticated control plane implementation plan

> Direct execution; subagent quota zero. Independent verification/review remains required before merge.

**Goal:** Implement the approved control plane with current-authority reads, deliberate commands and recoverable projections.
**Architecture:** Generated DTOs → same-origin ApiClient → bounded SSE/projection lifecycle → accessible React components. Backend remains authority.
**Toolchain:** Exact frozen package/lock/configuration; no added dependencies. Hosted install/typecheck/Vitest/build only. Browser integration is integrator-owned.
**Spec:** [Implementation design](../../requirements-and-design/2026-11-28-control-plane-design.md), [frozen API](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md) and [original React plan](2026-11-28-react-control-plan.md), with the authorized provisional-start scheduling addendum.

## Constraints

- Start: provisional `c3306568aeba978bebde91e0025ed53feb9c3356`, native `react-control` worktree. Actual reviewed t5 reconciliation remains mandatory before completion.
- Own only frontend source/tests/public/README and the two assigned documents. Do not edit contracts, dependencies, locks, configuration, backend or CI helpers.
- No local installs/builds/services/server, live QQ, secrets, reference copying, license choice or main merge.
- Wire revisions stay canonical decimal uint64 strings. BigInt comparison; omitted optional fields, not null.
- Do not equate network uncertainty with permission to resubmit a new logical mutation, or platform acceptance with human visibility.

## Files and interfaces

| Area | Implementation |
|---|---|
| Transport | [client](../../../frontend/src/api/client.ts): `ApiClient`, `ApiFailure`, same-origin requests, session lifetime, immutable pending commands |
| Projections | [projection](../../../frontend/src/api/projection.ts): `fromSnapshot`, `applyProjection`, scoped revision watermarks and tombstones |
| Stream | [decoder](../../../frontend/src/api/stream.ts): `decodeSse`, bounded incremental UTF-8 frames |
| Lifecycle | [controller](../../../frontend/src/api/lifecycle.ts): `ControlController`, snapshot-before-stream, reconnect, cancellation and reauthentication |
| Shell/receipts | [App](../../../frontend/src/App.tsx), [entry](../../../frontend/src/main.tsx), [styles](../../../frontend/src/styles.css) |
| Components | [shared](../../../frontend/src/components/shared.tsx), [scenes](../../../frontend/src/components/ScenePanel.tsx), [memory](../../../frontend/src/components/MemoryPanel.tsx), [operations](../../../frontend/src/components/OperationsPanel.tsx), [evolution](../../../frontend/src/components/EvolutionPanel.tsx) |
| Tests | [fixtures](../../../frontend/tests/fixtures.ts) and actual client/reducer/controller/component cases in the same test directory |

## Task 1 — Behavioral baseline and transport

- [x] Add compilable stubs and meaningful tests for cookie/CSRF/Origin/If-Match, retained command identities, revocation, typed conflicts and safe upstream errors.
- [x] Observe hosted behavioral RED after typecheck. Exclude the initial TS1294 setup failure.
- [x] Attempt the required RED helper and record its requested-suite limitation without claiming it passed.
- [x] Implement memory-only sessions and typed transport; no automatic mutation retry.
- [x] Observe exact-SHA hosted frontend GREEN, including expired/redacted idempotency outcomes.

## Task 2 — Projection and recovery

- [x] Observe RED for exact revisions above 2^53, duplicate/out-of-order events, per-scene identity, scoped filtering, tombstones and split UTF-8 SSE.
- [x] Implement bounded state/decoder, atomic snapshot replacement and opaque cursor resumption. Reauthenticate on loss; clear private workspace and reject obsolete responses.
- [x] Observe a stopped-startup race in hosted assertions before adding session/snapshot cancellation.
- [x] Observe 40-test GREEN after startup cancellation, prepaint pagination isolation and deleted-source cache invalidation.

## Task 3 — Authority-backed views

- [x] Observe component RED for setup, policy controls, viewer restrictions, memory tombstone/404, delivery semantics, XSS, job/budget submission and server-owned evolution fields.
- [x] Implement scene/history/identity/affect, delivery receipts, jobs, memory/search/lineage/evidence, budgets, workers and evolution/experiments with exact routes and DTOs.
- [x] Capture loaded draft revision and exact uncertain-retry payload/key. Typed conflicts require explicit refresh/review; never auto-overwrite. No unknown-send retry control.
- [x] Test a deleted child of an open lineage and discard all workspace content caches/drafts on authorized tombstone events.
- [x] Observe hosted install/audit/typecheck/tests/build GREEN with 40 executed cases and no skipped tests.

## Task 4 — Reviewed-base and handoff

- [ ] Reconcile actual reviewed t5 main/generated types by ordinary merge; coordinate drift without weakening schemas.
- [ ] Observe fresh final-SHA `python3 scripts/ci/verify.py --suite frontend` success after foundation/workflow availability; retain run URL/artifact digest/counts.
- [ ] Obtain hosted browser screenshots and hand off real-service browser prerequisites/selectors to the integrator. Component transport mocks do not establish service integration.
- [ ] Record final owned diff/evidence and submit t9 acceptance results. Do not merge main or self-approve review.

## Execution ledger

- 2026-11-28/29: native worktree created; frozen configuration, package and generated DTOs read. Scheduling addendum changes initial base timing only. Quota zero means direct implementation, with later independent review.
- Behavioral RED `7da810d09ef5e76197ccd3567d3664fe1537a49d`: [run 46164949788](https://github.com/lbn2011/qq-cognition/actions/runs/46164949788), 16 tests / 15 assertion failures / 0 errors; typecheck succeeded.
- Decoder RED `b316016415e0c16387d852059490a26fcee59e0a`: [run 46165241970](https://github.com/lbn2011/qq-cognition/actions/runs/46165241970), including the three decoder assertions.
- Operations RED `a76a2de86adda87cfb51d0d5e7313f832878dd50`: [run 46170453198](https://github.com/lbn2011/qq-cognition/actions/runs/46170453198), 33 tests / 4 new operations failures; all 29 existing cases passed.
- Idempotency-expiry RED `6e892338678a087dbce3929c3c741ed20f7d1b46`: [run 46170915664](https://github.com/lbn2011/qq-cognition/actions/runs/46170915664), named key-replacement failure before its fix.
- First complete-feature GREEN `26d0f6e97c6545e41d84533bebda165e66971d73`: [run 46171808771](https://github.com/lbn2011/qq-cognition/actions/runs/46171808771), 35 tests, 0 failures/skips; all five commands exited 0. Artifact `15272934909`, SHA-256 `42a1b07d2df098d0bcb4ed9b8cf0be07c967ea1de5077c5a95acf8bc3e8020a5`, downloaded bytes authenticated.
- Additional RED: [scope prepaint](https://github.com/lbn2011/qq-cognition/actions/runs/46172108195), [stopped startup](https://github.com/lbn2011/qq-cognition/actions/runs/46172481451), [deleted lineage child](https://github.com/lbn2011/qq-cognition/actions/runs/46173113593). Retained draft/retry boundary cases already passed.
- Current source GREEN `666b6a8fb974e862c755e96c1c7a4d107a07da13`: [run 46173770569](https://github.com/lbn2011/qq-cognition/actions/runs/46173770569), 40 tests / 0 failures / 0 skipped, locked install/audit/typecheck/tests/build all exited 0. This is provisional module evidence, not reviewed-main, browser or full-framework approval.
- Required provisional RED helper exited 1: `Artifact was not produced for the requested suite.` Push metadata says `requested_suite=foundation`, while the separately verified artifact says `suite=frontend`. Shared CI files remain untouched.
- Pending: actual reviewed base, final-SHA verifier success, browser evidence, integration handoff and independent review.
