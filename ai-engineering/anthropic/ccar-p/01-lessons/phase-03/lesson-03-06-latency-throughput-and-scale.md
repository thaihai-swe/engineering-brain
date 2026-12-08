---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Certification Coach — Lesson 3.6: Latency, Throughput & Scale

**Phase:** 3 — Enterprise Integration | **Week:** 6 | **Domain:** 3 — Integration (21% of the December 7, 2026 roadmap) | **Mode:** Deep Dive  
**Study status:** Teaching material delivered; no learner assessment performed.  
**Scope source:** `professional-roadmap.md`, Lesson 3.6 of the CCAR-P Certification Coach (Dec 7, 2026 edition). The examples and calculations are illustrative, not measured performance of Anthropic infrastructure.

## Learning objectives

1. **3.6.1 — End-to-end latency budget allocation** across model inference, retrieval, tool calls and networking.
2. **3.6.2 — Caching, batching and concurrency:** determine where each technique is suitable.
3. **3.6.3 — Queueing, backpressure, rate limiting and service limits:** prevent overload and preserve useful service behavior.

**Roadmap scenario:** Design a high-volume contact-center assistant for **500 concurrent sessions**.  
**Decision to defend:** Under load, should the architect accept higher latency or lower answer quality?  
**Practical build:** Implement a `BatchProcessor` that routes deadline-sensitive work to an interactive path or eligible noninteractive work to the Message Batches API, tracks batch outcomes, and tests a 50-concurrent-request workload. The roadmap's “≤2 seconds” and “>60 seconds” thresholds are teaching examples, not provider guarantees; we will critically examine them.

---

## 1. First principles: latency, throughput, concurrency and utilization

**Latency** is elapsed time per request, measured from an agreed boundary. User-perceived latency may include browser rendering, authentication, network, retrieval, Claude processing and postprocessing. **Time to first token (TTFT)** measures when visible output starts; **time to complete answer** measures when the full response is received and validated. Streaming can improve perceived responsiveness without necessarily reducing total computation time.

**Throughput** is completed requests (or jobs) per unit time. **Concurrency** is the number of requests, executions, or sessions simultaneously active. A **session** can be idle between user messages, so 500 connected sessions do not imply 500 concurrent Claude calls. **Utilization** indicates how much of a constrained resource's capacity is being consumed. The closer utilization is to saturation, the more queues and tail latency can rise when arrival rates fluctuate.

### Little's Law

For a reasonably stable system over the measurement interval:

\[L = \lambda W\]

- `L`: average number of *active requests in the system* (not simply open chat sessions).
- `λ`: average request completion rate per second.
- `W`: average end-to-end request duration in seconds.

**Illustration:** If 40 requests arrive and complete per second and mean duration is 3 seconds, about **120 requests** are in flight on average. This is an average relationship, not a peak-capacity promise and not a percentile guarantee. If the 500 sessions produce an average of 0.1 request/second each, the arrival rate is 50 requests/second, and 3-second mean duration implies ~150 in-flight requests.

### Why P95 and P99 matter

Averages can conceal unhappy users. In a contact center, a small percentage of long responses can block agents at busy periods. Track **P50, P95, P99** separately for TTFT and complete-response latency. Use a histogram with consistent measurement boundaries. Tail latency can be dominated by queue waits, dependent services or long generation, even if the median looks healthy.

## 2. Budget an entire response, not only the model call

Suppose the product sets a *hypothetical* **P95 end-to-end target of 5 seconds** for routine questions. One initial engineering budget might be:

| Component | Initial allocation | Control lever |
|---|---:|---|
| Gateway, identity, network | 0.35 s | connection pooling, proximity, fewer hops |
| Authorized retrieval | 0.80 s | indexed filters, candidate cap, parallel reads |
| Tool calls | 0.65 s | bounded calls, latency budgets, concurrency |
| Claude request and generation | 2.55 s | model choice, prompt length, output length, streaming |
| Output validation and response | 0.35 s | efficient validation, modest payloads |
| **Headroom** | **0.30 s** | absorb variability |
| **Total budget** | **5.00 s** | engineering target only |

