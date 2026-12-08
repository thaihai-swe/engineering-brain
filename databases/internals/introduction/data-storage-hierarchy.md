---
status: learning
tags: [databases, internals, introduction]
updated: 2026-12
---

# Data Storage Hierarchy
- **Definition**: Data storage hierarchy refers to the various levels of storage that data passes through from the highest-level cache to the lowest-level persistent storage.
- **Levels of Storage**:
	- **Cache**: High-speed storage directly accessible by the CPU. Used to hold frequently accessed data.
	- **Main Memory (RAM)**: Temporary storage used for data currently in use by running applications.
	- **Disk Storage**: Persistent storage on hard drives or SSDs where data is stored long-term.
- **Key Points**:
	- **Performance Trade-offs**: Faster storage levels (like cache and RAM) are more expensive and have limited capacity compared to slower, cheaper disk storage.
	- **Data Movement**: Data is moved between these storage levels based on usage patterns and system requirements.
