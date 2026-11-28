# Path ownership and integration protocol

The t1 API document section 2 is authoritative. This file is the contributor checklist, not a second interface design.

| Owner | Paths | Required handoff |
| --- | --- | --- |
| Foundation | root CMake, `cmake/`, `backend/CMakeLists.txt`, `backend/common/`, `contracts/`, `tests/foundation/`, `scripts/`, `infra/`, `.github/`, frontend package/lock/tsconfig/vite/vitest/index skeleton, `.gitignore`, `.env.example`, `README.md`, `AGENTS.md`, `docs/foundation/` | Locked shared types/ports, honest nonempty suites, hosted RED/GREEN and exact-SHA receipt |
| Runtime | `backend/core/`, `backend/adapters/`, `tests/runtime/`, `tests/adapters/` | Event/scene/job/delivery runtime; OneBot/model/worker real fixture-network tests; no repository ownership drift |
| Memory | `backend/memory/`, `tests/memory/` | Authoritative Mongo repositories, Qdrant derived index, service-backed adversarial tests |
| Cognition | `backend/cognition/`, `tests/cognition/`, `experiments/` | Bounded evidence-based proposals, cognition/evolution tests, H1–H5 experiments |
| Frontend | `frontend/src/`, `frontend/tests/` | Authenticated control UI and real behavioral rendering/request/reconnect tests |
| Integrator assembly | `backend/app/`, `tests/integration/`, `frontend/e2e/`, narrowly scoped wiring | Runnable composition, actual endpoints, browser/service failure tests and all-suite evidence |
| Independent verifier/reviewer | Read all; narrowly assigned test additions if authorized | Exact bytes, independent findings, explicit pass only after acceptance |

Do not create placeholder module directories/CMake/tests to satisfy readiness detection. Tests must assert the specified observable behavior. Foundation tests compile the API, not an implementation substitute. Requests to change a shared signature/schema/lock must go through the captain so all dependent contracts remain aligned.

Integration order: t1 contracts → foundation implementation → independent foundation verification/review → designated integrator foundation main merge → runtime/memory/cognition/frontend parallel → app assembly → independent all-suite verification/review → designated integrator main merge. A teammate message is not a formal gate verdict. Keep original commits and Actions links; no force pushes or destructive resets.

Excluded paths `references/`, `data/`, `runtime-data/`, `.agents/`, `.agent-teams/`, credentials and build artifacts stay untracked. Reference clones are read-only research, not source templates. The repository intentionally has no project license until the human selects one; third-party license notices are only dependency attribution.
