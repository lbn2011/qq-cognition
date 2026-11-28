# Authenticated React Control Plane Implementation Plan

> For agentic workers: REQUIRED SUB-SKILL: `subagent-driven-development` where permitted, otherwise `executing-plans`. Use observed hosted TDD evidence and frozen wire contracts.

**Goal:** Build the real React/TypeScript control UI for authorized scenes, evidence, cognition, delivery uncertainty, workers and candidate evolution.

**Architecture:** A typed same-origin client consumes snapshot plus resumable SSE projections. The server remains authority; commands use revisions/idempotency/CSRF and refresh on conflicts. Browser content is untrusted text.

**Tech Stack:** Foundation-pinned React 19.3.1, TypeScript 7.0.2, Vite/Vitest, Testing Library and Playwright. [API sections 3 and 7](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md) define exact fields/routes; import `contracts/v1/types.ts` rather than redefining DTOs.

**Spec:** [Frozen API design](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md), sections 3 and 7; shared ports and DTOs may change only through an explicit coordinated amendment.

**Global constraints:** Native `react-control` worktree from reviewed foundation. Own `frontend/src/`, `frontend/tests/`, `frontend/public/`, `frontend/README.md` and assigned docs. Coordinate package/config changes with foundation/integrator. Hosted install/test/build only; no secrets in bundles/storage/URLs, local server, dangerous HTML rendering or self-approved main merge.

**Review Focus (top 5):** Session/CSRF failure closes access (`session.test.tsx`); snapshot/SSE revision races (`projection.test.ts`); stale commands never overwrite (`commands.test.tsx`); private data/XSS containment (`scope-xss.test.tsx`); unknown/partial delivery stays distinct (`views.test.tsx`).

## Files and interfaces

Create `frontend/src/{main.tsx,App.tsx,styles.css}`, `frontend/src/api/{client.ts,session.ts,projection.ts}`, `frontend/src/views/{Scenes.tsx,Jobs.tsx,Deliveries.tsx,Memories.tsx,Identity.tsx,Budgets.tsx,Workers.tsx,Evolution.tsx,Experiments.tsx}`, reusable components under `frontend/src/components/`, and `frontend/tests/{session.test.tsx,projection.test.ts,commands.test.tsx,scope-xss.test.tsx,views.test.tsx}`. Browser integration tests live under `frontend/tests/e2e/` and are wired by integrator.

Public client surface: `request<T>(path: string, init?: RequestInit): Promise<T>`; `loadSnapshot(): Promise<ControlSnapshot>`; `applyProjection(state: ControlState, event: ProjectionEvent): ControlState`; `command<T>(path: string, method: string, body: unknown, expectedRevision?: Revision): Promise<T>`. These are frontend-local helpers over the frozen DTO/route contract, not new backend APIs. Revision is a canonical decimal string; compare using BigInt, never Number.

## Task 1 — Session and typed client

- [ ] Add compilable UI/client stubs and RED tests for configured bearer login, cookie session reload/logout, CSRF/origin headers, expired session, forbidden object and no secret storage. Assert API errors are rendered safely without raw backend bodies.
- [ ] Push and run `python3 scripts/ci/verify.py --suite frontend --expect failure`; confirm a named component/client assertion fails after install/typecheck succeeds.
- [ ] Implement login and in-memory CSRF state, credentialed same-origin fetch and typed error handling. Bearer input is cleared after login; no localStorage/sessionStorage/query token. Session loss clears authorized projections.
- [ ] Push GREEN and run `python3 scripts/ci/verify.py --suite frontend`; hosted job executes `npm ci`, `npm run typecheck`, `npm test -- --run`, `npm run build` with nonzero test counts.

## Task 2 — Snapshot and resumable projection reducer

- [ ] Add RED cases: snapshot at cursor followed by updates; duplicated/out-of-order event IDs/revisions; revision above 2^53; reconnect from cursor; expired cursor/resync; scope revocation and slow/disconnected stream.
- [ ] Implement bounded reducer keyed by aggregate kind and ID (identity uses canonical scene_id), increasing revisions only, reconnect/backoff and explicit resnapshot on `RESYNC_REQUIRED`. Do not silently replace authoritative state with optimistic edits or expose opaque cursors as global event counts.
- [ ] Push RED/GREEN evidence with frontend helper. Assert stale event cannot overwrite a newer delivery or restore deleted memory. Exercise role-gated optional admin snapshot fields, MemoryView live/tombstone union, IdentityView scope routing and identity refresh→GET /identity?scene_id=... without cross-scene projection.

## Task 3 — Commands and required views

- [ ] Add RED interaction tests for submit/cancel job, pause proactive activity, propose/correct/delete memory, change budgets and evolution evaluate/activate/promote/rollback. Existing records send quoted If-Match plus unique request/idempotency IDs; replay uses the same key only for the same request.
- [ ] Implement all required views and role/scope visibility. Use curiosity_gap iff curiosity, reject client activation fields in EvolutionProposal, and resolve EvidenceRef through GET /evidence/{kind}/{id}?revision=... for event/memory/operator_event. Show participation causes/silence, evidence lineage/disputes/time/scope, authorized identity history, queue/budget limits, worker degradation and experiment manifests. Render loading/empty/error/degraded states.
- [ ] A 409/428 refreshes current authority and requires deliberate resubmission with a new key; no automatic overwrite. Viewer never sees mutation controls; server rejection remains authoritative.
- [ ] Push RED/GREEN with frontend helper; record exact SHA/run/artifact evidence.

## Task 4 — Untrusted text, uncertainty and browser handoff

- [ ] Add RED malicious chat/name/claim/error fixtures: script/HTML/URL payload displays as text; private scene data is removed after permission change; no hidden reasoning/provider keys appear. Test unknown, partial, accepted-but-not-human-seen and cancellation-after-visible-content messages separately.
- [ ] Implement safe text rendering and concise evidence summaries, accessible labels/focus/status feedback and explicit unknown/partial delivery badges. No retry-unknown action exists.
- [ ] Add e2e scenarios ready for the actual server: login, snapshot/reconnect, command conflict, scoped memory lineage/delete, cancellation and rollback. Mock frontend tests do not claim real API integration; integrator runs `npm run test:e2e` against `qq-server`.
- [ ] Push final frontend GREEN. Report branch/base/SHA, RED/GREEN URLs/digests, tested views and e2e handoff to captain; do not merge main or start another local GUI server.

## Plan self-check

All required control views/actions are mapped to typed endpoints and meaningful tests. Permission removal, revision overflow, stale command and untrusted text are direct assertions. Product source is real, while cross-service browser acceptance remains the assembly gate.

## Scoped commit checkpoint

- [ ] For each RED/GREEN checkpoint, inspect the diff and stage only owned paths: `git add frontend/src/ frontend/tests/ frontend/public/ frontend/README.md`. Add only this module's separately assigned design/implementation document paths when actually changed. Commit and push the isolated checkpoint, then await the named run for that exact SHA. Report SHA/run URL/artifact digest only after observing its result; a commit does not authorize an unreviewed main merge.
