# Traceability guide

## Suggested identifiers
- REQ-F-001: functional requirement
- REQ-Q-001: quality requirement
- UC-001: use case
- ADR-0001: architecture decision
- SYS-001: system design element
- CMP-001: detailed component design
- DEV-M01-S01: development step
- TEST-001: test specification
- DEF-001: defect

Identifiers are examples. Preserve existing project identifiers when adopting this template.

## Relationships
`Product goal -> REQ -> SYS -> ARCH/ADR -> CMP/API/DATA -> DEV -> TEST -> evidence`

Each test should cite the requirement or risk it verifies. Architecture and technical design should cite applicable requirements. Work items should cite the design decisions they implement. A result should never be described as passing until executed evidence exists.
