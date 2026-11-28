# Authenticated cognitive control plane design

> Date: 2026-11-28; implementation schedule resumed across 2026-11-29.
> [Decided] Implement approved t1 API v1 and React plan. The 2026-11-28 scheduling addendum authorizes starting from provisional `c3306568aeba978bebde91e0025ed53feb9c3356`; sync to actual reviewed t5 main and generated types before completion. No new product approval is required by this implementation note.

## 1. Intent and baseline

Provide operators an evidence-oriented, authenticated view of authorized scenes and safe controls over cognition. UI state never grants authority. At the provisional base, `frontend/index.html:1` points to an absent `src/main.tsx`; `frontend/package.json:10` provides frozen build/test commands, `frontend/vitest.config.ts:7` discovers owned component tests, and `contracts/v1/types.ts:741` defines the shared snapshot. There is no existing application to preserve or static dashboard to extend.

| Gap | Current | Required |
|---|---|---|
| D1 | Package harness only | Real cookie-session API client, in-memory CSRF, typed errors |
| D2 | No projections | Snapshot + fetch-based SSE, opaque resume, BigInt revision order, permission purge |
| D3 | No views | Scene/timeline/receipts, evidence/memory/identity, jobs/budgets/workers, evolution/experiments |
| D4 | No application tests | Behavioral RED/GREEN, untrusted text and private scope tests, integration handoff |

## 2. Implementation approach

Use the frozen React toolchain and native fetch, with no new dependencies. A same-origin client imports generated wire DTOs, handles safe errors and immutable command identities. A pure projection reducer orders each aggregate by exact uint64 revision. A lifecycle controller obtains a current session and snapshot, streams events, reauthorizes reconnects, and replaces state on gaps. Fetch-based SSE exposes HTTP 401/409, unlike opaque browser EventSource error events.

Separate focused view modules share labeled forms, safe plain-text rendering, an evidence resolver and a revision-aware command wrapper. A narrow left navigation and responsive main region show one task at a time; scene selection limits local views without inferring server rights. Viewer mutation controls and admin-only collections are absent. Read-only fallback screens distinguish unavailable, empty and degraded results.

A monolithic component would couple credential lifetime to unrelated form state. A mock-data dashboard would not satisfy the approved integration goal. Neither approach is used. Tests replace only network transport; production has no fixture mode or seeded records.

## 3. Field sources and invariants

- Session role, scenes, CSRF and permission revision come only from `SessionView`. Bearer input is cleared after submission and never persisted. Requests use same-origin cookies; no arbitrary API-base input or credential URL.
- Scene policy commands use `scene.policy.revision`; job, memory, budget and candidate commands use their respective revisions. Revision values remain strings and compare through BigInt after canonical uint64 validation.
- Command IDs are UUIDs; network-uncertain retries preserve the original body, request ID and idempotency key. Definitive stale failures refresh authority and require deliberate resubmission. No direct send/retry-unknown route exists.
- Stream cursors are opaque; HTTP 409 RESYNC_REQUIRED causes snapshot replacement. Scope/permission changes clear projection and detail state. Identity keys use scene ID. Tombstones replace live memories and invalidate detail/evidence caches.
- Receipts are `MessageReceipt` states, not human-read proof. Unknown and partial remain visible, with no resend control. Decisions expose only concise summaries/evidence.
- Memory content/provenance comes from current authorized search/get/lineage/evidence routes. Deleted payloads omit content; restricted derivations never become global behavioral fields. Evolution request input excludes server-owned activation/evaluation.

## 4. Verification and risks

All installs/builds/browser execution are hosted Actions only. First checkpoint adds compilable stubs and tests for missing behavior. A pre-main helper bootstrap limitation must be reported exactly; it does not permit claiming RED/GREEN or stopping independent code work. Test auth headers, lost-response idempotency, 401/403/409/428, revisions above 2^53, duplicate/stale events, gap resnapshot, per-scene identity, permission purge, XSS and uncertain receipts. Later real cross-service Playwright belongs to `tests/integration/browser/` with integrator-owned configuration.

| Risk | Mitigation |
|---|---|
| Permission loss while reconnecting | Hide sensitive workspace while reauthorizing; unmount details on loss |
| Late read/command restoring old private data | Abort/cancel lifecycle, generation guard and current-authority refresh |
| Malformed/unbounded SSE | Incremental UTF-8 framing, bounded frame buffer, resnapshot on invalid frames |
| Repeated operator click after network failure | Immutable pending command identity and disabled in-flight controls |
| Shared semantic schema defects | Follow intended API; coordinate t22/t23 fixes, never weaken frontend fixtures |

## 5. Pending gates

[Pending] Actual t5 reviewed SHA and regenerated types; exact-SHA hosted RED/GREEN; screenshots; actual app/browser integration; production TLS/provider/retention/hardware/live QQ validation. These remain evidence gates, not implemented capability claims.

## Appendix A. Authority map

| Subject | Frozen source |
|---|---|
| UI intent and private traces | approved architecture §7, lines 170–176 |
| Routes/auth/CAS/idempotency | API §7.1–7.2 |
| Snapshot/identity/resume | API §7.3, lines 416–424 |
| Tombstones/evidence | API lines 123–124, 235, 244, 384 |
| Frontend execution | API §9.2; React control plan tasks 1–4 |
