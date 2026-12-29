# **Lesson 71 — API & Microservices Performance**

Phase 05 — Application & System Performance Engineering

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

## **1. API and microservices performance fundamentals**

### **1.1 From application performance to distributed performance**

In Lessons 59–70, we investigated individual performance boundaries: operating systems, CPU, memory, networking, CLR, garbage collection, asynchronous execution, ASP.NET Core, EF Core, connection pooling, Redis and messaging.

We now integrate these components into a distributed application architecture.

Banking clientAPI gatewayPayment APIAccount serviceFraud serviceReference data serviceRedisSQL databaseRisk databaseAuthoritative ledgerTransactional outboxMessage brokerSettlement consumerNotification consumer

Every remote dependency introduces additional execution costs and failure boundaries.

A microservices architecture is not inherently faster than a monolithic architecture. Its advantages are primarily independent deployment, resource isolation, ownership boundaries and selective scaling.

### **1.2 Local versus remote function execution**

| Dimension          | Local function                    | Remote service call                       |
| ------------------ | --------------------------------- | ----------------------------------------- |
| Invocation         | Function or method call           | Network protocol                          |
| Data transfer      | References or values              | Serialization                             |
| Failure            | Local exception                   | Partial failure, timeout, unknown outcome |
| Scheduling         | Local runtime                     | Multiple independent runtimes             |
| Resource ownership | Shared process                    | Independent processes                     |
| Consistency        | Local synchronization             | Distributed coordination                  |
| Cancellation       | Local cooperation                 | Remote propagation required               |
| Latency            | Often nanoseconds to microseconds | Frequently microseconds to seconds        |

The exact latency depends on the workload, implementation and deployment environment.

### **1.3 Distributed request lifecycle**

DatabaseAccount servicePayment APIGatewayClientDatabaseAccount servicePayment APIGatewayClientHTTP requestAuthentication and admissionForward requestValidate accountQuery accountResultValidation resultCommit paymentCommit confirmationResponseResponse

A complete performance investigation must account for gateway processing, network transport, application execution, downstream dependencies, database transactions and response transmission.

### **1.4 Performance dimensions**

| Metric              | Meaning                                                |
| ------------------- | ------------------------------------------------------ |
| RPS                 | Requests received per second                           |
| Goodput             | Correct, useful operations completed per second        |
| Response time       | Time from request initiation to completion             |
| Service time        | Time spent servicing a request at a defined boundary   |
| Queueing time       | Time waiting for execution capacity                    |
| Concurrency         | Simultaneously outstanding operations                  |
| Saturation          | Degree to which a resource approaches its capacity     |
| Error rate          | Fraction of operations classified as failed            |
| Retry amplification | Additional attempts per original operation             |
| Availability        | Probability of obtaining an acceptable service outcome |

For a banking API, HTTP 200 does not independently prove that a financial operation was executed correctly.

## **2. Mathematical foundations of distributed performance**

### **2.1 Sequential dependency latency**

For a request traversing \\(n\\) sequential dependencies:

\\[ T\_{total}=T\_{local}+\sum\_{i=1}^{n}T_i \\]

Suppose a payment request requires:

| Component            | Latency    |
| -------------------- | ---------- |
| Gateway              | 5 ms       |
| Local API processing | 10 ms      |
| Account validation   | 40 ms      |
| Fraud validation     | 80 ms      |
| Reference data       | 20 ms      |
| Ledger transaction   | 35 ms      |
| **Total**            | **190 ms** |

### **2.2 Parallel fan-out latency**

If account validation, fraud validation and reference data retrieval are independent, they may execute concurrently.

\\[ T\_{total}=T\_{local}+\max(T_1,T_2,\ldots,T_n) \\]

**Sequential versus parallel dependency execution**

● Account● Fraud● Reference● Other processing

Parallel execution reduces the modeled latency to:

\\[ 5+10+\max(40,80,20)+35=130ms \\]

\\[ Speedup=\frac{190}{130}\approx1.46 \\]

This assumes sufficient downstream capacity and no additional coordination overhead.

### **2.3 Critical-path analysis**

A distributed request can be represented as a directed acyclic graph.

Gateway 5msAPI 10msAccount 40msFraud 80msReference 20msLedger 35ms

For a node \\(v\\):

\\[ F(v)=S(v)+\max\_{u\in pred(v)}F(u) \\]

The critical path is the longest dependency path.

Optimizing a non-critical dependency may not improve total response time.

For example, reducing reference-data latency from 20 ms to 5 ms does not change the modeled 130 ms response time while fraud validation remains the critical dependency.

### **2.4 Fan-out tail amplification**

Suppose each dependency independently completes within 100 ms with probability 0.99.

For \\(n\\) parallel dependencies, all of which must succeed within that time:

\\[ P(T\_{max}\le100ms)=0.99^n \\]

25%50%75%100%125%15102050100

For 100 dependencies, the probability that at least one exceeds 100 ms is approximately 63.4%.

The general independent-distribution relationship is:

\\[ F\_{max}(t)=\prod\_{i=1}^{n}F_i(t) \\]

Shared infrastructure, correlated failures and synchronized traffic can invalidate the independence assumption.

### **2.5 Availability composition**

For ten mandatory independent dependencies, each with availability 99.9%:

\\[ A\_{system}=0.999^{10} \approx99.0045\\% \\]

That corresponds to approximately 7.17 hours of unavailability in a 30-day month under the simplified model.

Making noncritical dependencies optional can improve effective service availability, provided the degraded response remains correct and contractually acceptable.

### **2.6 Little's Law and dependency concurrency**

\\[ L=\lambda W \\]

An API processing 2,000 requests/s with mean response time 200 ms has approximately:

\\[ L=2000(0.2)=400 \\]

outstanding requests.

If each request performs four simultaneous dependency calls, peak downstream concurrency can be much larger than the number of outstanding parent requests.

### **2.7 Connection capacity**

For HTTP/1.1 without pipelining, a connection generally services one active request at a time.

For 5,000 dependency requests/s with mean connection occupancy of 40 ms:

\\[ C\approx5000(0.04)=200 \\]

Approximately 200 concurrently occupied connections are required in the idealized steady-state model.

HTTP/2 multiplexing changes this relationship because multiple streams can share one connection.

### **2.8 Retry amplification across service layers**

If each layer allows two retries after an initial attempt, each layer can make three attempts.

With four independently retrying layers, the worst-case number of calls at the deepest layer is:

\\[ 3^4=81 \\]

Retries should have a clearly defined owner and shared deadline budget rather than being independently enabled at every layer.

### **2.9 Queueing near saturation**

For the idealized M/M/1 queue:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ E[T]=\frac{1}{\mu-\lambda} \\]

Assume service capacity of 1,000 requests/s.

0 ms30 ms60 ms90 ms120 ms50%70%80%90%95%99%

A system operating close to saturation can experience a disproportionate increase in latency from a relatively small increase in traffic.

This queueing model assumes Poisson arrivals, exponential service times and one server. Real microservices typically violate several of these assumptions.

### **2.10 Deadline budgeting**

Consider a payment API with a 500 ms end-to-end deadline.

| Stage                 | Illustrative budget |
| --------------------- | ------------------- |
| Gateway and admission | 20 ms               |
| Dependency validation | 150 ms              |
| Ledger transaction    | 180 ms              |
| Response processing   | 30 ms               |
| Contingency           | 120 ms              |
| Total                 | 500 ms              |

A downstream operation should receive the remaining deadline, not automatically receive a fresh 500 ms timeout.

## **3. HTTP, REST, gRPC and network protocol internals**

### **3.1 Protocol comparison**

| Feature                  | HTTP/1.1                     | HTTP/2           | HTTP/3                        |
| ------------------------ | ---------------------------- | ---------------- | ----------------------------- |
| Transport                | TCP                          | TCP              | QUIC over UDP                 |
| Multiplexing             | Limited                      | Multiple streams | Multiple streams              |
| Header compression       | No native equivalent         | HPACK            | QPACK                         |
| Framing                  | Text headers, message bodies | Binary frames    | HTTP frames over QUIC streams |
| Encryption               | Optional TLS                 | Commonly TLS     | Integrated TLS 1.3 security   |
| Transport loss isolation | Connection-wide              | Connection-wide  | Primarily stream-specific     |

HTTP/3 reduces cross-stream transport head-of-line blocking, but congestion, flow control and shared resource contention can still affect multiple streams.

### **3.2 HTTP/1.1 connection reuse**

ServerClientServerClientEstablish TCP connectionRequest 1Response 1Request 2Response 2Request 3Response 3

Connection reuse amortizes TCP setup, TLS handshakes where applicable, socket allocation and connection initialization.

Creating a new connection for every request can increase CPU consumption, ephemeral-port pressure and tail latency.

### **3.3 HTTP/2 multiplexing**

Important HTTP/2 frame types include:

| Frame         | Purpose                              |
| ------------- | ------------------------------------ |
| HEADERS       | Encoded header block                 |
| DATA          | Request or response body             |
| SETTINGS      | Connection configuration             |
| WINDOW_UPDATE | Flow-control credit                  |
| RST_STREAM    | Terminate a stream                   |
| GOAWAY        | Signal connection shutdown           |
| PING          | Connection-level liveness and timing |

### **3.4 HPACK and QPACK**

HPACK reduces repetitive HTTP/2 header transmission using static and dynamic tables and optional Huffman encoding.

QPACK adapts header compression to QUIC's independently delivered streams.

Header compression saves bandwidth, but dynamic-table coordination and sensitive-header handling introduce additional complexity.

### **3.5 HTTP/3 and QUIC**

QUIC integrates secure transport establishment, stream multiplexing, loss recovery and congestion control.

Compared with TCP-based HTTP/2, it can avoid some connection-wide stream delivery delays caused by lost TCP segments.

It does not remove network latency, congestion or application queueing.

### **3.6 REST versus gRPC**

| Dimension             | REST with JSON                  | gRPC with Protobuf                    |
| --------------------- | ------------------------------- | ------------------------------------- |
| Contract              | Often OpenAPI                   | Protocol Buffers service definitions  |
| Encoding              | Commonly UTF-8 JSON             | Compact binary encoding               |
| Streaming             | Possible, application-dependent | Native RPC streaming models           |
| Browser compatibility | Broad                           | Often requires gRPC-Web or adaptation |
| Debugging             | Human-readable payloads         | Schema-aware decoding                 |
| Code generation       | Optional                        | Common                                |
| Transport             | Multiple HTTP versions          | Commonly HTTP/2                       |

gRPC is not universally faster. Small payloads, database-dominated workloads, proxy behavior and serialization choices may reduce its advantage.

### **3.7 Protobuf encoding example**

```protobuf
syntax = "proto3";

message PaymentRequest {
  string operation_id = 1;
  int64 amount_minor = 2;
  string currency = 3;
}

message PaymentResponse {
  string operation_id = 1;
  bool accepted = 2;
}

service PaymentService {
  rpc Submit(PaymentRequest)
      returns (PaymentResponse);
}
```

Protobuf uses field numbers and wire types rather than transmitting JSON property names for every message.

For financial values, integer minor units or a carefully specified decimal representation should be used instead of binary floating-point amounts.

### **3.8 Serialization and compression cost**

For payload size \\(B\\), available bandwidth \\(R\\), serialization time \\(S\\) and deserialization time \\(D\\):

