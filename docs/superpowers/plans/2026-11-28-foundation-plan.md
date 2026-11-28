# Foundation and Exact-SHA CI Implementation Plan

> For agentic workers: REQUIRED SUB-SKILL: use `subagent-driven-development` where permitted, or `executing-plans` for direct execution. Check off each bite-sized step. This approved plan needs no second start/design approval.

**Goal:** Deliver the common C++/wire foundation and honest remote verification infrastructure before module work begins.

**Architecture:** A header/value-contract library, schema fixtures, composable optional module targets and suite-counting Actions runner. Foundation validates its own frontend harness, while absent product modules remain explicitly unimplemented. The first workflow uses exact-SHA push evidence; registered workflows use uniquely correlated dispatch.

**Tech Stack:** C++20/Clang 20.1.8, Boost 1.92.0, JSON 3.12.0, Catch2 3.16.1, CMake 4.5.1/Ninja 1.13.2, Node 26.13.1, pinned React/TypeScript/Vite/Vitest, Python 3.12/jsonschema 4.26.0. All dependency pins and schemas are in the [API specification](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md).

**Spec:** API sections 2–4 and 7–10 are normative. This plan creates scripts/workflows; they do not exist at the bootstrap baseline.

**Global constraints:** New native `foundation-ci` worktree from the completed architecture SHA; no changes in main or another member's tree. Install, compile, npm, sanitizer and services run only on hosted Actions. Scoped git add; no secrets/reference clones/new project license. Only foundation paths listed below. Do not create module-local production sources or claim absent modules passed.

**Review Focus (top 5):**

1. Wrong/stale SHA cannot produce green evidence: `test_verify.py::test_rejects_wrong_head_and_request`.
2. Missing/no-test/skipped mandatory suites fail: `test_suite_registry.py::test_absent_suite_is_not_implemented` and `test_empty_ctest_fails`.
3. Schema/C++/TS match and numeric rights are safe: `contracts_test.cpp`, `test_contracts.py`, `contract.test.tsx`.
4. Push bootstrap is honest and TDD failure is behavioral: `test_verify.py::test_bootstrap_exact_push_and_named_failure`.
5. Auth/scope/revision defaults fail closed: negative contract fixtures and `auth_contract_test.cpp`.

## Files and boundaries

Create root `CMakeLists.txt`, `backend/CMakeLists.txt`, `cmake/Dependencies.cmake`, `cmake/QQModule.cmake`, `backend/common/CMakeLists.txt`, `backend/common/include/qq/{result,types,model,ports,wire}.hpp`, `backend/common/src/wire.cpp`.

Create `contracts/v1/{schema.json,openapi.yaml,types.ts}`, `contracts/fixtures/v1/`, `tests/foundation/{CMakeLists.txt,contracts_test.cpp,auth_contract_test.cpp,test_contracts.py,test_verify.py,test_suite_registry.py,test_repository_policy.py}`, and `tests/foundation/frontend/{index.html,main.tsx,contract.test.tsx,vite.config.ts}`.

Create `scripts/ci/{verify.py,run_suite.py,report.py,resolve_dependencies.py}`, `scripts/contracts/check.py`, `scripts/security/check_repository.py`, `.github/workflows/verify.yml`, `infra/{dependencies.lock.json,compose.ci.yml}`, `docs/foundation/{quickstart.md,ownership.md,verification.md}`. Add only fixture values in `.env.example`; update `.gitignore`, `README.md`, `AGENTS.md` as needed. Ignore `.agents/`, `.agent-teams/`, references, build/install/artifact data and secrets. The frontend-owned foundation files are package/lock/tsconfigs/index/Vite/Vitest config, not `frontend/src/`, tests or public assets.

## Task 1 — Make CI runnable with a real failing revision contract

