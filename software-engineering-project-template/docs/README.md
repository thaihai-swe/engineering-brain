# Documentation index

- **01-product** — 2 template(s)
- **02-governance** — 1 template(s)
- **03-domain** — 2 template(s)
- **04-requirements** — 3 template(s)
- **05-system-design** — 5 template(s)
- **06-architecture** — 6 template(s)
- **07-technical-architecture** — 4 template(s)
- **08-technical-design** — 8 template(s)
- **09-security** — 2 template(s)
- **10-performance-reliability** — 2 template(s)
- **11-data-integration** — 2 template(s)
- **12-ux** — 1 template(s)
- **13-engineering-standards** — 3 template(s)
- **14-development-planning** — 3 template(s)
- **15-testing** — 4 template(s)
- **16-infrastructure** — 0 template(s)
- **17-release** — 3 template(s)
- **18-operations** — 3 template(s)
- **19-maintenance** — 1 template(s)
- **20-guides** — 4 template(s)
- **21-compliance** — 1 template(s)
- **22-traceability** — 1 template(s)

Architecture and technical design are intentionally separate:

- `05-system-design`: end-to-end behavior and subsystem interactions.
- `06-architecture`: software structures, boundaries, principles and ADRs.
- `07-technical-architecture`: technologies, platform and operational mechanisms.
- `08-technical-design`: implementable component-level interfaces, state machines and algorithms.

Use one authoritative home for each decision; cross-reference rather than copy content.

## Consolidations and optional files
- Scope and project governance details: `01-product/product-definition.md`.
- Environment specification: `17-release/deployment-guide.md`.
- Technical debt: `14-development-planning/backlog.md`.
- Change-impact assessment: `22-traceability/traceability-matrix.md`.
- Significant architectural decisions: `06-architecture/decisions/` (ADRs).
- Conditional standalone files: `01-product/product-roadmap.md`, `07-technical-architecture/technology-compatibility.md`, `19-maintenance/maintenance-plan.md`, `20-guides/api-reference.md`, and `21-compliance/compliance-matrix.md`.

The `16-infrastructure/` category is intentionally empty after merging its environment template into deployment guidance; it is retained as a future extension point.
