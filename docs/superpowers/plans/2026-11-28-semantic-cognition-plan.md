# Semantic Cognition and Candidate Evolution Implementation Plan

> For agentic workers: REQUIRED SUB-SKILL: `subagent-driven-development` where permitted, otherwise `executing-plans`. Preserve real TDD RED/GREEN runs; no repeated design/start approval is needed.

**Goal:** Implement context-sensitive participation, scene affect, bounded curiosity/specialists and evidence-gated artifact evolution with falsifiable fixture experiments.

**Architecture:** Cognition consumes immutable authorized scene/identity/evidence snapshots through a budgeted model port and returns proposals. Runtime owns admission/send/budgets; repositories own writes. Stable personality rules and restricted scene derivations cannot be autonomously broadened.

**Tech Stack:** C++20, shared Boost/JSON/Catch2 foundation, Python fixture experiment runner; exact [API contracts](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md), sections 3–6 and 10.

**Spec:** [Frozen API design](../../requirements-and-design/2026-11-28-qq-cognition-api-design.md), sections 3–6; shared ports and DTOs may change only through an explicit coordinated amendment.

**Global constraints:** Native `semantic-cognition` worktree from reviewed foundation; own `backend/cognition/`, `tests/cognition/`, `experiments/` and assigned docs. No source/weight/permission/core-rule self-modification, arbitrary tool execution, live provider keys, local build/install or claims of AGI/neural training. Shared contract edits require coordination.

**Review Focus (top 5):** Silence is valid (`participation_test.cpp`); scene-local affect/derived behavior (`identity_affect_test.cpp`); nonbusy bounded curiosity (`curiosity_test.cpp`); specialist aggregate budgets (`specialist_test.cpp`); frozen-holdout eligibility/rollback (`evolution_test.cpp`).

## Files and interfaces

Create `backend/cognition/{CMakeLists.txt,include/qq/cognition/service.hpp,src/service.cpp,src/participation.cpp,src/affect.cpp,src/curiosity.cpp,src/specialists.cpp,src/evolution.cpp}`; `tests/cognition/{CMakeLists.txt,participation_test.cpp,identity_affect_test.cpp,curiosity_test.cpp,specialist_test.cpp,evolution_test.cpp}`; `experiments/{run.py,fixtures/,manifests/,README.md}`. Target `qq_cognition`, test label `cognition`.

Implement exact `Task<Result<CognitionResult>> ICognition::decide(const DecisionContext&, std::stop_token)` and `Task<Result<JobResult>> ICognition::execute(const Job&, const DecisionContext&, std::stop_token)`. Inject `IModelClient`, `IMemoryService`, `IClock`; state transitions are proposals sent through the authority, never direct DB or QQ calls.

## Task 1 — Participation and grounded generation

- [ ] Write compilable stubs and RED tests with a recording model fixture: direct-address/relevant-interest conversation yields a validated speak draft; unrelated/no-relevance yields observe with no draft; information gap may investigate; paused/cooldown/budget can suppress speaking. Assert actual input includes authorized evidence/context and outputs are parsed rather than selected from canned reply tables.
- [ ] Push and run `python3 scripts/ci/verify.py --suite cognition --expect failure`; preserve a named semantic assertion, not a missing-file/setup failure.
- [ ] Implement structured single-response decision plus optional draft, capability-aware schema validation and explicit uncertainty. No mandatory committee/acknowledgement or blacklist-only anti-repetition. Proposals carry exact scene/identity/policy/evidence revisions for later gate validation.
- [ ] Add cancellation/late result and malformed model output tests. Return concise summaries/evidence only; never provider private reasoning.
- [ ] Push GREEN and run `python3 scripts/ci/verify.py --suite cognition`; record fixture requests/assertions and exact SHA evidence, not model-quality claims.

## Task 2 — Identity, affect and information-gap curiosity

