# **Lesson 73 — Distributed Tracing & Profiling**

Phase 05 — Application & System Performance Engineering

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

## **1. Observability and performance investigation fundamentals**

### **1.1 From isolated measurements to end-to-end execution**

Throughout Lessons 59–72, we investigated operating systems, CPU architecture, memory, networking, CLR internals, garbage collection, asynchronous execution, ASP.NET Core, EF Core, ADO.NET, Redis, messaging, microservices and Kubernetes.

We now integrate these layers into a unified performance investigation methodology.

Consider a banking payment API with a p99 response time of 850 ms. CPU utilization is 35%, database query latency averages 12 ms, and Redis latency averages 1 ms.

None of these aggregate measurements independently explains the slow payment request.

The missing information is the execution relationship between individual operations.

Payment requestAPI gatewayPayment serviceAuthenticationAccount serviceFraud serviceRedisAccount databaseLedger transactionTransaction log flushTransactional outboxMessage brokerObservability platformCorrelationCorrelationCorrelationCorrelation

**Distributed tracing reconstructs the relationships between operations. Profiling explains where execution resources are consumed. Metrics establish population-level behavior. Logs and events provide contextual evidence.**

### **1.2 The five telemetry signals**

| Signal   | Primary question                     | Banking example               |
| -------- | ------------------------------------ | ----------------------------- |
| Metrics  | How much, how often, how fast?       | Payment p99 latency           |
| Logs     | What happened?                       | Transaction rejected          |
| Traces   | Where did this operation spend time? | Payment dependency execution  |
| Profiles | Which code consumed resources?       | Serialization CPU consumption |
| Events   | What changed at a particular moment? | Container restart             |

These signals complement one another rather than replace one another.

### **1.3 Monitoring versus observability**

Monitoring typically evaluates predefined conditions.

Observability supports investigation of system behavior through its emitted evidence, including conditions that were not anticipated when dashboards were created.

For example, a dashboard can detect increasing payment latency. A trace may reveal repeated account lookups. A CPU profile may then identify expensive object materialization inside those lookups.

### **1.4 RED, USE and golden signals**

| Method         | Dimensions                           | Primary application       |
| -------------- | ------------------------------------ | ------------------------- |
| RED            | Rate, Errors, Duration               | Request-oriented services |
| USE            | Utilization, Saturation, Errors      | Infrastructure resources  |
| Golden signals | Latency, Traffic, Errors, Saturation | Service reliability       |

For a payment service, combine RED metrics with CPU throttling, memory pressure, database connection-pool waiting and broker backlog.

### **1.5 Performance investigation methodology**

Detect SLO degradationIdentify affected workloadExamine metrics anddistributionsSelect representative slowtracesIdentify dominant executionintervalsCorrelate profiles andresource metricsForm causal hypothesisExecute controlledexperimentValidate performance andcorrectnessDeploy and monitorregression

Correlation is not proof of causation. The purpose of a controlled experiment is to isolate a proposed cause while preserving the workload and correctness contract.

## **2. Mathematical foundations of tracing and profiling**

### **2.1 Trace and span duration**

A span represents a timed operation.

For span \\(i\\):

\\[ D_i=E_i-S_i \\]

Where \\(S_i\\) is the start time and \\(E_i\\) is the end time.

Consider this illustrative payment trace.

### **Payment execution waterfall**

Illustrative trace. Account lookup and fraud evaluation execute concurrently.

| Span             | Start | End | Duration |
| ---------------- | ----- | --- | -------- |
| Payment request  | 0     | 300 | 300 ms   |
| Authentication   | 10    | 40  | 30 ms    |
| Account lookup   | 50    | 160 | 110 ms   |
| Redis lookup     | 55    | 65  | 10 ms    |
| Database query   | 70    | 150 | 80 ms    |
| Fraud evaluation | 50    | 200 | 150 ms   |
| Ledger commit    | 210   | 285 | 75 ms    |

Adding every span duration gives 755 ms, although the actual request duration is 300 ms.

This happens because spans can be nested and concurrent.

### **2.2 Inclusive versus exclusive duration**

Inclusive duration measures the entire span interval.

Exclusive duration subtracts the union of its direct children's intervals:

\\[ D\_{exclusive}(p)=D_p- \left|\bigcup\_{c\in Children(p)} I_c\right| \\]

For the payment root:

- Authentication covers 10–40 ms.
- Account lookup and fraud evaluation together cover 50–200 ms.
- Ledger commit covers 210–285 ms.

Therefore:

\\[ D\_{children}=30+150+75=255ms \\]

\\[ D\_{exclusive}=300-255=45ms \\]

The exclusive duration is **uncovered wall-clock time**, not necessarily CPU execution time.

It may contain scheduling delays, uninstrumented operations, asynchronous waits or other activity.

### **2.3 Interval union algorithm**

Given overlapping intervals:

\\[ [10,40], [50,160], [50,200], [210,285] \\]

Sort by start time, merge overlapping intervals and sum the merged lengths.

```python
def union_duration(intervals):
    merged = []

    for start, end in sorted(intervals):
        if end < start:
            raise ValueError("Invalid interval")

        if merged and start <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], end)
        else:
            merged.append([start, end])

    return sum(end - start for start, end in merged)
```

Time complexity:

\\[ O(n\log n) \\]

The sorting step dominates. The merge step is linear.

### **2.4 Critical-path analysis**

A critical path is the longest dependency-constrained execution path through a directed acyclic graph.

For a weighted dependency graph:

\\[ CP(v)=w(v)+\max\_{u\in Pred(v)}CP(u) \\]

Consider:

Authentication 30 msAccount lookup 110 msFraud evaluation 150 msLedger commit 75 ms

Under the explicit assumption that both branches start after authentication and the commit waits for both:

\\[ CP=30+\max(110,150)+75=255ms \\]

This excludes the root's other 45 ms of uncovered time.

The fraud branch is the limiting branch at the fan-in boundary.

Reducing account lookup from 110 ms to 20 ms would not reduce the modeled critical path while fraud evaluation remains 150 ms.

Reducing fraud evaluation from 150 ms to 80 ms would reduce the modeled critical path by 40 ms, because account lookup becomes the slower branch.

### **2.5 Critical-path optimization calculator**

Account lookup

**110 ms**

Fraud evaluation

**150 ms**

Ledger commit

**75 ms**

Modeled critical path

# **255 ms**

Sequential execution

# **365 ms**

Assumes 30 ms authentication, two independent parallel branches and a commit that waits for both. Excludes other overhead.

A span tree alone does not establish every causal dependency. Correct critical-path reconstruction requires knowledge of scheduling, asynchronous joins, synchronization and message relationships.

### **2.6 Sampling probability**

Suppose an error occurs with probability \\(p\\), and each trace is independently retained with probability \\(s\\).

For \\(N\\) requests, the probability of retaining at least one error trace is:

\\[ P=1-(1-ps)^N \\]

For an error rate of 0.1%, 1% trace sampling and 10,000 requests:

\\[ P=1-(1-0.001(0.01))^{10000} \approx9.52\\% \\]

Even though approximately ten errors are expected in the workload, there is only about a 9.5% probability of retaining at least one of their traces.

0%30%60%90%120%0.1%1%5%10%25%50%100%

Model: 10,000 independent requests, 0.1% error probability and independent head sampling.

This is one reason error-aware tail sampling is valuable.

### **2.7 Sampling error**

For an unbiased sample of \\(n\\) independent requests, the estimated mean has standard error:

\\[ SE=\frac{\sigma}{\sqrt{n}} \\]

Reducing standard error by half requires approximately four times as many samples.

Tail-sampled traces are generally not an unbiased sample of all requests. Their latency distribution should not automatically be used as the authoritative service latency distribution.

### **2.8 Telemetry bandwidth and storage**

Suppose a banking platform processes:

- 10,000 requests/s.
- 12 spans per request.
- 800 serialized bytes per span.
- 10% trace retention.

\\[ Spans/s=10000(12)(0.1)=12000 \\]

\\[ Bandwidth=12000(800)=9.6MB/s \\]

Daily uncompressed payload volume:

\\[ 9.6(86400)=829440MB \\]

Approximately 829.44 GB/day, before transport compression, indexing, replication and storage overhead.

Thirty days of retention would represent approximately 24.88 TB of raw retained span payloads.

### **2.9 Metric cardinality**

Suppose a request metric includes:

| Attribute   | Distinct values |
| ----------- | --------------- |
| Service     | 20              |
| Route       | 50              |
| Status      | 6               |
| Region      | 3               |
| HTTP method | 5               |

The theoretical maximum number of attribute combinations is:

\\[ 20(50)(6)(3)(5)=90000 \\]

Adding one million distinct customer identifiers could increase the theoretical combination space to 90 billion.

Never use transaction IDs, trace IDs or account IDs as ordinary metric dimensions.

### **2.10 Profiler overhead**

For matched baseline and instrumented workloads:

\\[ Overhead= \frac{T\_{instrumented}-T\_{baseline}} {T\_{baseline}}\times100\\% \\]

Profiling overhead must be measured separately from the application behavior being investigated.

CPU instrumentation, stack sampling, allocation tracing and heap snapshots have different overhead characteristics.

## **3. Distributed tracing architecture and context propagation**

### **3.1 Trace data model**

A trace represents a collection of causally related operations.

A span represents one operation within that trace.

Trace: Payment operationRoot span: Payment APIClient span: Account HTTPrequestServer span: Account serviceClient span: Redis GETClient span: SQL SELECTClient span: Fraud HTTPrequestServer span: Fraud serviceClient span: Ledgertransaction

### **3.2 Span anatomy**

| Field                 | Purpose                                        |
| --------------------- | ---------------------------------------------- |
| Trace ID              | Identifies the distributed trace               |
| Span ID               | Identifies an operation within the trace       |
| Parent span ID        | Identifies the causal parent                   |
| Name                  | Stable operation description                   |
| Kind                  | Client, server, producer, consumer or internal |
| Start timestamp       | Operation start                                |
| End timestamp         | Operation completion                           |
| Attributes            | Structured operation metadata                  |
| Events                | Timestamped occurrences                        |
| Links                 | Relationships to other spans                   |
| Status                | Unset, OK or error                             |
| Resource              | Identity of the emitting entity                |
| Instrumentation scope | Identity of the instrumentation library        |

### **3.3 Trace identity**

W3C Trace Context uses:

- A 128-bit trace identifier, represented by 32 hexadecimal characters.
- A 64-bit parent identifier, represented by 16 hexadecimal characters.
- An 8-bit trace flags field.
- A version field.

All-zero trace and parent identifiers are invalid.

### **3.4 W3C&#x20;**`traceparent`

```plaintext
00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01
```

Version — Version 00

00

Trace ID — 128-bit trace identity

4bf92f3577b34da6a3ce929d0e0e4736

Parent ID — 64-bit upstream span identity

00f067aa0ba902b7

Trace flags — Sampled bit set

01

The receiving service creates a new span ID while retaining the trace ID and establishing the incoming parent relationship.

### **3.5 Context propagation sequence**

DatabaseAccount servicePayment serviceDatabaseAccount servicePayment serviceStart payment root span RStart HTTP client span Ctraceparent with trace T and parent CExtract contextStart server span S, parent CStart database span Q, parent SExecute parameterized queryReturn rowsEnd QHTTP responseEnd SEnd CEnd R

### **3.6&#x20;**`tracestate`**&#x20;and baggage**

| Mechanism     | Purpose                                          |
| ------------- | ------------------------------------------------ |
| `traceparent` | Portable trace identity and flags                |
| `tracestate`  | Vendor-specific tracing state                    |
| Baggage       | Propagated application-defined contextual values |

Baggage is separate from span attributes.

Baggage can cross service and organizational boundaries. It should not contain passwords, access tokens, account numbers, payment card data or other sensitive financial information.

### **3.7 Span kinds**

| Kind       | Example                            |
| ---------- | ---------------------------------- |
| `SERVER`   | Incoming payment API request       |
| `CLIENT`   | Outgoing database or HTTP request  |
| `PRODUCER` | Publishing a settlement message    |
| `CONSUMER` | Processing a settlement message    |
| `INTERNAL` | Calculating a transaction checksum |

Span kind describes the operation's role. It does not independently establish whether the operation was synchronous or asynchronous.

### **3.8 Parent relationships versus span links**

For synchronous RPC, a parent-child relationship often expresses the operation structure naturally.

For asynchronous messaging, batching or replay, links can be more appropriate.

Payment trace ASettlement batchPayment trace BPayment trace CNew settlement trace

A batch processing span can link to multiple producing spans.

Forcing all messages into one arbitrary parent-child tree can lose important causal information.

### **3.9 Context propagation in Python**

Python's `contextvars` module supports context-local values across compatible asynchronous execution boundaries.

```python
from contextvars import ContextVar

current_trace = ContextVar("current_trace", default=None)

async def process_payment(trace_id):
    token = current_trace.set(trace_id)

    try:
        await validate_payment()
        await commit_payment()
    finally:
        current_trace.reset(token)
```

