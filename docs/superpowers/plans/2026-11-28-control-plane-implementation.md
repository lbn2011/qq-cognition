# Authenticated control plane implementation plan

> For agentic workers: use executing-plans inline; subagent quota is zero. Independent team verification/review remains required before merge.

**Goal:** Implement the approved t1 React control plane with current-authority reads, safe commands and recoverable projections.
**Architecture:** Generated wire DTOs → same-origin ApiClient → bounded SSE/projection lifecycle → focused accessible React views. Backend remains authority.
**Tech stack:** Exact foundation package/lock/configuration; React 19.3.1, TypeScript 7.0.2, Vitest/Testing Library and hosted Playwright.
**Spec:** `docs/requirements-and-design/2026-11-28-control-plane-design.md`; frozen API §§3,7; original React plan with scheduling addendum.

## Global constraints

- Provisional start c3306568aeba978bebde91e0025ed53feb9c3356 on native react-control; synchronize actual reviewed t5 main/generated types before final GREEN.
- Owned src/tests/public/README and the two assigned documents only. Never edit contracts, package/config/locks, backend or CI helpers.
- Hosted install/test/build/services only. No local server, live QQ, secrets, reference copying, new license or main merge.
- All wire revisions are canonical decimal uint64 strings; compare with BigInt. Optional fields omitted, not null.

## Review focus

Permission revocation during an outstanding request must purge private detail state; test session/projection cancellation.
A replayed mutation after deletion must never restore old sensitive content; test redacted/error outcomes.
Equal identity revisions in different scenes must remain distinct; test reducer keys.
Unknown/partial receipts must never expose a resend action; test rendered receipt semantics.
HTML/script payloads in all remote text remain literal; test DOM elements and request boundaries.

## Files and interfaces

- `frontend/src/api/client.ts`: `ApiClient`, `ApiFailure`, immutable idempotent command requests.
- `frontend/src/api/projection.ts`: `ControlState`, `fromSnapshot`, `applyProjection`, typed refresh resolution.
- `frontend/src/api/stream.ts`: bounded fetch-SSE decoder and abortable reconnect lifecycle.
- `frontend/src/App.tsx`, `main.tsx`, `styles.css`: session lifetime, navigation and responsive workspace.
- `frontend/src/components/`: safe content, evidence resolver, forms and mutation feedback.
- `frontend/src/views/`: scenes, deliveries, jobs, memories, identity, budgets, workers, evolution and experiments.
- `frontend/tests/`: complete synthetic wire fixtures and real-client/reducer/component behavior tests.

## Task 1 — Behavioral baseline and transport

- [ ] Add compilable stubs and tests: same-origin cookie/CSRF/origin and quoted If-Match; identical lost-response command retries keep IDs; 401 clears credentials; 409 exposes authorized current revision and never mutates optimistically.
- [ ] Commit/push and run `python3 scripts/ci/verify.py --suite frontend --expect failure`. Expected: named assertion failures with typecheck/setup successful. If pre-main requested-suite helper is blocked, record exact limitation and coordinate hosted execution while continuing authorized source work.
- [ ] Implement ApiClient using in-memory session only; sanitize non-API error bodies; no automatic command retry.
- [ ] Run exact-SHA hosted frontend verification; record actual run/verdict, never infer success.

## Task 2 — Projection and recovery

- [ ] Add RED tests for >2^53 revisions, duplicate/out-of-order events, scene-keyed identity, tombstones, scoped/admin filtering, split UTF-8 SSE, opaque cursor encoding and resync.
- [ ] Implement snapshot replacement, monotonic per-aggregate reducer, bounded deduplication and fetch-SSE parsing. Abort on unmount; reauthorize reconnect and clear details before exposing new permission scope.
- [ ] Hosted GREEN; retain assertion/run evidence.

## Task 3 — Usable authority-backed views

- [ ] Add RED tests for session setup, scene/timeline, unknown/partial receipts, viewer/admin controls, stale command refresh, lineage/tombstone and XSS.
- [ ] Implement all view routes and labeled forms. Submit/cancel/pause jobs; inspect/search/propose/correct/delete memory; edit budgets; inspect workers/identity/history; evidence drilldown and candidate/evaluation/limited activation/promotion/rollback/experiments. Use exact DTOs and conditional curiosity input.
- [ ] Command failure refreshes authority and requires deliberate action. Unknown-send retry never exists.
- [ ] Hosted tests/typecheck/build GREEN with nonzero cases.

## Task 4 — Reviewed-base and handoff

- [ ] Synchronize reviewed t5 main/generated types through ordinary merge; coordinate any drift, never weaken intended schemas.
- [ ] Fresh exact-SHA `python3 scripts/ci/verify.py --suite frontend`; record RED/GREEN SHA, URL, artifact hash/counts and screenshots from hosted browser evidence.
- [ ] Report owned diff and integration prerequisites. Actual cross-service browser scenarios belong to integrator `tests/integration/browser/` and scoped Playwright config; no claim component mocks prove integration.

## Execution ledger

2026-11-28/29: native worktree created at provisional SHA; frozen package/config/types read. Ruling: scheduling addendum supersedes initial reviewed-base timing only; reviewed-base sync remains a completion gate. Ruling: quota zero means direct execution and later independent team review, without private subdelegation.

RED/GREEN evidence: pending; no suite has run for this module yet.