\\[ T\_{payload}\approx S+\frac{B}{R}+D \\]

Compression is beneficial for latency only when the bandwidth savings exceed compression and decompression overhead, assuming other costs remain unchanged.

### **3.9 Streaming and pagination**

Streaming avoids materializing an entire large response before transmission.

Pagination limits the amount of data returned per operation.

For database-backed APIs, keyset pagination can avoid the increasing scan cost associated with large offset values:

```sql
SELECT TOP (100)
    TransactionId,
    AmountMinor,
    CreatedAt
FROM dbo.Transactions
WHERE TransactionId > @LastTransactionId
ORDER BY TransactionId;
```

A suitable index and stable ordering contract are required.

Streaming reduces some memory pressure but can increase connection occupancy and prolong database resource ownership if implemented carelessly.

## **4. API gateways, reverse proxies and service meshes**

### **4.1 API gateway execution architecture**

Incoming requestTLS terminationHTTP parsingAuthenticationAuthorizationRate limitingRoute selectionLoad balancingUpstream connection poolBackend serviceResponse processingClient

A gateway introduces an additional processing stage but can centralize expensive or duplicated infrastructure concerns.

### **4.2 Layer 4 versus Layer 7 load balancing**

| Dimension                 | Layer 4                       | Layer 7                       |
| ------------------------- | ----------------------------- | ----------------------------- |
| Routing information       | Transport addresses and ports | HTTP and application metadata |
| HTTP parsing              | Generally unnecessary         | Required                      |
| Content-based routing     | Limited                       | Supported                     |
| TLS termination           | Deployment-dependent          | Common                        |
| Processing overhead       | Generally lower               | Generally higher              |
| Application observability | Limited                       | Richer                        |
| Typical use               | Transport distribution        | API routing and policies      |

### **4.3 Load-balancing algorithms**

| Algorithm            | Behavior                                           | Limitation                                 |
| -------------------- | -------------------------------------------------- | ------------------------------------------ |
| Round robin          | Rotate across destinations                         | Ignores request cost                       |
| Weighted round robin | Distribute according to weights                    | Static weights may become inaccurate       |
| Least connections    | Prefer fewer active connections                    | Connections may not reflect active streams |
| Least requests       | Prefer fewer outstanding requests                  | Requires timely workload information       |
| Consistent hashing   | Preserve key affinity                              | Hot keys can create imbalance              |
| Power of two choices | Sample two destinations and choose the less loaded | Depends on useful load indicators          |
| Latency-aware        | Prefer faster destinations                         | Feedback loops can destabilize routing     |

### **4.4 Power of two choices**

Instead of maintaining perfectly current load information for every server, select two candidate servers and route to the less loaded one.

```python
import random

def choose_backend(backends):
    a, b = random.sample(backends, 2)
    return min(
        (a, b),
        key=lambda backend: backend["inflight"]
    )
```

This is a simplified illustrative implementation. Production routing also needs health status, failure handling and concurrency-safe load accounting.

### **4.5 Service mesh architecture**

Service ALocal proxyNetworkRemote proxyService BControl planeConfigurationConfiguration

Service meshes can provide mutual TLS, traffic policies, observability and routing.

Potential performance costs include additional proxy processing, serialization or buffering, encryption, context switches, memory consumption and network traversal.

Measure the actual deployment topology. Sidecar-based, node-based and other mesh architectures have different execution paths.

### **4.6 Gateway overhead model**

\\[ D\_{gateway}= D\_{parse}+D\_{auth}+D\_{route} +D\_{policy}+D\_{proxy}+D\_{telemetry} \\]

If a gateway consumes 250 µs of CPU per request at 20,000 requests/s:

\\[ CPU\_{cores}=20000(0.00025)=5 \\]

Approximately five fully utilized CPU cores would be required for that modeled service demand, excluding headroom and other workloads.

### **4.7 Gateway buffering**

Response buffering can protect upstream services from slow clients but increases proxy memory or temporary-storage usage.

Streaming can reduce buffering but may couple upstream connection occupancy to downstream client speed.

The appropriate policy depends on payload size, client behavior, memory limits and the application's resource ownership model.

## **5. .NET HttpClient and connection-management internals**

### **5.1 HttpClient architecture**

ApplicationHttpClientDelegatingHandler pipelineHttpMessageHandlerSocketsHttpHandlerConnection pool managerDestination poolHTTP/1.1 connectionHTTP/2 connectionHTTP/3 connection wheresupportedNetwork transport

`HttpClient` provides the application-facing request API.

`SocketsHttpHandler` manages much of the underlying connection, protocol and transport behavior in modern .NET.

### **5.2 Connection pool ownership**

A common anti-pattern:

```csharp
public async Task<string> GetAccountAsync()
{
    using var client = new HttpClient();

    return await client.GetStringAsync(
        "https://account-service/accounts/1001");
}
```

Repeatedly creating and disposing independent clients and handlers can prevent effective connection reuse.

A long-lived client or an appropriately configured `IHttpClientFactory` is generally preferable.

### **5.3 Long-lived HttpClient**

```csharp
private static readonly HttpClient Client =
    new(new SocketsHttpHandler
    {
        PooledConnectionLifetime =
            TimeSpan.FromMinutes(5),

        PooledConnectionIdleTimeout =
            TimeSpan.FromMinutes(1),

        MaxConnectionsPerServer = 64,

        ConnectTimeout =
            TimeSpan.FromSeconds(2)
    })
    {
        Timeout = Timeout.InfiniteTimeSpan
    };
```

An infinite client timeout is appropriate only when callers consistently enforce explicit cancellation and deadline budgets.

### **5.4 DNS refresh**

DNS changes do not necessarily terminate an existing pooled connection.

`PooledConnectionLifetime` limits how long connections remain eligible for reuse, allowing later connections to resolve the destination again.

It is not itself a DNS cache expiration policy.

### **5.5 IHttpClientFactory**

```csharp
builder.Services
    .AddHttpClient("account-service", client =>
    {
        client.BaseAddress =
            new Uri("https://account-service/");

        client.Timeout =
            Timeout.InfiniteTimeSpan;
    })
    .ConfigurePrimaryHttpMessageHandler(() =>
        new SocketsHttpHandler
        {
            PooledConnectionLifetime =
                TimeSpan.FromMinutes(2),

            MaxConnectionsPerServer = 32,

            ConnectTimeout =
                TimeSpan.FromSeconds(1)
        });
```

The factory manages handler lifetimes and supports named or typed client configurations.

Handler pooling and connection pooling are related but distinct mechanisms.

### **5.6 HTTP connection lifecycle**

ConnectingActiveClosedIdleFailureResponse completedReusedIdle expirationProtocol or transportfailureLifetime expiration

A connection is not necessarily reusable immediately after response headers arrive.

The response body must be consumed or otherwise handled according to the protocol and handler's cleanup behavior.

### **5.7 Response buffering versus streaming**

Default completion commonly waits for response content to be buffered.

For streaming:

```csharp
using var response = await client.GetAsync(
    "transactions/export",
    HttpCompletionOption.ResponseHeadersRead,
    cancellationToken);

response.EnsureSuccessStatusCode();

await using var stream =
    await response.Content.ReadAsStreamAsync(
        cancellationToken);

await stream.CopyToAsync(
    destination,
    cancellationToken);
```

`ResponseHeadersRead` does not remove the need for body-read deadlines.

The response and stream must remain correctly owned and disposed.

### **5.8 HTTP/2 connection concurrency**

HTTP/2 stream concurrency is governed by protocol settings and implementation policies.

A single connection may support multiple simultaneous requests.

Relevant .NET configuration includes:

```csharp
new SocketsHttpHandler
{
    EnableMultipleHttp2Connections = true
};
```

Enabling additional HTTP/2 connections can improve throughput when stream limits become restrictive, but may increase connection, TLS and memory overhead.

`MaxConnectionsPerServer` must not be interpreted as a universal maximum number of concurrent HTTP/2 requests.

### **5.9 Deadline propagation**

Use a monotonic clock for local elapsed-time calculations.

```csharp
using System.Diagnostics;

public sealed class RequestBudget
{
    private readonly long started =
        Stopwatch.GetTimestamp();

    private readonly TimeSpan total;

    public RequestBudget(TimeSpan total)
    {
        this.total = total;
    }

    public TimeSpan Remaining
    {
        get
        {
            var remaining =
                total -
                Stopwatch.GetElapsedTime(started);

            return remaining > TimeSpan.Zero
                ? remaining
                : TimeSpan.Zero;
        }
    }
}
```

Create a child cancellation scope from the remaining budget:

```csharp
using var child =
    CancellationTokenSource
        .CreateLinkedTokenSource(parentToken);

var remaining = budget.Remaining;

if (remaining == TimeSpan.Zero)
{
    throw new TimeoutException();
}

child.CancelAfter(remaining);

using var response = await client.GetAsync(
    endpoint,
    child.Token);
```

A monotonic timestamp from one machine cannot be directly interpreted as a monotonic timestamp on another machine.

Cross-service deadline propagation requires a relative remaining budget or a defined absolute-time protocol with clock-skew considerations.

### **5.10 gRPC deadlines**

```csharp
var response = await client.ValidateAccountAsync(
    request,
    deadline: DateTime.UtcNow.AddMilliseconds(150),
    cancellationToken: cancellationToken);
```

A gRPC deadline communicates the permitted completion time through the RPC mechanism.

The downstream service must still cooperate with cancellation. A client observing a deadline exceeded status does not prove that every remote operation stopped.

## **6. Microservices execution and coordination patterns**

### **6.1 Synchronous service chains**

GatewayPaymentAccountCustomerReference data

Deep synchronous chains accumulate latency and propagate failures.

A failure at the deepest dependency can occupy resources throughout the entire upstream chain.

### **6.2 Fan-out and fan-in**

Payment requestFan-outAccount validationFraud validationCurrency validationFan-inAuthoritative transaction

Parallelism is safe only when the dependencies are logically independent.

For example, fraud evaluation requiring the result of account validation cannot be moved into the same parallel stage without changing the contract.

### **6.3 C# parallel dependency execution**

```csharp
var accountTask =
    accountService.ValidateAsync(
        accountId, cancellationToken);

var riskTask =
    riskService.EvaluateAsync(
        payment, cancellationToken);

var currencyTask =
    currencyService.ValidateAsync(
        payment.Currency, cancellationToken);

await Task.WhenAll(
    accountTask,
    riskTask,
    currencyTask);

var account = await accountTask;
var risk = await riskTask;
var currency = await currencyTask;
```

`Task.WhenAll` waits for all supplied tasks to finish.

It does not automatically cancel sibling operations when one fails.

For fail-fast behavior, explicitly establish a linked cancellation scope, cancel siblings when appropriate and observe their completion.

### **6.4 Orchestration versus choreography**

**Orchestration**

A coordinator explicitly manages workflow progress.

**Choreography**

Services react to events and independently advance the workflow.

| Dimension           | Orchestration                  | Choreography                   |
| ------------------- | ------------------------------ | ------------------------------ |
| Workflow visibility | Centralized                    | Distributed                    |
| Coordination        | Explicit                       | Event-driven                   |
| Failure handling    | Coordinator-managed            | Distributed policies           |
| Temporal coupling   | Depends on implementation      | Often lower                    |
| Debugging           | Easier workflow reconstruction | Requires correlation           |
| Bottleneck risk     | Coordinator                    | Broker or individual consumers |

