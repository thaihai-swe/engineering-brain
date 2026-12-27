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
