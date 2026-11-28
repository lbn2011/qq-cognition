# QQ Cognition

A research-oriented QQ conversation framework: C++20 backend, React and TypeScript control plane, scene-scoped cognitive actors, evidence-linked compositional memory, and bounded foreground and background reasoning.

The user approved implementation of the [research architecture](docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md). Development starts on November 28, 2026. This initial repository records the design and collaboration rules; it does not yet contain a runnable bot or measured performance claims.

The target integration is NapCat / OneBot 11. Authoritative document storage and vector indexing are independent services. Cloud model APIs and an optional remote Windows inference worker are separate capabilities.

The architecture draws primarily on Cortico and also studies MaiBot and AstrBot. Reference repositories are local research inputs, excluded from this repository. Implementations here must respect upstream licenses and preserve source attribution where applicable.

No live QQ sending, database deployment, or model benchmark has been performed by this initial commit. Subsequent changes must document their own verification evidence.