**Critical warning:** Adding component P95 values does **not** mathematically produce an end-to-end P95. Dependencies can be correlated, parallel operations have different critical paths, and network variability affects stages together. The table is an allocation for engineering control, not a proven latency SLO. Measure full-request P95 directly with realistic load.

If retrieval and tools run concurrently, the critical path is closer to `max(retrieval, tool)` plus downstream stages, subject to dependencies. If they run sequentially, add them. The orchestrator should use a **deadline budget** (remaining time), not independent long timeouts for every stage. A request approaching its deadline should avoid starting speculative work that cannot complete safely.

### Latency diagnoses

- **High TTFT, normal output duration:** inspect queue wait, prompt size, network setup, retrieval latency, inference start.
- **Fast TTFT, slow final answer:** inspect output length, thinking/effort settings, serial tool loops and streaming backpressure.
- **P50 healthy, P99 poor:** inspect contention, retries, cold starts, rate-limit bursts, and slow downstream dependencies.
- **Quality drops under load:** check whether dynamic routing, aggressive truncation or skipped verification violates the approved evaluation baseline.

Official Claude latency guidance recommends selecting a suitable model, trimming input/output tokens and streaming responses where supported; these are candidate optimizations to evaluate, not universal guarantees.

## 3. Interactive, asynchronous and batch paths are different products

### Interactive Messages API

Used when the user needs an immediate answer or an evolving streamed response. A streaming interface helps perceived responsiveness. The application still needs queue admission, model timeout, output validation and cancellation semantics. **An API call that completes in under 2 seconds in a test is not guaranteed to complete within 2 seconds under load.**

### Durable application job queue

Useful when the task can take several seconds or minutes, but still requires domain-specific status, human review, cancellation and retries. A queue worker may invoke the normal Messages API. It gives the application ownership of retries, idempotency and response notification; it does **not** automatically confer the Batch API's pricing discount.

### Claude Message Batches API

Used for **asynchronous, noninteractive** workloads such as offline document analysis, overnight classification and large-scale evaluation. Anthropic documents **50% lower usage pricing** relative to standard Messages pricing, independent per-item results, and most batches completing within an hour; **completion can take up to 24 hours**. The API is unsuitable for promising a strict 60-second service-level objective. Batch jobs are retrieved by batch ID; once batch processing has ended, results can be streamed from the result file. This is **result-file streaming**, not token-by-token live output as individual requests finish.

The documented result statuses are `succeeded`, `errored`, `canceled`, and `expired`. Check every item and reconcile by `custom_id`; don't equate a batch's `ended` state with every item succeeding. The batches endpoint has distinct limits from the interactive Messages endpoint. Batches also have **data-retention/eligibility implications**, so regulated workloads need an explicit compliance check before using them.

| Workload | Prefer | Reason |
|---|---|---|
| Customer asks for a refund status now | Interactive | User waiting, bounded response |
| Human case review taking 15–60 seconds | Durable queued worker | Progress, cancellation, approval, accountable workflow |
| Analyze 80,000 historic tickets overnight | Message Batches | Noninteractive; cost-oriented |
| A task may tolerate >60 seconds, but *must finish in 90 seconds* | Do **not** assume batch | Batch has no such bounded completion guarantee |
| Generate an audit-ready regulatory document with high sensitivity | Evaluate eligibility first | Residency, retention, governance, and approval constraints dominate cost |

**Important distinction:** Batch selection depends on the **absence of an immediate completion deadline**, not simply a numerical threshold of 60 seconds.

## 4. Caching, batching, concurrency and streaming are different levers

