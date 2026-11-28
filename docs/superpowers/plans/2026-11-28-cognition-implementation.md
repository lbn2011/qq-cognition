# Cognition Implementation Ledger

> [Decided, scheduling addendum 2026-11-28] Start t8 immediately from provisional `c3306568aeba978bebde91e0025ed53feb9c3356`; reconcile reviewed t5/common changes before completion. No new architecture/start approval. Module-only changes, remote builds, quota zero.

## 1. Authority and baseline

Approved architecture and frozen API `8faefd6e29e1fa51fcebf6ce18f533bcfd7e4105`; execute `2026-11-28-semantic-cognition-plan.md` tasks 1–4. Native worktree `semantic-cognition`, branch of the same name, provisional start `c3306568aeba978bebde91e0025ed53feb9c3356`. Initial tracked tree clean. Reviewed-base reconciliation is pending.

## 2. Execution decisions

- Ruling: record this ledger in the expressly owned implementation-document path rather than a skill-private scratch directory — task limits writes to owned paths — risk is manual checkpoint bookkeeping.
- Ruling: use compact private semantic model-result schema and host-stamp shared output DTOs — scope/revisions/deadlines are trusted runtime values — raw provider DTOs cannot forge authority.
- Ruling: no subagent or self-approval; designated independent team review follows — quota0 and explicit team gate override skill fan-out — no independent review is claimed here.
- Ruling: a paused scene still evaluates direct foreground requests; cooldown and actual remaining budgets remain hard constraints — frozen API policy — incorrect broad pause would drop addressed user work.

## 3. Checkpoints

1. Participation/identity/curiosity RED observed at `2f22c1c44e33ab56359c7a5a6b62726983daedd2`: hosted compilation succeeded; 17 executed Catch2 cases, 14 assertion failures. Run https://github.com/lbn2011/qq-cognition/actions/runs/46163432319, cognition job141035637107. Direct draft, prompt privacy/hydration, affect decay, stale/cancel and bounded curiosity failures were observed. The earlier `91a7fda22bc2ab5117c04c1723d1734fe510a27a` run failed stub unused-private-field compilation and is not behavioral RED.
2. Identity/affect/curiosity: actual injected-model decisions, bounded prompt/hydration, scene half-life, interest/silence and useful-gap continuations implemented after the observed RED.
3. Specialists/evolution RED observed at `b12faffd9b8d7de96af654f07c8b106878e7d5b0`: run https://github.com/lbn2011/qq-cognition/actions/runs/46165633203 compiled and executed 25 real cases, 21 assertion failures, including tools/transcripts, root deduplication, SHA/gate, lifecycle and atomic-port forwarding. The earlier d51a70b run failed a test enum/string comparison at compile time and is not behavioral RED.
4. `8311cca21bc5f75476d202a978dc02fbac2a03ad`, run https://github.com/lbn2011/qq-cognition/actions/runs/46168611537: 25/25 normal C++ cases and 25/25 ASan+UBSan cases passed. The complete workflow failed because the experiment runner was still an explicit NOT_IMPLEMENTED placeholder. This is not complete module GREEN.
5. Actual H1–H5 native probe, original-compatible Python JSON runner, optional same-case JUnit, four runner unit tests and design document prepared. Reporter unit tests and Python AST checks passed locally (lightweight only); no local C++ build. One initial runner test wrongly demanded a fabricated research case for zero execution; corrected to require an empty actual case list and an explicit validation error.
6. [Pending] Hosted experiment compilation/execution, artifact digests, reviewed-foundation reconciliation, final required cognition helper and independent review.

## 4. Verification evidence

No local compile/install/provider/service/live QQ calls. Required final command: `python3 scripts/ci/verify.py --suite cognition`. RED, GREEN exact-SHA Actions evidence and artifact hashes will be appended after observation. C++ and model fixtures measure policy behavior, not human naturalness or neural training.

## Appendix A. Interface references

- `backend/common/include/qq/ports.hpp:73` — exact ICognition entry points.
- `backend/common/include/qq/model.hpp:1774` — DecisionContext and proposal results.
- `scripts/ci/run_suite.py:142` — original experiments/run.py CLI with optional JUnit.
