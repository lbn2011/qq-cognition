# Bounded Cognition Implementation Design

## Status and authority

[Decided] Implements the approved QQ Cognition architecture and frozen API at `8faefd6e29e1fa51fcebf6ce18f533bcfd7e4105`, using the frozen semantic-cognition implementation plan. This document explains the module's implementation choices; it does not change shared contracts. Development started from provisional `c3306568aeba978bebde91e0025ed53feb9c3356` under the November 28 scheduling addendum. [Pending] Reconcile the independently reviewed foundation before final verification and integration.

## Requirements and observable behavior

| Requirement | Implementation and falsifiable observation |
| --- | --- |
| Interest and useful silence | `Service::decide` obtains bounded semantic relevance, interest, commitment and interruption proposals from the injected model. Host thresholds, uncertainty, current cooldown and budgets decide whether any draft exists. Unrelated chatter produces observation without a forced acknowledgement. Proactive pause still permits direct foreground evaluation. |
| Fast/deep and selective work | Separate bounded foreground/background in-flight slots. Uncertain foreground work can propose a deep continuation; relevant unresolved questions can propose bounded curiosity. No unconditional committee, background loop or child direct send. Children divide remaining budgets, retain parent/version/deadline fences and cannot recursively fan out. |
| One identity, scene affect | Core rules, interests and expression preferences remain read-only. Relationship/commitment references are hydrated and authorized before use. Only current-scene affect is decayed by a fake-clock-testable half-life; bounded semantic proposals cannot mutate another scene or the stable core. |
| Authorized evidence echoes | Rehydrate current memory, enforce generation permission and validate references before prompting and again after awaiting a model. Deduplicate independent roots, label inferred records as hypotheses, attenuate echoes and exclude bot self-praise as independent support. Private-derived references and deleted contents do not enter another scene's prompt, result or indirect affect. |
| Specific expression | Prompt construction supplies the current task, accepted/unknown visible expression history and requirements for context-specific, proportionate expression. Logistics should lead to useful action; emotional context can warrant warmth. This is a model instruction and fixture-tested plumbing, not an externally established naturalness result or a banned-word filter. |
| Evaluated evolution | Only authorized external outcomes can ground a proposed supported artifact kind. Trusted registered holdouts are required. A frozen manifest gate derives eligibility from positive cases, complete finite registered metrics, safety and runtime usage constraints. Lifecycle changes use the atomic repository transition port. |

## Module boundaries

`qq_cognition` implements the existing `ICognition::decide` and `ICognition::execute` coroutine signatures. It receives `IModelClient`, `IMemoryService`, `IClock` and bounded `Config`. It does not send messages, mutate identity, write memories, run processes or contact raw providers. All state changes are proposals. Runtime owns authoritative scene epochs, admission, aggregate root budgets, persistence and delivery.

- `participation.cpp`: current-context fences, strict compact model-result validation, host authorization of references/proposals and speech cooldown interpretation.
- `specialists.cpp`: bounded prompt construction, current memory hydration, actual injected model calls, provider-safe evidence tool loop and transcript preservation.
- `affect.cpp`: per-scene exponential decay toward neutral.
- `curiosity.cpp`: useful-gap admission and bounded child-budget partitioning.
- `service.cpp`: foreground/deep decisions and specialist proposal orchestration, host-stamped drafts and candidates.
- `evolution.cpp`: canonical manifest SHA-256, frozen evaluation gates and lifecycle transition planning; `EvolutionController` invokes the existing atomic repository port.

## Trusted integration configuration

Runtime must inject its budgeted model client. `Config::before_tool(job_id)` must debit the root ledger for every attempted tool call, including rejected arguments and unknown names. Tools are disabled when that callback is absent. Model calls, child allocations and retries must share the runtime's root budget; local counters are an additional bound, not a replacement.

`Config::holdout_ids` is a trusted registry populated by the host. An empty registry disables evolution proposals. Model-produced holdout names, permissions or eligibility flags cannot register a holdout or activate an artifact. Configured numeric thresholds, limits, intervals and TTLs are validated before use.

The full nonempty compact `response_schema` always accompanies model requests. Its nested optional objects may require the runtime adapter's documented JSON-instruction fallback instead of a native strict schema. Local shape/type/unknown-field/bound/reference checks still apply. Provider-safe tool names are `evidence_search` and `evidence_inspect`; the host injects scope, use and authorization. Assistant tool calls and matching call IDs remain in subsequent requests.

## Privacy, concurrency and receipt invariants

Events are current-account/current-scene, watermark-bounded and ID-deduplicated. Memory candidates are current-state hydrated; missing, tombstoned, expired, superseded or unauthorized data is excluded. Model-controlled tool arguments cannot expand scope or change use. No inaccessible reference IDs or hidden counts are emitted as substitutes. Derived source restrictions remain the memory authority's responsibility and are rechecked through its ports.

Only accepted/unknown durable delivery activity affects speaking cooldown. Unknown delivery is visibly uncertain and is not treated as confirmed speech or a retry request. Rejected/cancelled pre-admission drafts do not count. Cognition reads this activity and never advances it itself. Stale scene, identity or policy revisions, expired deadlines, cancelled jobs and invalid artifact revisions fail closed; runtime must recheck these again at admission.

## Evaluation and reversible artifacts

The frozen manifest binds fixture/split digests, model capabilities, seed, budget, baseline/candidate artifact references, evaluator version and metric rules. Unknown/duplicate/missing metrics, zero or insufficient cases, nonfinite values, changed identities, safety failures and usage overflow are invalid. A model claiming `eligible: true` is invalid input. At least one registered positive improvement is required without violating regression limits; increased unsupported sources is never success.

Supported payloads are retrieval policy, scoped preference, procedure and scheduling. Code, weights, permissions and stable identity are excluded. Activation/rollback/expiry planning checks the candidate and current target revisions. Limited activation expires within the frozen contract's bound. Promotion requires a distinct holdout, experiment and manifest. An old candidate cannot roll back a newer target. The repository owns atomic candidate/artifact/audit/projection changes, monotonic history, crash idempotence and invalidation; these are not recreated in cognition.

## Reproducible verification and limits

Hosted `--suite cognition` builds `qq_cognition`, runs actual nonempty Catch2 cases normally and with ASan/UBSan, then runs:

```text
python3 experiments/run.py --fixture-only --output artifacts/experiments.json --junit artifacts/cognition/experiments.xml
```

The original command without optional `--junit` remains supported. A freshly executed native `qq_cognition_probe` exercises Service/EvaluationGate/lifecycle code. H1 root feedback, H2 private-derived noninterference, H3 useful-gap curiosity, H4 expression context/history and H5 frozen holdout/lifecycle have stable IDs, explicit naive baseline/ablation policies, budget ceilings, actual fixture-call accounting, metrics and assertion failures. Reports bind fixture, canonical fixture, implementation, probe source and probe binary digests. Missing/skipped/duplicate/zero cases fail; JSON and JUnit describe the same executed research cases. Report integrity failures are separate errors and never fabricated research observations.

Recording-model responses, fake memory/clock and synthetic measurements isolate policy behavior. Naive comparators consume zero model calls and share the same ceilings, not identical token consumption. H4 responses are scripted; no real-model preference, naturalness, longitudinal human quality, live QQ, Windows hardware, AGI or neural training result is claimed. Source permissions, database transactional behavior and runtime delivery need their owners' independent integration tests. Final required command is `python3 scripts/ci/verify.py --suite cognition`, followed by independent verification/review before merge.
