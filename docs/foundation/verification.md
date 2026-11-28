# Foundation verification and evidence ledger

This ledger records observed history and how to reproduce verification. It is not independent implementation approval. The current candidate is the clean pushed branch tip; the exact-SHA receipt produced by `scripts/ci/verify.py` binds its actual result, run ID/attempt, artifact digest and file hashes. Never infer a candidate pass from this historical table.

| Phase | Immutable commit | Observed hosted run | Observation |
| --- | --- | --- | --- |
| t1 contract source | `8faefd6e29e1fa51fcebf6ce18f533bcfd7e4105` | Static requirements/preflight gate | Architecture/API and six plans; not executable verification |
| Prior nested-scope RED | `913801526866beb6c249d159f4f8db99641892e7` | https://github.com/lbn2011/qq-cognition/actions/runs/46133951387 | C++ `nested memory scopes reject cross-account aliases` failed at the expected Error assertion; 9 cases, 8 passed, 1 failed |
| Recovery suite-registry RED | `96fa00837b3c9e6d371a3e752df527197f757352` | https://github.com/lbn2011/qq-cognition/actions/runs/46136736779 | 14 Python cases, 10 passed, 4 failed: missing modules incorrectly ready, empty/missing XML accepted, actual two cases incorrectly counted as zero. Production runner stub returned those wrong results. |
| Evidence/nullable regression RED | `bef04b34d7aff0cbcd3e6a8ac6eb16680698f4d5` | https://github.com/lbn2011/qq-cognition/actions/runs/46142523382 | 17 Python cases, 3 explicit assertion failures: teardown returned zero, loader failure not classified as setup, optional structured response accepted null. Exact-SHA helper verified artifact SHA-256 `099d51a46e6b26c9a3418ec84e66706fb0e040cb99bfdeb70fbaa8788cb51ebe` as expected failure, not GREEN. |
| Optional budget-null validator failure | `f94132108b92af49e9fcf886bf2cdaf1eacf61df` | https://github.com/lbn2011/qq-cognition/actions/runs/46144001364 | All 17 Python cases passed; 1316 schema assertions had one failure: the budget cross-field format checker compared null with an integer before ordinary type validation. Recovery adds an integer guard; the committed negative fixture remains unchanged. |
| Frontend report-location rejection | `4f485a4e8d310904ffb2ff684ff441dbadf4945d` | https://github.com/lbn2011/qq-cognition/actions/runs/46146570144 | Python 17, schema 1316 and repository-security 8 passed. Vitest exited zero but wrote its report outside the checkout because its configured root changes output resolution. Missing mandatory report correctly failed the run; frontend tests/build and C++ were not yet verified. |
| Frozen runner-command RED | `1f68ee5d176e531e1e703c3e887c800cb2aac6fa` | https://github.com/lbn2011/qq-cognition/actions/runs/46148292851 | 20 Python cases, 17 passed, 3 assertion failures: rejected frozen build-dir argument, missing high-severity dependency audit, wrong browser script. Exact-SHA expected-failure receipt checked artifact SHA-256 `4a53cac116c68aed1061778ebeb71578ea676c6ac59a309516c74dbdfb94f9a8`. |
| Reporting-integrity RED | `063e6bbb37405bf00b9f17c4cddd02b9c87bda93` | https://github.com/lbn2011/qq-cognition/actions/runs/46148992843 | 24 Python cases, 17 passed, 7 explicit assertion failures including stale-JUnit acceptance, wrong cognition readiness/argv and ignored build directory. Exact-SHA expected-failure receipt checked artifact SHA-256 `de435e0cb892a52bd5fd214fa4edc90a06004f636c7cb1a738acaf38a0be0c92`. |
| Portable-schema build failure | `701ac6409bd680dcb9a8ebef9ac7e3874b24dc4b` | https://github.com/lbn2011/qq-cognition/actions/runs/46150452736 | All 24 Python, 1316 schema and 8 repository-security cases passed; npm audit found zero vulnerabilities; React fixtures and TypeScript/Vite build completed. C++ compilation correctly failed under unchanged warnings-as-errors because a 115594-byte generated literal exceeded the portable 65536-byte limit. Generator recovery emits 15 separate literals of at most 8192 characters and reconstructs identical schema bytes; C++/sanitizer success still requires the exact candidate receipt. |
| Hosted dependency graph | `a028bd4` (preserved ancestor) | https://github.com/lbn2011/qq-cognition/actions/runs/46132847480 | Hosted dependency-lock resolution; locks preserved, not regenerated on the constrained host |

The recovery tree was created natively from `foundation-ci` at full SHA `913801526866beb6c249d159f4f8db99641892e7`; t1 is an ancestor. The interrupted original worktree was left untouched. Four tracked patches and four explicit untracked locks were copied after binding source SHA/diff and comparing SHA-256 bytes and tracked diffs. The recovery branch is the sole t2 candidate for handoff; do not choose between similarly named old branches by their latest green badge.

## Verification commands and failure semantics