Context propagation into independently created threads and processes requires explicit attention.

For a thread-pool boundary, an appropriate copied context can be used:

```python
from contextvars import copy_context

context = copy_context()

future = executor.submit(
    context.run,
    process_dependency
)
```

Create separate context copies where required for concurrent execution.

### **3.10 Context propagation in .NET**

.NET uses `Activity` and execution-context mechanisms to represent ambient tracing context.

```csharp
using System.Diagnostics;

using var source = new ActivitySource("Bank.Payments");

using var activity = source.StartActivity(
    "payment.authorize",
    ActivityKind.Internal);

activity?.SetTag("payment.channel", "mobile");

await ProcessPaymentAsync();
```

`Activity.Current` normally flows across compatible asynchronous execution boundaries.

`StartActivity()` may return `null` when no listener requests the activity. Instrumentation must tolerate this condition.

### **3.11 Trace context is not a security credential**

An incoming trace identifier is untrusted metadata.

It must never authorize a financial operation, establish customer identity, prove message ownership or substitute for an idempotency key.

A trace may be sampled out, forged, duplicated, incomplete or unavailable.

Financial correctness must remain independent of observability.

## **4. OpenTelemetry architecture and implementation internals**

### **4.1 OpenTelemetry architecture**

Application codeOpenTelemetry APIInstrumentation librariesOpenTelemetry SDKTracer providerMeter providerLogger providerSampler and span processorMetric aggregationLog processorExporterOTLPOpenTelemetry CollectorTrace backendMetrics backendLog backend

### **4.2 API versus SDK**

| Layer           | Responsibility                              |
| --------------- | ------------------------------------------- |
| API             | Portable instrumentation interfaces         |
| SDK             | Recording, sampling, processing and export  |
| Instrumentation | Observing framework and library operations  |
| Exporter        | Sending telemetry to another system         |
| Collector       | Receiving, processing and routing telemetry |

A library can depend on the OpenTelemetry API without selecting the application's exporter or telemetry backend.

### **4.3 Span lifecycle**

ContextExtractedSamplingDecisionRecordingNonRecordingEndedProcessorExportQueueExportedDropped

The precise lifecycle depends on the SDK and sampling decision.

Non-recording spans can still participate in context propagation.

### **4.4 Resource attributes**

Resource attributes identify the entity producing telemetry.

```plaintext
service.name = payment-service
service.namespace = retail-banking
service.version = 2026.12
deployment.environment.name = production
k8s.namespace.name = payments
k8s.pod.name = payment-service-abc
```

Resource identity is distinct from per-operation attributes.

Avoid embedding unique customer or transaction identifiers in resource attributes.

### **4.5 Semantic conventions**

Semantic conventions standardize attribute names and meanings across instrumentation libraries.

Representative categories include:

| Category   | Example attributes                       |
| ---------- | ---------------------------------------- |
| HTTP       | Request method, route, response status   |
| Database   | Database system, operation name          |
| Messaging  | Messaging system, destination, operation |
| Network    | Peer address, transport                  |
| Error      | Error type                               |
| Kubernetes | Namespace, workload and pod identity     |

Exact attribute names and stability levels depend on the semantic-convention release. Pin compatible versions and validate emitted telemetry before designing production dashboards.

### **4.6 OTLP**

OpenTelemetry Protocol supports telemetry transport using mechanisms including gRPC and HTTP.

Common default endpoints:

| Transport | Port |
| --------- | ---- |
| OTLP/gRPC | 4317 |
| OTLP/HTTP | 4318 |

Common HTTP signal paths include:

```plaintext
/v1/traces
/v1/metrics
/v1/logs
```

Transport success does not independently establish that telemetry has been durably stored and indexed by the final backend.

### **4.7 Collector architecture**

OTLP receiverMemory limiterAttribute processingSamplingBatch processorExporter queueTelemetry backendRetry

| Component | Function                           |
| --------- | ---------------------------------- |
| Receiver  | Accept incoming telemetry          |
| Processor | Transform, filter, batch or sample |
| Connector | Connect telemetry pipelines        |
| Exporter  | Send telemetry to a destination    |
| Extension | Auxiliary collector functionality  |

A connector can, for example, derive aggregate metrics from spans and connect a traces pipeline to a metrics pipeline.

### **4.8 Batching and backpressure**

Exporting every span synchronously would increase application overhead and make application latency dependent on telemetry availability.

A bounded asynchronous queue reduces this coupling.

Application threadsBounded span queueBatch workerCollectorBackendDrop policy when full

Suppose a service produces 12,000 spans/s while its exporter temporarily handles only 8,000 spans/s.

A queue with capacity 40,000 spans fills in:

\\[ T=\frac{40000}{12000-8000}=10s \\]

A larger queue postpones saturation but does not eliminate a sustained throughput deficit.

### **4.9 Collector memory limiting**

The memory limiter processor helps protect the Collector against excessive memory usage.

It does not provide a complete substitute for container memory limits, exporter queue limits or application-side backpressure.

When a telemetry backend becomes unavailable, the application must continue to preserve financial correctness even if telemetry is dropped.

### **4.10 Collector scaling**

Application podsNode-local collectorsGateway collector AGateway collector BTrace backendMetrics backend

Tail sampling introduces an additional constraint: spans belonging to the same trace must reach a compatible sampling decision boundary.

Randomly distributing individual spans across independent tail samplers can produce incomplete traces or inconsistent retention decisions.

Trace-aware routing is therefore important in horizontally scaled tail-sampling architectures.

## **5. Sampling engineering, telemetry economics and security**

### **5.1 Head sampling**

Head sampling decides whether to record a trace near its beginning.

Request startsSampling decisionCollect spansPropagate context withoutfull recordingExport traceRecordDo not record

Advantages include low buffering requirements and early reduction of telemetry volume.

Its principal limitation is that the final request outcome is unknown at decision time.

### **5.2 Tail sampling**

Tail sampling makes a retention decision after observing more of the trace.

Receive spansGroup by trace IDWait for decision windowRetention policyRetainDiscardErrorSlow traceSelected normal traceOther

Tail sampling can retain unusual or high-latency traces, but requires buffering and introduces decision delay.

Late-arriving spans and incomplete traces remain possible.

### **5.3 Tail-sampling memory model**

Using Little's Law, suppose a Collector receives 5,000 new traces/s and waits ten seconds before deciding.

\\[ L=5000(10)=50000\ traces \\]

If each buffered trace contains ten spans averaging 1 KiB:

\\[ M=50000(10)(1024) \\]

Approximately 488 MiB of raw span payload alone.

In-memory objects, indexes, queues and runtime overhead can make actual memory consumption considerably higher.

### **5.4 Sampling strategy comparison**

| Strategy              | Strength                        | Limitation                      |
| --------------------- | ------------------------------- | ------------------------------- |
| Always on             | Maximum recorded coverage       | High resource cost              |
| Always off            | Minimal recording overhead      | No recorded trace investigation |
| Probability sampling  | Predictable expected volume     | Rare failures may be missed     |
| Parent-based sampling | Consistent propagated decisions | Depends on upstream decision    |
| Tail sampling         | Outcome-aware retention         | Memory and routing complexity   |
| Adaptive sampling     | Responds to volume changes      | Time-varying sampling bias      |
| Hybrid sampling       | Combines multiple objectives    | More complex interpretation     |

### **5.5 Deterministic probability sampling**

A simplified educational implementation can map uniformly distributed trace identifiers into a numeric range.

```python
def sampled(trace_id, probability):
    if not 0 <= probability <= 1:
        raise ValueError("Invalid probability")

    value = int(trace_id, 16)
    threshold = int(probability * (1 << 128))

    return value < threshold
```

This is not a complete implementation of the OpenTelemetry sampling specifications.

It illustrates how the same trace ID can produce a consistent probability decision across compatible participants.

### **5.6 Banking retention policy**

An illustrative policy might retain:

| Trace category                      | Candidate retention |
| ----------------------------------- | ------------------- |
| Ordinary successful account inquiry | 1%                  |
| Ordinary successful payment         | 5%                  |
| High-latency payment                | 100%                |
| Unexpected payment error            | 100%                |
| Uncertain transaction outcome       | 100%                |

These are example engineering choices, not regulatory requirements.

Actual retention must account for privacy, jurisdiction, incident investigation requirements, telemetry costs and storage security.

### **5.7 Sensitive telemetry**

| Unsafe practice                               | Safer approach                               |
| --------------------------------------------- | -------------------------------------------- |
| Recording raw authorization headers           | Omit headers or use explicit allowlists      |
| Recording account numbers                     | Avoid or use approved protected references   |
| Recording full payment payloads               | Record operation type and bounded metadata   |
| Recording SQL parameter values                | Record normalized operation information      |
| Using customer IDs as metric labels           | Use bounded service-level dimensions         |
| Exporting exception contents indiscriminately | Sanitize and classify errors                 |
| Treating trace storage as an audit ledger     | Maintain an independent durable audit system |

Redaction should occur as close to the source as practical.

Collector-side redaction is a secondary protection boundary, not justification for emitting unrestricted sensitive data.

## **6. Trace reconstruction and critical-path engineering**

### **6.1 Trace validation**

A trace analyzer should distinguish structural validity from completeness.

| Condition                     | Interpretation                                              |
| ----------------------------- | ----------------------------------------------------------- |
| Duplicate span identity       | Duplicate delivery or identity collision                    |
| Missing parent                | Partial trace or propagation failure                        |
| Multiple roots                | Potentially incomplete or merged trace                      |
| Invalid interval              | Clock or instrumentation defect                             |
| Parent cycle                  | Invalid causal structure                                    |
| Child outside parent interval | Asynchronous execution, clock skew or instrumentation issue |
| Missing server span           | Sampling, export loss or absent instrumentation             |
| Repeated dependency operation | Retry, duplicate call or legitimate repetition              |

Not every incomplete trace is invalid in production.

A strict laboratory analyzer can reject incomplete structures, but a production analyzer should preserve partial evidence and classify uncertainty.

### **6.2 Clock skew**

Consider two services running on different machines:

| Operation   | Recorded start | Recorded end |
| ----------- | -------------- | ------------ |
| Client span | 100 ms         | 150 ms       |
| Server span | 85 ms          | 125 ms       |

The server appears to start before the client request.

Possible causes include clock offset, clock adjustments and timestamp conversion errors.

Use local monotonic clocks for elapsed duration. Use synchronized wall-clock timestamps and explicit causal relationships for cross-machine reconstruction.

A monotonic timestamp from machine A cannot generally be subtracted from a monotonic timestamp from machine B.

### **6.3 Retry reconstruction**

Payment rootAccount lookup attempt 1TimeoutRetry backoffAccount lookup attempt 2Success

Each attempt should have its own span identity.

The attempts can share a stable logical operation reference, subject to privacy controls.

Important measurements include:

\\[ RetryAmplification= \frac{TotalAttempts}{LogicalOperations} \\]

For 1,000 logical operations and 1,250 attempts:

\\[ RetryAmplification=1.25 \\]

This represents 25% additional attempts relative to the logical workload.

### **6.4 Fan-out and fan-in**

Suppose an API calls three independent services.

**Sequential execution**

**Parallel execution**

Illustrative dependency durations. Parallel execution reduces the modeled critical path but can increase simultaneous resource demand.

The theoretical speedup is:

\\[ Speedup=\frac{160}{80}=2 \\]

Parallelization is beneficial only when dependencies are independent and downstream resources can support the increased concurrency.

### **6.5 Fan-out tail amplification**

If each dependency independently has a 1% probability of exceeding a latency threshold, the probability that at least one of 20 dependencies exceeds it is:

\\[ 1-(0.99)^{20}\approx18.21\\% \\]

This independence assumption may not hold when dependencies share infrastructure.

Correlated congestion can produce substantially different tail behavior.

### **6.6 Dependency attribution**

For a client span and its server child:

\\[ D\_{client}=D\_{server}+D\_{uncovered} \\]

The uncovered portion can include:

- Client-side queueing.
- Connection acquisition.
- DNS resolution.
- TCP and TLS establishment.
- Network transfer.
- Serialization and deserialization.
- Server activity outside instrumentation boundaries.

It is incorrect to automatically label the entire client-server duration difference as network latency.

## **7. CPU, memory and continuous profiling internals**

### **7.1 Sampling versus instrumentation profilers**

| Dimension              | Sampling profiler                     | Instrumentation profiler               |
| ---------------------- | ------------------------------------- | -------------------------------------- |
| Mechanism              | Periodically captures execution state | Observes instrumented execution events |
| Call counts            | Estimated or unavailable              | Often exact within observed scope      |
| Overhead               | Frequency-dependent                   | Event-frequency-dependent              |
| Short functions        | May be missed                         | Can be recorded                        |
| Production suitability | Often suitable with controls          | Depends on instrumentation cost        |

