# Universal Software Engineering Project Template

A reusable, technology-agnostic starting point for product definition, systems engineering, architecture, technical design, development, verification, delivery, and operations.

## Getting started
1. Copy this repository layout into a new software project.
2. Fill in `docs/01-product/product-definition.md` (including scope) and `docs/04-requirements/requirements.md`.
3. Develop system design and architecture in `docs/05-system-design/`, `docs/06-architecture/`, and `docs/07-technical-architecture/`.
4. Create per-component detailed designs under `docs/08-technical-design/` only as needed.
5. Link requirement IDs, decisions, development steps, and tests in `docs/22-traceability/traceability-matrix.md`.
6. Tailor the remaining sections to the system's scale, risk, and release model; do not create unnecessary documents.

## Documentation map
See [Documentation Index](docs/README.md), [Template Usage](docs/TEMPLATE-USAGE.md), and [Traceability Guide](docs/TRACEABILITY-GUIDE.md).

## Project information
- Product: TBD
- Audience: TBD
- Repository URL: TBD
- Status: Draft

## Engineering directories
- `docs/`: durable documentation and design records
- `development-steps/`: work items grouped by milestone
- `artifacts/`: generated verification and deliverable evidence
- `src/`: application code (placeholder)
- `tests/`: automated test sources (placeholder)

This project is a **template**, not an implemented product. Placeholder content is intentionally marked TBD.

## Targeted template simplification
The standalone scope, project charter, decision log, environment specification, technical debt, and change-impact templates have been removed or consolidated into their authoritative homes. Roadmap, compatibility, maintenance, public API reference, and compliance templates remain **conditional** rather than mandatory. See `docs/TEMPLATE-USAGE.md` for applicability. Other documentation families and design templates are unchanged.