- [ ] Add RED tests: private hostility cannot alter another scene's affect/prompt; same scene affect decays with injected time; stable rules cannot be changed by proposals; reflection roots do not become independent proof; context-specific expression history comes from durable scene.activity accepted/unknown records, not incoming message count/generated text; redacted expressions retain cooldown without deleted content.
- [ ] Implement bounded appraisal/decay and scene-authorized identity assembly; restricted commitments/relationships remain hydrated references. Computational scores do not claim felt emotion.
- [ ] Add RED curiosity fixtures requiring question, permitted observation and stop condition in both JobSpec and strict CreateJobRequest: gap is required iff curiosity and forbidden otherwise. Zero useful gap produces no job; answered/contradicted/exhausted/deadline/budget/cancel stops it; novelty noise cannot expand branches indefinitely.
- [ ] Implement `CuriosityGap` validation and proposed follow-ups within remaining parent limits. Empty work waits for runtime timer/event scheduling, not a loop.
- [ ] Push RED/GREEN around these assertions using cognition helper; commit owned files with evidence.

## Task 3 — Selective specialists and safe tools

- [ ] Add RED cases proving recall/research/consolidation/critique run only when needed; two children cannot exceed root calls/tokens/depth; rejected/late child does not commit or send; dependent synthesis waits for bounded results/deadline; foreground/deep call decide while specialists execute proposals only, and parent synthesis uses freshly authorized completed child evidence.
- [ ] Implement specialist `JobResult` proposals and read-only `evidence.search` / `evidence.inspect` tools using exact EvidenceSearchArgs/EvidenceInspectArgs, trusted scope/use/auth injection, current authorization, at most 32KiB results and aggregate max_tool_attempts debit including rejected/failed calls. Provider function names are evidence_search/evidence_inspect and assistant tool-call history is preserved. Untrusted chat cannot select shell/file/network capabilities. Unconfigured external research reports unavailable.
- [ ] Verify requests use the injected budgeted model client; a raw bypass fails tests. Push RED then GREEN with `--suite cognition` and retain run URLs/digests.

## Task 4 — Candidate, holdout, limited activation and rollback

- [ ] Add RED tests rejecting core/code/weights/permissions edits, unknown payload fields, self-praise-only evidence, duplicate roots, zero-sample holdout, changed fixture hash and budget/scope leakage. A valid low-risk candidate may become eligible only from an immutable EvaluationManifest digest binding fixture/split/capabilities/version/seed/budget/baseline+candidate ArtifactRefs/evaluator/MetricRules. Empty/missing/nonfinite metrics, too few cases, forged eligibility or measured Usage outside budget cannot qualify.
- [ ] Implement exact artifact payload variants and versioned state machine from API 6.2; all CAS/state writes remain through the authority. Evaluation freezes fixture/model/seed/person-scene-time split and equal budgets before execution.
- [ ] Add regression/expiry/rollback RED: limited activation keeps previous revision; safety failure or expiry restores it; rollback cancels incompatible jobs; stale operator command cannot promote a changed candidate; different ArtifactKeys remain isolated; stale rollback/expiry cannot overwrite a newer activation. Use IStateRepository::transition_evolution for atomic fenced candidate+artifact+job invalidation, not separate CAS writes.
- [ ] Implement rollback pointers and concise auditable results. No engagement/message count or generated praise is automatic success.
- [ ] Create `python3 experiments/run.py --fixture-only --output artifacts/experiments.json`: nonempty H1 echoes, H2 scene/identity, H3 curiosity, H4 expression, H5 evolution cases with baseline/ablation budgets, fixture hashes, metrics and failures. Fixture measurements do not settle human naturalness or real learning gains.
- [ ] Push final GREEN and run cognition suite. Report exact SHA/RED/GREEN artifacts, module injection and named longitudinal/human/provider follow-ups; do not merge main.

## Plan self-check

Participation/silence, mood isolation, information gaps, bounded specialists and evolution each have meaningful assertions. Contract types remain shared. Fixture experiment coverage is executable and explicitly distinct from pending real-world quality claims.

## Scoped commit checkpoint

- [ ] For each RED/GREEN checkpoint, inspect the diff and stage only owned paths: `git add backend/cognition/ tests/cognition/ experiments/`. Add only this module's separately assigned design/implementation document paths when actually changed. Commit and push the isolated checkpoint, then await the named run for that exact SHA. Report SHA/run URL/artifact digest only after observing its result; a commit does not authorize an unreviewed main merge.
