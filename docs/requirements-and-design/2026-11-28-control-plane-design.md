# Authenticated cognitive control plane design

> Date: 2026-11-28; implementation continued on 2026-11-29.
> [Decided] Implement approved t1 API v1 and React plan. The scheduling addendum authorizes provisional `c3306568aeba978bebde91e0025ed53feb9c3356`; reconcile actual reviewed t5 main and generated types before module completion.

## 1. Intent and baseline

Provide operators an authenticated view of authorized scenes, supporting evidence and deliberate cognition controls. UI state never grants authority. The provisional base supplied a locked package harness without application sources. The [application](../../frontend/src/App.tsx), [transport](../../frontend/src/api/client.ts), [controller](../../frontend/src/api/lifecycle.ts), [projections](../../frontend/src/api/projection.ts) and focused components now implement that missing layer. Production contains no fixture mode or fabricated service data.

| Gap | Implemented | Evidence boundary |
|---|---|---|
| D1: authentication | Same-origin cookie session, memory-only CSRF, typed failures and retained command identity | Hosted client tests; reviewed-base reconciliation pending |
| D2: recovery | Atomic snapshot/resume, bounded incremental SSE, exact revision ordering, private-state purge | Hosted lifecycle/reducer/decoder and cancellation/deletion regressions pass |
| D3: operator workspace | Scenes/activity/identity, receipts, memory/provenance, jobs/budgets/workers, evolution/experiments | Actual API calls and component tests; cross-service browser execution belongs to assembly |
| D4: verification | Observed behavioral RED followed by 40-test module GREEN | No browser screenshot, real-service, reviewed-main or full-framework pass claimed |

## 2. Implementation approach

Use the frozen React toolchain and native fetch, with no new dependencies. The client imports generated wire DTOs and handles safe errors and immutable command identities. The pure reducer orders each aggregate by canonical uint64 revision. The controller restores a session and snapshot before opening the stream. Fetch-based SSE exposes HTTP 401/409 so the client can distinguish reauthentication from a lost cursor.

Focused components share labeled forms, plain-text rendering, an authorized evidence resolver and a revision-aware command wrapper. Navigation shows one workspace at a time. Scene selection narrows the local view without granting rights. Viewer mutation controls and admin-only collections are absent. Loading, unavailable, empty and degraded results are distinct.

The snapshot is bounded to the server's collections. Explicit list/detail views supplement it; list pages use opaque cursors, a page size of 50 and a 500-row display bound. Stream frames are limited to 256 KiB. Event IDs and aggregate revision watermarks are bounded to 4,096; capacity forces a fresh snapshot rather than silent state loss.

## 3. Field sources and invariants

- Role, allowed scenes, CSRF and permission revision come only from `SessionView`. Bearer input is cleared after submission and never persisted. API requests use same-origin cookies; there is no arbitrary API-base field or credential URL.
- Policy commands use `scene.policy.revision`; job, memory, budget and candidate commands use their respective revisions. Revision values remain strings and compare with BigInt after canonical uint64 validation.
- UUID request/idempotency keys belong to an exact captured command. Network uncertainty, idempotency expiry and result redaction retain that identity. Conflicts show the current revision and require explicit refresh/review; no automatic overwrite or command replay occurs.
- A JSON editor retains the revision loaded with its draft, even if a live projection advances. An explicit retry retains the original payload and key. There is no delivery-send or unknown-delivery retry control.
- Opaque cursor HTTP 409 `RESYNC_REQUIRED` replaces the snapshot. Duplicates do not multiply contributions. Identity projection keys include the scene ID. Scope/permission loss clears the workspace and aborts outstanding reads.
- Stopping/replacing startup aborts session and snapshot requests. Cancelled or obsolete responses cannot install a session. Request deadlines cover body decoding as well as headers.
- An authorized memory tombstone strips cached claim/source fields and changes an internal content-cache key. The workspace remount discards open evidence, lineage, search results and drafts, including references to deleted children of an inspected root. Command identity remains in the client; nothing is automatically resubmitted.
- Receipts describe platform outcomes, not human-read proof. Unknown, partial and accepted outcomes remain distinct. Cancellation does not retract visible messages. Non-text segments render descriptive text without remote media loads.
- Memory/provenance comes from current authorized search/get/lineage/evidence routes. Deleted payloads omit content. Evolution input excludes server-owned activation/evaluation; comparisons show returned metrics, sample counts and manifest hashes without inferred quality claims.

