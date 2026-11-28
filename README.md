# QQ Cognition

A research-oriented QQ conversation framework: C++20 backend, React and TypeScript control plane, scene-scoped cognitive actors, evidence-linked compositional memory, and bounded foreground and background reasoning.

The user approved implementation of the [research architecture](docs/requirements-and-design/2026-11-24-qq-cognition-architecture.md). Development started on November 28, 2026. The foundation supplies C++20 shared contracts, JSON Schema/OpenAPI/TypeScript generation, locked build tools and honest staged GitHub Actions verification. Product modules and executable assembly are separate implementation gates; this is not yet a runnable bot.

The target integration is NapCat / OneBot 11. Authoritative document storage and vector indexing are independent services. Cloud model APIs and an optional remote Windows inference worker are separate capabilities.

The architecture draws primarily on Cortico and also studies MaiBot and AstrBot. Reference repositories are local research inputs, excluded from this repository. Implementations here must respect upstream licenses and preserve source attribution where applicable.

Start with the [contributor quickstart](docs/foundation/quickstart.md), [path ownership](docs/foundation/ownership.md), [verification ledger](docs/foundation/verification.md) and [frozen API contracts](docs/requirements-and-design/2026-11-28-qq-cognition-api-design.md). From a clean pushed branch, `python3 scripts/ci/verify.py --suite foundation` observes the exact candidate SHA remotely; installs, builds and service tests run on hosted runners. Later suites fail when unimplemented rather than reporting empty passes.

No live QQ sending, database deployment, real model benchmark or Windows hardware validation is claimed. Third-party dependencies retain their own licenses; the original project's license remains pending human selection.
