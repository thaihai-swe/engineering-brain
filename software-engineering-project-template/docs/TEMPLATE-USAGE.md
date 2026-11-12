# Template usage and tailoring

## Profiles
- **Small library / prototype**: product definition, requirements, architecture, component/API design as appropriate, standards, tests, README. Combine files if simpler.
- **Standard application / SDK**: start with the core files flagged as such; include specialized domains needed by the product.
- **Critical / regulated service**: expand security, reliability, operations, privacy, compliance, approvals and audit evidence based on actual obligations.

## Lifecycle
Documents can evolve iteratively. Requirements, architecture, design and tests should remain synchronized; this is not a waterfall gate checklist.

## Placeholder rules
- TBD means information not yet decided, not approved.
- Do not fabricate names, dates, approvals, estimates, test results or performance claims.
- Remove irrelevant sections only with a clear applicability decision.
- Keep stable document and requirement identifiers after publication.

## Priority rules
- **Core**: expected for most substantive projects, may be combined for small projects.
- **Conditional**: create only if the capability, risk or operating model applies.
- **Recommended**: useful but not universal.

## Completion bar
A template is not complete merely because its headings exist. Review for scope, concrete decisions, rationale, consistent references, verifiable criteria and evidence.

## Targeted applicability decisions
- **Merged / removed**: `scope.md` → product definition; `project-charter.md` → project governance in product definition; `decision-log.md` → architectural decisions in ADRs and other decisions in their authoritative project records; `environment-specification.md` → deployment guide; `technical-debt.md` → backlog; `change-impact.md` → traceability matrix.
- **Retained conditional**: `product-roadmap.md` (multi-phase direction), `technology-compatibility.md` (support commitments), `maintenance-plan.md` (ongoing support), `api-reference.md` (published API/SDK), `compliance-matrix.md` (applicable obligations).
- Do not delete architectural decisions or required evidence merely because their standalone administrative template has been removed.
