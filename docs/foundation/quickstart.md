# Foundation contributor quickstart

Status: shared contracts and verification scaffolding. Runtime, memory, cognition, UI and executable composition are later owned modules. A foundation pass does not mean those modules, live QQ, model quality, Windows inference or deployment have passed.

## Authority and checkout

Read `AGENTS.md`, the approved architecture, and `docs/requirements-and-design/2026-11-28-qq-cognition-api-design.md` at t1 commit `8faefd6e29e1fa51fcebf6ce18f533bcfd7e4105`. This branch includes that ancestor. The API document freezes DTOs, ports, HTTP auth/preconditions, service versions and staged coverage. Do not replace interfaces with local approximations.

Use one isolated native worktree per module. After the integrator publishes the independently verified/reviewed foundation merge, branch from that exact main SHA. Do not branch module implementations from an unreviewed recovery branch. Keep commits and branch tips immutable after sending an exact-SHA verification/review request.

## Resource policy

On the constrained coordinator host, edit source, inspect Git state and run bounded syntax/generation/diff checks only. Do not install dependencies, compile C++, run npm builds, start MongoDB/Qdrant/NapCat/models or run sanitizers here. All install/build/service/test commands below run on GitHub-hosted runners through the verification workflow.

Copy `.env.example` only in a future authorized deployment environment. Its values are fixture placeholders. Supply actual credentials through private configuration; never commit them or put bearer/session tokens in browser storage, URLs or logs. No default production token exists.

## Normal module verification

1. Implement real tests first and push a behavioral RED commit. Record the exact SHA, Actions URL and named assertion. A configure/download/compile failure alone is not behavioral RED.
2. Implement the bounded behavior in the owned paths, preserving t1 contracts.
3. Stage explicit paths, run source checks, commit, and push the module branch.
4. From the clean worktree run `python3 scripts/ci/verify.py --suite runtime` (replace `runtime` with `memory`, `cognition`, `frontend` or `integration`). The script verifies local/requested/remote SHA equality, dispatches on that ref once the workflow is registered on main, waits for exactly its request ID, and checks the Actions artifact digest and evidence file hashes.
5. Send the immutable SHA and observed artifact/run receipt for independent verification and review. Only the designated integrator merges reviewed branches.

Before the workflow exists on main, branch pushes provide bootstrap evidence. `python3 scripts/ci/verify.py --suite foundation` consumes the unique exact-SHA push run, explicitly reports `push_bootstrap`, and never pretends a dispatch succeeded. Missing/ambiguous/wrong-suite/failed runs are errors.

## Contract source and generation

`contracts/catalog.py` contains closed DTO shapes; `contracts/http.py` contains the exact operation inventory. `python3 scripts/contracts/generate.py` deterministically emits JSON Schema 2020-12, OpenAPI 3.1 (`openapi.yaml` is JSON syntax, valid YAML), TypeScript types and C++ model/port headers. `--check` rejects drift. Generated artifacts are committed, including strict decimal-string uint64 revisions. Never hand-edit generated files.

`contracts/fixtures/v1/cases.json` is a committed witness/mutation corpus. `make_fixtures.py` materializes its structural seeds; review all changed expectations against the API, including hand-authored negative boundaries. CI independently validates the committed bytes using Python jsonschema and the C++ bounded parser/validator. This checks wire shape, not repository transaction behavior or all runtime semantic invariants.

The authenticated-control skeleton is the shared `AuthContext`, `CommandContext`, typed ports, closed request/response types and secured OpenAPI route/header inventory. Session issuance, cookie handling, persistent authorization, idempotency transactions, HTTP routing and rate limits belong to executable assembly and must be exercised there; they are not implemented by a schema pass.

## Build/test conventions for module authors

The hosted runner installs Python 3.12.16, Node 26.13.1/npm 11.20.0, checksum-verified Clang 20.1.8/CMake 4.5.1/Ninja 1.13.2, and the locked language dependencies. C++20 project code uses warnings as errors; sanitizer builds enable `QQ_SANITIZE=ON` with ASan+UBSan. Dependency identities are in `cmake/Dependencies.cmake`, `frontend/package-lock.json`, `scripts/ci/requirements.lock`, and `infra/ci/*.lock.json`; do not silently update them to make a failure disappear.

Each module supplies its native CMake file and nonempty CTest cases labeled for its suite. No disabled/skip-only placeholders count. The root verifies requested module paths exist. Link the `qq_common` target, which exposes generated contracts and Boost async interfaces; return typed proposals through the frozen ports. Module CMake files must be usable independently for their own suite without linking other unfinished implementations.

- Runtime: `backend/core/`, `backend/adapters/`, `tests/runtime/`, `tests/adapters/`; labels `runtime` and `adapters`.
- Memory: `backend/memory/`, `tests/memory/`; label `memory`. Use `QQ_MONGO_URI` and `QQ_QDRANT_URL`; Mongo URI uses the `qq-ci` replica set and direct loopback fixture connection. The suite starts actual locked containers and requires a writable replica-set primary. Module tests must prove transactions, fences, restart/reconciliation and authorized hydration; readiness alone is not those tests.
- Cognition: `backend/cognition/`, `tests/cognition/`, `experiments/`; label `cognition`. Keep the approved `python3 experiments/run.py --fixture-only --output artifacts/experiments.json` command. Hosted verification adds optional `--junit <absolute artifacts/cognition/experiments.xml path>`; JSON and JUnit must derive from the same actual nonempty H1–H5/baseline/ablation fixture cases. See the reporting agreement in `verification.md`. Fixture model identity is `fixture-chat-v1`; report measurements without claiming model superiority.
- Frontend: `frontend/src/`, `frontend/tests/`; normal `typecheck`, `test`, `build` scripts. The existing `test:foundation`/`build:foundation` exercise only the isolated shared-contract harness. They do not validate an absent UI.
- Assembly: `backend/app/`, `tests/integration/`, `frontend/e2e/`; CTest label `integration`. `QQ_BUILD_APP=ON`; executable convention `build-integration/backend/app/qq-server`. Playwright uses `QQ_APP_BINARY` and emits `artifacts/browser.xml`; its fixture config must own app startup/shutdown and actual browser requests. No live QQ or real model key is required.

`all` requires every module and every mandatory category. Explicitly requesting an absent suite reports `not_implemented` and fails. Pushes execute foundation plus all suites whose required native paths exist; missing modules remain separately listed rather than passing empty tests.