- [ ] Step 1: Create the native worktree from the architecture branch; record base SHA and inspect current root/ignore state. Read AGENTS and exact API types before edits.
- [ ] Step 2: Add a minimal compilable `qq_common`, Catch2 test registration and a wire parser stub. Write `TEST_CASE("revision above JavaScript safe range round-trips", "[foundation]")`: parse/serialize `"9007199254740993"`, require exact `uint64_t` value and identical string; reject `"01"` and `"18446744073709551616"`. Stub returns a validation error, producing the named assertion failure rather than a missing-symbol/build error.
- [ ] Step 3: Create a push-trigger workflow with pinned checkout/toolchain, real configure/build/CTest and `if: always()` evidence upload. Minimal reporter must preserve test exit codes and checkout SHA even for RED. Do not replace failure with `continue-on-error`.
- [ ] Step 4: Commit only these exact test/stub/workflow paths and push the RED branch. Before `verify.py` exists, obtain its push run with `gh run list --workflow verify.yml --branch foundation-ci --json databaseId,headSha,event,conclusion,url`; inspect `gh run view <run-id> --log-failed` and verify its exact `headSha`. Record the named assertion, not an infrastructure failure.
- [ ] Step 5: Implement canonical bounded decimal parse/serialize, finish the helper bootstrap path, then validate the preserved RED run using `python3 scripts/ci/verify.py --suite foundation --sha <red-sha> --ref foundation-ci --bootstrap-run <red-run-id> --expect failure`. Historical --bootstrap-run mode only reads the preserved exact-SHA push evidence, verifies remote branch ancestry and never dispatches/repoints the worktree. Fresh dispatch still requires HEAD and remote tip to match.
- [ ] Step 6: Push GREEN and run `python3 scripts/ci/verify.py --suite foundation`. Preserve actual run URL, SHA, assertion counts and artifact digest. No local build or npm command.

## Task 2 — Complete typed values, ports and schema parity

- [ ] Step 1: Add all API section 3/4 DTO declarations and serializers. Before serializer implementations, add RED tests for scope absence, unknown JSON members, enum variants, omitted-vs-null optional fields, UTC normalization, source restrictions, oversized arrays and weak worker generations. Freeze IngressEvent/NormalizedEvent ownership, OutboundMessage/MessageReceipt, MemoryView tombstones, typed curiosity, SpeechActivity, tool-call history, ArtifactKey/atomic evolution transition and role-gated/scene-scoped projection variants from the corrected API; test their invalid variants.
- [ ] Step 2: Add schema `$defs` and OpenAPI references for every named request/response and worker/model frame. Add TypeScript declarations in `contracts/v1/types.ts`, not another private frontend DTO set. `scripts/contracts/check.py` validates schema itself, positive and negative fixtures, required fields and exact route/body consistency.
- [ ] Step 3: Push the named failing validation case and run `python3 scripts/ci/verify.py --suite foundation --expect failure`. Confirm compilation succeeds and the intended fixture/assertion fails.
- [ ] Step 4: Implement the missing validation only. C++ `Result<T>` uses variant rather than C++23 expected; ports preserve exact signatures. `AuthContext` is never accepted from client JSON. Public DTO serializers omit forbidden fields instead of serializing null placeholders.
- [ ] Step 5: Push and run `python3 scripts/ci/verify.py --suite foundation`; inspect nonzero C++/schema/frontend contract test counts. Commit the contract implementation with explicit scoped paths.

## Task 3 — Build suite composition and prove no false-green modules

- [ ] Step 1: Write RED Python tests for `run_suite.py`: absent module returns `NOT_IMPLEMENTED`; absent tests never become pass; CTest no-tests fails; all requires all modules; nonzero commands propagate; suite request cannot be shell-injected.
- [ ] Step 2: Implement `QQ_SUITE=foundation|runtime|memory|cognition|frontend|integration|all`, `QQ_BUILD_APP`, `QQ_SANITIZE`, target warning flags and optional module-local discovery. Root composition links only existing module targets; a specifically requested missing target is an error. Add Catch labels and `--no-tests=error`.
- [ ] Step 3: Add the standalone frontend foundation harness; package scripts are `test:foundation`, `build:foundation`, `typecheck`, `test`, `build`, `test:e2e`. Normal product commands must fail when the product source is absent. The harness imports React and real shared contracts and tests HTML escaping plus stale revision handling; it is not reported as a product UI pass.
- [ ] Step 4: Push RED/GREEN around the suite-count behavior, invoking the foundation helper each time with the appropriate expectation. Assert suite evidence lists runtime/memory/cognition/frontend/integration as `not_implemented` at this stage and that `--suite all` does not pass.
- [ ] Step 5: Document exact module target names/CMake include conventions and scripts. Commit only foundation-owned paths.