### **7.2 On-CPU and off-CPU profiling**

On-CPU profiling investigates where threads execute instructions.

Off-CPU profiling investigates where threads are waiting or not scheduled.

Request elapsed timeExecuting on CPUNot executing on CPUApplication codeRuntime and kernelLock waitingI/O waitingScheduler waitingAsync dependency waiting

For asynchronous applications, request elapsed time cannot be reconstructed simply by summing one thread's on-CPU and off-CPU intervals. Requests can move between threads and overlap with other requests.

### **7.3 Sampling frequency**

At a sampling frequency of 100 Hz, a profiler nominally collects one sample every 10 ms.

A ten-second recording produces approximately 1,000 sampling opportunities per continuously observed execution stream, subject to the profiler's actual scope and behavior.

If 400 of 1,000 samples contain a particular function in the relevant stack position, its estimated sample share is 40%.

This is a statistical estimate, not an exact instruction count.

### **7.4 Stack unwinding**

Stack unwinding reconstructs the active call chain.

```plaintext
PaymentEndpoint
  PaymentService.Authorize
    AccountRepository.Load
      MaterializeAccount
        StringDecoder.Decode
```

Challenges include:

- Optimized or inlined functions.
- Missing symbols.
- Native-to-managed transitions.
- JIT-generated code.
- Frame-pointer omission.
- Asynchronous state machines.
- Truncated stacks.

A missing stack frame does not prove that the corresponding function was never executed.

### **7.5 Flame graphs**

Illustrative flame graph, not an actual BankPerf managed CPU profile. Width represents aggregated sample weight, not chronological duration.

A flame graph's horizontal axis generally does not represent time.

A flame chart, by contrast, typically preserves chronological execution order.

### **7.6 Inclusive and self profiling time**

For a function:

\\[ T\_{inclusive}=T\_{self}+T\_{descendants} \\]

In a single-threaded call tree, inclusive time includes nested calls.

Self time excludes nested calls observed by the profiler.

This is analogous to span inclusive and exclusive duration, but the profiling measurement boundary may be CPU time, elapsed time or another sampled resource.

### **7.7 Allocation profiling**

Allocation profiling identifies where memory is allocated.

Heap profiling investigates memory objects that remain present.

These are distinct problems.

| Workload                    | Allocation rate | Retained memory    |
| --------------------------- | --------------- | ------------------ |
| Short-lived JSON buffers    | High            | Potentially low    |
| Unbounded customer cache    | Moderate        | Increasing         |
| Connection leak             | Potentially low | Increasing         |
| Large response construction | Bursty          | Workload-dependent |

A high allocation rate does not necessarily imply a memory leak.

A memory leak can exist even with a relatively low allocation rate.

### **7.8 Heap retention**

GC rootSingleton serviceDictionaryCached account objectTransaction collectionLarge object graph

An object remains reachable because of its reference relationships.

A heap investigation should examine retained size, dominators, reference paths and object lifetime rather than only counting allocations.

### **7.9 Lock contention profiling**

A lock-contention investigation should correlate:

| Evidence              | Question                         |
| --------------------- | -------------------------------- |
| Lock acquisition wait | How long did the waiter block?   |
| Lock holding time     | How long was the resource owned? |
| Owner stack           | Which code held the lock?        |
| Waiter stack          | Which code needed the lock?      |
| Concurrency           | How many operations competed?    |
| Throughput            | Did contention limit goodput?    |

This connects to the database lock and latch internals studied in Lessons 28–29.

### **7.10 Continuous profiling**

Continuous profiling collects bounded profiles over recurring production intervals.

Application instancesPeriodic stack samplingProfile aggregationSymbol resolutionProfile storageCompare versionsInvestigate CPU regressionCorrelate with traces

Production continuous profiling requires explicit overhead budgets, access controls, retention limits and sensitive-data handling.

## **8. .NET runtime tracing and profiling**

### **8.1 .NET diagnostics architecture**

ASP.NET Core applicationActivitySourceMeterDiagnosticSourceEventSourceCLR runtimeOpenTelemetry SDKDiagnostic listenersEventPipeETW on Windowsdotnet-tracedotnet-countersOpenTelemetry Collector

### **8.2 Diagnostic mechanisms**

| Mechanism            | Responsibility                            |
| -------------------- | ----------------------------------------- |
| `Activity`           | Represents an individual traced operation |
| `ActivitySource`     | Creates activities for instrumentation    |
| `ActivityListener`   | Observes and controls activity recording  |
| `DiagnosticSource`   | In-process diagnostic event publication   |
| `DiagnosticListener` | Subscription to diagnostic events         |
| `Meter`              | Application metric instruments            |
| `EventSource`        | Structured runtime and application events |
| EventPipe            | Cross-platform runtime event collection   |
| ETW                  | Windows event tracing infrastructure      |

### **8.3 ActivitySource instrumentation**

```csharp
using System.Diagnostics;

public static class PaymentTelemetry
{
    public static readonly ActivitySource Source =
        new("Bank.Payments", "1.0.0");
}
```

Application service:

```csharp
public async Task<PaymentResult> ProcessAsync(
    PaymentCommand command,
    CancellationToken cancellationToken)
{
    using var activity =
        PaymentTelemetry.Source.StartActivity(
            "payment.process",
            ActivityKind.Internal);

    activity?.SetTag(
        "payment.channel",
        command.Channel);

    try
    {
        var result = await ExecutePaymentAsync(
            command,
            cancellationToken);

        activity?.SetStatus(ActivityStatusCode.Ok);

        return result;
    }
    catch (Exception)
    {
        activity?.SetStatus(
            ActivityStatusCode.Error);

        throw;
    }
}
```

This is a representative instrumentation pattern, not a complete financial transaction implementation.

The operation name should remain stable across requests.

### **8.4 Activity events**

```csharp
activity?.AddEvent(
    new ActivityEvent("ledger.commit.started"));

await CommitAsync(cancellationToken);

activity?.AddEvent(
    new ActivityEvent("ledger.commit.completed"));
```

Events are useful for recording significant points within an operation.

An emitted `ledger.commit.completed` event is not independently authoritative evidence of a durable commit. The ledger database remains the source of truth.

### **8.5 Metrics using Meter**

```csharp
using System.Diagnostics.Metrics;

public static class PaymentMetrics
{
    public static readonly Meter Meter =
        new("Bank.Payments");

    public static readonly Counter<long> Completed =
        Meter.CreateCounter<long>(
            "bank.payment.completed");

    public static readonly Histogram<double> Duration =
        Meter.CreateHistogram<double>(
            "bank.payment.duration",
            unit: "ms");

    public static readonly UpDownCounter<long> Active =
        Meter.CreateUpDownCounter<long>(
            "bank.payment.active");
}
```

Metric instrument selection:

| Instrument        | Appropriate measurement               |
| ----------------- | ------------------------------------- |
| Counter           | Completed operations                  |
| UpDownCounter     | Active requests                       |
| Histogram         | Request latency                       |
| ObservableGauge   | Current queue depth                   |
| ObservableCounter | Cumulative externally measured events |

### **8.6 EventPipe internals**

EventPipe provides a runtime-supported event collection mechanism.

Conceptual path:

Runtime event providerEventPipe sessionEvent buffersDiagnostics transportDiagnostic clientTrace fileOffline analysis

EventPipe can expose runtime events, GC activity, JIT events, contention information and sampling data depending on the configured providers.

### **8.7&#x20;**`dotnet-counters`

Representative commands on a compatible .NET host:

```bash
dotnet-counters ps

dotnet-counters monitor \
  --process-id 1234 \
  --counters System.Runtime
```

Investigate:

| Signal                   | Potential interpretation          |
| ------------------------ | --------------------------------- |
| Allocation rate          | Object creation pressure          |
| GC heap size             | Managed memory consumption        |
| GC collections           | Collection activity               |
| Time in GC               | Collection-related execution cost |
| Thread-pool queue length | Pending managed work              |
| Thread-pool thread count | Worker population                 |
| Exception rate           | Error or control-flow overhead    |
| CPU usage                | Process execution demand          |

Available instruments and displayed names vary by runtime and tool version.

### **8.8&#x20;**`dotnet-trace`

```bash
dotnet-trace collect \
  --process-id 1234 \
  --duration 00:00:30
```

For a supported CPU sampling profile:

```bash
dotnet-trace collect \
  --process-id 1234 \
  --profile cpu-sampling \
  --duration 00:00:30
```

Use the installed tool's help output to verify supported profiles and options.

Collected traces can be investigated with compatible diagnostic tools, including PerfView or supported trace conversion and visualization workflows.

### **8.9 Memory diagnostics**

```bash
dotnet-gcdump collect \
  --process-id 1234

dotnet-dump collect \
  --process-id 1234
```

Representative dump investigation:

```plaintext
dumpheap -stat
gcroot <object-address>
clrstack
threads
```

Memory dumps can contain sensitive application data and may impose significant CPU, memory, storage and pause overhead.

Production collection requires appropriate authorization and an explicit diagnostic budget.

### **8.10 BenchmarkDotNet**

A standalone microbenchmark can isolate a suspected CPU or allocation cost.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

BenchmarkRunner.Run<PaymentAggregation>();

[MemoryDiagnoser]
public class PaymentAggregation
{
    private readonly int[] amounts =
        Enumerable.Range(0, 10000)
            .Select(i => i % 251 + 1)
            .ToArray();

    [Benchmark(Baseline = true)]
    public long Loop()
    {
        long total = 0;

        foreach (var amount in amounts)
            total += amount;

        return total;
    }

    [Benchmark]
    public long Linq()
    {
        return amounts.Sum(x => (long)x);
    }
}
```

BenchmarkDotNet helps manage warm-up, repeated execution and measurement.

It does not establish distributed request performance or database correctness.

The example was not compiled or benchmarked in the current environment.

## **9. Linux profiling, eBPF and container resource correlation**

### **9.1 Linux performance observability architecture**

Application processUser-space instrumentationLinux kernelScheduler eventsSystem callsPage faultsNetwork eventsBlock I/O eventsHardware performancecountersperf or eBPF toolingCorrelation engine

### **9.2 Linux perf**

Representative performance counters include:

- CPU cycles.
- Retired instructions.
- Cache misses.
- Branch misses.
- Context switches.
- CPU migrations.
- Page faults.

Example on an authorized development machine:

```bash
perf stat \
  -e cycles,instructions,cache-misses,context-switches \
  -- python trace_lab.py
```

Instructions per cycle:

\\[ IPC=\frac{Instructions}{Cycles} \\]

IPC is a workload-dependent hardware efficiency indicator. It is not a universal measure of application quality.

### **9.3 Stack sampling with perf**

```bash
perf record \
  -F 99 \
  -g \
  -p 1234 \
  -- sleep 15

perf report
```

The sampling frequency, stack-unwinding configuration and symbol availability affect the resulting profile.

Access may be restricted by kernel security settings, container capabilities and infrastructure policy.

### **9.4 eBPF architecture**

Kernel or user-space eventeBPF attachment pointVerified BPF programBPF mapsRing bufferUser-space collectorAggregated diagnosticoutput

eBPF enables supported programs to observe or participate in kernel execution through controlled attachment mechanisms.

| Attachment mechanism | Typical purpose                                |
| -------------------- | ---------------------------------------------- |
| Tracepoint           | Observe defined kernel events                  |
| Kprobe               | Observe selected kernel function execution     |
| Uprobe               | Observe selected user-space function execution |
| Perf event           | Observe performance sampling events            |
| BTF-enabled tracing  | Typed kernel instrumentation where supported   |

### **9.5 Representative bpftrace example**

```bash
sudo bpftrace -e '
tracepoint:sched:sched_switch
{
    @[comm] = count();
}
interval:s:10
{
    exit();
}'
```

This counts scheduler switch events grouped by the executing context's command name.

It is not a direct measurement of CPU consumption or request latency.

The command is provided for an authorized, isolated diagnostic environment and was not executed here.

### **9.6 Scheduler waiting**

A thread can be runnable without currently executing.

A simplified scheduling-delay model is:

\\[ T\_{runqueue}=T\_{scheduled}-T\_{runnable} \\]

Kernel scheduling events can help distinguish:

- Application blocking.
- Runnable queue waiting.
- CPU quota throttling.
- Preemption.
- CPU migration.

### **9.7 Cgroup correlation**

Lesson 72 introduced CPU and memory accounting boundaries.

The new laboratory reuses the inherited cgroup snapshot implementation.

Trace intervalProcess CPU observationsCgroup CPU countersMemory eventsPage faultsPSI observationsPerformance hypothesis

For a measured interval:

\\[ AverageCores= \frac{\Delta CPUTime}{\Delta WallTime} \\]

Cgroup counters may include other processes.

A cgroup CPU delta cannot automatically be attributed to a specific span.

### **9.8 Profiling inside Kubernetes**

Diagnostic access depends on process namespace visibility, permissions, runtime diagnostic sockets and security policy.

A profiler running in a sidecar does not automatically have access to every application process.

Possible deployment patterns include:

| Pattern                         | Consideration                          |
| ------------------------------- | -------------------------------------- |
| Application-integrated profiler | Application overhead and lifecycle     |
| Diagnostic sidecar              | Shared process visibility and access   |
| Node-level profiling agent      | Broader visibility and security impact |
| Temporary debug container       | Controlled incident-specific access    |
| Runtime diagnostic socket       | Socket sharing and authorization       |

Avoid granting broad privileged access simply to make profiling easier.

## **10. Source-code investigation and cross-platform internals**

### **10.1 OpenTelemetry source repositories**

| Project                                                                                                             | Representative investigation                   |
| ------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| [OpenTelemetry specification](https://github.com/open-telemetry/opentelemetry-specification?utm_source=chatgpt.com) | Trace, metrics, sampling and context contracts |
| [OpenTelemetry .NET](https://github.com/open-telemetry/opentelemetry-dotnet?utm_source=chatgpt.com)                 | SDK, providers, processors and exporters       |
| [OpenTelemetry Collector](https://github.com/open-telemetry/opentelemetry-collector?utm_source=chatgpt.com)         | Component lifecycle and pipelines              |
| [Collector Contrib](https://github.com/open-telemetry/opentelemetry-collector-contrib?utm_source=chatgpt.com)       | Tail sampling and additional integrations      |
| [OpenTelemetry Python](https://github.com/open-telemetry/opentelemetry-python?utm_source=chatgpt.com)               | Python API, SDK and context                    |

Representative source exploration:

```bash
git clone https://github.com/open-telemetry/opentelemetry-dotnet.git

