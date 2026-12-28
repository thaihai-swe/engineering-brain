# Formula Handbook

| Concept | Formula or interpretation |
|---|---|
| Little’s Law | L = λW, stable system with consistent boundaries |
| Throughput | completed operations / elapsed time |
| Goodput | useful successful work / elapsed time |
| Utilization | busy time / observation time |
| Percentile | quantile of measured distribution; do not average server percentiles |
| M/M/1 | W = 1/(μ−λ), λ < μ, Poisson arrivals and exponential service |
| Fan-out tail | 1−(1−p)^n for independent calls |
| Amdahl | speedup = 1/(1−f+f/N) |
| Availability | uptime / total observed time |
| Error budget | 1−SLO target, for a proportion-based SLO |
| Storage growth | events/day × bytes/event × retention days, before overhead |
| Bandwidth | bytes/second × 8 bits/byte |

## Additional models (assumptions matter)

| Model | Formula / interpretation |
|---|---|
| Service demand | D = busy time / completed requests |
| M/M/1 utilization | ρ = λ/μ; requires ρ < 1 |
| M/M/1 queue delay | Wq = ρ/(μ−λ) |
| Kingman approximation | Wq ≈ ρ/(1−ρ) × (Ca²+Cs²)/2 × E[S] |
| Gustafson | S = N − α(N−1) |
| USL | C(N)=N/[1+α(N−1)+βN(N−1)] |
| BDP | bandwidth × RTT, consistent units |
| Cache latency | h × hit latency + (1−h) × miss latency |
| Bloom false positive | (1−exp(−kn/m))^k, approximate |
| Availability repair model | MTBF/(MTBF+MTTR), alternating uptime/repair |
| Independent series availability | product of component availabilities |
| Independent parallel availability | 1−product of unavailabilities |
| Quorum overlap | R+W>N, not sufficient alone for linearizability |
| Precision | TP/(TP+FP) |
| Recall | TP/(TP+FN) |
| NDCG | DCG/ideal DCG at same cutoff |
| Unit cost | total attributable cost / successful operations |
| ROI | (benefit−cost)/cost |
| Raw KV cache bytes | 2 × layers × KV heads × head dimension × tokens × bytes per element; per sequence, excludes overhead |

## Extended engineering models

Use dimensional analysis and distinguish input assumptions from measured values. Rates are per second unless stated otherwise. All examples are models, not production guarantees.

