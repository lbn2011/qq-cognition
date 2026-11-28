# Authoritative Store and Scoped Memory Implementation Plan

> For agentic workers: REQUIRED SUB-SKILL: `subagent-driven-development` where permitted, otherwise `executing-plans`. Follow TDD; record actual hosted RED and GREEN evidence.

**Goal:** Implement durable repositories and scoped compositional retrieval against real MongoDB and Qdrant development services.

**Architecture:** The document store owns revisions, fences, permissions, provenance and tombstones. Qdrant is a rebuildable derived index driven by transactional outbox. Every candidate is hydrated and reauthorized; specialists only propose changes.

**Tech Stack:** C++20, mongo-cxx-driver 4.6.2 / mongo-c-driver 2.5.10, MongoDB 8.2.4 replica set, Qdrant 1.20.2 via shared HTTP stack, Catch2. Pins and exact signatures are in the [API specification](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md), sections 3–6.

**Spec:** [Frozen API design](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md), sections 3–4 and 6.1–6.2; shared ports and DTOs may change only through an explicit coordinated amendment.

**Global constraints:** Native `scoped-memory` worktree from reviewed foundation SHA. Own `backend/memory/`, `tests/memory/` and assigned memory docs; coordinate shared-contract changes. No local installation/build/services, SQLite substitution, credentials, reference source copying or production-fit claims. Tests use synthetic service data in Actions.

**Review Focus (top 5):** Fenced atomic mutations (`repository_test.cpp`); crash/outbox convergence (`outbox_test.cpp`); private-derived rights intersection (`scope_test.cpp`); immediate deletion blocking (`deletion_test.cpp`); independent-source/echo bounds (`retrieval_test.cpp`).

## Files and shared interfaces

Create `backend/memory/{CMakeLists.txt,include/qq/memory/repositories.hpp,include/qq/memory/service.hpp,src/repositories.cpp,src/service.cpp,src/outbox.cpp,src/retrieval.cpp}` and `tests/memory/{CMakeLists.txt,repository_test.cpp,outbox_test.cpp,scope_test.cpp,deletion_test.cpp,retrieval_test.cpp}`. Module target is `qq_memory`; all tests carry `memory` label.

Implement `IRuntimeRepository`, `IStateRepository`, `IProjectionRepository`, `IMemoryService` from shared `ports.hpp` unchanged. In particular, `Task<Result<AppendEventResult>> append_event(const CommandContext&, const IngressEvent&)`, `Task<Result<CommitResult<DeliveryIntent>>> admit_delivery(const CommandContext&, const ReplyDraft&)` and `Task<Result<EvidenceBundle>> query(const AuthContext&, const MemoryQuery&, std::stop_token)` are authority boundaries. Concrete factories take configuration/executor; Mongo driver headers stay private.

## Task 1 — Real transactional authority

- [ ] Add compilable repository stubs and failing tests: replayed event retains original sequence/epoch; conflicting payload is quarantined; concurrent expected revision has exactly one winner; a replaced owner cannot mutate; command/result/projection commit atomically; revisions 2^63 and UINT64_MAX round-trip through BSON Decimal128 and overflow rejects without write; arbitrary valid Ids map deterministically to UUIDv5 point IDs; saturated DB queue/deadline cannot block actor threads.
- [ ] Push RED and run `python3 scripts/ci/verify.py --suite memory --expect failure`. Verify the named assertion fails after the real replica set is ready; setup/no-tests failures do not qualify.
- [ ] Implement required collections/indexes, owner acquisition/renewal and conditional fence write in every mutation transaction. Recheck rights/evidence after transaction retries. Idempotency fingerprint conflicts must fail without duplicate effects.
- [ ] Add admission tests for stale epoch/evidence/policy/identity, retracted reply target, cancelled/expired job and deleted root. Implement `admit_delivery`, receipt CAS, durable inbox/jobs and permission-filtered projections. Receipt transactions persist accepted/unknown SpeechActivity with cooldown; restart restores it and never treats a proposed/rejected draft as speech. Implement fenced transition_evolution candidate+target CAS, immutable prior payload history and incompatible-job invalidation atomically; a rollback cannot overwrite a newer candidate. No network/model await inside a transaction.
- [ ] Push GREEN and run `python3 scripts/ci/verify.py --suite memory`; preserve run URL/SHA/artifact digest and real service test counts. Commit only owned paths.

## Task 2 — Outbox, restart and index rebuild

- [ ] Add RED faults after document commit/before index, after index/before acknowledgement, duplicate task, stale upsert after deletion and restart with pending work. Assert eventual current index state and no resurrection.
- [ ] Push/run memory with `--expect failure`; capture the convergence assertion.
- [ ] Implement transactionally created stable outbox operations, bounded retry/backoff, idempotent upsert/delete and current revision checks. Serialize per-memory work; Qdrant wait=true plus result.status=completed is mandatory, acknowledged/wait_timeout are not completion. Reconcile uncertain operations before newer writes and repair current tombstone/revision before acknowledgement; update_filter is not insert protection. Collection namespace includes provider/model/revision/dimensions/metric; mismatch never silently mixes embeddings.
- [ ] Implement rebuild from authoritative current records. Persist resume cursor; restart tests actually close/reopen clients and reconnect services.
- [ ] Push/run memory GREEN and record evidence; mock-only success is insufficient.

## Task 3 — Rights, corrections and deletion closure

- [ ] Add RED fixtures with two roots having disjoint audiences, stale vector permissions, a private-derived relationship/style, disputed time-varying claims and revoked source access. Assert group queries never return restricted content or hidden parent IDs.
- [ ] Implement all-source restriction intersection, current hydration/root validation, temporal/supersession filtering and correction lineage. Candidate confidence/self-reflection never auto-establishes support.
- [ ] Add deletion RED with more than 128 descendants: root tombstone immediately blocks every descendant before purge batches run, including cached contexts/admission; restart resumes cleanup. Replay original propose/correct after erase and resume old projections: no deleted claim/attribution/source excerpt may reappear; content-free MemoryTombstone/MemoryView replaces live content and cooldown timing survives activity redaction. Backup purge must remain pending.
- [ ] Implement durable closure task, bounded tombstone/index/cache/job invalidation and minimal content-free identity tombstones. Repeat permission checks at use/admission, not just search.
- [ ] Push RED/GREEN evidence with the memory helper for each behavioral change; inspect deletion and scope reports before scoped commits.

## Task 4 — Evidence retrieval and echoes

- [ ] Add RED assertions for lexical-only fallback, vector outage, root-source deduplication, echo depth ≤2/items ≤16, hop decay 0.5 and hypothetical links not adding factual support.
- [ ] Implement bounded lexical/recent retrieval, optional vector merge/RRF, authorized excerpts and explicit degradation signals. Hydrate every echo hop; repeated reflections count one root.
- [ ] Push and run `python3 scripts/ci/verify.py --suite memory` GREEN after preserved RED. Report module factory/configuration, schema/index migration, restart/fault evidence and remaining production retention/sizing decisions to captain. Do not merge main.

## Plan self-check

Exact port signatures come from one API; all authority and retrieval behavior has decisive tests. Real services and restart faults are required, while production resource fit, retention and backup expiry stay pending. Run no resource-heavy local verification.

## Scoped commit checkpoint

- [ ] For each RED/GREEN checkpoint, inspect the diff and stage only owned paths: `git add backend/memory/ tests/memory/`. Add only this module's separately assigned design/implementation document paths when actually changed. Commit and push the isolated checkpoint, then await the named run for that exact SHA. Report SHA/run URL/artifact digest only after observing its result; a commit does not authorize an unreviewed main merge.