cd opentelemetry-dotnet

git rev-parse HEAD

rg 'BatchActivityExportProcessor'
rg 'ParentBasedSampler'
rg 'TracerProviderSdk'
```

### **10.2 .NET runtime source**

Repository: [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com).

| Representative source area            | Investigation                         |
| ------------------------------------- | ------------------------------------- |
| `System.Diagnostics.DiagnosticSource` | Activity and diagnostic listeners     |
| `System.Diagnostics.Tracing`          | EventSource                           |
| CoreCLR EventPipe implementation      | Runtime event collection              |
| CoreCLR GC implementation             | GC event generation                   |
| Thread-pool implementation            | Worker scheduling and instrumentation |
| `System.Net.Http`                     | HTTP diagnostics and propagation      |

```bash
rg 'class ActivitySource' src

rg 'class ActivityListener' src

rg 'EventPipe' src/native src/coreclr

rg 'DiagnosticListener' src/libraries
```

### **10.3 ASP.NET Core source**

Repository: [dotnet/aspnetcore](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com).

Investigate hosting diagnostics, request activity creation, Kestrel event emission, middleware execution and metrics instrumentation.

Representative exploration:

```bash
rg 'HostingApplicationDiagnostics' src

rg 'ActivitySource' src/Hosting

rg 'KestrelMetrics' src
```

### **10.4 Linux source**

Repository: [torvalds/linux](https://github.com/torvalds/linux?utm_source=chatgpt.com).

| Source area      | Investigation                            |
| ---------------- | ---------------------------------------- |
| `kernel/events/` | Performance event infrastructure         |
| `kernel/trace/`  | Tracing mechanisms                       |
| `kernel/bpf/`    | BPF infrastructure                       |
| `kernel/sched/`  | Scheduling events                        |
| `tools/perf/`    | perf userspace tooling                   |
| `mm/`            | Page faults, reclaim and memory behavior |

### **10.5 Python profiling internals**

Repository: [python/cpython](https://github.com/python/cpython?utm_source=chatgpt.com).

Representative investigation areas:

```plaintext
Modules/_lsprof.c
Lib/cProfile.py
Lib/pstats.py
Lib/tracemalloc.py
Python/tracemalloc.c
```

`cProfile` observes supported Python call and return events and aggregates timing information.

`tracemalloc` tracks supported Python memory allocations and their associated traceback information.

Neither tool is a substitute for a native sampling profiler or complete operating-system memory accounting.

### **10.6 Evidence boundary**

The upstream repositories were not downloaded or inspected at a pinned commit during this lesson.

These paths and symbols are representative source-investigation targets.

The actual BankPerf source package, inherited tests, local HTTP communication, Python profiling and resource snapshots were executed and inspected.

## **11. BankPerf v0.15 — Actual distributed tracing implementation**

### **11.1 Inherited package verification**

The actual BankPerf v0.14 archive from Lesson 72 was available and extracted.

Before implementation, the complete inherited regression suite was executed. All 134 inherited files were subsequently verified byte-for-byte against the original archive.

## **BankPerf v0.15**

Distributed tracing, critical-path analysis and profiling

Download complete BankPerf v0.15 source code

Inherited regression

# **148/148**

23.957 seconds

Final regression

# **164/164**

20.691 seconds

Inherited files preserved

# **134/134**

Byte-for-byte verified

Archive files

# **144**

ZIP integrity verified

### **11.2 Actual implementation architecture**

BankPerf v0.14BankPerf v0.15134 unchanged inheritedfilesPython trace laboratorySynthetic payment rootHTTP client spansActual loopback HTTP serverServer dependency spansStructured span recordsTrace validatorInterval union analyzerDependency critical-pathmodelcProfiletracemallocInherited cgroup snapshotsManaged TraceLab sourceInherited MicroLabOTLP CollectorUnverified executionUnverified export

### **11.3 New files**

| File                         | Purpose                                                    |
| ---------------------------- | ---------------------------------------------------------- |
| `trace_lab.py`               | Trace generation, HTTP propagation, analysis and profiling |
| `test_trace_lab.py`          | Sixteen new regression tests                               |
| `trace-benchmarks.json`      | Actual trace and profiling measurements                    |
| `baseline-v15.txt`           | Complete inherited regression                              |
| `initial-regression-v15.txt` | Preserved initial failed regression                        |
| `regression-v15.txt`         | Complete corrected regression                              |
| `README-v15.md`              | Reproduction instructions and limitations                  |
| `TraceLab/TraceLab.csproj`   | Managed OpenTelemetry project                              |
| `TraceLab/Program.cs`        | Managed client instrumentation                             |
| `deploy/otel-collector.yaml` | Representative Collector configuration                     |

### **11.4 Actual capability detection**

| Capability                         | Observed result        |
| ---------------------------------- | ---------------------- |
| Python standard-library HTTP       | Available and executed |
| Python `cProfile`                  | Available and executed |
| Python `pstats`                    | Available and executed |
| Python `tracemalloc`               | Available and executed |
| Python OpenTelemetry namespace     | Discoverable           |
| Complete Python OpenTelemetry SDK  | Not verified           |
| Linux procfs and cgroups           | Available              |
| .NET executable                    | Not found              |
| dotnet-trace                       | Not found              |
| dotnet-counters                    | Not found              |
| dotnet-dump                        | Not found              |
| dotnet-gcdump                      | Not found              |
| perf                               | Not found              |
| bpftrace                           | Not found              |
| bpftool                            | Not found              |
| OpenTelemetry Collector executable | Not found              |
| Docker                             | Not found              |
| kubectl                            | Not found              |
| Redis server                       | Not found              |
| RabbitMQ server                    | Not found              |
| Kafka server launcher              | Not found              |

The new Python tracing laboratory uses its own educational span implementation, not the OpenTelemetry SDK.

No Kubernetes cluster was contacted. No managed project was compiled. No native CPU sampling profile was collected.

### **11.5 Actual trace identity generation**

```python
def ident(n):
    while True:
        s = secrets.token_hex(n)

        if int(s, 16):
            return s
```

For trace identifiers:

```python
trace_id = ident(16)
```

For span identifiers:

```python
span_id = ident(8)
```

The implementation rejects all-zero generated identities.

### **11.6 Actual W3C version-00 parser**

```python
def parse(s):
    if (
        not isinstance(s, str)
        or not re.fullmatch(
            r'00-[0-9a-f]{32}-'
            r'[0-9a-f]{16}-[0-9a-f]{2}',
            s
        )
    ):
        raise ValueError('traceparent')

    _, t, p, f = s.split('-')

    if not int(t, 16) or not int(p, 16):
        raise ValueError('zero id')

    return t, p, f
```

The parser validates:

| Property                             | Supported       |
| ------------------------------------ | --------------- |
| Version 00                           | Yes             |
| Trace identifier length              | Yes             |
| Parent identifier length             | Yes             |
| Lowercase hexadecimal representation | Yes             |
| All-zero identifier rejection        | Yes             |
| Trace flags extraction               | Yes             |
| Future-version compatibility         | No              |
| Tracestate processing                | No              |
| Baggage processing                   | No              |
| Complete W3C interoperability        | Not established |

### **11.7 Actual span recording**

```python
def record(
    t, i, p, name, start,
    status, op, attempt=1
):
    with lock:
        spans.append(dict(
            trace=t,
            id=i,
            parent=p,
            name=name,
            start=start,
            end=time.monotonic_ns(),
            status=status,
            operation=op,
            attempt=attempt
        ))
```

Each span records its identity, parent, operation, monotonic interval, status and attempt number.

The current successful workload records attempt number one. Actual retry injection and retry recovery are not implemented.

### **11.8 Actual HTTP context propagation**

The client creates an HTTP span and sends its context through an actual HTTP header:

```python
c.request(
    'GET',
    f'/{d}/{op}',
    headers={
        'traceparent': f'00-{t}-{i}-01'
    }
)
```

The server extracts that header:

```python
t, p, f = parse(
    self.headers.get('traceparent')
)
```

The server then generates a new span ID and records the incoming client span as its parent.

This establishes actual header propagation over loopback TCP.

It is not merely a simulated HTTP call.

### **11.9 Actual dependency workload**

The server implements three synthetic dependencies:

| Dependency   | Configured delay | Returned value |
| ------------ | ---------------- | -------------- |
| Dependency 0 | 5 ms             | \\(3i\\)       |
| Dependency 1 | 10 ms            | \\(3i+1\\)     |
| Dependency 2 | 15 ms            | \\(3i+2\\)     |

For logical operation \\(i\\):

\\[ ExpectedChecksum(i)=9i+3 \\]

For operation 10:

\\[ 30+31+32=93 \\]

Every individual dependency response is validated before the aggregate checksum is accepted.

This synthetic checksum is a correctness fixture, not a real payment or double-entry ledger.

### **11.10 Sequential versus parallel execution**

Sequential implementation:

```python
values = [
    call(d)
    for d in range(3)
]
```

Parallel implementation:

```python
with ThreadPoolExecutor(
    max_workers=3
) as pool:
    values = list(
        pool.map(call, range(3))
    )
```

Both execute the same three dependency operations.

The experiment processes logical requests sequentially, with concurrency introduced only inside each parallel request.

This isolates dependency fan-out behavior more clearly than changing both request-level concurrency and dependency concurrency simultaneously.

### **11.11 Actual span structure**

Each successful operation generates seven spans:

Payment rootClient dependency 0Client dependency 1Client dependency 2Server dependency 0Server dependency 1Server dependency 2

The server span currently ends after synthetic computation and response serialization, before the HTTP response is transmitted.

Therefore, its recorded duration is narrower than the full server request lifetime.

### **11.12 Actual trace validator**

The implementation builds a span index:

```python
by = {}
children = {}

for s in spans:
    parse(
        '00-' + s['trace']
        + '-' + s['id'] + '-01'
    )

    if (
        s['id'] in by
        or type(s['start']) is not int
        or type(s['end']) is not int
        or not 0 <= s['start'] <= s['end']
    ):
        raise ValueError('identity/interval')

    by[s['id']] = s
    children[s['id']] = []
```

For each child, it validates parent existence, matching trace identity and interval containment.

It also walks parent relationships to detect cycles and requires exactly one root.

The strict interval-containment rule is appropriate for this laboratory's synchronous, same-clock HTTP execution.

It is not a general rule for asynchronous distributed tracing.

### **11.13 Actual exclusive-duration calculation**

```python
return {
    s['id']: {
        'inclusive_ns':
            s['end'] - s['start'],

        'exclusive_ns':
            s['end'] - s['start']
            - union([
                (c['start'], c['end'])
                for c in children[s['id']]
            ])
    }
    for s in spans
}
```

This implementation avoids double-subtracting overlapping child intervals.

The current cycle detection repeatedly walks ancestor chains, so its worst-case complexity can become quadratic for deeply nested traces.

A production implementation should use bounded input sizes and a more efficient graph-validation algorithm.

### **11.14 Actual dependency DAG analyzer**

```python
def critical(nodes):
    memo = {}
    visiting = set()

    def visit(k):
        if k in visiting or k not in nodes:
            raise ValueError('invalid DAG')

        if k in memo:
            return memo[k]

        w, deps = nodes[k]

        if not math.isfinite(w) or w < 0:
            raise ValueError('weight')

        visiting.add(k)

        memo[k] = w + max(
            (visit(d) for d in deps),
            default=0
        )

        visiting.remove(k)

        return memo[k]

    return max(
        (visit(k) for k in nodes),
        default=0
    )