## Task 4 — Make dispatch/wait/artifact verification adversarially reliable

- [ ] Step 1: Write RED unit tests with fake `gh` JSON: wrong SHA/ref/event/request ID, latest unrelated successful run, in-progress job, skipped job, timeout, missing artifact, digest mismatch, path traversal, unauthorized download and setup-only failure cannot pass. A named assertion failure can satisfy `--expect failure`; unavailable toolchain cannot.
- [ ] Step 2: Implement local clean-tree/origin/exact-remote-head preflight; unique dispatch inputs and run-name correlation; bounded waiting; default-branch-registration detection; exact push-bootstrap fallback only. Default `--suite foundation` works after push with no local compilation.
- [ ] Step 3: Implement `verification.json` and artifacts per API section 9, preserving exit codes, test counts and run attempts. Use safe structured subprocess arguments, no shell expansion of branch/suite/body inputs. Validate extracted paths before any file write.
- [ ] Step 4: Push RED/GREEN with foundation verification. Inspect actual workflow logs in addition to mocked helper tests; exact candidate SHA must be present inside artifacts and the Actions API response.
- [ ] Step 5: Publish helper usage, exit codes, push-bootstrap limitation and module/all readiness semantics in `docs/foundation/verification.md`. Do not call a missing/disabled workflow a pass.

## Task 5 — Lock dependencies remotely and complete hosted security/service infrastructure

- [ ] Step 1: Resolve official immutable commits/checksums and image digests through bounded hosted jobs; use the API source-pin table. Resolve a real Clang 20.1.8 hosted installation source and verify its checksum before GREEN; the requirements doc does not assert a prebuilt asset exists. If unavailable, report an evidence-backed pin amendment rather than fabricate one. Inventory dependency licenses/notices without adding a project license.
- [ ] Step 2: Generate npm `package-lock.json` in Actions with Node 26.13.1/npm 11.20.0, download only the lock artifact and inspect/commit it; all following jobs use `npm ci`. Lock Python transitive hashes. Freeze tool/action/source/container digests in `infra/dependencies.lock.json`.
- [ ] Step 3: Add RED policy tests rejecting floating tags/ranges, unresolved hashes, tracked credentials/reference/team artifacts and default auth bypass. Add `.env.example` fake tokens and external service variables; no real connection credentials.
- [ ] Step 4: Add MongoDB replica-set and Qdrant fixture setup in `infra/compose.ci.yml`; service-backed jobs connect only when relevant suites exist. Add hosted ASan/UBSan, dependency audit and repository/auth-contract security checks. Do not claim foundation has already tested unimplemented memory persistence.
- [ ] Step 5: Push and run final `python3 scripts/ci/verify.py --suite foundation`; inspect all required jobs and test counts, not only overall conclusion. Review tracked-file list for scoped changes and sensitive data.
- [ ] Step 6: Report branch/base/candidate SHA, RED/GREEN URLs/digests, missing modules, integration instructions and exact command to captain. Independent verifier/reviewer handle acceptance; do not merge main or self-approve.

## Plan self-check

- Every API foundation requirement maps to a positive and negative test; module behavior is deliberately not fabricated.
- Exact public signatures and schema fields are in the API spec, avoiding private substitute APIs.
- RED is an observed behavioral assertion on a pushed SHA; GREEN is an observed exact-SHA Actions result.
- The staged suite truth table, default-branch dispatch limitation and artifact integrity receive direct tests.
- This is foundation scope only; module/app plans carry their own behavior and real integration gates.
