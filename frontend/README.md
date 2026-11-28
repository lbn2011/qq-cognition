# Authenticated cognitive control plane

A React/TypeScript client for the frozen API v1. Production uses same-origin HTTP and SSE and has no fixture-data mode. The source checkpoint `666b6a8fb974e862c755e96c1c7a4d107a07da13` has hosted **40-test GREEN**, including install, audit, typecheck and production build. Reviewed-base reconciliation, the required final verifier command and browser evidence remain pending; this is not a complete-framework or live-QQ claim.

## Application and authority

The [entry point](src/main.tsx) loads the [application](src/App.tsx). Serve the built assets on the backend's origin. There is no arbitrary API-base selector, token URL, client-side token configuration or browser-storage persistence. The [frozen package](package.json), [wire DTOs](../contracts/v1/types.ts) and [API design](../docs/requirements-and-design/2026-11-28-qq-cognition-api-design.md) govern integration.

Enter the administrator-configured bearer token in **Bearer token**, then **Connect**. It is sent only to session creation and cleared from the form. Subsequent requests use the HttpOnly same-origin cookie and memory-only CSRF. Viewer/operator/admin claims never override scene authorization. The server owns permissions, revisions and command outcomes.

| View | API v1 routes | Controls and behavior |
|---|---|---|
| Session/workspace | `/session`, `/snapshot`, `/events?after=…` | Restore or connect; initial snapshot before SSE; explicit sign-out/refresh |
| Scenes | `/scenes`, `/scenes/{id}`, `/scenes/{id}/events`, `/scenes/{id}/policy` | Activity, participation summaries, silence reasons, affect and evidence; operator policy/pause controls |
| Identity | `/identity?scene_id=…`, `/identity/history?scene_id=…` | Current scene-scoped identity, interests, expression and relationship/commitment references |
| Deliveries | Snapshot deliveries and `/deliveries` history | Accepted, unknown, partial and cancelled outcomes and actual message receipts; no send/resend action |
| Memory | `/memory/search`, `/memories`, `/memories/{id}`, `/memories/{id}/lineage`, `/memories/{id}/corrections` | Search and inspect; operator proposal/correction; deliberate admin deletion with If-Match |
| Evidence | `/evidence/{kind}/{id}?revision=…` | Authorized event/memory/operator-event inspection and redacted/deleted state |
| Jobs | `/jobs`, `/jobs/{id}`, `/jobs/{id}/cancel` | Exact create payload; conditional curiosity gap; inspect and revision-matched cancellation |
| Workers/budgets | `/workers`, `/budgets` | Reported capability/health; admin revision-matched global budget changes |
| Evolution/experiments | `/evolution`, `/evolution/{id}`, candidate action routes, `/experiments` | Admin proposal/evaluation/limited activation/promotion/rollback; registered experiment input and returned metric comparisons |

Navigation and buttons are role-gated; server authorization remains mandatory. JSON command editors accept the request fields only and show a typed error rather than accepting server-owned activation/state fields. Model IDs, holdouts, artifact revisions and evidence references must refer to real registered backend resources. Blank proposal templates are not defaults for an active policy.

## Safety and recovery

- Revisions stay canonical decimal strings and compare with BigInt. Policy commands use policy revision, not scene revision. Drafts retain their loaded revision; conflicts require deliberate refresh/review.
- Commands capture their exact body, request ID and idempotency key. Simultaneous identical calls share one in-flight request. An uncertain result offers only explicit retry of the captured command. Expired/redacted results do not create a replacement key. There is no offline mutation queue or automatic command replay.
- Unknown delivery is a platform outcome, separate from an uncertain HTTP command. Refreshing/cancelling does not resend messages or claim to retract them. Platform acceptance is not proof of human visibility.
- The controller obtains an atomic snapshot, resumes at its opaque cursor, deduplicates event IDs and rejects revision regressions. `RESYNC_REQUIRED` replaces state. No cursor positions are decoded or compared.
- Session loss clears the workspace and outstanding requests. Stop/restart aborts session/snapshot reads; cancelled or obsolete responses cannot install an old session. Requests have a 20-second deadline; SSE headers/idle watchdogs and bounded reconnect prevent an unbounded retry loop.
- Authorized memory tombstones remove cached claim/source fields and invalidate all open workspace details, searches, lineage and drafts, including deleted children of another root. Reopen a record to inspect current authority. This does not automatically replay any pending command.
- Page caches are bound to route/principal/policy during render, so a scope switch cannot paint old rows while effect cleanup waits. Pages use opaque next cursors, 50 records per request and a 500-row display limit.
- Remote text renders as React text. No raw HTML/Markdown execution, embedded provider content, implicit media fetches or hidden reasoning panel exists. Non-text message segments display descriptive text.
- Loading, empty, unavailable and degraded are distinct. A failed authority request is not an empty authoritative result. Missing workers/vector stages show returned health/degradation, never fabricated content or performance claims.

