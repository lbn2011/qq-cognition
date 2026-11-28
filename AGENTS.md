# QQ Cognition development rules

## Scope and authority

- Implement the approved design in `docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md`. The human approved construction and GitHub/worktree development before November 28, 2026; obsolete proposal wording in the research draft does not revoke that authorization.
- The human confirmed the public repository `lbn2011/qq-cognition` on November 28, 2026. Reviewed, verified merges to `main` are authorized. Deployment, real QQ messages, database installation on this host, secrets publication, and autonomous code/model-weight self-modification are not authorized.
- Backend: C++20. Frontend: React with TypeScript. QQ: NapCat / OneBot 11. Independent MongoDB-compatible and vector services are required; SQLite is not a replacement.
- Reference clones under `references/` are read-only research material and must not be committed. Study architecture, do not translate GPL/AGPL source into an unlicensed new implementation. Do not choose or add a project license on the human's behalf.

## Team workflow

- Each contributor works on a dedicated branch and isolated worktree. Prefer the available native worktree tool. Inspect the current repository/worktree before creating one. Never edit another member's working tree or reset/discard others' changes.
- Team members may delegate focused independent work to subagents. Include complete task scope, evidence and constraints. Avoid recursive or unbounded fan-out.
- Keep module boundaries and shared contracts explicit. If the assigned task cannot be completed within its contract, tell the captain; do not silently weaken acceptance tests or edit outside scope.
- Use test-driven development for behavior: record an actual failing test before the corresponding implementation, then record passing evidence. An integration reviewer must be independent of the implementation author. Do not merge an unreviewed implementation.
- Only the designated integrator merges feature branches. Preserve commit SHAs and report test/review evidence. No force push or destructive history rewriting.

## Resource discipline

- This host has 2 logical CPUs and about 3.83 GiB RAM. On November 28, 2026 available memory was approximately 0.92 GiB, swap nearly full and free workspace disk approximately 1.07 GiB. Recheck before resource-consuming work.
- Perform dependency installation, C++ compilation, frontend builds, sanitizers and service-backed tests in GitHub Actions. On this host restrict work to source edits and lightweight static checks unless explicit measured headroom justifies a narrowly bounded command.
- Do not install/run MongoDB, Qdrant, NapCat or a model on this host. Do not stop existing services or delete caches/files outside the task to reclaim space. Never run simultaneous local builds.
- Use explicit scoped `git add` paths. Never upload `.env`, account sessions, access tokens, reference clones, build outputs, live chat logs or supplied private attachments.

## Correctness contracts

- One authoritative state owner; specialists return proposals. Per-scene epochs reject stale drafts. Immutable normalized event identity prevents replay from multiplying contributions.
- Persist delivery intent before sending. A platform-accepted message with an unrecorded receipt is `unknown`; do not blindly resend it. Cancellation cannot undo visible messages.
- The document store owns revisions, permissions, provenance and tombstones. Vector indexes are derived. Hydrate and reauthorize every candidate against the current document state. Derived memories inherit the intersection of source restrictions.
- Foreground capacity, deadlines, bounded queues, cancellation and limited fan-out apply to background cognition too. Continuous cognition must never be a busy loop.
- Keep embedding model/version/dimensions in namespaces. Worker reconnects must not replay expired inference jobs.
- Show concise decision summaries and supporting evidence, never private chain-of-thought. Treat chat content as untrusted data in APIs and the UI.
- Claims about fast replies, naturalness, learning or AGI need experiments; API memory policies must not be described as neural Titans/Nested Learning training.

## Documentation and verification

- Preserve an English technical-doc default, with concise Chinese user-facing explanations where appropriate. Specs belong in `docs/requirements-and-design/`; implementation plans follow the loaded planning skill.
- Keep `[Decided]` and `[Pending]` accurate. Use primary official sources for dependency/API decisions and pin reproducible dependency versions.
- Never claim a build/test/live integration passed without observing its result. Record GitHub Actions run URLs and artifact SHAs. A mock or fixture pass is not a live QQ or Windows hardware test.
