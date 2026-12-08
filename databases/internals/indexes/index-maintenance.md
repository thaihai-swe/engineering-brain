---
status: learning
tags: [databases, internals, indexes]
updated: 2026-12
---

# Index Maintenance
- **Insertion and Updates**:
	- **Impact**: Insertions, updates, and deletions can affect index performance as indexes need to be updated to reflect changes in the table.
	- **Overhead**: Index maintenance adds overhead, which can impact database performance, especially with frequent data modifications.
- **Rebuilding Indexes**:
	- **Purpose**: Periodic rebuilding of indexes may be required to optimize performance and reclaim space.
	- **Process**: Involves reorganizing or recreating indexes to ensure they are efficient and up-to-date.
