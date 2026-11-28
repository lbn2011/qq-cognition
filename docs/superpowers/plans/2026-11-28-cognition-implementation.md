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

1. Participation RED prepared: compilable ICognition stub observes everything; eight behavior tests require actual model-derived grounded speech, valid silence, pause semantics, cooldown, expiry/cancellation, output rejection and zero-budget handling. Experiment runner is explicitly NOT_IMPLEMENTED at this checkpoint, never a fabricated pass.
2. Identity/affect/curiosity: pending.
3. Specialists/tools: pending.
4. Evolution/experiments: pending.

## 4. Verification evidence

No local compile/install/provider/service/live QQ calls. Required final command: `python3 scripts/ci/verify.py --suite cognition`. RED, GREEN exact-SHA Actions evidence and artifact hashes will be appended after observation. C++ and model fixtures measure policy behavior, not human naturalness or neural training.

## Appendix A. Interface references

- `backend/common/include/qq/ports.hpp:73` — exact ICognition entry points.
- `backend/common/include/qq/model.hpp:1774` — DecisionContext and proposal results.
- `scripts/ci/run_suite.py:142` — original experiments/run.py CLI with optional JUnit.