```

The algorithm uses memoized depth-first traversal.

For a valid bounded DAG:

\\[ Time=O(V+E) \\]

\\[ Space=O(V) \\]

The recursive implementation can encounter Python recursion limits for very deep graphs.

The HTTP experiment uses known execution semantics:

| Mode       | Dependency-duration model           |
| ---------- | ----------------------------------- |
| Sequential | Sum of direct client span durations |
| Parallel   | Maximum direct client span duration |

The parallel model does not reconstruct every actual scheduling delay or asynchronous dependency edge. It is an explicitly simplified dependency-cost model.

## **12. Actual distributed tracing and profiling experiments**

### **12.1 Experimental design**

Actual HTTP experiment runs

# **6**

Three repetitions per mode

Validated logical operations

# **72**

Actual HTTP dependency calls

# **216**

Recorded spans

# **504**

Each experiment executes 12 logical operations and 36 actual HTTP dependency calls.

All six experiments use the same deterministic result contract.

### **12.2 Actual latency distributions**

| Metric               | Sequential | Parallel  |
| -------------------- | ---------- | --------- |
| Validated operations | 36         | 36        |
| Median root duration | 37.072 ms  | 21.443 ms |
| Nearest-rank p50     | 36.863 ms  | 21.421 ms |
| Nearest-rank p95     | 39.964 ms  | 26.725 ms |
| Nearest-rank p99     | 41.511 ms  | 32.249 ms |
| Maximum              | 41.511 ms  | 32.249 ms |
| Aggregate checksum   | 1,890      | 1,890     |

Sequential

Parallel

0 ms15 ms30 ms45 msp50p95p99

With only 36 observations per mode, the nearest-rank p99 equals the maximum.

These results do not establish a statistically stable production p99.

### **12.3 Actual median speedup**

Median latency reduction

# **42.2%**

Median latency speedup

# **1.73×**

Sequential

**37.072 ms**

Parallel

**21.443 ms**

Actual local HTTP experiment medians. These are not managed-runtime or production microservice benchmarks.

\\[ Speedup=\frac{37.072}{21.443}\approx1.729 \\]

The configured dependency delays alone suggest an idealized speedup of:

\\[ \frac{5+10+15}{\max(5,10,15)}=2 \\]

The observed speedup is lower because the measured execution also includes HTTP communication, thread scheduling, thread-pool construction, connection establishment and instrumentation.

The individual contribution of each overhead was not isolated.

### **12.4 Actual exclusive-duration analysis**

| Metric                      | Sequential median | Parallel median |
| --------------------------- | ----------------- | --------------- |
| Root duration               | 37.072 ms         | 21.443 ms       |
| Root exclusive duration     | 0.055 ms          | 1.820 ms        |
| Modeled dependency duration | 37.020 ms         | 17.837 ms       |

Root duration

Modeled dependency duration

Root exclusive duration

0 ms10 ms20 ms30 ms40 msSequentialParallel

These are independently calculated medians, not additive components of one representative trace.

The parallel mode creates a thread pool for each logical request. This can contribute to uncovered root time, but the experiment does not isolate its precise cost.

### **12.5 Correctness validation**

For operations 0 through 11:

\\[ Checksum= \sum\_{i=0}^{11}(9i+3) \\]

\\[ =9(66)+36=630 \\]

Three repetitions produce:

\\[ 630(3)=1890 \\]

Both modes returned exactly 1,890 as their aggregate checksum.

Total across both modes:

\\[ 1890+1890=3780 \\]

The result confirms that the performance comparison preserved the synthetic dependency-result contract.

### **12.6 Actual Python profiling implementation**

The profiling workload calculates a deterministic integer sum.

```python
def work():
    return sum([
        i % 251 + 1
        for i in range(n)
    ])
```

The laboratory executes the same computation:

1. Without explicit profiling.
2. Under `cProfile`.
3. Under `tracemalloc`.

All three results must match the independently calculated expected checksum.

### **12.7 Actual cProfile collection**

```python
prof = cProfile.Profile()

a = time.perf_counter_ns()

v2 = prof.runcall(work)

instrumented = time.perf_counter_ns() - a

stats = pstats.Stats(prof)
```

The structured report records function identity, call count, self time and cumulative time.

The default cProfile timing in this laboratory is elapsed-time profiling of function calls. It is not native on-CPU stack sampling.

### **12.8 Actual profiling measurements**

Three repetitions were executed at each of two workload sizes.

| Metric                        | 20,000 elements | 80,000 elements |
| ----------------------------- | --------------- | --------------- |
| Expected checksum             | 2,513,160       | 10,073,721      |
| Median baseline duration      | 0.618 ms        | 5.108 ms        |
| Median cProfile duration      | 1.654 ms        | 4.114 ms        |
| Median traced allocation peak | 173,064 bytes   | 712,008 bytes   |

Uninstrumented elapsed time

cProfile elapsed time

0 ms2 ms4 ms6 ms20,000 elements80,000 elements

### **12.9 Profiling overhead interpretation**

For 20,000 elements, the ratio of measured medians gives:

\\[ Overhead\approx \frac{1.654231-0.618274}{0.618274} (100\\%)\approx167.6\\% \\]

For 80,000 elements, the instrumented median was lower than the baseline median.

That is an apparent negative overhead of approximately 19.5%.

It should not be interpreted as evidence that enabling cProfile makes the computation faster.

The experiment uses only three repetitions, fixed measurement ordering, very short workloads and no statistical confidence intervals. Scheduling variability and runtime state can dominate such comparisons.

### **12.10 Actual function-level profile**

The first recorded 80,000-element profiling run contained the following function statistics.

| Function         | Calls | Self time | Cumulative time |
| ---------------- | ----- | --------- | --------------- |
| `work`           | 1     | 3.840 ms  | 4.036 ms        |
| `builtins.sum`   | 1     | 0.197 ms  | 0.197 ms        |
| Profiler disable | 1     | 0.024 ms  | 0.024 ms        |

**Actual recorded function self-time distribution**

work

94.5%

builtins.sum

4.8%

Profiler disable

0.6%

One actual cProfile run. This is function-level elapsed self time, not a sampled CPU flame graph.

Most recorded self time belongs to the `work` function.

Python's optimized comprehension implementation and profiler event boundaries influence how that time is attributed.

### **12.11 Actual allocation tracing**

```python
tracemalloc.start()

try:
    v3 = work()

    current, peak = (
        tracemalloc.get_traced_memory()
    )

    allocations = [
        str(x)
        for x in tracemalloc
            .take_snapshot()
            .statistics('lineno')[:10]
    ]

finally:
    tracemalloc.stop()
```

0 KiB200 KiB400 KiB600 KiB800 KiB20,000 elements80,000 elements

The workload size increased fourfold.

The traced allocation peak increased by approximately:

\\[ \frac{712008}{173064}=4.11 \\]

This is consistent with increased list storage, although the experiment does not independently attribute every allocated byte.

### **12.12 Peak allocation versus retained allocation**

In the first 20,000-element trial:

| Measurement                                 | Actual value  |
| ------------------------------------------- | ------------- |
| Peak traced allocation                      | 173,064 bytes |
| Current traced allocation after computation | 28 bytes      |

The list is temporary and is no longer retained after the function returns.

The subsequent allocation snapshot therefore cannot reconstruct the complete temporary list allocation history.

It shows allocations still tracked at the snapshot boundary, not all allocation events that occurred earlier.

### **12.13 Actual resource-correlation observations**

The inherited resource snapshot implementation recorded the following before and after the complete tracing and profiling suite.

| Resource           | Before     | After      | Difference |
| ------------------ | ---------- | ---------- | ---------- |
| Process CPU time   | 1.707 s    | 2.449 s    | 0.741 s    |
| Minor page faults  | 25,912     | 26,806     | 894        |
| Major page faults  | 0          | 0          | 0          |
| Peak RSS           | 96,908 KiB | 98,184 KiB | 1,276 KiB  |
| Monotonic interval | —          | —          | 5.216 s    |

Approximate process CPU utilization across this interval:

\\[ \frac{0.7411655}{5.2160743}(100\\%) \approx14.21\\% \\]

This interval includes HTTP server lifecycle overhead, thread creation, tracing, profiling and other laboratory activity.

The peak RSS difference is a change in the process's high-water mark, not an allocation total or current-memory delta.

### **12.14 Actual measurement boundaries**

| Evidence                           | Status          |
| ---------------------------------- | --------------- |
| Local TCP/HTTP communication       | Executed        |
| Trace header propagation           | Executed        |
| Parent-child span recording        | Executed        |
| Trace structural validation        | Executed        |
| Sequential dependency execution    | Executed        |
| Parallel dependency execution      | Executed        |
| Interval union                     | Executed        |
| Dependency-duration model          | Executed        |
| Python elapsed-time profiling      | Executed        |
| Python allocation tracing          | Executed        |
| Process and cgroup snapshots       | Captured        |
| Per-span CPU attribution           | Not implemented |
| Cross-machine clock correction     | Not implemented |
| Actual retry injection             | Not implemented |
| Native CPU sampling                | Unavailable     |
| Managed EventPipe profiling        | Unavailable     |
| OTLP export validation             | Not executed    |
| Real financial transaction tracing | Not implemented |

Download the complete structured trace and profiling report.

## **13. Managed OpenTelemetry implementation and practical laboratories**

### **13.1 Actual managed project**

BankPerf v0.15 includes a new standalone managed client that calls the inherited MicroLab service.

The inherited MicroLab source remains unchanged.

TraceLab clientActivitySourceMeterHttpClient instrumentationInherited MicroLabSynthetic dependenciesOpenTelemetry SDKOTLP exporterCollector

This approach preserves inherited compatibility while providing a reproducible managed instrumentation example.

It does not add complete server-side OpenTelemetry instrumentation to MicroLab.

### **13.2 Actual project configuration**

```xml
<Project Sdk="Microsoft.NET.Sdk">

  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
  </PropertyGroup>

  <ItemGroup>
    <PackageReference
      Include="OpenTelemetry"
      Version="1.12.0"/>

    <PackageReference
      Include="OpenTelemetry.Exporter.OpenTelemetryProtocol"
      Version="1.12.0"/>

    <PackageReference
      Include="OpenTelemetry.Instrumentation.Http"
      Version="1.12.0"/>
  </ItemGroup>

</Project>
```

These are educational package pins. Package restoration, compatibility and current security status have not been verified.

### **13.3 Actual managed instrumentation**

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;
using OpenTelemetry;
using OpenTelemetry.Trace;
using OpenTelemetry.Metrics;

using var source =
    new ActivitySource("BankPerf.TraceLab");

using var meter =
    new Meter("BankPerf.TraceLab");

using var traces =
    Sdk.CreateTracerProviderBuilder()
        .AddSource(source.Name)
        .AddHttpClientInstrumentation()
        .AddOtlpExporter()
        .Build();

using var metrics =
    Sdk.CreateMeterProviderBuilder()
        .AddMeter(meter.Name)
        .AddOtlpExporter()
        .Build();

var latency =
    meter.CreateHistogram<double>(
        "bankperf.payment.duration",
        "ms");
```

The tracer provider observes the application source and outgoing HTTP instrumentation.

The meter provider observes the application histogram.

Both providers are disposed at application shutdown.

### **13.4 Actual managed workload**

```csharp
using var client = new HttpClient
{
    BaseAddress =
        new Uri("http://127.0.0.1:5087"),

    Timeout = TimeSpan.FromSeconds(2)
};

for (int i = 0; i < 12; i++)
{
    using var activity =
        source.StartActivity("payment.synthetic");

    var start = Stopwatch.GetTimestamp();

    try
    {
        using var response =
            await client.GetAsync(
                $"/aggregate/{i}?parallel=true");

        response.EnsureSuccessStatusCode();

        using var doc =
            System.Text.Json.JsonDocument.Parse(
                await response.Content
                    .ReadAsStringAsync());

        if (
            doc.RootElement
                .GetProperty("id")
                .GetInt32() != i
            ||
            doc.RootElement
                .GetProperty("checksum")
                .GetInt32() != 9 * i + 3
        )
        {
            throw new InvalidDataException();
        }

        activity?.SetStatus(
            ActivityStatusCode.Ok);
    }
    catch
    {
        activity?.SetStatus(
            ActivityStatusCode.Error);

        throw;
    }
    finally
    {
        latency.Record(
            Stopwatch.GetElapsedTime(start)
                .TotalMilliseconds);
    }
}
```

The managed client validates both the operation identity and aggregate checksum.

The workload stops on its first unhandled failure.

It does not currently produce a structured managed benchmark report or verify successful telemetry delivery.

**Execution status:** source provided; compilation, NuGet restoration, managed HTTP execution and OTLP export remain unverified because .NET is unavailable.

### **13.5 Actual Collector configuration**