Neither approach removes the need for durable state and idempotency.

### **6.5 Saga transactions**

A saga coordinates a sequence of independently committed local transactions.

Reserve fundsCreate settlementSubmit instructionConfirm settlementCompensation workflowFailure

Compensation is a new business operation, not necessarily a database rollback.

For financial systems, compensation may require reversing entries, audit records and independent authorization.

### **6.6 Partial failures**

Consider an API returning account information, recent transactions and marketing recommendations.

If marketing recommendations fail, an account response may still be valid.

If authoritative account balance retrieval fails, returning an invented or stale balance without an appropriate contract is unacceptable.

Degraded responses must be defined according to business correctness, not simply technical availability.

## **7. Resilience engineering and overload protection**

### **7.1 Timeouts, retries and cancellation**

| Mechanism           | Purpose                                             |
| ------------------- | --------------------------------------------------- |
| Connection timeout  | Bound connection establishment                      |
| Attempt timeout     | Bound one dependency attempt                        |
| Overall deadline    | Bound the complete logical operation                |
| Retry               | Repeat an eligible failed attempt                   |
| Cancellation        | Request cooperative termination                     |
| Circuit breaker     | Temporarily prevent calls to unhealthy dependencies |
| Bulkhead            | Isolate resource consumption                        |
| Rate limiter        | Restrict admission rate                             |
| Concurrency limiter | Restrict simultaneous work                          |
| Load shedding       | Reject excess work                                  |

These mechanisms solve different problems and must be composed deliberately.

### **7.2 Exponential backoff and jitter**

\\[ D_k=\min(D\_{max},D_0 2^k) \\]

With full jitter:

\\[ J_k\sim Uniform(0,D_k) \\]

0 ms300 ms600 ms900 ms1.2K ms123456

Jitter reduces synchronized retry bursts.

Every retry must fit within the remaining logical-operation deadline.

### **7.3 HTTP retry classification**

| Outcome                  | Typical policy                           |
| ------------------------ | ---------------------------------------- |
| HTTP 400                 | Do not retry unchanged request           |
| HTTP 401/403             | Resolve authentication or authorization  |
| HTTP 404                 | Usually do not retry                     |
| HTTP 409                 | Business-specific resolution             |
| HTTP 429                 | Respect server guidance and retry budget |
| HTTP 502/503/504         | Potentially retry if safe                |
| Connection reset         | Outcome may be unknown                   |
| Timeout                  | Outcome may be unknown                   |
| Invalid response payload | Investigate contract failure             |

HTTP method semantics matter, but method names alone do not establish that a financial operation is safe to repeat.

### **7.4 Circuit breaker state machine**

Production breakers should define failure classification, sampling windows, minimum throughput, failure thresholds, probe concurrency and ownership of in-flight results.

### **7.5 Bulkheads**

Without isolation:

PaymentsShared resource poolReportsReplay jobsDatabase

A reporting workload can consume resources required for real-time payments.

With bulkheads:

PaymentsPayment concurrency budgetReportsReporting concurrencybudgetReplay jobsReplay concurrency budgetDatabase

Logical isolation does not eliminate shared physical database CPU, memory or storage contention.

### **7.6 Token bucket**

A token bucket permits a bounded burst while controlling the long-term admission rate.

Let:

- \\(B\\) = maximum token capacity.
- \\(r\\) = refill rate.
- \\(b(t)\\) = available tokens.

\\[ b(t+\Delta t)= \min(B,b(t)+r\Delta t) \\]

Each admitted request consumes tokens.

A bucket with capacity 100 and refill rate 50/s can initially admit a burst of 100 requests, then sustain approximately 50/s.

### **7.7 Rate limiting versus concurrency limiting**

A rate limiter constrains arrivals per unit time.

A concurrency limiter constrains outstanding operations.

At 100 requests/s:

- With 10 ms mean service time, average concurrency is approximately one.
- With 2-second mean service time, average concurrency is approximately 200.

A fixed rate limit alone does not protect against rising dependency latency.

### **7.8 ASP.NET Core concurrency limiter**

```csharp
using System.Threading.RateLimiting;

builder.Services.AddRateLimiter(options =>
{
    options.RejectionStatusCode = 429;

    options.AddConcurrencyLimiter(
        "payments",
        limiter =>
        {
            limiter.PermitLimit = 64;
            limiter.QueueLimit = 16;

            limiter.QueueProcessingOrder =
                QueueProcessingOrder.OldestFirst;
        });
});

app.UseRateLimiter();

app.MapPost("/payments", HandlePayment)
   .RequireRateLimiting("payments");
```

The limits are illustrative. They must be derived from actual application and downstream capacity.

### **7.9 Adaptive concurrency**

Adaptive concurrency mechanisms adjust admission based on observed latency, queueing or other resource signals.

One conceptual signal is:

\\[ QueueEstimate\approx L\left(1-\frac{RTT\_{min}}{RTT\_{observed}}\right) \\]

This assumes a relatively stable baseline and interprets increased latency as evidence of queueing.

Changing workload cost, network conditions and GC pauses can make this estimate inaccurate.

### **7.10 Hedged requests**

A hedge launches an additional request when an original request exceeds a chosen latency threshold.

Replica BReplica AClientReplica BReplica AClientHedge threshold reachedRead requestDuplicate readValid resultRequest cancellation

Hedging may reduce tail latency for safe read operations but increases offered load.

It should not be used indiscriminately for financial writes. Cancelling the losing attempt does not guarantee that it had no external effect.

### **7.11 Overload feedback**

Dependency slowsMore outstanding requestsMore retained memoryGC and scheduling pressureHigher latencyMore timeoutsMore retries

This positive feedback loop can transform a small performance degradation into a cascading outage.

Bounded concurrency, retry budgets, admission control and fast failure interrupt the loop.

## **8. Source-code investigation and cross-platform architecture**

### **8.1 .NET HTTP implementation**

Official repository: [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com).

Representative source directory:

```plaintext
src/libraries/System.Net.Http/src/System/Net/Http/
```

Important investigation targets:

| Component                | Representative source symbol |
| ------------------------ | ---------------------------- |
| Application-facing API   | `HttpClient`                 |
| Handler abstraction      | `HttpMessageHandler`         |
| Middleware-like handlers | `DelegatingHandler`          |
| Transport implementation | `SocketsHttpHandler`         |
| Pool management          | `HttpConnectionPoolManager`  |
| Destination pool         | `HttpConnectionPool`         |
| HTTP/1.1 execution       | `HttpConnection`             |
| HTTP/2 execution         | `Http2Connection`            |
| HTTP/2 stream            | `Http2Stream`                |
| HTTP/3 execution         | `Http3Connection`            |
| HTTP/3 stream            | `Http3RequestStream`         |

Exact source locations and implementation details vary across runtime versions.

### **8.2 Representative request execution path**

HttpClient.SendAsyncValidate requestPrepare cancellationHandler pipelineConnection pool selectionEligible connection available?Acquire connection or streamWait or establish connectionWrite headers and bodyRead response headersRead or stream contentRelease resourcesYesNo

This is a conceptual execution path, not an exact call stack from a particular .NET release.

### **8.3 Source investigation commands**

```bash
git clone https://github.com/dotnet/runtime.git

cd runtime

git rev-parse HEAD

rg -n 'class HttpConnectionPool'
rg -n 'class HttpConnectionPoolManager'
rg -n 'class Http2Connection'
rg -n 'class Http2Stream'
rg -n 'class SocketsHttpHandler'
```

Trace the following operations:

1. Pool selection by destination.
2. Waiting for connection capacity.
3. Establishing TCP and TLS connections.
4. Allocating an HTTP/2 stream.
5. Handling cancellation during response reading.
6. Returning an eligible connection to the pool.

### **8.4 ASP.NET Core and Kestrel**

Official repository: [dotnet/aspnetcore](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com).

Representative source areas:

```plaintext
src/Servers/Kestrel/Core/
src/Servers/Kestrel/Transport.Sockets/
src/Middleware/
src/Http/
```

Correlate these with Lesson 66:

| Area                   | Performance relationship              |
| ---------------------- | ------------------------------------- |
| Connection processing  | Socket ownership and scheduling       |
| HTTP parsing           | CPU and allocation                    |
| Pipelines              | Buffer management                     |
| Middleware             | Per-request overhead                  |
| Routing                | Endpoint selection                    |
| Authentication         | Cryptographic and identity processing |
| Rate limiting          | Admission control                     |
| Response serialization | CPU and bandwidth                     |
| Request cancellation   | Resource lifetime                     |

### **8.5 gRPC .NET source**