| Technique | Main benefit | What it does *not* solve | Caveat |
|---|---|---|---|
| Prompt caching | Reuse stable prompt prefixes; lower cost/latency or effective input throughput | Wrong retrieved evidence | Exact-prefix behavior and cache metrics matter |
| Application data cache | Avoid repeated authorized reads | Permission freshness or invalidation automatically | Partition by tenant, user permissions, data version |
| Batches API | Asynchronous scale and discounted inference | Real-time user latency | Variable completion, result reconciliation, retention |
| Concurrency | Overlap independent requests | Unlimited capacity | Must remain within RPM, token limits, backend limits |
| Streaming | Lower perceived TTFT | End-to-end completion time automatically | UI must handle partial output and errors |
| Model/task routing | Reduce cost and latency on simple tasks | Factual correctness without evaluation | Risk-based validation and regression gates |

**Cache-safety example:** A bank must not serve Customer B a cached result computed for Customer A. Cache keys need to include the authorization context and relevant data versions, or the application must cache only appropriately shared, nonsensitive content. An old cached permission decision is not an authorization system.

**Caching-specific provider nuance:** Anthropic currently documents that, for rate-limit accounting, uncached `input_tokens` and `cache_creation_input_tokens` count toward ITPM, while cache-read tokens do not. Do not assume this is identical for every deployment surface or future policy; verify the actual workspace/model rate limits.

## 5. Rate limits and admission control

The Claude API's relevant dimensions include **requests per minute (RPM)**, **input tokens per minute (ITPM)** and **output tokens per minute (OTPM)**. Exact ceilings vary by model, tier, and workspace; check current Console or rate-limit APIs rather than embedding fixed values in an architecture document.

A system can be below the RPM limit but exceed input-token capacity because each request carries long documents. Likewise, long outputs can constrain output-token throughput even when request counts are modest.

### Illustrative capacity calculation

Suppose 500 sessions each issue **one request every 20 seconds on average** at peak. That's **25 requests/second**, or **1,500 requests/minute**. If each request consumes 2,000 *billable-for-ITPM* input tokens and generates 500 output tokens, workload demand is approximately **3 million ITPM** and **750,000 OTPM**, before retries and bursts. These are **demand estimates**, not known available quotas.

A 500-session system must also assess downstream search-QPS, authorization latency, application worker slots, maximum queue depth, and tenant fairness.

### Backpressure and admission policy

1. Reserve some capacity for high-priority, policy-critical work without starving ordinary users indefinitely.
2. Use bounded queues per priority class or tenant; reject or defer requests when capacity is exhausted.
3. Track request deadlines so stale work isn't processed after it has become useless.
4. Use rate-limit headers/Retry-After where available; apply bounded randomized backoff to retryable errors.
5. Distinguish temporary rate-limit errors from exhausted spend caps or permanent authorization/configuration failures.
6. Do not retry side-effecting tools blindly; enforce idempotency, reconciliation and approval checks.
7. Show a meaningful customer status and offer human handoff when the service cannot meet the quality or safety threshold.

### Queueing example

If the system receives **30 requests/sec** but can sustainably process only **25 requests/sec**, backlog grows by **5 requests/sec**. After two minutes, that is roughly **600 extra waiting requests**, assuming no admission limits, no abandonment and stable rates. A queue smooths short bursts but cannot fix a lasting capacity deficit.

## 6. Contact-center reference architecture for 500 concurrent sessions

```mermaid
flowchart TD
    U[500 open employee sessions] --> G[Gateway + trusted identity]
    G --> A[Admission controller / deadline policy]
    A -->|Interactive eligible| Q[Bounded priority queue]
    A -->|Offline eligible| B[Durable batch job ledger]
    A -->|Capacity exceeded| E[Safe deferral or human handoff]
    Q --> O[Orchestrator + remaining deadline]
    O --> R[Permission-filtered retrieval]
    O --> T[Bounded enterprise tools]
    R --> C[Claude Messages API / streaming]
    T --> C
    C --> V[Grounding + policy validation]
    V --> W[Agent-assist response]
    B --> M[Message Batches API]
    M --> P[Poll, result-file stream, reconcile by ID]
    P --> D[Durable results + notifications]
    O --> X[Traces, queue metrics, token usage, cost]
    M --> X
```

