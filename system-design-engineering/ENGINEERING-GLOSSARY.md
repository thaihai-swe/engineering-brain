# Starter engineering glossary

Latency: elapsed time for an operation. Throughput: completed operations per unit time. Goodput: useful successful work per unit time. Percentile: distribution quantile. Saturation: demand exceeding available service capacity. Idempotency: repeated application has the same intended effect. Linearizability: operations appear atomic in an order respecting real time. Durability: committed data survives specified failures. RPO: tolerable data loss measured in time. RTO: target restoration duration. SLO: measurable service objective. Expand during lessons; not exhaustive.

## Additional terminology

- **Goodput:** Useful successful work per unit time.
- **Coordinated omission:** Measurement bias when a load generator fails to issue work during stalls.
- **Fencing token:** Monotonically ordered credential checked by the protected resource to reject stale holders.
- **Watermark:** Estimate of event-time progress, not a guarantee that no late events arrive.
- **Bitemporal data:** Records with both valid-time and system-time dimensions.
- **Brownout:** Intentional reduction of optional functionality under resource pressure.
- **Headroom:** Capacity reserved above expected demand.
- **TTFT:** Elapsed time until the first generated token is delivered.
- **Unit economics:** Cost and value attributable to a meaningful business operation.