## Source map

- [Client](src/api/client.ts): safe same-origin transport, typed failures and command identity.
- [Projection reducer](src/api/projection.ts), [SSE decoder](src/api/stream.ts), [lifecycle](src/api/lifecycle.ts): bounded state, incremental framing, authorization and recovery.
- [Shared controls](src/components/shared.tsx): current-context reads/pages, JSON editors, error handling, captured commands and evidence resolution.
- [Scenes](src/components/ScenePanel.tsx), [memory](src/components/MemoryPanel.tsx), [operations](src/components/OperationsPanel.tsx), [evolution](src/components/EvolutionPanel.tsx): focused authority-backed views.
- [Synthetic fixtures](tests/fixtures.ts) and behavioral tests in the same directory; no live credentials, chat logs or real QQ account data.

## Verification evidence

All dependency installation, compilation, builds, services and browser execution belong in GitHub Actions. Do not run a replacement local server on the constrained development host. The [frozen workflow](../.github/workflows/verify.yml) invokes locked install/audit/typecheck/Vitest/build. The required repository helper is:

```sh
python3 scripts/ci/verify.py --suite frontend
```

The provisional helper attempt with `--expect failure` exited 1: `Artifact was not produced for the requested suite.` Push metadata identifies `requested_suite=foundation`, whereas the independently inspected module artifact identifies `suite=frontend`. This is a remaining foundation/helper gate; no CI files were changed here.

| Evidence | Checkpoint and result |
|---|---|
| Proper initial RED | `7da810d09ef5e76197ccd3567d3664fe1537a49d`, [run 46164949788](https://github.com/lbn2011/qq-cognition/actions/runs/46164949788): 16 tests / 15 assertion failures after successful typecheck. Initial TS1294 setup failure is excluded. |
| Complete-feature GREEN | `26d0f6e97c6545e41d84533bebda165e66971d73`, [run 46171808771](https://github.com/lbn2011/qq-cognition/actions/runs/46171808771): 35 tests pass; artifact `15272934909`, authenticated ZIP SHA-256 `42a1b07d2df098d0bcb4ed9b8cf0be07c967ea1de5077c5a95acf8bc3e8020a5`. |
| Current source GREEN | `666b6a8fb974e862c755e96c1c7a4d107a07da13`, [run 46173770569](https://github.com/lbn2011/qq-cognition/actions/runs/46173770569): 40 tests / 0 failures / 0 skipped; all five install/audit/typecheck/test/build commands exit 0. Artifact `15274304280`, authenticated ZIP SHA-256 `2a99ed31b643aa6ecd358d5c5bd138ef861855345a25b88b6556c88380dc3ded`. |

The 40 cases exercise transport/auth/idempotency (10), projections (5), SSE (3), lifecycle (6), shell/receipts/XSS (4), scene/memory controls (4), job/budget/evolution input (4), draft/retry/page boundaries (3), and open-lineage deletion (1). Each repaired behavior follows an observed hosted assertion RED. These network-fixture tests do not establish real backend, database, browser, hardware or QQ integration.

## Integrator handoff

Actual service/browser scenarios and scoped Playwright configuration belong to the integrator's planned `tests/integration/browser/` assembly work. Reconcile reviewed t5 main and regenerated contracts first; then rerun the final exact-SHA frontend helper and hosted browser checks. No package, lock, contract, backend or workflow changes are part of this module.

Use synthetic authenticated principals with viewer/operator/admin roles and distinct allowed/private scenes. Back real routes with ephemeral authority; do not use a production fixture mode. Provide a current document store, controlled worker/vector availability, registered holdout/model/artifact data and synthetic uncertain-delivery records. No real QQ or production credentials are needed.

Stable accessible controls include **Bearer token**, **Connect**, **Control views**, **Memory ID**, **Inspect memory**, **Inspect lineage**, **Pause proactive work**, **Job question**, **Job kind**, **Submit job**, **Cancel job**, and **Update global budgets**. Assert role restrictions and data, not CSS positions.

Browser cases must cover snapshot/change/subscription race; duplicate and stale events; expired cursor resnapshot; 401/private-scene purge; a stopped/replaced startup; scope pagination without a stale frame; deleted lineage/search/evidence caches; stale If-Match; retained uncertain-command identity; unknown/partial receipts without resend; literal XSS; authority 503 and optional-service degradation. Capture responsive desktop/narrow screenshots and keyboard focus/loading/error states in hosted CI. Screenshots and real-service browser evidence have not been produced by this module checkpoint.
