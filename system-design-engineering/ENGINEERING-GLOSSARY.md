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

## Extended engineering terminology

- **Poisson arrivals:** P(N(t)=k)=exp(−λt)(λt)^k/k!; constant independent arrival rate λ in events/s.
- **Exponential waiting:** P(S>t)=exp(−μt); mean 1/μ seconds, memoryless assumption.
- **Renewal rate:** Long-run N(t)/t → 1/E[T] for IID positive intervals with finite mean.
- **Stationary Markov distribution:** πP=π, sum π=1; stationary distribution need not imply convergence.
- **Variance:** E[(X−E[X])²]; squared units of X.
- **Sample standard error:** s/√n for independent samples with finite variance.
- **Normal confidence interval:** mean ± 1.96s/√n, large independent samples, approximate 95%; use block/bootstrap for dependence.
- **Empirical CDF:** F̂(t)=number of observations ≤ t / n; nearest-rank percentile is sorted value at ceil(pn).
- **M/G/1 PK mean queue wait:** Wq=λE[S²]/(2(1−ρ)), ρ=λE[S]<1; Poisson arrivals, FCFS.
- **M/G/1 processor sharing:** E[T given size x]=x/(1−ρ), ideal processor sharing, Poisson arrivals.
- **Erlang-C probability of waiting:** C=(a^c/(c!(1−ρ)))/(Σ(k=0..c−1)a^k/k!+a^c/(c!(1−ρ))); a=λ/μ, ρ=a/c<1, M/M/c.
- **M/M/c mean queue wait:** Wq=C/(cμ−λ); seconds, Erlang-C assumptions.
- **Interactive response-time law:** N=X(R+Z), N clients, X throughput/s, R response and Z think time in seconds.
- **Utilization law:** U=X D; D resource service demand in seconds/operation, single resource.
- **Bottleneck throughput bound:** X≤1/max(D_i) for single-server resources; adjust for parallel capacity.
- **Closed network MVA:** R_i(n)=D_i(1+Q_i(n−1)); X(n)=n/(Z+ΣR_i(n)); Q_i(n)=X(n)R_i(n), simple product-form single-server network.
- **Latency budget:** Sum sequential path durations; parallel join dominated by maximum branch plus overhead.
- **Peak RPS:** daily requests/86400 × peak-to-average ratio.
- **Concurrency estimate:** λ×mean end-to-end duration, stable consistent population.
- **Cache backend RPS:** incoming RPS×(1−hit ratio), ignores refresh/prefetch/write traffic.
- **Bloom optimal hashes:** k≈(m/n)ln 2 for m bits and n inserted elements.
- **Bloom sizing:** m≈−n ln(p)/(ln 2)^2 bits at optimal k, desired false positive p.
- **HyperLogLog relative error:** ≈1.04/√m for standard estimator in suitable cardinality regime, m registers.
- **Count-Min Sketch dimensions:** width ceil(e/ε), depth ceil(ln(1/δ)); nonnegative updates, additive error ≤ε total mass with probability ≥1−δ.
- **Replication raw capacity:** logical data × replica count; add indexes, metadata, headroom separately.
- **Erasure coding overhead:** (k+m)/k for k data and m parity fragments of equal size.
- **Write amplification:** physical bytes written / logical bytes written, define measurement boundary.
- **Replication catch-up time:** backlog/(apply rate−arrival rate) when apply rate > arrival rate and rates stable.
- **SLO burn rate:** observed bad-event fraction/(1−SLO); dimensionless, same denominator as SLI.
- **Downtime budget:** period duration × (1−time-based availability target); not equivalent to request-based budget.
- **Retry amplification:** expected attempts Σ(j=0..r)p^j for at most r retries and IID retryable failure p.
- **MTTR recovery estimate:** detect + diagnose + mitigate + validate, if sequential; measure overlap otherwise.
- **F1 score:** 2PR/(P+R), P precision and R recall; specify zero-denominator convention.
- **MRR:** mean reciprocal rank of first relevant result, zero when none.
- **Recall@k:** relevant items retrieved in top k / total relevant items; requires relevance labels.
- **DCG@k:** Σ(i=1..k)(2^rel_i−1)/log2(i+1), use same gain definition in IDCG.
- **BM25 score:** sum IDF(t)·tf·(k1+1)/(tf+k1(1−b+b·dl/avgdl)); tokenizer and IDF conventions matter.
- **Cosine similarity:** dot(a,b)/(norm(a)norm(b)), nonzero vectors.
- **Token throughput:** generated tokens / wall-clock seconds; report aggregate and per-user separately.
- **Time per output token:** decode duration/(generated tokens−1) when measured from first to last token.
- **GPU memory estimate:** weights bytes + KV cache bytes + activation/workspace + allocator overhead; measure peak.
- **Weight memory:** parameter count × bits per weight / 8, excludes scales and metadata.
- **Commitment utilization:** consumed committed capacity / purchased committed capacity over matching period.
- **TCO:** initial cost + operating + migration + exit costs over chosen horizon; discount if comparing present value.
- **Net present value:** Σ CF_t/(1+r)^t, r per period.
- **Toil reduction ROI:** (hours saved × value/hour − automation cost)/automation cost over chosen horizon.
- **Egress cost:** Σ charged GB by route × applicable unit price; tiering and billing units may change.
 
- **Service demand:** Resource busy time attributable to a completed operation, not end-to-end response time.
- **Heavy tail:** A distribution whose tail decays slowly; extreme service times can dominate queues and tail latency.
- **Phi accrual detector:** Estimates suspicion from arrival history instead of making an immediate binary failure declaration.
- **Consistent cut:** A global snapshot that does not contain a receive without its corresponding send.
- **Linearizability history check:** Searches for a legal operation order respecting real-time precedence and outcomes.
- **Sloppy quorum:** Uses reachable substitute nodes when preferred replica nodes are unavailable; quorum overlap assumptions differ.
- **Static stability:** Data plane continues operating during control-plane failure without needing fresh provisioning or configuration.
- **Metastable failure:** Self-sustaining overload or feedback loop that persists after the initiating disturbance disappears.
- **Shuffle sharding:** Assigns tenants overlapping subsets of workers to limit failure blast radius.
- **Architecture quantum:** Independently deployable architectural unit with the functional and operational coupling required to operate.
- **Fitness function:** Repeatable check of an architectural quality or constraint.
- **Point-in-time correctness:** A feature query uses only information available at the historical prediction time.
- **Prefill:** Transformer inference stage processing input context before token generation.
- **Decode:** Autoregressive generation of subsequent tokens using prior context and cached attention state.
- **Paged attention:** Blocks of KV cache are managed with indirection to improve memory allocation flexibility.
- **Continuous batching:** Admit and remove sequences during ongoing model generation to improve accelerator utilization.
- **Team API:** Explicit interface of a team's capabilities, dependencies and interaction expectations.
- **Paved road:** Supported, low-friction platform workflow that embeds standard operational controls.
- **Multiwindow burn alert:** Alert requiring sustained elevated budget consumption over multiple windows.
- **Toil:** Repetitive manual operational work that scales with service growth and can often be automated.
- **Control plane / data plane:** Configuration and orchestration versus request processing; isolate dependencies where feasible.
- **Watermark / trigger / retraction:** Progress estimate, output emission condition, and correction of previously emitted result.
- **CRD / operator:** Kubernetes custom resource definition and controller that reconciles desired state.
- **ABB / SBB:** Architecture building block specifies capability; solution building block realizes it.