## 4. Verification and risks

All installs, builds and browser execution are hosted Actions only. Tests replace network transport; production uses the real client. Proper RED checkpoints fail behavior assertions after typecheck, rather than missing imports or setup. The initial TS1294 checkpoint is explicitly excluded as behavioral RED.

| Risk | Mitigation |
|---|---|
| Permission loss or obsolete startup response | Hide workspace while reauthorizing, abort startup and guard authorization generation |
| Deleted content retained through another detail | Tombstone-triggered workspace cache invalidation |
| Scope switch paints old page rows | Filter by current page/principal/policy context during render, before passive cleanup |
| Malformed/unbounded stream | Incremental UTF-8 framing, frame bounds and snapshot recovery |
| Repeated command after uncertain outcome | Captured payload/revision/key, synchronous in-flight lock and deliberate retry |
| Shared schema defects | Follow intended API and coordinate shared repairs; do not weaken fixtures |

## 5. Pending gates

[Pending] Actual t5 reviewed SHA/types reconciliation, fresh final-SHA frontend GREEN and successful required verifier command, hosted screenshots and integration handoff. The provisional source checkpoint now has observed 40-test GREEN.

Actual backend/browser integration belongs to the integrator's assembly work in the planned `tests/integration/browser/` directory. Production deployment, live QQ, provider/hardware validation and retention operations are outside this module's authorized validation scope; none is claimed.

## Appendix A. Authority map

| Subject | Frozen source |
|---|---|
| UI intent/private traces | [Approved architecture](2026-11-24-qq-cognition-architecture.md), section 7 |
| Routes/auth/CAS/idempotency | [API design](2026-11-28-qq-cognition-api-design.md), sections 7.1–7.2 |
| Snapshot/resume/tombstones/evidence | [API design](2026-11-28-qq-cognition-api-design.md), section 7.3 and DTO definitions |
| Wire types | [Generated contracts](../../contracts/v1/types.ts) |
| Execution ledger | [Implementation plan](../superpowers/plans/2026-11-28-control-plane-implementation.md) |

## Appendix B. Observed evidence

- Behavioral RED `7da810d09ef5e76197ccd3567d3664fe1537a49d`: [run 46164949788](https://github.com/lbn2011/qq-cognition/actions/runs/46164949788), 16 tests / 15 assertion failures / 0 errors after typecheck.
- Current source GREEN `666b6a8fb974e862c755e96c1c7a4d107a07da13`: [run 46173770569](https://github.com/lbn2011/qq-cognition/actions/runs/46173770569), 40 tests / 0 failures / 0 skipped; locked install, audit, typecheck, tests and build all exited 0. The three new privacy/lifecycle repairs are included.
- Earlier module GREEN `26d0f6e97c6545e41d84533bebda165e66971d73`: [run 46171808771](https://github.com/lbn2011/qq-cognition/actions/runs/46171808771), 35 tests / 0 failures / 0 skipped; locked install, audit, typecheck, tests and build all exited 0.
- That GREEN frontend artifact is `15272934909`, SHA-256 `42a1b07d2df098d0bcb4ed9b8cf0be07c967ea1de5077c5a95acf8bc3e8020a5`, verified against downloaded ZIP bytes.
- Additional boundary RED: [pagination 46172108195](https://github.com/lbn2011/qq-cognition/actions/runs/46172108195), [startup 46172481451](https://github.com/lbn2011/qq-cognition/actions/runs/46172481451), [deleted lineage 46173113593](https://github.com/lbn2011/qq-cognition/actions/runs/46173113593). The captured-draft and retained-command tests already pass; each repair follows an observed assertion failure.
- The provisional required helper attempt exited 1 with `Artifact was not produced for the requested suite.` Push metadata labels `requested_suite=foundation` despite an authenticated frontend suite artifact. This remains a helper/foundation gate, not a passed frontend helper or browser test.