**Security and governance constraints:** The gateway derives user identity from authenticated sessions; retrieval enforces document ACLs before ranking; tool actions require independent authorization; result caches are tenant-aware; logs minimize sensitive data. Batch workloads are admitted only if their storage/retention behavior is contractually acceptable.

### The key 500-session misunderstanding

Calculate *request arrival rate and token demand*, not merely connected-session count. Peak cohorts can generate bursts (for example, all agents opening a case at shift change). Load testing must model arrival distributions, payload length, cache hit rate, model routing and downstream APIs.

### SLO tradeoff: higher latency or lower quality?

For **routine, low-risk** queries, a pre-evaluated faster model or shorter output may be acceptable if quality still passes the release gate. For **high-risk** actions, don't skip required checks merely to hit the latency SLO. Preferred actions are queueing, partial response with explicit status, human escalation, or rejecting the request safely. If neither the safety/quality requirement nor the latency target can be met, **renegotiate the SLO or restrict scope**, rather than silently degrade required controls.

## 7. Architecture Decision Record (illustrative, not approved)

**ADR-036: Interactive and batch processing for contact-center AI**  
**Status:** Proposed, pending evaluation  
**Context:** 500 concurrent sessions; variable arrivals; time-sensitive employee questions; high-volume after-hours case analysis; tenant-isolated data.  
**Decision:** Interactive Messages API for bounded customer-facing assistance with streaming and deadline-aware queueing; separate durable jobs for long-running business workflows; Message Batches API only for offline, eligible tasks without strict short completion deadlines.  
**Alternatives:** All requests interactive; all requests via batch; all requests via a single general agent runtime.  
**Benefits:** Predictable user journey, separate cost-optimized workload, explicit fail-safe behavior.  
**Consequences:** Additional scheduling, batch reconciliation, monitoring and data-lifecycle controls.  
**Go-live evidence needed:** P50/P95/P99 for real request classes under expected and burst load; representative model-quality acceptance; quota verification; credential and tenant isolation tests; cancellation/retry tests; batch retention review; incident playbook.  
**Review triggers:** Changes to rate limits, request mix, observed cache economics, batch availability, residency requirements, or error rates.

## 8. Implementation: BatchProcessor with testable transport

The following **standard-library Python 3.9+** implementation is intentionally transport-neutral. It models routing and result reconciliation without requiring API keys; a production adapter must implement actual API calls, authentication, persistent job storage and retry policies. It does **not** pretend that `>60 seconds` tolerance means a batch will finish within 60 seconds.