The package includes `deploy/otel-collector.yaml`.

```yaml
receivers:
  otlp:
    protocols:
      grpc:
        endpoint: 127.0.0.1:4317
      http:
        endpoint: 127.0.0.1:4318

processors:
  memory_limiter:
    check_interval: 1s
    limit_mib: 128

  batch: {}

exporters:
  debug:
    verbosity: basic

service:
  pipelines:
    traces:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]

    metrics:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
```

The configuration is intentionally local and uses a debug exporter.

It does not configure durable trace storage, authentication, TLS, tail sampling or a production exporter queue.

No Collector executable was available to validate this configuration.

Download Collector configuration.

### **13.6 Production-oriented observability architecture**

Banking applicationsOpenTelemetry agentsCollector gatewayTrace-aware routingTail-sampling collectorsTempo or JaegerPrometheus-compatiblemetrics backendCentralized log backendContinuous profiling agentsProfile backendGrafana

Representative backend choices:

| Signal        | Candidate technologies |
| ------------- | ---------------------- |
| Traces        | Jaeger, Grafana Tempo  |
| Metrics       | Prometheus, Mimir      |
| Logs          | Loki, Elasticsearch    |
| Profiles      | Pyroscope, Parca       |
| Visualization | Grafana                |

The actual package does not deploy these systems.

### **13.7 Prometheus request-rate queries**

Representative PromQL, assuming matching metric names and labels:

```promql
sum by (service) (
  rate(http_requests_total[5m])
)
```

Error ratio:

```promql
sum by (service) (
  rate(
    http_requests_total{
      status=~"5.."
    }[5m]
  )
)
/
sum by (service) (
  rate(http_requests_total[5m])
)
```

Classic histogram p99:

```promql
histogram_quantile(
  0.99,
  sum by (le, service) (
    rate(
      http_request_duration_seconds_bucket[5m]
    )
  )
)
```

The metric names are illustrative. Verify the actual exporter translation, histogram type and label schema before using these queries.

Do not calculate a service-wide p99 by averaging individual pod p99 values.

### **13.8 Exemplars**

Exemplars can associate selected metric observations with contextual identifiers such as trace IDs.

Latency histogramHigh-latency observationExemplar trace referenceDistributed traceDependency investigationProfile and resourcecorrelation

This enables navigation from aggregate latency degradation to representative request traces without making every trace ID a metric label.

### **13.9 Lab A — Reproduce BankPerf v0.15**

```bash
unzip bankperf_v15.zip -d bankperf_v15

cd bankperf_v15

python -m unittest discover -v

python trace_lab.py > local-traces.json
```

The current Python laboratory requires no third-party tracing or profiling packages.

Linux is recommended because the inherited resource discovery implementation uses Linux procfs and cgroups.

### **13.10 Lab B — Execute sequential and parallel traces**

```python
from trace_lab import experiment

sequential = experiment(
    n=12,
    parallel=False
)

parallel = experiment(
    n=12,
    parallel=True
)

for result in (sequential, parallel):
    print("Parallel:", result["parallel"])

    print(
        "Span count:",
        len(result["spans"])
    )

    print(
        "Checksum:",
        sum(
            x["checksum"]
            for x in result["rows"]
        )
    )
```

Expected structural results per experiment:

| Property           | Value |
| ------------------ | ----- |
| Logical operations | 12    |
| Dependency calls   | 36    |
| Recorded spans     | 84    |
| Aggregate checksum | 630   |

Elapsed times will vary across environments.

### **13.11 Lab C — Analyze overlapping intervals**

```python
from trace_lab import union

intervals = [
    (0, 10),
    (5, 15),
    (20, 22)
]

print(union(intervals))
```

Expected result:

```plaintext
17
```

The first two intervals merge into a 15-unit interval. The third contributes two additional units.

### **13.12 Lab D — Calculate a dependency critical path**

```python
from trace_lab import critical

graph = {
    "authentication": (30, []),

    "account": (
        110,
        ["authentication"]
    ),

    "fraud": (
        150,
        ["authentication"]
    ),

    "commit": (
        75,
        ["account", "fraud"]
    )
}

print(critical(graph))
```

Expected result:

```plaintext
255
```

This result is covered by an executed regression test.

### **13.13 Lab E — Inspect a recorded trace**

```python
import json

from trace_lab import analyze

with open("trace-benchmarks.json") as f:
    report = json.load(f)

spans = report["traces"][0]["spans"]

trace_id = spans[0]["trace"]

group = [
    s for s in spans
    if s["trace"] == trace_id
]

metrics = analyze(group)

for s in sorted(
    group,
    key=lambda x: x["start"]
):
    m = metrics[s["id"]]

    print(
        s["name"],
        m["inclusive_ns"] / 1e6,
        m["exclusive_ns"] / 1e6
    )
```

The report contains actual recorded monotonic timestamps.

For visualization, subtract the selected trace's root start timestamp from each span's timestamps.

### **13.14 Lab F — Python function profiling**

```bash
python -m cProfile \
  -s cumulative \
  trace_lab.py
```

This command profiles the main Python execution path, including orchestration.

It does not automatically establish complete profiling coverage of every worker thread.

For offline analysis:

```bash
python -m cProfile \
  -o trace-lab.prof \
  trace_lab.py

python -m pstats trace-lab.prof
```

Inside pstats:

```plaintext
sort cumulative
stats 20
sort time
stats 20
```

### **13.15 Lab G — Allocation tracing**

```python
from trace_lab import profile

for n in (20000, 80000):
    result = profile(n)

    print(
        n,
        result["checksum"],
        result["peak_bytes"]
    )
```

The laboratory rejects workload sizes outside its configured bounds of 1–100,000 elements.

### **13.16 Lab H — Managed OpenTelemetry**

On a compatible development machine, start the inherited service:

```bash
dotnet run \
  --project MicroLab
```

In another terminal, start a compatible Collector:

```bash
otelcol \
  --config=deploy/otel-collector.yaml
```

Then run the managed tracing client:

```bash
export OTEL_SERVICE_NAME=bankperf-tracelab

export OTEL_EXPORTER_OTLP_ENDPOINT=http://127.0.0.1:4317

dotnet run \
  --project TraceLab
```

Verify the installed Collector distribution supports the configured components.

These commands are reproducible instructions, not evidence of successful managed execution in the current environment.

### **13.17 Lab I — Container observability comparison**

On an isolated compatible container environment, compare:

| Case | CPU limit | Tracing configuration |
| ---- | --------- | --------------------- |
| A    | 1 CPU     | Disabled              |
| B    | 1 CPU     | Probability sampling  |
| C    | 1 CPU     | Full recording        |
| D    | 500m      | Probability sampling  |
| E    | 500m      | Full recording        |

Keep the application workload, image, dependency behavior and result validation identical.

Measure request latency, goodput, process CPU, allocation rate, exporter queue pressure, dropped telemetry and CPU throttling.

This proposed experiment combines Lessons 72 and 73. It has not been executed.

### **13.18 Complete regression evidence**

The inherited baseline completed successfully:

```plaintext
----------------------------------------------------------------------
Ran 148 tests in 23.957s

OK
```

During implementation, the initial expanded regression exposed a bug: a broad source replacement accidentally passed an argument to `tracemalloc.take_snapshot()`.

That initial regression produced one error. The mistake was corrected, the measurement suite was rerun and the complete regression suite was executed again.

Final result:

```plaintext
----------------------------------------------------------------------
Ran 164 tests in 20.691s

OK
```

### **13.19 New regression coverage**

| Test                | Validated behavior                              |
| ------------------- | ----------------------------------------------- |
| `test_parse`        | Valid traceparent extraction                    |
| `test_invalid`      | Malformed and zero identifier rejection         |
| `test_union`        | Overlapping interval union                      |
| `test_interval`     | Invalid interval rejection                      |
| `test_exclusive`    | Exclusive span duration                         |
| `test_duplicate`    | Duplicate span identity rejection               |
| `test_missing`      | Missing parent detection                        |
| `test_cycle`        | Parent cycle detection                          |
| `test_boundary`     | Invalid child interval rejection                |
| `test_critical`     | Dependency critical-path calculation            |
| `test_dag_cycle`    | Dependency graph cycle detection                |
| `test_sampling`     | Probability sampling endpoints                  |
| `test_http`         | Actual HTTP propagation and checksum validation |
| `test_profile`      | Actual profiling checksum                       |
| `test_bounds`       | Workload configuration bounds                   |
| `test_capabilities` | Capability-report structure                     |

**Final regression passed**

**164/164**

148 inherited tests16 new tests

Supporting evidence: Inherited baseline · Initial failed regression · Final regression · Reproduction instructions.

## **14. Enterprise banking performance investigation scenarios**

### **14.1 Unified banking observability architecture**

Mobile banking clientAPI gatewayPayment serviceAuthentication serviceAccount serviceFraud serviceRedisAccount databaseAuthoritative ledgerTransactional outboxMessage brokerSettlement consumerReconciliation consumerObservability platformKubernetes and LinuxmetricsTraces and metricsDatabase diagnosticsDatabase diagnosticsBroker metricsTraces and profiles

### **14.2 Scenario A — EF Core N+1 query amplification**

A transaction-history endpoint becomes slow after a new deployment.

**Illustrative N+1 trace**

Illustrative pattern. Actual query count and execution times must be established from instrumentation.

Suppose a request executes 201 database commands, each averaging 2 ms of round-trip time.

\\[ T\_{roundtrip}=201(2)=402ms \\]

A single appropriate set-based query could remove most of those round trips.

However, query correctness, result cardinality, duplicated rows and database execution plans must be validated.

This connects directly to Lesson 67.

### **14.3 Scenario B — ADO.NET connection-pool exhaustion**

Illustrative request trace:

| Operation              | Duration |
| ---------------------- | -------- |
| Request validation     | 5 ms     |
| Connection acquisition | 380 ms   |
| SQL execution          | 12 ms    |
| Result consumption     | 4 ms     |
| Response serialization | 3 ms     |

The dominant cost is connection acquisition, not SQL execution.

A single database span covering acquisition and command execution would hide this distinction.

Instrument separate boundaries for:

Acquire connectionExecute commandConsume resultsCommit or rollbackRelease connection

Increasing pool size without checking database capacity may worsen the underlying incident.

This connects to Lesson 68.

### **14.4 Scenario C — Redis fallback amplification**

Account inquiryRedis GETCache hit?Return accountDatabase fallbackCache populationYesNo or failure

When Redis becomes unavailable, a service can experience increased database demand even if incoming traffic remains unchanged.

Useful trace attributes include cache outcome, fallback classification and operation category.

Useful aggregate metrics include cache hit ratio, fallback rate, database connection waiting and validated goodput.

This connects to Lesson 69.

### **14.5 Scenario D — Messaging lag and duplicate delivery**

A settlement consumer appears to process messages slowly.

Separate:

\\[ T\_{end-to-end}= T\_{queue}+T\_{processing}+T\_{durability} +T\_{acknowledgement} \\]

A consumer processing span that begins only after message delivery excludes broker waiting time.

Record appropriate message timestamps and link producer and consumer traces where possible.

Financial processing must remain idempotent under redelivery.

A duplicate trace or repeated consumer span does not independently prove duplicate financial settlement.

This connects to Lesson 70.

### **14.6 Scenario E — Retry storms**

Suppose 10,000 incoming requests/s call a downstream service.

If each logical request generates an average of 1.4 attempts:

\\[ \lambda\_{downstream}=10000(1.4)=14000/s \\]

The downstream service receives 40% more attempts than logical requests.

Downstream latency risesTimeoutsRetriesHigher downstream demand

Instrument retry attempts, backoff, remaining deadline and terminal outcome.

A trace should distinguish an original logical operation from its individual attempts.

This connects to Lesson 71.

### **14.7 Scenario F — CPU throttling versus application CPU cost**

| Metric                      | Case A    | Case B             |
| --------------------------- | --------- | ------------------ |
| API p99                     | 400 ms    | 400 ms             |
| SQL execution p99           | 15 ms     | 15 ms              |
| CPU throttling              | High      | Low                |
| Serialization profile share | Moderate  | High               |
| Potential investigation     | CPU quota | Serialization cost |

These are illustrative cases.

Identical request latency can have different causes and require different remediations.

Trace and profile evidence should be correlated with cgroup resource accounting before changing application code or infrastructure limits.

### **14.8 Scenario G — Garbage collection and memory retention**

A payment service experiences recurring latency spikes.

Possible evidence:

Latency spikeInspect GC eventsAllocation profileIdentify allocation hot spotsHeap retentionIdentify reference ownershipCgroup memory pressureInspect reclaim and resourcelimits

A high managed allocation rate, a long GC pause and kernel memory pressure are distinct conditions.

Their temporal correlation helps narrow the investigation but does not establish a complete causal explanation.

### **14.9 Scenario H — Unknown transaction outcome**