| Model | Formula and conditions |
|---|---|
| Poisson arrivals | P(N(t)=k)=exp(−λt)(λt)^k/k!; constant independent arrival rate λ in events/s |
| Exponential waiting | P(S>t)=exp(−μt); mean 1/μ seconds, memoryless assumption |
| Renewal rate | Long-run N(t)/t → 1/E[T] for IID positive intervals with finite mean |
| Stationary Markov distribution | πP=π, sum π=1; stationary distribution need not imply convergence |
| Variance | E[(X−E[X])²]; squared units of X |
| Sample standard error | s/√n for independent samples with finite variance |
| Normal confidence interval | mean ± 1.96s/√n, large independent samples, approximate 95%; use block/bootstrap for dependence |
| Empirical CDF | F̂(t)=number of observations ≤ t / n; nearest-rank percentile is sorted value at ceil(pn) |
| M/G/1 PK mean queue wait | Wq=λE[S²]/(2(1−ρ)), ρ=λE[S]<1; Poisson arrivals, FCFS |
| M/G/1 processor sharing | E[T given size x]=x/(1−ρ), ideal processor sharing, Poisson arrivals |
| Erlang-C probability of waiting | C=(a^c/(c!(1−ρ)))/(Σ(k=0..c−1)a^k/k!+a^c/(c!(1−ρ))); a=λ/μ, ρ=a/c<1, M/M/c |
| M/M/c mean queue wait | Wq=C/(cμ−λ); seconds, Erlang-C assumptions |
| Interactive response-time law | N=X(R+Z), N clients, X throughput/s, R response and Z think time in seconds |
| Utilization law | U=X D; D resource service demand in seconds/operation, single resource |
| Bottleneck throughput bound | X≤1/max(D_i) for single-server resources; adjust for parallel capacity |
| Closed network MVA | R_i(n)=D_i(1+Q_i(n−1)); X(n)=n/(Z+ΣR_i(n)); Q_i(n)=X(n)R_i(n), simple product-form single-server network |
| Latency budget | Sum sequential path durations; parallel join dominated by maximum branch plus overhead |
| Peak RPS | daily requests/86400 × peak-to-average ratio |
| Concurrency estimate | λ×mean end-to-end duration, stable consistent population |
| Cache backend RPS | incoming RPS×(1−hit ratio), ignores refresh/prefetch/write traffic |
| Bloom optimal hashes | k≈(m/n)ln 2 for m bits and n inserted elements |
| Bloom sizing | m≈−n ln(p)/(ln 2)^2 bits at optimal k, desired false positive p |
| HyperLogLog relative error | ≈1.04/√m for standard estimator in suitable cardinality regime, m registers |
| Count-Min Sketch dimensions | width ceil(e/ε), depth ceil(ln(1/δ)); nonnegative updates, additive error ≤ε total mass with probability ≥1−δ |
| Replication raw capacity | logical data × replica count; add indexes, metadata, headroom separately |
| Erasure coding overhead | (k+m)/k for k data and m parity fragments of equal size |
| Write amplification | physical bytes written / logical bytes written, define measurement boundary |
| Replication catch-up time | backlog/(apply rate−arrival rate) when apply rate > arrival rate and rates stable |
| SLO burn rate | observed bad-event fraction/(1−SLO); dimensionless, same denominator as SLI |
| Downtime budget | period duration × (1−time-based availability target); not equivalent to request-based budget |
| Retry amplification | expected attempts Σ(j=0..r)p^j for at most r retries and IID retryable failure p |
| MTTR recovery estimate | detect + diagnose + mitigate + validate, if sequential; measure overlap otherwise |
| F1 score | 2PR/(P+R), P precision and R recall; specify zero-denominator convention |
| MRR | mean reciprocal rank of first relevant result, zero when none |
| Recall@k | relevant items retrieved in top k / total relevant items; requires relevance labels |
| DCG@k | Σ(i=1..k)(2^rel_i−1)/log2(i+1), use same gain definition in IDCG |
| BM25 score | sum IDF(t)·tf·(k1+1)/(tf+k1(1−b+b·dl/avgdl)); tokenizer and IDF conventions matter |
| Cosine similarity | dot(a,b)/(norm(a)norm(b)), nonzero vectors |
| Token throughput | generated tokens / wall-clock seconds; report aggregate and per-user separately |
| Time per output token | decode duration/(generated tokens−1) when measured from first to last token |
| GPU memory estimate | weights bytes + KV cache bytes + activation/workspace + allocator overhead; measure peak |
| Weight memory | parameter count × bits per weight / 8, excludes scales and metadata |
| Commitment utilization | consumed committed capacity / purchased committed capacity over matching period |
| TCO | initial cost + operating + migration + exit costs over chosen horizon; discount if comparing present value |
| Net present value | Σ CF_t/(1+r)^t, r per period |
| Toil reduction ROI | (hours saved × value/hour − automation cost)/automation cost over chosen horizon |
| Egress cost | Σ charged GB by route × applicable unit price; tiering and billing units may change |
 
## Worked laboratory examples

- A stable service completes 500 requests/s at mean latency 40 ms: Little’s Law gives 20 average in-flight requests; p99 cannot be substituted for the mean.
- With Poisson arrivals at 80/s and exponential service at 100/s, M/M/1 utilization is 0.8, average system time is 50 ms and average queue time is 40 ms. A heavier service-time tail changes the queue time even at the same mean.
- A 1 Gbit/s link with 20 ms RTT has a bandwidth-delay product of 20 Mbit or 2.5 MB; window sizes and competing traffic affect achieved throughput.
- A 99.9% request SLO with 0.5% bad events over a window burns budget at 5× the sustainable rate; compare windows before paging.
- For one sequence, 32 layers, 8 KV heads, head size 128, 4096 tokens and 2 bytes/element give 512 MiB raw KV cache, excluding metadata and other GPU allocations.
- At 100 million requests per day and a 99% hit ratio, cache misses average about 11.6 requests/s; peak variation and refresh traffic change backend capacity.