Official repository: [grpc/grpc-dotnet](https://github.com/grpc/grpc-dotnet?utm_source=chatgpt.com).

Investigate channel creation, HTTP transport integration, call deadlines, serialization, retries and streaming.

A gRPC channel should generally be reused rather than recreated for every RPC.

### **8.6 Reverse-proxy source investigation**

| Platform | Repository                                                                                   | Investigation area                        |
| -------- | -------------------------------------------------------------------------------------------- | ----------------------------------------- |
| YARP     | [microsoft/reverse-proxy](https://github.com/microsoft/reverse-proxy?utm_source=chatgpt.com) | HTTP forwarding and destination selection |
| Envoy    | [envoyproxy/envoy](https://github.com/envoyproxy/envoy?utm_source=chatgpt.com)               | Event loops, filters and upstream pools   |
| NGINX    | [nginx/nginx](https://github.com/nginx/nginx?utm_source=chatgpt.com)                         | Worker processes and event-driven I/O     |
| HAProxy  | [haproxy/haproxy](https://github.com/haproxy/haproxy?utm_source=chatgpt.com)                 | Connection handling and load balancing    |

### **8.7 Cross-platform application execution**

| Platform        | Execution model                    | Important performance risks                   |
| --------------- | ---------------------------------- | --------------------------------------------- |
| ASP.NET Core    | Async I/O and managed thread pool  | Blocking, allocation, starvation              |
| Java Spring MVC | Servlet-oriented request execution | Thread occupancy, pool exhaustion             |
| Java WebFlux    | Reactive execution                 | Blocking event-loop threads                   |
| Go HTTP         | Goroutines and runtime scheduler   | Unbounded goroutines, retained memory         |
| Node.js         | Event loop with asynchronous I/O   | Blocking JavaScript execution                 |
| Python asyncio  | Cooperative event-loop scheduling  | Blocking calls, interpreter overhead          |
| Rust Tokio      | Async tasks and runtime scheduler  | Blocking executor workers, ownership mistakes |

Every platform can suffer from unbounded outstanding work and downstream saturation.

**Evidence boundary:** the upstream repositories were not checked out or live-inspected during this lesson. These are representative source investigation targets. The actual inherited BankPerf package and newly implemented Python source were inspected and executed.

## **9. BankPerf v0.13 — Actual implementation**

### **9.1 Inherited package validation**

The actual BankPerf v0.12 archive was available and extracted before implementation.

The complete inherited regression suite was executed before adding new functionality.

## **BankPerf v0.13**

Local HTTP microservices performance laboratory

Download BankPerf v0.13 source code

Inherited regression

# **125/125**

20.652 seconds

Complete regression

# **135/135**

22.520 seconds

Inherited files preserved

# **117/117**

Byte-for-byte verified

Archive files

# **125**

ZIP integrity verified

### **9.2 Actual environment capabilities**

| Capability            | Observed result            |
| --------------------- | -------------------------- |
| Operating system      | Linux 6.18.64              |
| Architecture          | x86-64                     |
| Python                | 3.13.5                     |
| glibc                 | 2.41                       |
| Python HTTP client    | Available and executed     |
| Python HTTP server    | Available and executed     |
| IPv4 loopback TCP     | Available and executed     |
| curl                  | Available                  |
| .NET executable       | Not found                  |
| .NET SDK and runtime  | Unavailable for validation |
| Targeting packs       | Not independently verified |
| Docker                | Not found                  |
| Podman                | Not found                  |
| Redis server          | Not found                  |
| Kafka server launcher | Not found                  |
| RabbitMQ server       | Not found                  |
| dotnet-counters       | Not found                  |
| dotnet-trace          | Not found                  |
| dotnet-dump           | Not found                  |
| perf                  | Not found                  |

No external service was contacted.

### **9.3 Actual implementation architecture**

BankPerf v0.12BankPerf v0.13117 unchanged inherited filesPython microserviceslaboratoryManaged ASP.NET CoresourceBounded parent workersSequential coordinatorParallel fan-out coordinatorHTTP connectionmanagementActual loopback TCPLocal HTTP/1.1 fixtureDependency ADependency BDependency CRetry and deadline handlingCircuit breakerStructured measurements

The Python parent coordinator performs actual HTTP calls to three logical dependency endpoints.

The coordinator itself is not exposed as a separate HTTP gateway. All three dependency endpoints run within one local fixture server.

This distinction is important when interpreting the results.

### **9.4 New implementation files**

| File                       | Purpose                                        |
| -------------------------- | ---------------------------------------------- |
| `micro_lab.py`             | Actual local HTTP experiments                  |
| `test_micro_lab.py`        | Ten new regression tests                       |
| `MicroLab/Program.cs`      | Managed ASP.NET Core and HttpClient laboratory |
| `MicroLab/MicroLab.csproj` | .NET 8 web project                             |
| `micro-benchmarks.json`    | Actual structured measurements                 |
| `baseline-v13.txt`         | Inherited regression evidence                  |
| `regression-v13.txt`       | Complete regression evidence                   |
| `README-v13.md`            | Reproduction instructions and limitations      |

### **9.5 Workload bounds**

| Parameter                       | Supported bound |
| ------------------------------- | --------------- |
| Parent operations               | 1–256           |
| Parent workers                  | 1–8             |
| Dependency executor workers     | Up to 24        |
| Logical dependencies per parent | 3               |
| Active admitted server handlers | 8               |
| Retries per dependency          | 0–2             |
| Configured base service delay   | 0–50 ms         |
| Parent deadline                 | 5 ms–2 seconds  |

The server's active business-handler work is bounded by a semaphore.

The underlying accepted connection-handler threads are not independently capped. The laboratory therefore relies on its bounded trusted client workload and is not suitable for exposure to untrusted traffic.

### **9.6 Deterministic dependency contract**

For parent operation identity \\(i\\), each dependency returns:

\\[ A(i)=3i \\]

\\[ B(i)=3i+1 \\]

\\[ C(i)=3i+2 \\]

The independently expected aggregate is:

\\[ S(i)=9i+3 \\]

For 24 successful parent operations, with identities zero through 23:

\\[ Checksum=\sum\_{i=0}^{23}(9i+3) \\]

\\[ =9(276)+72=2556 \\]

This validates synthetic read-only computations. It is not a financial transaction or ledger invariant.

### **9.7 Actual response validation**

```python
def check(data, i, dep):
    if (
        data != dict(
            id=i,
            dep=dep,
            value=i * 3 + 'abc'.index(dep)
        )
        or type(data.get('value')) is not int
        or type(data.get('id')) is not int
    ):
        raise Failure('validation')

    return data['value']
```

A successful HTTP response must also contain the expected operation identity, dependency identity and exact integer value.

### **9.8 Actual server admission control**

The fixture uses:

```python
slots = threading.BoundedSemaphore(8)
```

Admission logic:

```python
admitted = slots.acquire(False)

with lock:
    stats['requests'] += 1

    if admitted:
        stats['active'] += 1

        stats['peak'] = max(
            stats['peak'],
            stats['active']
        )
    else:
        stats['rejected'] += 1
```

If no slot is available, the fixture returns HTTP 429.

The semaphore protects active simulated dependency work rather than all connection resources.

### **9.9 Actual dependency service model**

The fixture introduces deterministic delays:

```python
time.sleep(
    delay * ('abc'.index(dep) + 1)
)
```

With a configured base delay of 5 ms:

| Dependency | Simulated processing delay |
| ---------- | -------------------------- |
| A          | 5 ms                       |
| B          | 10 ms                      |
| C          | 15 ms                      |

The HTTP transport, socket operations, server execution and response parsing are real.

The underlying business processing cost is simulated using timers.

### **9.10 Actual transient failure injection**

```python
status = (
    429 if not admitted
    else 503
    if fault and i % 5 == 0 and attempt == 1
    else 200
)
```

When fault injection is enabled, operation identities divisible by five receive HTTP 503 on their first admitted attempt at each dependency.

A retry can subsequently succeed.

### **9.11 Actual connection reuse**

The client uses a thread-local HTTP connection:

```python
c = (
    getattr(local, 'conn', None)
    if reuse else None
)

if c is None:
    c = http.client.HTTPConnection(
        *addr,
        timeout=remaining
    )

    if reuse:
        local.conn = c

        with lock:
            conns.append(c)
```

This allows sequential requests executed by the same worker thread to reuse their connection.

It is a simplified thread-affine connection strategy, not an implementation of .NET's `SocketsHttpHandler` connection pool.

### **9.12 Actual sequential and parallel execution**

```python
if parallel:
    fs = [
        deps.submit(call, i, d, end)
        for d in 'abc'
    ]

    cf.wait(fs)

    values = [
        f.result()
        for f in fs
    ]
else:
    values = [
        call(i, d, end)
        for d in 'abc'
    ]

if sum(values) != 9 * i + 3:
    raise Failure('checksum')
```

Parallel execution uses a bounded dependency executor.

The parent waits for all submitted dependency futures before collecting their results.

It does not implement fail-fast sibling cancellation.

### **9.13 Bounded parent workload scheduling**

Instead of submitting an arbitrary number of parent operations into an executor queue, the implementation assigns fixed worker lanes.

```python
def lane(w):
    return [
        request(i)
        for i in range(w, n, workers)
    ]

rows = [
    r
    for group in pool.map(
        lane,
        range(workers)
    )
    for r in group
]
```

Each lane completes one parent operation before starting the next.

This creates a closed-loop workload rather than a controlled open-loop arrival process.

## **10. Deadline, retry and circuit-breaker implementation**

### **10.1 Actual deadline handling**

Each parent operation establishes a local monotonic deadline:

```python
start = time.monotonic()
end = start + deadline
```

Before each dependency attempt:

```python
remaining = end - time.monotonic()

if remaining <= 0:
    raise Failure('deadline')
```

The remaining budget is assigned to the connection and socket timeout.

```python
c.timeout = remaining

if c.sock:
    c.sock.settimeout(remaining)
```

The implementation also checks the deadline after receiving the response body.

### **10.2 Deadline limitations**

A socket timeout is not necessarily an absolute deadline for an entire multi-step HTTP exchange.

Connection establishment, request transmission and response reading may involve multiple blocking operations.

Additionally, a dependency future can wait in the executor queue, and the parent waits for all futures to finish.

Consequently, measured parent latency can exceed its configured deadline.

The experiments explicitly demonstrate this limitation.

### **10.3 Actual bounded retry loop**

```python
for a in range(retries + 1):
    remaining = end - time.monotonic()

    if remaining <= 0:
        raise Failure('deadline')

    # Execute one HTTP attempt.
    # Validate response.
    # Retry eligible failures only.

    if a == retries:
        raise Failure(status)

    time.sleep(
        min(
            .002 * 2**a,
            max(
                0,
                end - time.monotonic()
            )
        )
    )
```

HTTP 429, HTTP 503 and selected transport failures are eligible for retry in this synthetic read-only workload.

The retry delay is deterministic and does not include jitter.

The implementation does not parse `Retry-After`.

### **10.4 Actual circuit breaker**

```python
class Breaker:
    def __init__(self):
        self.failures = 0
        self.open_until = 0
        self.probe = False
        self.lock = threading.Lock()
        self.transitions = 0

    def enter(self):
        with self.lock:
            if self.open_until:
                if (
                    time.monotonic() < self.open_until
                    or self.probe
                ):
                    return False

                self.probe = True
                self.transitions += 1

            return True
```

Completion handling:

```python
def finish(self, ok):
    with self.lock:
        if ok:
            if self.open_until:
                self.transitions += 1

            self.failures = 0
            self.open_until = 0
            self.probe = False
        else:
            self.failures += 1

            if self.failures >= 3 or self.probe:
                if not self.open_until or self.probe:
                    self.transitions += 1

                self.open_until = (
                    time.monotonic() + .05
                )

                self.probe = False
```

The educational breaker uses three consecutive observed failures and a 50 ms cooldown.

### **10.5 Circuit-breaker correctness limitation**

This implementation is deliberately simple and has an important concurrency limitation.

A successful operation admitted before the breaker opened can complete later and reset the breaker.

A production implementation should associate each admitted operation with a breaker generation or another ownership mechanism so that obsolete completions cannot incorrectly change the current state.

The current breaker also shares one state across all three logical dependencies.

Production breakers should generally be scoped according to meaningful dependency and failure-isolation boundaries.

### **10.6 Failure classification**

The structured parent records distinguish outcomes such as:

| Status         | Meaning                                           |
| -------------- | ------------------------------------------------- |
| `ok`           | All required dependency values validated          |
| `429`          | Admission rejection exhausted the retry policy    |
| `503`          | Transient HTTP failure exhausted the retry policy |
| `timeout`      | Socket operation timed out                        |
| `deadline`     | Logical deadline expired                          |
| `transport`    | Selected transport failure                        |
| `circuit_open` | Breaker denied an attempt                         |
| `validation`   | Deterministic response validation failed          |

A parent failure can coexist with successful individual dependency calls.

The parent status is not a complete enumeration of all sibling failures. Individual attempt records provide additional evidence.

## **11. Actual controlled HTTP performance experiments**

### **11.1 Experimental matrix**

Twenty-one actual local HTTP experiments were executed.

Each configuration was repeated three times, with 24 original parent operations per trial.

| Case | Configuration                                                 |
| ---- | ------------------------------------------------------------- |
| A    | Sequential dependencies, connection reuse                     |
| B    | Parallel dependencies, connection reuse                       |
| C    | Parallel dependencies, new connections                        |
| D    | Parallel dependencies, transient failures and retries         |
| E    | Parallel dependencies, eight parent workers                   |
| F    | Parallel dependencies, slow service and short deadline        |
| G    | Parallel dependencies, transient failures and circuit breaker |

Default settings:

- Two parent workers.
- Three dependencies per parent.
- Eight admitted server operations.
- Base dependency delay of 5 ms.
- Parent deadline of 500 ms.
- One retry where applicable.

Case F uses a 30 ms base service delay, a 15 ms parent deadline and no retries.

Case G enables the breaker and disables retries.

### **11.2 Actual experimental evidence**

Actual HTTP trials

# **21**

Original parent operations

# **504**

Validated successful operations

# **404**

Recorded dependency attempts

# **1,534**

The 100 unsuccessful parent operations primarily arise from deliberately injected timeout, overload and breaker experiments.

They are not evidence of a production service's failure rate.

### **11.3 Actual goodput**

Goodput is the number of fully validated parent operations per elapsed second.

| Case                   | Successful operations across 3 trials | Median goodput |
| ---------------------- | ------------------------------------- | -------------- |
| A — Sequential         | 72/72                                 | 12.10/s        |
| B — Parallel           | 72/72                                 | 30.38/s        |
| C — New connections    | 72/72                                 | 73.34/s        |
| D — Retries            | 72/72                                 | 25.92/s        |
| E — Higher concurrency | 70/72                                 | 85.30/s        |
| F — Short deadline     | 0/72                                  | 0.00/s         |
| G — Circuit breaker    | 46/72                                 | 24.55/s        |

0255075100ABCDEFG

These are actual local Python HTTP/1.1 measurements. They are not ASP.NET Core, gRPC, HTTP/2, HTTP/3 or production microservices benchmark results.

### **11.4 Actual latency measurements**

Median of three individual trial p99 values:

| Case | Median trial p99 |
| ---- | ---------------- |
| A    | 179.279 ms       |
| B    | 95.707 ms        |
| C    | 48.628 ms        |
| D    | 137.979 ms       |
| E    | 124.080 ms       |
| F    | 149.205 ms       |
| G    | 101.341 ms       |

0 ms50 ms100 ms150 ms200 msABCDEFG

Each trial contains only 24 parent operations. With nearest-rank percentile calculation, its p99 is effectively its maximum observed latency.

These results should not be interpreted as statistically robust production p99 estimates.

### **11.5 Sequential versus parallel execution**

\\[ Speedup=\frac{30.38}{12.10} \approx2.51 \\]

Parallel execution produced approximately 2.51 times the median goodput of sequential execution.

Median trial p99 reduction:

\\[ 1-\frac{95.707}{179.279} \approx46.6\\% \\]

This demonstrates the benefit of overlapping independent dependency work in the tested local architecture.

### **11.6 Unexpected result: new connections outperformed reuse**

Case C achieved higher measured goodput than Case B despite establishing many more connections.

| Metric                       | B — Reuse | C — New connections |
| ---------------------------- | --------- | ------------------- |
| Median goodput               | 30.38/s   | 73.34/s             |
| Median trial p99             | 95.707 ms | 48.628 ms           |
| Connections per trial        | 6         | 72                  |
| Successful parents per trial | 24        | 24                  |

020406080Sequential reuseParallel reuseParallel reconnect

This result deserves investigation rather than dismissal.

A plausible explanation is interaction between small HTTP response writes, TCP delayed acknowledgements and Nagle's algorithm on persistent connections. The fixture writes response headers and bodies separately, and connection reuse can expose different transport behavior.

However, no packet capture, TCP socket statistics or controlled TCP_NODELAY comparison was performed.

**The cause remains unverified.**

The experiment does not establish that reconnecting is generally faster than pooling. TLS, WAN latency and production server implementations would materially change the cost model.

### **11.7 Retry amplification experiment**

Case D:

| Metric                           | Actual total |
| -------------------------------- | ------------ |
| Original parent operations       | 72           |
| Successful parent operations     | 72           |
| Normal dependency calls required | 216          |
| Recorded attempts                | 261          |
| Additional attempts              | 45           |

\\[ Amplification=\frac{261}{216} \approx1.2083 \\]

The fault-injection policy increased dependency attempts by approximately 20.8%.

Median goodput reduction compared with Case B:

\\[ 1-\frac{25.92}{30.38} \approx14.7\\% \\]

Retries preserved successful completion in this particular deterministic transient-failure workload, at the cost of additional requests and latency.

### **11.8 Higher-concurrency experiment**

Case E increased parent concurrency from two to eight.

| Metric                           | Actual total across three trials |
| -------------------------------- | -------------------------------- |
| Original parents                 | 72                               |
| Successful parents               | 70                               |
| Dependency attempts              | 236                              |
| HTTP requests observed by server | 234                              |
| Server admission rejections      | 20                               |
| Parent deadline failures         | 2                                |

The higher-concurrency workload produced more goodput but also caused overload rejection and deadline failures.

Its individual trial goodput values were approximately 85.3, 40.4 and 93.0 operations/s.

The variability illustrates why a single short benchmark is insufficient for production capacity planning.

### **11.9 Deadline experiment**

Case F deliberately makes each dependency slower than the parent deadline.

Configured parent deadline

# **15 ms**

Observed median trial p99

# **149.2 ms**

**Parent outcome distribution**

● Timeout: 46● HTTP 429: 21● Deadline: 5

All 72 original parent operations failed. The observed deadline overshoot is a real limitation of the current laboratory.

Why did a 15 ms deadline produce substantially longer observed response times?

The implementation combines socket-operation timeouts, executor scheduling, connection establishment and waiting for all dependency futures. It does not forcibly terminate an entire parent operation at the exact deadline.

Furthermore, server-side processing continues briefly after a client abandons its wait.

This demonstrates the distinction between:

- A configured timeout.
- A logical deadline.
- Observed client response time.
- Actual remote work termination.

### **11.10 Circuit-breaker experiment**

Case G produced:

| Outcome               | Count |
| --------------------- | ----- |
| Successful parents    | 46    |
| HTTP 503 failures     | 14    |
| Circuit-open failures | 12    |
| Total                 | 72    |

Observed breaker transition counts across the three trials were 3, 2 and 0.

The result is scheduling-dependent because concurrent successes can reset the shared consecutive-failure counter.

The regression suite separately verifies the deterministic closed/open/half-open transition sequence.

### **11.11 Measurement definitions**

| Metric              | Actual measurement boundary                         |
| ------------------- | --------------------------------------------------- |
| Parent latency      | Start of parent execution through terminal handling |
| Dependency latency  | Individual HTTP attempt elapsed time                |
| Goodput             | Fully validated parent operations per second        |
| Throughput          | All terminal parent operations per second           |
| Connections         | Accepted server TCP connections                     |
| Active peak         | Maximum admitted dependency handlers                |
| Rejections          | Failed server admission attempts                    |
| Breaker transitions | Recorded educational breaker state changes          |
| Process resources   | Whole Python process interval                       |
| Financial effects   | Not implemented                                     |

The structured report includes per-parent records, per-attempt records, resource snapshots and server counters.

The parent and fixture run in the same Python process, so process resource measurements cannot independently attribute CPU or memory to each logical service.

Download the complete structured HTTP measurement report

## **12. Managed ASP.NET Core implementation**

### **12.1 Actual MicroLab project**

The new managed project targets .NET 8 using:

```xml
<Project Sdk="Microsoft.NET.Sdk.Web">
  <PropertyGroup>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
  </PropertyGroup>
</Project>
```

It requires no external NuGet dependencies.

The source is included in BankPerf v0.13 but could not be compiled or executed because the .NET executable was unavailable.

### **12.2 Managed architecture**

HTTP clientKestrel aggregate endpointSemaphore: 4 parentoperationsIHttpClientFactorySocketsHttpHandlerLocal dependency ALocal dependency BLocal dependency CValidate aggregate checksumHTTP response

The managed laboratory uses self-calls to endpoints within the same ASP.NET Core process.

It is not a separately deployed multi-process microservices environment.

### **12.3 Actual client registration**

```csharp
var builder =
    WebApplication.CreateBuilder(args);

builder.WebHost.UseUrls(
    "http://127.0.0.1:5087");

builder.Services
    .AddHttpClient("deps", c =>
    {
        c.BaseAddress =
            new Uri(
                "http://127.0.0.1:5087");

        c.Timeout =
            Timeout.InfiniteTimeSpan;
    })
    .ConfigurePrimaryHttpMessageHandler(() =>
        new SocketsHttpHandler
        {
            MaxConnectionsPerServer = 16,

            PooledConnectionLifetime =
                TimeSpan.FromMinutes(2)
        });

var app = builder.Build();

using var gate = new SemaphoreSlim(4);
```

### **12.4 Actual dependency endpoint**

```csharp
app.MapGet(
    "/dep/{d:int}/{id:int}",
    async (
        int d,
        int id,
        CancellationToken ct) =>
    {
        if (d < 0 || d > 2 ||
            id < 0 || id > 255)
        {
            return Results.BadRequest();
        }

        await Task.Delay(
            5 * (d + 1),
            ct);

        return Results.Ok(
            3 * id + d);
    });
```

### **12.5 Actual aggregation endpoint**

```csharp
app.MapGet(
    "/aggregate/{id:int}",
    async (
        int id,
        bool parallel,
        IHttpClientFactory factory,
        CancellationToken ct) =>
    {
        if (id < 0 || id > 255)
        {
            return Results.BadRequest();
        }

        if (!gate.Wait(0))
        {
            return Results.StatusCode(429);
        }

        try
        {
            using var budget =
                CancellationTokenSource
                    .CreateLinkedTokenSource(ct);

            budget.CancelAfter(
                TimeSpan.FromMilliseconds(500));

            using var client =
                factory.CreateClient("deps");

            async Task<int> Call(int d)
            {
                using var response =
                    await client.GetAsync(
                        $"/dep/{d}/{id}",
                        HttpCompletionOption
                            .ResponseHeadersRead,
                        budget.Token);

                response.EnsureSuccessStatusCode();

                var value =
                    await response.Content
                        .ReadFromJsonAsync<int>(
                            cancellationToken:
                                budget.Token);

                if (value != 3 * id + d)
                {
                    throw new InvalidDataException();
                }

                return value;
            }

            int sum = 0;

            if (parallel)
            {
                sum = (
                    await Task.WhenAll(
                        Enumerable.Range(0, 3)
                            .Select(Call))
                ).Sum();
            }
            else
            {
                for (int d = 0; d < 3; d++)
                {
                    sum += await Call(d);
                }
            }

            return Results.Ok(
                new { id, checksum = sum });
        }
        catch (OperationCanceledException)
        {
            return Results.StatusCode(504);
        }
        catch (HttpRequestException)
        {
            return Results.StatusCode(502);
        }
        finally
        {
            gate.Release();
        }
    });

app.Run();
```

This implementation includes bounded parent admission, HTTP connection reuse, sequential and parallel dependency execution, response validation and cooperative cancellation.

It does not yet include the complete retry and circuit-breaker functionality of the Python laboratory.

Unexpected validation and serialization exceptions also require more comprehensive structured handling.

### **12.6 Expected source-derived response**

For:

```http
GET /aggregate/10?parallel=true
```

Expected dependency values:

\\[ 30+31+32=93 \\]

Expected response:

```json
{
  "id": 10,
  "checksum": 93
}
```

This is an expected result derived from the source, not an observed managed HTTP response.

### **12.7 Representative .NET resilience integration**

A production-oriented alternative is the .NET HTTP resilience library.

```csharp
builder.Services
    .AddHttpClient("account-service")
    .AddStandardResilienceHandler();
```

This requires the appropriate `Microsoft.Extensions.Http.Resilience` package.

The standard handler provides a configurable resilience pipeline. Its default policies must be reviewed carefully, especially retry behavior for unsafe or non-idempotent operations.

For payment submission, explicitly establish durable idempotency before enabling retries.

This integration example is not part of the compiled or executed evidence.

### **12.8 BenchmarkDotNet example**

```csharp
using BenchmarkDotNet.Attributes;

[MemoryDiagnoser]
public class FanOutBenchmarks
{
    [Benchmark(Baseline = true)]
    public async Task<int> Sequential()
    {
        int a = await Dependency(1);
        int b = await Dependency(2);
        int c = await Dependency(3);

        return a + b + c;
    }

    [Benchmark]
    public async Task<int> Parallel()
    {
        var results = await Task.WhenAll(
            Dependency(1),
            Dependency(2),
            Dependency(3));

        return results.Sum();
    }

    private static async Task<int> Dependency(
        int value)
    {
        await Task.Delay(5);
        return value;
    }
}
```

This measures simulated asynchronous coordination, not actual HTTP performance.

A separate HTTP workload generator is needed to measure transport, server and dependency behavior.

## **13. Observability, diagnostics and practical laboratories**

### **13.1 Distributed observability architecture**

GatewayOpenTelemetry CollectorPayment APIDependency servicesDatabase and messagingMetrics backendTrace backendLog backendPerformance investigation

Metrics identify trends and saturation.

Traces reveal execution paths and dependency relationships.

Logs provide event details, failure context and operational evidence.

### **13.2 Distributed trace critical path**

Illustrative distributed trace. Child spans overlap; their durations must not simply be summed to calculate parent latency.

### **13.3 OpenTelemetry instrumentation**

Representative ASP.NET Core setup:

```csharp
builder.Services.AddOpenTelemetry()
    .WithTracing(tracing =>
    {
        tracing
            .AddAspNetCoreInstrumentation()
            .AddHttpClientInstrumentation()
            .AddOtlpExporter();
    })
    .WithMetrics(metrics =>
    {
        metrics
            .AddAspNetCoreInstrumentation()
            .AddHttpClientInstrumentation()
            .AddRuntimeInstrumentation()
            .AddOtlpExporter();
    });
```

Appropriate OpenTelemetry NuGet packages and collector configuration are required.

This example was not executed.

### **13.4 Custom application metrics**

```csharp
using System.Diagnostics.Metrics;

static readonly Meter Meter =
    new("Banking.Payments");

static readonly Counter<long> Completed =
    Meter.CreateCounter<long>(
        "payments.completed");

static readonly Histogram<double> Duration =
    Meter.CreateHistogram<double>(
        "payments.duration",
        unit: "ms");
```

Record business completion only after the defined authoritative operation succeeds.

Avoid high-cardinality metric attributes such as account IDs, payment IDs and raw URLs.

### **13.5 Essential API metrics**

| Metric                   | Diagnostic purpose             |
| ------------------------ | ------------------------------ |
| Request arrival rate     | Offered workload               |
| Validated goodput        | Useful completed work          |
| HTTP status distribution | Failure and rejection behavior |
| Response latency         | User-facing performance        |
| Active requests          | Concurrency                    |
| Queue depth              | Admission pressure             |
| Dependency duration      | Remote bottlenecks             |
| Connection pool wait     | Transport capacity             |
| Retry rate               | Failure amplification          |
| Breaker state            | Dependency protection          |
| Deadline exceeded        | Budget violations              |
| GC allocation rate       | Managed memory pressure        |
| Database pool wait       | Downstream capacity            |
| Outbox age               | Asynchronous publication delay |

### **13.6 .NET diagnostics**

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime,System.Net.Http
```

```bash
dotnet-trace collect \
  --process-id <PID> \
  --duration 00:00:30
```

Investigate:

- Thread-pool queue length.
- Thread-pool thread count.
- Managed allocation rate.
- GC collections.
- HTTP request duration.
- Active HTTP requests.
- Connection behavior.
- Exceptions.

Counter names and instrumentation availability vary across runtime releases.

### **13.7 Operating-system networking diagnostics**

```bash
ss -tinp

ss -s

pidstat -p <PID> 1

vmstat 1

nstat -az
```

For the unexpected connection-reuse result, a useful next investigation is a controlled packet capture:

```bash
sudo tcpdump \
  -i lo \
  -nn \
  tcp port 5087
```

Use only an isolated laboratory and avoid capturing sensitive production payloads.

Inspect request and response timing, packet segmentation, acknowledgement behavior and connection establishment.

No such packet capture was executed in this lesson.

### **13.8 Lab A — Reproduce BankPerf v0.13**

```bash
unzip bankperf_v13.zip -d bankperf_v13

cd bankperf_v13

python -m unittest discover -v

python micro_lab.py > micro-local.json
```

The inherited package requires Python 3.11 or later for its structured asynchronous concurrency features.

### **13.9 Lab B — Sequential versus parallel HTTP**

```python
from micro_lab import trial

for parallel in [False, True]:
    result = trial(
        n=24,
        workers=2,
        parallel=parallel,
        reuse=True
    )

    print(
        parallel,
        result["success"],
        result["checksum"],
        result["goodput"],
        result["latency"]
    )
```

For a fully successful 24-operation trial, the expected checksum is 2,556.

### **13.10 Lab C — Connection reuse**

```python
from micro_lab import trial

for reuse in [True, False]:
    result = trial(
        n=24,
        workers=2,
        parallel=True,
        reuse=reuse
    )

    print(
        reuse,
        result["goodput"],
        result["server"]["connections"],
        result["latency"]
    )
```

Extend this laboratory by controlling TCP_NODELAY on both client and server sockets.

That extension is proposed, not implemented in the recorded benchmark.

### **13.11 Lab D — Concurrency saturation**

```python
from micro_lab import trial

for workers in [1, 2, 4, 8]:
    result = trial(
        n=48,
        workers=workers,
        parallel=True
    )

    print(
        workers,
        result["success"],
        result["goodput"],
        result["server"]["peak"],
        result["server"]["rejected"]
    )
```

Expected qualitative behavior:

Increasing concurrency can improve throughput until the limiting resource saturates. Beyond that point, rejection, queueing and retry overhead may dominate.

The full four-point sweep is proposed; only selected concurrency configurations were executed in the recorded experiments.

### **13.12 Lab E — Deadline violations**

```python
from micro_lab import trial

result = trial(
    n=12,
    parallel=True,
    delay=.03,
    deadline=.015,
    retries=0
)

for row in result["rows"]:
    print(
        row["id"],
        row["status"],
        row["elapsed_s"]
    )
```

Compare observed elapsed time with the configured deadline.

Do not assert that all observed latencies must be below the deadline; the current implementation does not provide that guarantee.

### **13.13 Lab F — Circuit-breaker behavior**

```python
import time
from micro_lab import Breaker

breaker = Breaker()

for _ in range(3):
    assert breaker.enter()
    breaker.finish(False)

assert not breaker.enter()

time.sleep(.06)

assert breaker.enter()
assert not breaker.enter()

breaker.finish(True)

assert breaker.enter()
```

This deterministic transition scenario was included in the executed regression suite.

### **13.14 Lab G — Managed HTTP validation**

On a compatible .NET development environment:

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

Validate the inherited managed projects:

```bash
for project in \
    RuntimeLab GcLab AsyncLab HttpLab \
    EfLab AdoLab RedisLab MessagingLab MicroLab
do
    dotnet build "$project" -c Release || exit 1
done
```

Run the new laboratory:

```bash
dotnet run --project MicroLab -c Release
```

From another terminal:

```bash
curl 'http://127.0.0.1:5087/aggregate/10?parallel=false'
```

```bash
curl 'http://127.0.0.1:5087/aggregate/10?parallel=true'
```

All nine managed projects remain unverified in the current environment.

### **13.15 Complete regression evidence**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 125 tests in 20.652s

OK
```

Final regression:

```plaintext
----------------------------------------------------------------------
Ran 135 tests in 22.520s

OK
```

| New test          | Actual validated behavior                      |
| ----------------- | ---------------------------------------------- |
| `test_bounds`     | Configuration bounds                           |
| `test_validation` | Invalid deterministic response rejection       |
| `test_sequential` | Sequential HTTP completion and checksum        |
| `test_parallel`   | Parallel HTTP completion and attempt count     |
| `test_retries`    | Transient failure recovery                     |
| `test_failure`    | Failure without retry                          |
| `test_timeout`    | Timeout workload failure                       |
| `test_capacity`   | Server admission concurrency bound and cleanup |
| `test_breaker`    | Deterministic breaker transitions              |
| `test_reuse`      | New-connection accounting                      |

**Complete regression passed**

**135/135**

125 inherited tests10 new tests

Supporting evidence: Inherited baseline · Complete regression · Reproduction instructions.

## **14. Enterprise banking microservices performance engineering**

### **14.1 Payment processing architecture**

Banking clientAPI gatewayAuthentication andadmissionPayment orchestrationAccount validationFraud evaluationCurrency and reference dataRedis and account databaseRisk engineReference databaseAuthoritative ledgertransactionDurable operation receiptTransactional outboxMessage brokerSettlementNotificationsReconciliation

The authoritative ledger transaction must enforce financial invariants independently of earlier remote validation.

An account balance retrieved during pre-validation may become stale before the payment commits.

### **14.2 Time-of-check versus time-of-use**

Ledger databasePayment BPayment ALedger databasePayment BPayment ARead balance 100Read balance 100Request debit 80CommitRequest debit 80Reject insufficient balance

The initial reads cannot authorize both debits.

The database transaction must enforce the final balance and concurrency conditions.

Performance optimization must not move critical financial validation outside its required consistency boundary.

### **14.3 Idempotent payment API**

Example request:

```http
POST /payments
Idempotency-Key: payment-100001
Content-Type: application/json
```

```json
{
  "sourceAccount": "account-1001",
  "destinationAccount": "account-2001",
  "amountMinor": 12500,
  "currency": "SGD"
}
```

The authoritative service should persist the operation identity, payload identity and financial result atomically with the transaction.

Repeated requests with the same identity and same payload can return the existing result.

Repeated requests with the same identity but different payloads should be rejected according to the API contract.

### **14.4 Unknown transaction outcome**

LedgerPayment APIClientLedgerPayment APIClientSubmit paymentCommit transactionCommit successfulResponse lostRetry same operation identityResolve durable receiptExisting committed resultReturn existing result

The correct retry behavior depends on the durable operation identity, not on assuming that a lost response means the transaction failed.

### **14.5 Illustrative banking capacity calculation**

Suppose the system receives 2,000 payment requests/s.

Each payment requires:

| Dependency     | Mean service time | Calls per payment |
| -------------- | ----------------- | ----------------- |
| Account        | 20 ms             | 1                 |
| Fraud          | 50 ms             | 1                 |
| Reference data | 5 ms              | 1                 |
| Ledger         | 25 ms             | 1                 |

Idealized average concurrency:

\\[ L\_{account}=2000(0.020)=40 \\]

\\[ L\_{fraud}=2000(0.050)=100 \\]

\\[ L\_{reference}=2000(0.005)=10 \\]

\\[ L\_{ledger}=2000(0.025)=50 \\]

These are average outstanding-operation estimates, not sufficient production pool-size recommendations.

Tail latency, variability, retries and resource headroom must also be considered.

### **14.6 Interactive downstream capacity model**

The following calculator assumes one downstream connection is occupied for the entire mean dependency service interval.

iframe

### **14.7 Cache failure and database amplification**

Suppose an account service receives 10,000 requests/s with a Redis hit ratio of 95%.

Normal database request rate:

\\[ 10000(1-0.95)=500/s \\]

If the cache becomes unavailable:

\\[ DatabaseDemand=10000/s \\]

The database demand increases by a factor of 20.

03K6K9K12K95% cache hit80% cache hit50% cache hitCache unavailable

This connects directly to Lesson 69.

A cache fallback must protect the database rather than forwarding unlimited failed cache requests downstream.

### **14.8 Banking workload isolation**

| Workload           | Primary performance objective                 |
| ------------------ | --------------------------------------------- |
| Payment initiation | Correctness and low tail latency              |
| Account inquiry    | High read throughput                          |
| Fraud evaluation   | Bounded decision latency                      |
| Settlement         | Durable processing throughput                 |
| Reconciliation     | Completeness and predictable batch completion |
| Notifications      | Independent failure isolation                 |
| Historical replay  | Strict resource budgeting                     |

### **14.9 Degraded service policy**

| Dependency failure             | Potential response                                 |
| ------------------------------ | -------------------------------------------------- |
| Marketing recommendations      | Omit optional section                              |
| Noncritical notification       | Persist outbox and continue                        |
| Reference data cache           | Use eligible validated fallback                    |
| Authoritative balance database | Fail or return explicitly permitted stale view     |
| Fraud decision service         | Apply approved risk policy; do not silently bypass |
| Ledger transaction             | Resolve outcome before retry                       |
| Message broker                 | Preserve committed outbox records                  |

Degraded operation is a business policy as much as a technical resilience mechanism.

### **14.10 Graceful shutdown**

ServingStopAdmissionDrainRequestsFlushCancelResolveUnknownOutcomesCloseConnectionsShutdown requestedOutstanding workcompletedShutdown deadlineexceeded

For banking services, graceful shutdown must preserve durable operation identity and recoverability of uncertain transactions.

## **15. Production runbooks, engineering decisions and technical debt**

### **15.1 Runbook — API latency incident**

| Step | Investigation                                           |
| ---- | ------------------------------------------------------- |
| 1    | Identify affected endpoints and customer impact         |
| 2    | Compare arrival rate, goodput and error rate            |
| 3    | Inspect p50, p95, p99 and timeout distributions         |
| 4    | Locate the critical dependency path                     |
| 5    | Inspect connection-pool waiting                         |
| 6    | Inspect application CPU, GC and thread-pool activity    |
| 7    | Inspect database waits and transaction latency          |
| 8    | Inspect cache hit ratio and broker backlog              |
| 9    | Inspect retries, breaker state and admission rejections |
| 10   | Apply bounded remediation and verify correctness        |

### **15.2 Diagnostic decision tree**

API latency increasesLocal CPU saturated?Profile CPU and allocationDependency latencyincreased?Database bottleneck?Database capacity and queryanalysisNetwork pool and remoteservice analysisQueueing increased?Admission and concurrencyanalysisTrace scheduling andtelemetry gapsControlled remediationValidate goodput andfinancial outcomesYesNoYesYesNoNoYesNo

### **15.3 Runbook — connection-pool exhaustion**

Investigate connection reuse, response-body disposal, request duration, destination cardinality, connection limits, HTTP protocol version, DNS behavior and downstream saturation.

Do not immediately increase the connection limit.

A larger connection pool can simply transfer queueing pressure to the downstream service.

### **15.4 Runbook — retry storm**

1. Identify the dependency causing failures.
2. Measure original operations separately from attempts.
3. Restrict retry concurrency and budgets.
4. Disable unsafe retries where necessary.
5. Protect authoritative databases.
6. Resolve uncertain financial outcomes.
7. Restore traffic gradually while measuring goodput.

### **15.5 Runbook — unexpected benchmark results**

The connection-reuse anomaly in this lesson provides a practical example.

| Investigation                     | Purpose                                 |
| --------------------------------- | --------------------------------------- |
| Repeat trials                     | Confirm reproducibility                 |
| Randomize trial order             | Reduce temporal bias                    |
| Inspect raw latency distributions | Identify repeated delay patterns        |
| Capture loopback packets          | Examine transport behavior              |
| Control TCP_NODELAY               | Test Nagle-related hypothesis           |
| Combine response writes           | Test framing/write interaction          |
| Compare server implementations    | Isolate fixture-specific effects        |
| Introduce TLS and network delay   | Evaluate generalization                 |
| Measure CPU and connections       | Compare resource cost, not only latency |

An observed correlation is not sufficient to establish a transport-level root cause.

### **15.6 Engineering decision matrix**

| Requirement                   | Candidate approach   | Trade-off                        |
| ----------------------------- | -------------------- | -------------------------------- |
| Independent dependency calls  | Parallel fan-out     | Higher simultaneous demand       |
| Dependent business operations | Sequential execution | Accumulated latency              |
| Frequent service calls        | Connection pooling   | Connection lifetime management   |
| Compact typed contracts       | gRPC                 | Schema and tooling requirements  |
| Public API interoperability   | REST/JSON            | Potential serialization overhead |
| Large responses               | Streaming            | Longer resource occupancy        |
| Dependency protection         | Circuit breaker      | Temporary rejection              |
| Resource isolation            | Bulkhead             | Capacity fragmentation           |
| Burst control                 | Token bucket         | Admission rejection              |
| Outstanding-work control      | Concurrency limiter  | Queueing or rejection            |
| Safe transient recovery       | Bounded retry        | Additional load                  |
| Read-tail reduction           | Selective hedging    | Duplicate work                   |
| Financial correctness         | Durable idempotency  | Transaction overhead             |
| Asynchronous side effects     | Transactional outbox | Publication lag                  |
| Deep performance analysis     | Distributed tracing  | Telemetry overhead               |

### **15.7 Architecture decision records**

Continuing from ADR-PERF-194:

| ADR          | Decision                                       |
| ------------ | ---------------------------------------------- |
| ADR-PERF-195 | Extend the actual BankPerf v0.12 archive       |
| ADR-PERF-196 | Preserve all 117 inherited files               |
| ADR-PERF-197 | Execute the inherited regression baseline      |
| ADR-PERF-198 | Use actual local HTTP/1.1 communication        |
| ADR-PERF-199 | Bind fixture exclusively to IPv4 loopback      |
| ADR-PERF-200 | Use three deterministic logical dependencies   |
| ADR-PERF-201 | Validate every successful dependency response  |
| ADR-PERF-202 | Validate independent aggregate checksums       |
| ADR-PERF-203 | Bound parent and dependency worker counts      |
| ADR-PERF-204 | Implement server admission rejection           |
| ADR-PERF-205 | Compare sequential and parallel execution      |
| ADR-PERF-206 | Compare reuse and reconnect behavior           |
| ADR-PERF-207 | Inject deterministic transient failures        |
| ADR-PERF-208 | Apply bounded retry attempts                   |
| ADR-PERF-209 | Use monotonic parent deadline accounting       |
| ADR-PERF-210 | Implement educational breaker transitions      |
| ADR-PERF-211 | Record parent and dependency measurements      |
| ADR-PERF-212 | Preserve actual deadline overshoot evidence    |
| ADR-PERF-213 | Provide uncompiled managed HTTP source         |
| ADR-PERF-214 | Avoid claiming unmeasured protocol performance |

### **15.8 Risk register**

| Risk                             | Severity | Mitigation                         |
| -------------------------------- | -------- | ---------------------------------- |
| Duplicate financial operation    | Critical | Durable operation identity         |
| Unknown commit outcome           | Critical | Authoritative receipt resolution   |
| Stale account validation         | Critical | Transactional revalidation         |
| Retry amplification              | High     | Shared retry budgets               |
| Dependency saturation            | High     | Admission and bulkheads            |
| Deadline overshoot               | High     | End-to-end deadline enforcement    |
| Unbounded connection handlers    | High     | Connection admission limits        |
| Circuit-breaker race             | High     | Generation-aware ownership         |
| Cache failure amplification      | High     | Database fallback protection       |
| Unverified managed code          | High     | Build and integration validation   |
| Misinterpreted benchmark anomaly | High     | Controlled transport investigation |
| Sensitive telemetry              | High     | Redaction and attribute policies   |

### **15.9 Technical debt**

Continuing from PERF-TD369:

| ID         | Outstanding capability                                     |
| ---------- | ---------------------------------------------------------- |
| PERF-TD370 | Resolve inherited managed compilation                      |
| PERF-TD371 | Compile and execute MicroLab                               |
| PERF-TD372 | Independently enumerate .NET targeting packs               |
| PERF-TD373 | Validate actual Redis integration                          |
| PERF-TD374 | Validate actual distributed messaging brokers              |
| PERF-TD375 | Deploy separate microservice processes                     |
| PERF-TD376 | Implement actual HTTP gateway fixture                      |
| PERF-TD377 | Implement HTTP/2 experiments                               |
| PERF-TD378 | Implement HTTP/3 and QUIC experiments                      |
| PERF-TD379 | Implement gRPC integration experiments                     |
| PERF-TD380 | Add TLS and mutual TLS comparisons                         |
| PERF-TD381 | Add controlled TCP_NODELAY comparison                      |
| PERF-TD382 | Investigate connection-reuse anomaly                       |
| PERF-TD383 | Add packet-level transport evidence                        |
| PERF-TD384 | Implement strict connection-handler admission              |
| PERF-TD385 | Enforce absolute parent deadlines                          |
| PERF-TD386 | Add fail-fast sibling cancellation                         |
| PERF-TD387 | Propagate deadlines to remote handlers                     |
| PERF-TD388 | Add retry jitter                                           |
| PERF-TD389 | Support Retry-After                                        |
| PERF-TD390 | Implement shared retry budgets                             |
| PERF-TD391 | Add generation-aware circuit-breaker state                 |
| PERF-TD392 | Isolate breaker state by dependency                        |
| PERF-TD393 | Implement adaptive concurrency                             |
| PERF-TD394 | Add token-bucket admission                                 |
| PERF-TD395 | Add controlled open-loop offered load                      |
| PERF-TD396 | Record explicit executor queue latency                     |
| PERF-TD397 | Add independent per-service CPU accounting                 |
| PERF-TD398 | Add managed allocation and GC measurements                 |
| PERF-TD399 | Implement comprehensive graceful shutdown                  |
| PERF-TD400 | Add dedicated shutdown and cancellation regressions        |
| PERF-TD401 | Add unavailable-runtime and subprocess regression coverage |
| PERF-TD402 | Add durable financial effects                              |
| PERF-TD403 | Integrate authoritative ledger and outbox                  |
| PERF-TD404 | Add randomized trial order and warm-up                     |
| PERF-TD405 | Add statistically supported performance gates              |
| PERF-TD406 | Add actual distributed tracing                             |
| PERF-TD407 | Add upstream source checkout and version pinning           |

### **15.10 Explicit implementation limitations**

| Area                      | Actual status                                        |
| ------------------------- | ---------------------------------------------------- |
| Inherited package         | Verified and preserved                               |
| Python regression         | 135 tests passed                                     |
| Actual HTTP transport     | Executed                                             |
| Protocol                  | HTTP/1.1 over IPv4 loopback                          |
| Parent coordinator        | Local Python execution                               |
| Dependency topology       | Three endpoints in one fixture server                |
| Business processing       | Simulated delays and deterministic arithmetic        |
| Financial transactions    | Not implemented                                      |
| Managed execution         | Unavailable                                          |
| HTTP/2, HTTP/3 and gRPC   | Not measured                                         |
| TLS                       | Not measured                                         |
| Deadline propagation      | Client-side budget accounting only                   |
| Cancellation              | No fail-fast sibling termination                     |
| Server connection threads | Not independently bounded                            |
| Circuit breaker           | Simplified, concurrency limitations remain           |
| Graceful shutdown         | Local fixture cleanup, not production drain protocol |
| Queue latency             | Not independently decomposed                         |
| Resource accounting       | Whole-process measurements                           |
| Benchmark design          | Short fixed-order closed-loop trials                 |
| Source investigation      | No upstream checkout                                 |
| Distributed tracing       | Illustrative configuration only                      |

The first combined benchmark and regression command exceeded its tool execution timeout. The measurement report had already been written successfully, but the regression run was incomplete. I reran the complete regression suite separately and obtained the verified 135-test result.

The timeout experiments also emitted connection-reset diagnostics when clients disconnected. These were not silently removed from the experimental interpretation.

I selected the workload sizes, dependency delays, concurrency limits, retry policies, breaker thresholds and .NET 8 target for reproducibility. They are educational configuration choices, not validated production recommendations.

The full requested production-grade deadline propagation, managed execution, distributed tracing, separate microservice deployment and financial-effect validation remain incomplete.

## **16. References, engineering summary and next milestone**

### **16.1 Technical references**

| Subject                 | Reference                                                                                                                                             |
| ----------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| HTTP semantics          | [RFC 9110](https://www.rfc-editor.org/rfc/rfc9110?utm_source=chatgpt.com)                                                                             |
| HTTP/1.1                | [RFC 9112](https://www.rfc-editor.org/rfc/rfc9112?utm_source=chatgpt.com)                                                                             |
| HTTP/2                  | [RFC 9113](https://www.rfc-editor.org/rfc/rfc9113?utm_source=chatgpt.com)                                                                             |
| HTTP/3                  | [RFC 9114](https://www.rfc-editor.org/rfc/rfc9114?utm_source=chatgpt.com)                                                                             |
| QUIC                    | [RFC 9000](https://www.rfc-editor.org/rfc/rfc9000?utm_source=chatgpt.com)                                                                             |
| HPACK                   | [RFC 7541](https://www.rfc-editor.org/rfc/rfc7541?utm_source=chatgpt.com)                                                                             |
| QPACK                   | [RFC 9204](https://www.rfc-editor.org/rfc/rfc9204?utm_source=chatgpt.com)                                                                             |
| HttpClient              | [Microsoft HttpClient guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines?utm_source=chatgpt.com) |
| IHttpClientFactory      | [Microsoft documentation](https://learn.microsoft.com/en-us/dotnet/core/extensions/httpclient-factory?utm_source=chatgpt.com)                         |
| HTTP resilience         | [Microsoft HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience?utm_source=chatgpt.com)                          |
| gRPC                    | [gRPC documentation](https://grpc.io/docs/?utm_source=chatgpt.com)                                                                                    |
| ASP.NET Core            | [Microsoft ASP.NET Core documentation](https://learn.microsoft.com/en-us/aspnet/core/?utm_source=chatgpt.com)                                         |
| OpenTelemetry           | [OpenTelemetry documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                                  |
| Distributed reliability | [Google SRE books](https://sre.google/books/?utm_source=chatgpt.com)                                                                                  |
| Benchmarking            | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                |

These references are supplied for further investigation and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                 | Engineering implication                        |
| ----------------------------------------- | ---------------------------------------------- |
| Remote calls are expensive abstractions   | Account for transport and failure boundaries   |
| Parallelism changes the critical path     | It also increases concurrent demand            |
| Fan-out amplifies tail latency            | Minimize mandatory dependencies                |
| Connection reuse usually amortizes setup  | Investigate actual protocol behavior           |
| Rate and concurrency are different        | Protect both arrival and outstanding work      |
| Timeouts do not guarantee termination     | Establish cancellation and ownership contracts |
| Retries multiply resource demand          | Bound attempts across the service chain        |
| Circuit breakers are state machines       | Concurrent completion ownership matters        |
| Cache fallback can overload databases     | Protect downstream capacity                    |
| HTTP success is not financial correctness | Validate durable business effects              |
| Asynchronous processing moves work        | It does not remove processing cost             |
| Distributed traces reveal critical paths  | Do not sum overlapping span durations          |
| Synthetic experiments have limited scope  | Separate measured facts from inference         |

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

Lesson 63 — .NET Runtime & CLR Internals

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

**BankPerf v0.14 — Next**

Container & Kubernetes Performance

### **16.4 Remaining Phase 05 lessons**

| Lesson | Topic                              | BankPerf |
| ------ | ---------------------------------- | -------- |
| 72     | Container & Kubernetes Performance | v0.14    |
| 73     | Distributed Tracing & Profiling    | v0.15    |
| 74     | End-to-End Performance Capstone    | v1.0     |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **68.27%**

71 of 104 lessons

Phase 05 coverage

# **81.25%**

13 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

13/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

33 lessons remaining. Curriculum coverage is not an independent assessment of mastery.

# **Next lesson — Lesson 72: Container & Kubernetes Performance**

Lesson 72 moves from application-level performance into containerized execution, Linux resource isolation, Kubernetes scheduling, networking and autoscaling.

### **Proposed BankPerf v0.14 architecture**

Kubernetes ingressServicePayment pod APayment pod BContainer runtimeLinux namespacescgroups v2CPU quota and throttlingMemory limits and OOMI/O resource controlsDependency servicesMetrics and autoscaling

### **Complete Lesson 72 prompt**

Start Lesson 72 — Container & Kubernetes Performance.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Linux container architecture, OCI specifications, container images, image layers, overlay filesystems, containerd, runc, CRI-O, Docker, Linux namespaces, PID namespaces, network namespaces, mount namespaces, user namespaces, capabilities, seccomp and container isolation.

Include cgroups v1 and v2, CPU shares and weights, CPU quotas, CFS bandwidth control, CPU throttling, cpuset, CPU affinity, NUMA, memory accounting, memory.high, memory.max, memory.events, page cache, memory pressure, swap, OOM killing, process limits, I/O controllers and Pressure Stall Information.

Include Kubernetes control-plane architecture, API server, etcd, scheduler, controller manager, kubelet, container runtime, pods, deployments, replica sets, services, endpoints, EndpointSlices, resource requests, resource limits, QoS classes, scheduling, bin packing, eviction, priority, preemption and node resource reservations.

Include Kubernetes networking, CNI, veth pairs, bridges, routing, NAT, conntrack, kube-proxy, iptables, IPVS, eBPF-based networking, DNS, CoreDNS, ingress, Gateway API, service meshes, network policies, connection tracking and cross-node communication.

Include Kubernetes storage performance, ephemeral storage, overlay filesystem overhead, persistent volumes, CSI, network-attached storage, storage latency, IOPS, throughput, filesystem caching and database workload considerations.

Include containerized .NET runtime behavior, CPU detection, GC heap sizing, server GC, thread-pool behavior, memory limits, allocation pressure, startup performance, readiness probes, liveness probes, startup probes, termination grace periods, connection draining and graceful shutdown.

Include Horizontal Pod Autoscaler, Vertical Pod Autoscaler, cluster autoscaling, event-driven autoscaling, KEDA, stabilization windows, scaling lag, custom metrics, queue-based scaling, CPU-based scaling, capacity headroom and autoscaling feedback loops.

Include mathematical models for CPU quotas, throttling, CPU service demand, memory working sets, pod density, node capacity, scheduling constraints, resource fragmentation, container startup, network overhead, queueing, scaling efficiency, autoscaling delay, backlog growth and recovery.

Correlate container and Kubernetes performance with Lessons 59–71, including operating-system scheduling, CPU caches, network I/O, CLR, garbage collection, async execution, ASP.NET Core, EF Core, connection pooling, Redis, messaging and microservices performance.

Implement BankPerf v0.13 to v0.14 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–71, unavailable Redis and distributed broker validation, the observed HTTP connection-reuse anomaly and incomplete absolute deadline enforcement.

Detect actual Linux capabilities, cgroup version, cgroup mounts, process cgroup membership, CPU quota, CPU weight, cpuset, memory limits, memory events, I/O statistics, PSI, namespace information, container runtime availability, Kubernetes tooling, cluster access and diagnostic capabilities.

Implement a read-only container resource observability laboratory using actual accessible procfs and cgroup data. Correctly distinguish process, cgroup, host and container resource boundaries.

Implement bounded CPU, memory and I/O workload experiments where supported. Measure actual elapsed time, CPU time, resource usage, cgroup counter deltas, throttling, memory pressure, faults, I/O and PSI where available.

Do not modify host cgroup configuration, create privileged containers, change Kubernetes clusters or intentionally trigger host OOM conditions. Use conservative workload limits and explicitly document unavailable capabilities.

Implement deterministic Kubernetes resource scheduling, capacity planning and autoscaling models. Clearly distinguish simulations from actual Kubernetes scheduler and autoscaler behavior.

Provide reproducible Dockerfiles, Kubernetes deployment manifests, resource requests and limits, health probes, graceful shutdown configuration, HPA examples and monitoring configurations for the BankPerf application.

Where an isolated compatible container or Kubernetes environment is actually available, execute controlled containerized application experiments. Otherwise provide reproducible configuration and execute supported local Linux laboratories only.

Do not fabricate Docker, Kubernetes, container isolation, CPU throttling, managed runtime, cluster scheduling, autoscaling or distributed network measurements.

Implement meaningful regression tests covering cgroup parsing, unlimited resource values, missing files, malformed counters, resource delta calculations, counter resets, CPU quota calculations, memory accounting, workload bounds, scheduling constraints, autoscaling behavior, capability detection and inherited compatibility.

Execute the complete inherited and new regression suite. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Include representative Linux kernel, cgroups, containerd, runc, Kubernetes scheduler, kubelet and autoscaler source-code investigation, architecture diagrams, resource accounting diagrams, scheduling diagrams, mathematical calculations, Python implementations, C# container configuration examples, Prometheus, Grafana, OpenTelemetry, kubectl, crictl and operating-system diagnostics.

Include enterprise banking scenarios for payment service deployment, CPU throttling, memory pressure, connection-pool multiplication across replicas, Redis and database saturation, messaging consumer scaling, pod eviction, rolling deployments, disruption budgets, node failure, availability zones, resource isolation and financial transaction correctness during shutdown.

Include practical laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankPerf v0.14 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 72 — Container & Kubernetes Performance&#x20;

**Lesson 71 completed at the curriculum level.** BankPerf v0.13 preserves all 117 inherited files, passes all 135 Python regression tests and records 21 actual local HTTP experiments covering 504 parent operations and 1,534 dependency attempts.

The connection-reuse anomaly, deadline overshoot, managed execution and production-grade distributed resilience validation remain explicit engineering follow-up items.