Trace collectorLedger databasePayment serviceTrace collectorLedger databasePayment serviceCommit paymentDurable commitResponse unavailableRecord timeout or errorResolve durable operation identityPreviously committed result

The trace records an error or timeout, while the ledger may contain a successful transaction.

This is a fundamental distinction:

| Observability outcome | Financial outcome                            |
| --------------------- | -------------------------------------------- |
| HTTP timeout          | May be committed or uncommitted              |
| Trace error           | May be committed or uncommitted              |
| Missing span          | Unknown telemetry completeness               |
| HTTP success          | Must still satisfy durable business contract |
| Ledger reconciliation | Authoritative financial evidence             |

Tracing must never be used as the sole source of truth for determining whether a payment occurred.

### **14.10 Scenario I — Deployment regression**

A new version increases CPU cost while request traffic remains stable.

Illustrative comparison:

| Metric             | Previous version | New version |
| ------------------ | ---------------- | ----------- |
| Validated goodput  | 2,000/s          | 2,000/s     |
| CPU consumption    | 4 cores          | 6 cores     |
| CPU demand/request | 2 ms             | 3 ms        |
| Allocation/request | 8 KiB            | 24 KiB      |
| p99 latency        | 80 ms            | 110 ms      |

CPU demand per request:

\\[ D\_{CPU}=\frac{CPUSeconds}{CompletedRequests} \\]

The example represents a 50% increase in CPU demand per request.

Profile comparison can identify newly expensive functions. Trace comparison can reveal new dependency calls. Allocation analysis can identify increased object creation.

A production regression gate should consider all three, together with correctness and error-rate constraints.

## **15. Production runbooks, engineering decisions and technical debt**

### **15.1 Runbook — Investigating high API latency**

| Step | Investigation                                                   |
| ---- | --------------------------------------------------------------- |
| 1    | Identify affected route, workload and deployment version        |
| 2    | Compare request rate, goodput, errors and latency distributions |
| 3    | Select representative slow and normal traces                    |
| 4    | Validate trace completeness and timestamp assumptions           |
| 5    | Identify dominant dependency and uncovered intervals            |
| 6    | Inspect database, cache and broker telemetry                    |
| 7    | Correlate CPU, GC, thread-pool and cgroup metrics               |
| 8    | Collect bounded profiles where authorized                       |
| 9    | Form and test a causal hypothesis                               |
| 10   | Validate financial correctness and performance improvement      |

### **15.2 Runbook — High CPU consumption**

High CPU consumptionNormalize by validatedgoodputCPU demand/requestincreased?Investigate increasedworkloadCollect CPU profileCompare deploymentversionsIdentify hot execution pathsCheck allocation and GCControlled optimizationexperimentNoYes

High CPU utilization can be healthy when the service is completing useful work efficiently.

CPU demand per validated operation is often more informative than utilization alone.

### **15.3 Runbook — Low CPU and high latency**

Potential investigation boundaries:

| Boundary           | Evidence                                          |
| ------------------ | ------------------------------------------------- |
| Database pool      | Connection acquisition latency                    |
| Database execution | Query plans, waits and blocking                   |
| Network            | RTT, retransmissions and connection establishment |
| Thread pool        | Pending work and blocked workers                  |
| Synchronization    | Lock and semaphore waiting                        |
| Messaging          | Queue age and processing lag                      |
| Resource control   | CPU throttling and scheduling pressure            |
| Storage            | I/O completion latency                            |

A CPU profile alone is insufficient for diagnosing most waiting-dominated workloads.

### **15.4 Runbook — Missing distributed traces**

Expected trace unavailableCheck instrumentationCheck context propagationCheck sampling decisionsCheck SDK export queueCheck OTLP connectivityCheck Collector processingCheck backend ingestionCheck retention and queryfilters

Telemetry loss should be measured explicitly.

A missing trace is not evidence that the associated application operation never happened.

### **15.5 Runbook — Telemetry infrastructure saturation**

| Signal                        | Candidate action                                 |
| ----------------------------- | ------------------------------------------------ |
| Export queue increasing       | Inspect downstream export throughput             |
| Dropped spans increasing      | Review bounded queue and sampling policy         |
| Collector memory pressure     | Review batching, tail sampling and buffering     |
| Export errors                 | Investigate network and backend availability     |
| Excessive metric cardinality  | Remove unbounded dimensions                      |
| Application CPU regression    | Measure instrumentation overhead                 |
| Sensitive attributes detected | Stop unsafe export and remediate instrumentation |

Financial service availability and correctness must not depend on the telemetry backend being healthy.

### **15.6 Engineering decision matrix**

| Requirement                         | Preferred technique       | Principal limitation            |
| ----------------------------------- | ------------------------- | ------------------------------- |
| Detect service degradation          | RED metrics               | Limited request-level detail    |
| Identify infrastructure pressure    | USE metrics and PSI       | Attribution boundaries          |
| Reconstruct request execution       | Distributed tracing       | Sampling and missing spans      |
| Identify CPU hot spots              | CPU sampling profiler     | Statistical uncertainty         |
| Identify waiting hot spots          | Off-CPU profiling         | Async correlation complexity    |
| Identify object creation            | Allocation profiling      | Instrumentation overhead        |
| Identify retained objects           | Heap analysis             | Collection cost and sensitivity |
| Identify managed runtime events     | EventPipe                 | Provider configuration          |
| Identify kernel scheduling behavior | perf or eBPF              | Permissions and kernel support  |
| Preserve rare failures              | Tail sampling             | Memory and routing cost         |
| Control telemetry volume            | Probability sampling      | Rare-event loss                 |
| Compare releases                    | Differential profiling    | Workload equivalence            |
| Establish payment correctness       | Ledger and reconciliation | Separate durable architecture   |

### **15.7 Architecture decision records**

Continuing from ADR-PERF-234:

| ADR          | Decision                                                         |
| ------------ | ---------------------------------------------------------------- |
| ADR-PERF-235 | Extend the actual BankPerf v0.14 package                         |
| ADR-PERF-236 | Preserve all 134 inherited files                                 |
| ADR-PERF-237 | Execute the inherited baseline before implementation             |
| ADR-PERF-238 | Use actual loopback HTTP dependency communication                |
| ADR-PERF-239 | Generate nonzero cryptographically random trace identifiers      |
| ADR-PERF-240 | Implement a bounded W3C version-00 parser                        |
| ADR-PERF-241 | Use a common local monotonic clock                               |
| ADR-PERF-242 | Record separate client and server spans                          |
| ADR-PERF-243 | Validate every dependency result                                 |
| ADR-PERF-244 | Preserve synthetic operation checksums                           |
| ADR-PERF-245 | Separate sequential and parallel execution modes                 |
| ADR-PERF-246 | Calculate exclusive duration using interval union                |
| ADR-PERF-247 | Require explicit dependency semantics for critical-path modeling |
| ADR-PERF-248 | Reject malformed synchronous trace structures                    |
| ADR-PERF-249 | Use standard-library Python profiling                            |
| ADR-PERF-250 | Distinguish elapsed profiling from native CPU sampling           |
| ADR-PERF-251 | Separate traced allocation peak from process RSS                 |
| ADR-PERF-252 | Reuse inherited resource snapshots                               |
| ADR-PERF-253 | Add a separate managed client without modifying MicroLab         |
| ADR-PERF-254 | Preserve failed regression evidence                              |
| ADR-PERF-255 | Provide local-only Collector configuration                       |
| ADR-PERF-256 | Do not fabricate managed or native profiling results             |

### **15.8 Risk register**

| Risk                                          | Severity | Mitigation                           |
| --------------------------------------------- | -------- | ------------------------------------ |
| Sensitive payment data in telemetry           | Critical | Source-side allowlists and redaction |
| Trace mistaken for financial audit evidence   | Critical | Independent durable ledger and audit |
| Retry attempts mistaken for distinct payments | Critical | Durable operation identity           |
| Telemetry failure blocks payment processing   | Critical | Bounded asynchronous export          |
| Sampling hides rare failures                  | High     | Outcome-aware retention              |
| Collector memory exhaustion                   | High     | Bounded queues and memory budgeting  |
| Trace clock skew                              | High     | Local durations and causal analysis  |
| Incorrect critical-path attribution           | High     | Explicit dependency graph            |
| Profiling-induced production latency          | High     | Controlled diagnostic budgets        |
| Heap dump exposes secrets                     | High     | Restricted collection and storage    |
| Metric cardinality explosion                  | High     | Bounded dimensions                   |
| Unverified managed instrumentation            | High     | Compatible integration environment   |
| Incomplete trace reconstruction               | Medium   | Explicit completeness classification |

### **15.9 Technical debt**

Continuing from PERF-TD448:

| ID         | Outstanding capability                                         |
| ---------- | -------------------------------------------------------------- |
| PERF-TD449 | Resolve inherited managed compilation and execution            |
| PERF-TD450 | Restore and compile TraceLab                                   |
| PERF-TD451 | Validate actual managed ActivitySource behavior                |
| PERF-TD452 | Instrument inherited MicroLab server operations                |
| PERF-TD453 | Validate complete managed trace propagation                    |
| PERF-TD454 | Validate managed metric export                                 |
| PERF-TD455 | Execute an actual OpenTelemetry Collector                      |
| PERF-TD456 | Validate OTLP export and ingestion                             |
| PERF-TD457 | Integrate a persistent trace backend                           |
| PERF-TD458 | Integrate a metrics backend                                    |
| PERF-TD459 | Implement actual tail sampling                                 |
| PERF-TD460 | Implement trace-aware Collector routing                        |
| PERF-TD461 | Implement bounded exporter backpressure                        |
| PERF-TD462 | Validate telemetry loss and retry behavior                     |
| PERF-TD463 | Implement tracestate support                                   |
| PERF-TD464 | Implement safe baggage propagation                             |
| PERF-TD465 | Support future trace-context versions                          |
| PERF-TD466 | Support asynchronous span links                                |
| PERF-TD467 | Preserve incomplete traces with diagnostic classification      |
| PERF-TD468 | Implement efficient iterative graph validation                 |
| PERF-TD469 | Implement cross-machine timestamp reconciliation               |
| PERF-TD470 | Reconstruct richer causal dependency graphs                    |
| PERF-TD471 | Implement actual HTTP retry injection                          |
| PERF-TD472 | Record retry backoff and attempt outcomes                      |
| PERF-TD473 | Preserve partial experiment results on failure                 |
| PERF-TD474 | Add stronger deadline and cancellation validation              |
| PERF-TD475 | Resolve inherited HTTP connection-reuse anomaly                |
| PERF-TD476 | Resolve inherited deadline overshoot                           |
| PERF-TD477 | Add request-level concurrent tracing workloads                 |
| PERF-TD478 | Measure instrumentation-disabled HTTP baseline                 |
| PERF-TD479 | Measure tracing overhead independently                         |
| PERF-TD480 | Add randomized benchmark ordering                              |
| PERF-TD481 | Add warm-up and statistical confidence intervals               |
| PERF-TD482 | Execute native CPU sampling                                    |
| PERF-TD483 | Execute managed EventPipe profiling                            |
| PERF-TD484 | Implement off-CPU profiling                                    |
| PERF-TD485 | Implement allocation-event attribution                         |
| PERF-TD486 | Implement actual retained-object analysis                      |
| PERF-TD487 | Correlate resource measurements per operation                  |
| PERF-TD488 | Complete inherited I/O and PSI interval accounting             |
| PERF-TD489 | Validate containerized profiling                               |
| PERF-TD490 | Validate Kubernetes observability deployment                   |
| PERF-TD491 | Validate Redis and distributed broker tracing                  |
| PERF-TD492 | Implement database-native telemetry correlation                |
| PERF-TD493 | Implement real financial-operation trace correlation           |
| PERF-TD494 | Add sensitive-attribute redaction tests                        |
| PERF-TD495 | Add statistical sampling-distribution tests                    |
| PERF-TD496 | Add comprehensive capability and failure-path tests            |
| PERF-TD497 | Pin and inspect upstream source revisions                      |
| PERF-TD498 | Establish statistically supported performance regression gates |

### **15.10 Explicit limitations and engineering choices**

| Area                             | Actual status                           |
| -------------------------------- | --------------------------------------- |
| Inherited package preservation   | Verified                                |
| Complete regression              | 164 tests passed                        |
| Actual HTTP dependency calls     | 216                                     |
| Actual recorded spans            | 504                                     |
| Python profiling trials          | 6                                       |
| Trace context                    | Version-00 subset                       |
| Span analyzer                    | Strict synchronous containment          |
| Critical-path analysis           | Simplified known dependency semantics   |
| Sampling implementation          | Educational deterministic model         |
| Sampling distribution validation | Not performed                           |
| Retry attempts                   | Recorded field only; no actual retries  |
| Cross-machine tracing            | Not executed                            |
| CPU profiling                    | Python function-level elapsed profiling |
| Native stack sampling            | Unavailable                             |
| Managed profiling                | Unavailable                             |
| Allocation tracing               | Actual Python traced memory             |
| Complete heap retention analysis | Not implemented                         |
| Resource correlation             | Whole-suite snapshots                   |
| OTLP export                      | Unverified                              |
| Collector configuration          | Unverified                              |
| Docker and Kubernetes deployment | Unverified                              |
| Actual banking ledger tracing    | Not implemented                         |