```python
from dataclasses import dataclass
from typing import Dict, List, Optional

@dataclass(frozen=True)
class Task:
    task_id: str
    text: str
    interactive: bool
    max_wait_seconds: Optional[float] = None
    batch_eligible: bool = True

class BatchProcessor:
    def choose(self, task: Task) -> str:
        if task.interactive:
            return "messages"
        if task.max_wait_seconds is not None and task.max_wait_seconds < 24 * 3600:
            # No strict short-deadline guarantee from the Batches API.
            return "durable_worker"
        if not task.batch_eligible:
            return "durable_worker"
        return "batch"

    def prepare_batch_requests(self, tasks: List[Task], model: str) -> List[dict]:
        requests = []
        seen = set()
        for t in tasks:
            if self.choose(t) != "batch":
                raise ValueError(f"Task {t.task_id} is not eligible for batching")
            if t.task_id in seen:
                raise ValueError("Duplicate task ID")
            seen.add(t.task_id)
            requests.append({
                "custom_id": t.task_id,
                "params": {
                    "model": model,
                    "max_tokens": 256,
                    "messages": [{"role": "user", "content": t.text}],
                },
            })
        return requests

    def reconcile(self, expected_ids: List[str], results: List[dict]) -> Dict[str, str]:
        output = {task_id: "missing" for task_id in expected_ids}
        for result in results:
            key = result["custom_id"]
            status = result["result"]["type"]
            if key not in output or output[key] != "missing":
                raise ValueError("Unknown or duplicate result")
            if status not in {"succeeded", "errored", "canceled", "expired"}:
                raise ValueError("Unexpected status")
            output[key] = status
        return output

if __name__ == "__main__":
    proc = BatchProcessor()
    assert proc.choose(Task("live", "status?", True, 2)) == "messages"
    assert proc.choose(Task("quick", "review", False, 60)) == "durable_worker"
    assert proc.choose(Task("night", "summarize", False)) == "batch"
    results = proc.reconcile(["a", "b"], [
        {"custom_id": "a", "result": {"type": "succeeded"}},
        {"custom_id": "b", "result": {"type": "expired"}},
    ])
    assert results == {"a": "succeeded", "b": "expired"}
    print("Routing and reconciliation checks passed")
```

**Integration adapter outline:** Create a batch using `client.messages.batches.create(requests=...)`; persist returned `batch.id`; poll `client.messages.batches.retrieve(batch_id)` at a bounded cadence; once `processing_status == "ended"`, iterate `client.messages.batches.results(batch_id)`, persist each outcome by `custom_id`, and distinguish `succeeded` from `errored`, `canceled` and `expired`. This is **not** a real-time response stream. The SDK and supported model identifiers must be checked at implementation time.

### Live-API adapter considerations

- Use an approved provider workspace and model, authenticated service account, and rate-limit-aware client.
- Persist batch job IDs *before* proceeding with dependent work; restart polling after process restarts.
- Reconcile partial/canceled/expired cases explicitly; avoid accidental duplicate batch submission.
- Enforce tenant partitioning on request content, result storage and notifications.
- Verify batch data retention and workload eligibility before submission.
- Export request and per-result telemetry; do not assume batch completion implies success.

## 9. Reproducible 50-concurrent-request load test (offline simulator)

This code measures local scheduling, not Claude API latency. Run it as a separate script in a Python 3.9+ environment. Results depend on the machine and event loop and must not be reported as production performance.

```python
import asyncio
import statistics
import time

async def run_load(n=50, concurrent=50, simulated_duration=0.05):
    sem = asyncio.Semaphore(concurrent)
    async def one(i):
        start = time.perf_counter()
        async with sem:
            await asyncio.sleep(simulated_duration)
        return (time.perf_counter() - start) * 1000
    latencies = await asyncio.gather(*(one(i) for i in range(n)))
    ordered = sorted(latencies)
    def percentile(p):
        position = (len(ordered)-1) * p / 100
        low = int(position)
        high = min(low+1, len(ordered)-1)
        return ordered[low] + (ordered[high]-ordered[low])*(position-low)
    return {"n": n, "p50_ms": percentile(50),
            "p95_ms": percentile(95), "p99_ms": percentile(99)}

if __name__ == "__main__":
    print(asyncio.run(run_load()))
```

**Interpretation:** With all 50 requests released simultaneously and 50 permitted slots, a `sleep`-based test can demonstrate harness behavior but not real queue saturation. Extend testing to multiple arrival patterns, 10/20/50 worker caps, heavy-tailed response times, representative token lengths, injected `429`/`529`/timeouts, downstream API contention, cache-hit distributions and measured cost. Report confidence intervals and run the same experiment repeatedly when comparing variants.

### Acceptance evidence before production

