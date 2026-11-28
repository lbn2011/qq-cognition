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
2. Identity/affect/curiosity implementation: pending.
3. Specialists/tools: transcript, trusted arguments, rejected-attempt budgets and echo cases prepared against the stub.
4. Evolution/experiments: trusted frozen-manifest gate and atomic-port lifecycle fixtures prepared against explicit NOT_IMPLEMENTED stubs.

## 4. Verification evidence

No local compile/install/provider/service/live QQ calls. Required final command: `python3 scripts/ci/verify.py --suite cognition`. RED, GREEN exact-SHA Actions evidence and artifact hashes will be appended after observation. C++ and model fixtures measure policy behavior, not human naturalness or neural training.

## Appendix A. Interface references

- `backend/common/include/qq/ports.hpp:73` — exact ICognition entry points.
- `backend/common/include/qq/model.hpp:1774` — DecisionContext and proposal results.
- `scripts/ci/run_suite.py:142` — original experiments/run.py CLI with optional JUnit.