I selected the three dependency delays, workload sizes, repetition counts, thread-pool strategy, strict validation rules, profiling workload, .NET target, package pins and Collector memory limit for educational reproducibility.

These are not production requirements or validated production settings.

The initial implementation error was corrected and the failed regression evidence was preserved. The final archive passes all tests, but the tests do not cover every originally requested failure mode, statistical property or infrastructure integration.

The experimental scope is therefore partially complete: actual local HTTP tracing, trace analysis, Python profiling and inherited compatibility are verified; managed, native, remote distributed and production observability integrations remain outstanding.

## **16. References, engineering summary and next milestone**

### **16.1 Technical references**

| Subject              | Reference                                                                                                                                           |
| -------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| Trace propagation    | [W3C Trace Context](https://www.w3.org/TR/trace-context/?utm_source=chatgpt.com)                                                                    |
| Baggage              | [W3C Baggage](https://www.w3.org/TR/baggage/?utm_source=chatgpt.com)                                                                                |
| OpenTelemetry        | [OpenTelemetry documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                                |
| Specifications       | [OpenTelemetry specifications](https://opentelemetry.io/docs/specs/?utm_source=chatgpt.com)                                                         |
| Semantic conventions | [OpenTelemetry semantic conventions](https://opentelemetry.io/docs/specs/semconv/?utm_source=chatgpt.com)                                           |
| Collector            | [OpenTelemetry Collector](https://opentelemetry.io/docs/collector/?utm_source=chatgpt.com)                                                          |
| .NET instrumentation | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/?utm_source=chatgpt.com)                                                        |
| Distributed tracing  | [Microsoft distributed tracing documentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing?utm_source=chatgpt.com) |
| EventPipe            | [Microsoft EventPipe documentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/eventpipe?utm_source=chatgpt.com)                     |
| Managed diagnostics  | [Microsoft .NET diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                                     |
| Benchmarking         | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                              |
| Python profiling     | [Python profilers](https://docs.python.org/3/library/profile.html?utm_source=chatgpt.com)                                                           |
| Allocation tracing   | [Python tracemalloc](https://docs.python.org/3/library/tracemalloc.html?utm_source=chatgpt.com)                                                     |
| Async context        | [Python contextvars](https://docs.python.org/3/library/contextvars.html?utm_source=chatgpt.com)                                                     |
| Linux performance    | [Linux perf documentation](https://perf.wiki.kernel.org/?utm_source=chatgpt.com)                                                                    |
| BPF                  | [Linux BPF documentation](https://docs.kernel.org/bpf/?utm_source=chatgpt.com)                                                                      |
| Flame graphs         | [Brendan Gregg's Flame Graphs](https://www.brendangregg.com/flamegraphs.html?utm_source=chatgpt.com)                                                |
| Metrics              | [Prometheus documentation](https://prometheus.io/docs/?utm_source=chatgpt.com)                                                                      |
| Trace backend        | [Grafana Tempo](https://grafana.com/docs/tempo/?utm_source=chatgpt.com)                                                                             |
| Trace backend        | [Jaeger documentation](https://www.jaegertracing.io/docs/?utm_source=chatgpt.com)                                                                   |

These references are provided for further study and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                   | Engineering implication                      |
| ------------------------------------------- | -------------------------------------------- |
| Metrics describe populations                | Use distributions rather than averages alone |
| Traces describe execution relationships     | Preserve causal context                      |
| Profiles attribute execution cost           | Select the appropriate profiling mechanism   |
| Inclusive durations overlap                 | Do not sum nested spans indiscriminately     |
| Exclusive duration is uncovered time        | It is not automatically CPU time             |
| Critical paths require dependency knowledge | A span tree alone may be insufficient        |
| Parallel execution changes resource demand  | Validate downstream capacity                 |
| Sampling changes retained populations       | Avoid biased latency conclusions             |
| Clock domains matter                        | Do not subtract unrelated monotonic clocks   |
| Allocation differs from retention           | Use the correct memory diagnostic            |
| Cgroup accounting has shared boundaries     | Avoid false per-request attribution          |
| Telemetry consumes resources                | Measure and bound its overhead               |
| Traces can be incomplete                    | Preserve uncertainty                         |
| Financial truth resides in durable state    | Observability is not a ledger                |

### **16.3 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance

10 tests

**BankPerf v0.2**

Lesson 60 — Operating System Performance

19 tests

**BankPerf v0.3**

Lesson 61 — CPU & Memory Performance

25 tests

**BankPerf v0.4**

Lesson 62 — Network Performance

35 tests

**BankPerf v0.5**

Lesson 63 — .NET Runtime & CLR

46 tests

**BankPerf v0.6**

Lesson 64 — .NET Garbage Collection

60 tests

**BankPerf v0.7**

Lesson 65 — Async/Await & Thread Pool

73 tests

**BankPerf v0.8**

Lesson 66 — ASP.NET Core Performance

81 tests

**BankPerf v0.9**

Lesson 67 — EF Core Performance

90 tests

**BankPerf v0.10**

Lesson 68 — ADO.NET & Connection Pooling

100 tests

**BankPerf v0.11**

Lesson 69 — Redis Performance

113 tests

**BankPerf v0.12**

Lesson 70 — Messaging Performance

125 tests

**BankPerf v0.13**

Lesson 71 — API & Microservices Performance

135 tests

**BankPerf v0.14**

Lesson 72 — Container & Kubernetes Performance

148 tests

**BankPerf v0.15**

Lesson 73 — Distributed Tracing & Profiling

164 tests

**BankPerf v1.0 — Next**

End-to-End Performance Capstone

### **16.4 Regression suite growth**

045901351800.10.20.30.40.50.60.70.80.90.100.110.120.130.140.15

Regression test growth demonstrates expanding tested behavior. It does not independently establish production readiness or complete coverage.

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **70.19%**

73 of 104 lessons

Phase 05 coverage

# **93.75%**

15 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

15/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

31 lessons remaining. One lesson remains in Phase 05.

# **Next lesson — Lesson 74: End-to-End Performance Capstone**

Lesson 74 completes Phase 05 and integrates the fifteen preceding BankPerf implementations into BankPerf v1.0.

The objective is to move beyond isolated performance laboratories toward a unified, correctness-aware performance engineering platform.

### **Proposed BankPerf v1.0 architecture**

Workload generatorAdmission and rate controlBanking applicationRuntime and async executionDatabase accessCacheMessagingAuthoritative financial stateSettlement and reconciliationDistributed tracesRuntime profilesDatabase diagnosticsCache metricsBroker metricsLinux and containerresourcesResource telemetryUnified analysis engineCorrectness validatorPerformance regressionreportCapacity modelIncident investigation

### **Capstone integration scope**

| Layer                 | Lessons | Integration objective                  |
| --------------------- | ------- | -------------------------------------- |
| Workload engineering  | 59      | Controlled load and validated goodput  |
| Operating system      | 60      | Process and system resource accounting |
| CPU and memory        | 61      | Hardware-aware investigation           |
| Networking            | 62      | Connection and transfer performance    |
| CLR                   | 63      | Managed execution behavior             |
| Garbage collection    | 64      | Allocation and memory analysis         |
| Async and thread pool | 65      | Concurrency and waiting                |
| ASP.NET Core          | 66      | HTTP request processing                |
| EF Core               | 67      | ORM and query efficiency               |
| ADO.NET               | 68      | Connection ownership and capacity      |
| Redis                 | 69      | Cache and fallback performance         |
| Messaging             | 70      | Broker and consumer performance        |
| Microservices         | 71      | Distributed dependency behavior        |
| Kubernetes            | 72      | Resource isolation and scaling         |
| Observability         | 73      | Tracing and profiling                  |

### **Complete Lesson 74 prompt**

Start Lesson 74 — End-to-End Performance Capstone.

Complete Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Integrate all Lessons 59–73 into a unified end-to-end performance engineering methodology covering workload modeling, open-loop and closed-loop workloads, admission control, queueing, latency distributions, validated goodput, coordinated omission, Little's Law, Universal Scalability Law, bottleneck analysis, resource demand, capacity planning, performance budgets and regression detection.

Include operating-system scheduling, process and thread execution, CPU architecture, caches, NUMA, memory allocation, page faults, storage I/O, TCP networking, connection reuse, serialization, CLR internals, JIT compilation, garbage collection, async/await, thread-pool behavior, ASP.NET Core, EF Core, ADO.NET, connection pooling, Redis, distributed messaging, microservices, Linux cgroups, Docker, Kubernetes, autoscaling, distributed tracing and profiling.

Correlate the complete application stack with Lessons 01–58, including database execution plans, cardinality estimation, optimizer behavior, storage engines, buffer pools, transaction logs, locking, MVCC, database reliability engineering, replication, consensus, distributed transactions, sharding, CDC, caching, messaging and financial correctness.

Implement BankPerf v0.15 to BankPerf v1.0 using the actual previous package. Inspect and preserve all 134 inherited v0.14 files and the additional v0.15 implementation files. Execute the complete inherited baseline before implementation.

Inspect the actual BankDDS v1.0 package and existing BankPerf banking fixture. Where available, integrate the authoritative banking workload without reconstructing missing implementations or fabricating inherited compatibility.

Build a unified bounded performance orchestration layer that coordinates supported inherited laboratories, workload execution, deterministic fixtures, operation identities, checksums, correctness validation, latency accounting, process and cgroup resource measurements, trace analysis and profiling.

Implement representative enterprise banking workload scenarios for payment transfers, account inquiries, transaction history, cache hits and misses, connection-pool contention, message processing, settlement, reconciliation, retries, overload, resource pressure and deployment regression.

Where actual compatible services are unavailable, explicitly distinguish local relational experiments, in-process fixtures, loopback communication and mathematical simulations from real distributed infrastructure.

Implement an end-to-end financial correctness contract covering durable operation identities, double-entry invariants, conservation of balances, duplicate prevention, rollback, unknown transaction outcomes and reconciliation where supported by the actual inherited banking implementation.

Implement controlled baseline and optimized experiments with equivalent workload and correctness contracts. Include bounded concurrency, deterministic inputs, warm-up, repeated trials, latency distributions, error and rejection accounting, validated goodput, CPU demand per operation, resource accounting and explicit measurement boundaries.

Implement a unified performance report and regression comparison engine covering p50, p95, p99, throughput, goodput, CPU time, allocation, memory, page faults, connection acquisition, dependency latency, queueing, trace completeness, exclusive span duration, critical-path models and financial validation.

Detect actual .NET SDK and runtime, database providers, local database services, Redis, messaging brokers, Docker, Kubernetes, OpenTelemetry Collector, native profiling tools and managed diagnostic capabilities.

Carry forward unresolved managed compilation and execution limitations, Redis and distributed broker validation, HTTP connection-reuse anomaly, deadline overshoot, incomplete cgroup resource accounting, unverified container deployment, unverified OTLP export, native profiling limitations and all relevant inherited technical debt.

Where compatible tooling is available, compile and independently validate inherited managed projects and execute actual integration experiments. Otherwise preserve reproducible managed source and explicitly report unavailable evidence.

Implement meaningful new regression tests covering orchestration bounds, deterministic workloads, financial invariants, duplicate prevention, rollback, checksum validation, trace analysis, latency accounting, missing measurements, counter resets, failure propagation, cancellation, timeout handling, report consistency, regression classification and inherited compatibility.

Execute the complete inherited and new regression suite. Preserve inherited files byte-for-byte unless necessary compatibility changes are explicitly documented.

Include complete end-to-end architecture diagrams, sequence diagrams, execution timelines, mathematical calculations, C# and Python implementations, SQL examples, actual experiment results, production runbooks, capacity models, engineering decision matrices, architecture decision records, risk register and explicit implementation limitations.

Evaluate the complete Phase 05 engineering capability against actual evidence. Distinguish completed implementation, partially implemented capability, simulation, unavailable infrastructure and outstanding production-readiness requirements.

Provide downloadable BankPerf v1.0 source code, structured measurement reports, complete regression evidence, reproducible execution instructions and a consolidated technical debt register.

Conclude Phase 05 and provide the complete Lesson 75 prompt for Phase 06 — Cloud Data Platform Engineering.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 74 — End-to-End Performance Capstone&#x20;

**Lesson 73 is complete at the curriculum level.** BankPerf v0.15 preserves all 134 inherited files, passes all 164 final regression tests, executes 216 actual HTTP dependency calls, records 504 spans and completes six Python profiling trials.

The next milestone is BankPerf v1.0, where we will integrate the individual performance laboratories with end-to-end banking correctness, unified measurement and performance regression engineering.