The required command is `python3 scripts/ci/verify.py --suite foundation`, run from a clean committed/pushed module worktree. Local HEAD, explicit/requested SHA and `origin` branch tip must agree. Once registered on the default branch it dispatches the selected workflow ref with that SHA and a unique random request ID. Before registration, it consumes only the exact branch-push run and labels the receipt `push_bootstrap`.

For historical evidence use `python3 scripts/ci/verify.py --suite foundation --bootstrap-run <run-id> --sha <full-sha> --ref <preserved-branch> --expect failure`. That path does not dispatch, checks remote-branch ancestry, exact workflow/repository/event/head and run attempt. Legacy bootstrap artifacts without the current evidence schema are deliberately rejected; the historical RED log observations above are not fabricated as new-schema helper receipts.

Exit codes: 0 means the requested expectation was actually satisfied (inspect `expected`/`actual_conclusion`); 1 means verification or test failure; 2 means local/remote/credential/workflow preflight failure; 3 means missing or timed-out evidence. An expected-failure exit 0 is an observed RED, never a GREEN.

The helper rejects wrong repository/workflow/head/ref/event/request ID, unfinished/skipped/cancelled jobs, absent/ambiguous/expired artifacts, incorrect zip digest, unsafe archive members, mismatching run/attempt/file hashes, missing suite reports, zero actual cases, skipped tests, missing mandatory categories, failed commands and setup-only failures offered as behavioral RED. The filename/aggregate `tests=` attribute is not trusted; JUnit counts come from actual testcase elements. Report JSON binds all command argv/exit codes and stage timing.

## Coordinated experiment reporting and build outputs

The captain and cognition owner agreed on November 28, 2026 to an additive optional `--junit PATH` on the approved experiment entrypoint. The standalone research command remains `python3 experiments/run.py --fixture-only --output artifacts/experiments.json`. Hosted cognition verification runs the same command with `--junit <absolute artifacts/cognition/experiments.xml path>`. Readiness checks `experiments/run.py` together with cognition module/test CMake entrypoints; foundation supplies no fake experiment implementation.

Both files must describe the same actually executed nonempty H1–H5, baseline/ablation and equal-budget fixture cases, including fixture hashes and metrics in the original JSON research output. Standard JUnit contains the actual assertions/errors; its cases are counted with the existing strict parser rather than inferred from JSON metrics. Empty/skipped/missing reports and nonzero exits fail. Before running a reporting command, the designated previous JUnit file is removed; the previous experiment JSON is also removed. The newly generated JSON is copied byte-for-byte into `artifacts/cognition/experiments.json`, where the existing artifact file manifest hashes it along with XML/log evidence. The module owner must test optional-argument compatibility, JSON/JUnit case parity, assertion/error propagation, empty reports and output preservation in t8; those module behaviors are not claimed by foundation wiring tests.

The hosted runner supports `python3 scripts/ci/run_suite.py --suite <name> --build-dir <checkout-relative-directory>`. Normal builds use that directory; sanitizer builds append `-san`. With `--suite all`, each suite gets its own child directory. Defaults remain `build-<suite>` and `build-<suite>-san`. Playwright receives the matching app binary path through `QQ_APP_BINARY`.

## Actual staged coverage

| Suite | Required execution | Absent module policy |
| --- | --- | --- |
| foundation | Nonempty Python helper/registry tests; generated schema/OpenAPI/C++/TS drift and positive/negative wire fixtures; security/dependency/license checks; React contract harness and TypeScript/Vite build; normal and ASan+UBSan CTest fixtures | Always implemented; later modules are separately `not_implemented` |
| runtime | Core and adapter CTest fixtures plus ASan+UBSan; module plan requires real fixture HTTP/WS behavior | Missing required module/test CMake files fail |
| memory | Actual locked Mongo replica-set and Qdrant readiness plus repository/index CTest and sanitizers | Missing module/tests fail; readiness is not a replacement for transaction tests |
| cognition | CTest, sanitizers and nonempty H1–H5 experiment runner report | Missing implementation or experiment runner fails |
| frontend | `npm ci`, typecheck, actual src/test behavioral cases, Vite build | Isolated foundation harness cannot satisfy this suite |
| integration | All modules, real service-backed executable CTest, sanitizers, built UI and actual Playwright browser tests | Missing app/tests/e2e or zero reports fail |
| all | Every preceding suite with every mandatory category | Any missing suite fails |

Pushes run foundation and implemented modules only. A foundation-only push can succeed while the report truthfully lists later modules `not_implemented`; it cannot pass an explicit later suite or `all`. Each suite has its own hosted job, logs and reports; merge checks job identity before aggregating. Artifact retention is 14 days, so preserve external review receipts when longer evidence retention is required. Expired artifacts are not reusable evidence.

## Boundaries and pending validation

Foundation provides typed contracts and the authenticated-control interface skeleton. It does not issue browser sessions, mutate a database, implement cognitive behavior, deliver QQ messages, run a real model, demonstrate learning quality, validate Windows hardware or constitute deployment. Those claims remain pending their owned modules and independent gates. Remote service scaffolding is provided now; service-backed product behavior is only counted once actual module tests exist. No new project license is granted by dependency notices.
