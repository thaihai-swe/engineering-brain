---
status: learning
tags: [system-design, concepts]
updated: 2026-12
---

# Estimate Request Processing Time
The key to calculating RPS is determining how long it takes to process a single request. This time includes all stages of request handling.
1. **Network Latency**:
	- Time to receive the request and send the response.
	- Internal latency (e.g., between load balancer and server): ~1 ms.
2. **HTTP Parsing and Routing**:
	- Web server (e.g., Kestrel) parses headers and routes the request.
	- ~0.5 ms for a simple API call.
3. **Business Logic**:
	- Application logic (e.g., validate request, update vote counter).
	- ~0.5 ms for lightweight operations (e.g., incrementing a counter).
4. **Database I/O**:
	- Read/write to the database (e.g., Cassandra for upvotes).
	- ~1-2 ms for a single query on an SSD-backed database with indexing.
	- Heavy queries (e.g., search) may take 5-10 ms.
5. **Response Generation**:
	- Serialize response (e.g., JSON for 100 bytes).
	- ~0.2 ms.
- **Total for a Lightweight Request (e.g., Upvote)**:
1ms+0.5ms+0.5ms+1ms+0.2ms=3.2ms
    1 ms+0.5 ms+0.5 ms+1 ms+0.2 ms=3.2 ms1 \, \text{ms} + 0.5 \, \text{ms} + 0.5 \, \text{ms} + 1 \, \text{ms} + 0.2 \, \text{ms} = 3.2 \, \text{ms}
- **Total for a Heavy Request (e.g., Recommendation)**:
1ms+0.5ms+10ms+1ms+0.2ms=12.7ms
    1 ms+0.5 ms+10 ms+1 ms+0.2 ms=12.7 ms1 \, \text{ms} + 0.5 \, \text{ms} + 10 \, \text{ms} + 1 \, \text{ms} + 0.2 \, \text{ms} = 12.7 \, \text{ms}
- **Weighted Average**:
	- Assume 60% lightweight (upvotes/comments), 30% medium (views/searches), 10% heavy (recommendations).
	- Weighted time = (0.6 × 3.2 ms) + (0.3 × 5 ms) + (0.1 × 12.7 ms).
	- = 1.92 ms + 1.5 ms + 1.27 ms ≈ **4.69 ms/request**.
	- Round to **5 ms/request** for simplicity.