| Verification | Expected evidence (not claimed as completed) |
|---|---|
| Routine interactive latency | Measured P50/P95/P99 under realistic workload; compare with agreed SLO |
| 500 active sessions | Observed request arrivals, actual in-flight requests, and resource utilization |
| Backpressure | Bounded queue, rejection/deferral behavior and no runaway backlog |
| Rate limits | Controlled behavior at RPM, ITPM, OTPM and workspace spend limits |
| Model quality | Regression evaluation under overload and fallback routing |
| Batch results | All outcomes reconciled, including expired and errored |
| Security | Cross-tenant cache isolation and per-user retrieval controls |
| Recovery | Process restarts, retries, cancellation and durable job ledger tested |

## 10. CCAR-P scenario reasoning and exam traps

**Trap 1 — “500 sessions require 500 concurrent model executions.”** Sessions are not calls. Derive throughput from traffic patterns and in-flight requests.

**Trap 2 — “An asynchronous batch is a 60-second response service.”** Message Batches is throughput/cost-oriented with variable completion, potentially up to 24 hours.

**Trap 3 — “P95 stage budgets sum to P95 end-to-end.”** Component percentiles are not safely additive. Measure the complete critical path.

**Trap 4 — “Increasing concurrency always increases throughput.”** Above capacity, queueing, token limits and backend contention increase tail latency and failures.

**Trap 5 — “Rate limit = requests per minute only.”** Separate RPM, ITPM, OTPM and spending; apply current configuration.

**Trap 6 — “Quality can always be traded away to protect the SLO.”** Mandatory verification, privacy, financial authorization and groundedness thresholds may be non-negotiable.

**Trap 7 — “Streaming means the job finishes faster.”** Streaming improves user-perceived responsiveness; total completion time still needs measuring.

**Trap 8 — “A cache hit proves the response is authorized.”** Authorization and freshness must be enforced independently.

### Architectural selection checklist

1. Define user journey and **business completion deadline**, not merely a timeout value.
2. Separate interactive inference, durable app jobs and provider-managed asynchronous batches.
3. Estimate demand in **requests and tokens** using peak and burst assumptions.
4. Budget the complete critical path and measure P50/P95/P99.
5. Apply caching, short output, routing, and bounded concurrency only after quality tests.
6. Enforce admission, rate limits, backpressure and priority fairness.
7. Protect authorization and approvals under all degraded conditions.
8. Instrument rate-limit, queue, model, retrieval, tool, batch and cost metrics.
9. Record SLO concessions and acceptance evidence in an ADR.

## 11. Final synthesis

**Design for demand, not the headline number of connected sessions.** Use the interactive Claude Messages API for user-facing responses, application-managed durable workers for accountable long-running work, and the Message Batches API for noninteractive tasks whose deadlines and data-governance constraints are compatible with batch behavior. Monitor queue health and token limits, and never silently weaken required security or quality controls to meet latency targets.

**Memory cue:** **Measure → Budget → Classify → Route → Admit → Observe → Recover.**

---

## Official references (verified November 23, 2026)

- Anthropic, **Rate limits**: https://platform.claude.com/docs/en/api/rate-limits — RPM / ITPM / OTPM, cache accounting, workspace/model-specific quotas.
- Anthropic, **Batch processing**: https://platform.claude.com/docs/en/build-with-claude/batch-processing — 50% usage discount, asynchronous behavior, completion and result statuses, limits and data-retention restrictions.
- Anthropic, **Reducing latency**: https://platform.claude.com/docs/en/test-and-evaluate/strengthen-guardrails/reduce-latency — TTFT, model and token trade-offs, streaming.
- Anthropic, **Prompt caching**: https://platform.claude.com/docs/en/build-with-claude/prompt-caching — reuse, cache breakpoints and usage.
- Internal curriculum source: `ccar-p-certification-coach/professional-roadmap.md`, Lesson 3.6; December 7, 2026 edition.

**Next curriculum lesson:** 3.7 — Integration Reliability and Recovery. This file contains Lesson 3.6 only.
