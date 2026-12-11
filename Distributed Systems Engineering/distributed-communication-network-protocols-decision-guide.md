# Distributed Communication & Network Protocols Decision Guide

**Phase 03 — Distributed Systems Engineering Handbook | Guide 02 | Proposed ADR-DS-002**  
Baseline: C# 14, .NET 10, ASP.NET Core 10, SQL Server 2022 (compatibility 160), Redis.  
Audience: backend engineers, architects, database engineers, SRE and security reviewers.

> Network delivery is not financial completion. A transport acknowledgement, HTTP response, broker acknowledgement and durable business receipt establish different facts.

**Scope and status.** This is a reference design and reproducible laboratory manual, not a certified banking system. Examples use synthetic SGD minor units, a fixed trusted laboratory tenant, disposable infrastructure and loopback-only development endpoints. No real payment rails, production authentication, broker deployment or HA failover are supplied. Labs are intended to be executed in sequence; optional protocol demonstrations are separate projects. No runtime measurements are claimed. Read [Guide 01 — Fundamentals](distributed-systems-fundamentals-decision-guide.md), [Backend API Design](backend-api-design-architecture-decision-guide.md), [Transactions](backend-application-transaction-management-decision-guide.md), [Resilience](backend-performance-resilience-decision-guide.md) and [Backend Capstone](backend-enterprise-reference-architecture-decision-guide.md) alongside this guide.

## 01. Core principles and mental models

### 1.1 Communication is a contract between independently failing processes

A remote call is not a local method call. Its execution may involve DNS resolution, connection acquisition, routing, encryption, proxy queues, serialization, server admission, application work, database commitment and response transfer. Each stage introduces independent latency and failure modes. The client may lose the response after the server committed. Cancellation can stop waiting without undoing work. A successful TCP write can mean bytes were accepted by the local kernel, not that a peer application read them.

| Fallacy | Reality | Engineering response |
|---|---|---|
| Network is reliable | Loss, resets, partitions, duplicate application attempts | Explicit failure states and durable identity |
| Latency is zero | Propagation, serialization and queueing | End-to-end deadlines and percentile budgets |
| Bandwidth is infinite | Shared bottlenecks and congestion | Bounded payloads, streaming and flow control |
| Network is secure | Peers and intermediaries require verification | TLS, authorization and least privilege |
| Topology never changes | DNS, proxies, pod replacement and failover | Discovery and connection recycling |
| One administrator | Independent teams and trust domains | Versioned contracts and ownership |
| Transport cost is zero | CPU, egress, connections, retries | Capacity and cost measurement |
| Network is homogeneous | Different protocol versions, MTUs, middleboxes | Compatibility and fallback testing |

### 1.2 OSI versus TCP/IP

| OSI layer | TCP/IP grouping | Example | Typical diagnostic |
|---|---|---|---|
| 7 Application | Application | HTTP, DNS, gRPC | Status, trace, request contract |
| 6 Presentation | Application | JSON, Protobuf, encryption encoding | Serialization error, schema |
| 5 Session | Application | Application sessions, RPC lifecycle | Reconnect, resume |
| 4 Transport | Transport | TCP, UDP; QUIC over UDP | RTT, retransmission, flow control |
| 3 Network | Internet | IPv4, IPv6, routing | Route, packet loss, MTU |
| 2 Data link | Link | Ethernet, Wi-Fi | Frame error, neighbor resolution |
| 1 Physical | Link | Fiber, radio, copper | Link state, signal quality |

This mapping is conceptual, not a rigid implementation taxonomy. TLS sits between application semantics and transport in common TCP stacks; QUIC integrates TLS 1.3 with transport. Proxies terminate connections and establish new ones, so each hop may use different versions.

```mermaid
flowchart TB
 A[Business payment instruction] --> B[HTTP or gRPC serialization]
 B --> C[TLS over TCP or HTTP/3 over QUIC]
 C --> D[IP routing]
 D --> E[Link frames and physical medium]
 E --> F[Peer protocol stack]
 F --> G[Application validation and authorization]
 G --> H[SQL transaction and durable receipt]
```

### 1.3 Separate guarantees

| Observation | Establishes | Does not establish |
|---|---|---|
| TCP ACK | Peer transport accepted bytes in sequence space | Application processing or commit |
| TLS handshake | Authenticated channel under configured trust | Resource entitlement |
| HTTP 202 | Server accepted according to contract | Completion or settlement |
| HTTP 200/201 | Server reports success | Independent evidence of correct ledger effects |
| Broker publish confirmation | Broker accepted per configured durability | Consumer committed |
| Consumer ACK | Delivery acknowledged | Exactly-once external effect |
| SQL receipt | Committed local transaction under stated durability | External rail settlement |
| Reconciliation | Verified expected vs actual effects | Future absence of errors |

### 1.4 Synchronous versus asynchronous

Synchronous request-response means the caller expects a response for the current operation; it need not block a thread. `await HttpClient.SendAsync` is asynchronous I/O implementing a synchronous interaction contract. Asynchronous business messaging decouples execution lifetimes and introduces durable obligations, lag, replay and correlation. A fire-and-forget Task is neither a durable queue nor a reliable integration event. Use synchronous interactions for immediate decisions that fit deadlines; durable async for long-running obligations. Never disguise an unknown payment outcome as a rejection merely to simplify the API.

## 02. Architecture and internal mechanisms

### 2.1 Sockets, addresses and connection lifecycle

A socket is an operating-system communication endpoint. A typical TCP connection is distinguished within a network namespace by protocol and local/remote address and port. Listening sockets accept new connected sockets; clients normally use ephemeral ports. NAT translates tuples and can exhaust translation capacity independently of process socket limits. UDP sockets may be connected for filtering/default destination without a TCP-style handshake. IPv6 addresses, dual stack, Happy Eyeballs and DNS answers can affect which route is chosen. Never infer a principal from an IP address alone.

TCP exposes an ordered byte stream, not application message boundaries. `ReadAsync` can return fewer bytes than requested, and zero means end of stream for a nonempty read. Frame by length or delimiter with strict maximum sizes. A single send does not imply a single receive. A half-close permits one direction to finish while the other continues. FIN is orderly closure; RST aborts the connection. TIME_WAIT protects against stale segments and allows retransmission of the final ACK; high counts are evidence to investigate churn, not a reason to disable protocol safeguards.

```mermaid
sequenceDiagram
 participant C as Client
 participant S as Server
 C->>S: SYN seq=x
 S->>C: SYN ACK seq=y ack=x+1
 C->>S: ACK ack=y+1
 Note over C,S: Established byte stream
 C->>S: Application bytes
 S-->>C: TCP ACK
 Note over S: Business processing may still be pending
 C->>S: FIN
 S-->>C: ACK
 S->>C: FIN
 C-->>S: ACK
```

TCP sequence numbers count bytes (SYN and FIN consume sequence space). Cumulative acknowledgements, selective acknowledgements and retransmission recover many losses. The retransmission timeout adapts to RTT; fast recovery can avoid waiting for it. Reliability is not unlimited: permanent partition, connection reset or process failure can terminate the stream. Application reconnect creates a new stream; replay safety is an application responsibility.

### 2.2 DNS and service discovery

A stub resolver typically asks a recursive resolver, which may answer from cache or query authoritative hierarchy. A/AAAA map names to addresses; CNAME aliases names; SRV records can advertise service targets/ports where clients support them. TTL controls DNS cache eligibility, not a guarantee that every application connection migrates at expiration. Negative answers can be cached. DNS may use UDP or TCP; encrypted transports include DoT and DoH. DNSSEC authenticates DNS data where deployed; it is not transport confidentiality. DNS rebinding and untrusted discovery targets require outbound network controls.

```mermaid
flowchart LR
 C[Client] --> R[Recursive resolver]
 R --> D[Authoritative DNS]
 R --> C
 C --> P[Pool of existing connections]
 P --> L[Load balancer]
 L --> A[Healthy instance A]
 L --> B[Healthy instance B]
```

Client-side discovery selects an endpoint from registry/DNS; server-side discovery sends to a stable gateway or virtual IP. Kubernetes Service can route L4 traffic, while L7 gateways route by HTTP fields and can terminate TLS. DNS round robin is not request-level load balancing. Long-lived HTTP/2 connections may pin traffic to one backend when a balancer operates at connection level. Test endpoint churn and graceful connection draining. Health checks distinguish ready from live, but a successful probe is not proof every route is functional. Avoid synchronized health flapping; use thresholds and controlled removal/reintroduction.

### 2.3 TCP, UDP and QUIC

| Property | TCP | UDP | QUIC v1 |
|---|---|---|---|
| Abstraction | Reliable ordered byte stream | Datagrams | Secure multiplexed streams |
| Setup | TCP handshake | None | Integrated transport/TLS handshake |
| Loss | Retransmits, stream HOL | Application handles loss | Reliable stream retransmission; stream-level ordering |
| Congestion | Built in | Application/protocol must provide suitable control | Built in |
| Flow control | Receive window | None intrinsic | Connection and stream credit |
| Security | TLS separately | DTLS or application protocol if required | TLS 1.3 integrated |
| Migration | Normally connection tied to tuple | Application-defined | Connection IDs can support path migration |
| Use | HTTP/1.1, HTTP/2, databases | DNS, media, custom datagrams | HTTP/3 |

UDP preserves datagram boundaries but may lose, reorder or duplicate datagrams. IP fragmentation increases loss sensitivity; use suitable datagram sizes and path MTU discovery. QUIC packet numbers and stream offsets are distinct; retransmitted stream data can be placed into new packets. Loss on one stream need not block delivery of data on another stream, but congestion control, connection credit, CPU, QPACK dependencies and application ordering can still cause interference. QUIC 0-RTT is replayable in relevant threat models; disable early data for financial mutations or enforce a reviewed replay-safe design. QUIC is not simply unreliable HTTP over UDP. See RFC 9000, 9001, 9002 and 9114 [R1–R4].

### 2.4 HTTP versions, framing and head-of-line blocking

| Feature | HTTP/1.1 | HTTP/2 | HTTP/3 |
|---|---|---|---|
| Transport | TCP | TCP | QUIC over UDP |
| Framing | Text headers and body framing | Binary frames | QUIC streams and HTTP frames |
| Concurrent requests | Multiple connections or ordered pipelining | Multiplexed streams | Multiplexed streams |
| Header compression | None protocol-native | HPACK | QPACK |
| Loss coupling | Within TCP connection | TCP loss can stall all streams | Stream loss isolation, shared congestion |
| Negotiation | ALPN or conventional HTTP | ALPN h2, special cleartext configurations | ALPN h3, usually Alt-Svc discovery |
| Deployment | Broad compatibility | Common RPC and web APIs | Verify UDP path and fallback |

HTTP semantics (methods, status, caching) are independent of version. HTTP/1.1 persistent connections reuse TCP/TLS; pipelined responses must preserve request order. HTTP/2 frames interleave streams and provide stream/connection flow-control windows for DATA; HEADERS are not controlled by those DATA windows. A lost TCP segment delays subsequent bytes even for independent HTTP/2 streams. HTTP/3 maps HTTP frames to QUIC streams; loss can block affected streams without imposing TCP-wide byte ordering. QPACK may intentionally block header decoding awaiting dynamic-table updates. Server push is not a universal deployment feature and should not drive architecture. Verify actual negotiated protocol at every proxy hop rather than assuming client preference is honored.

```mermaid
flowchart TB
 subgraph H1[HTTP/1.1 on one connection]
 A1[Response A slow] --> B1[Response B waits]
 end
 subgraph H2[HTTP/2 over TCP]
 A2[Stream A frames] --> T[TCP ordered bytes]
 B2[Stream B frames] --> T
 T --> X[Missing segment blocks later bytes]
 end
 subgraph H3[HTTP/3 over QUIC]
 A3[Stream A missing data] --> Q[Shared congestion controller]
 B3[Stream B data ready] --> Q
 Q --> Z[Independent stream delivery when credit permits]
 end
```

### 2.5 Congestion control, flow control and application backpressure

Congestion control protects the network path: sender congestion window (cwnd), RTT feedback, loss/ECN and algorithms such as CUBIC govern sending. Flow control protects a receiver's buffer: TCP advertised receive window or QUIC/HTTP2 stream and connection limits. Application backpressure protects downstream work: bounded Channels, broker prefetch, rate limits and concurrency caps. They are different feedback loops. Transport flow control cannot constrain number of pending SQL commands if the application eagerly buffers requests. Rate limiting caps rate, concurrency limiting caps in-flight work, and queue bounds cap waiting items. Do not enlarge all buffers to hide overload; bufferbloat increases delay.

Bandwidth-delay product (BDP) is path rate times RTT. To fill 100 Mbit/s with 80 ms RTT, about 1,000,000 bytes must be in flight (100e6 / 8 × .08). Effective TCP throughput is constrained by min(cwnd,rwnd)/RTT and link rate in a simplified steady-state model. Loss, pacing, ACK behavior, headers and application stalls reduce it. With a 64 KiB effective window at 80 ms, upper bound ≈ 6.55 Mbit/s. Window scaling and autotuning matter on high-BDP links.

### 2.6 REST and gRPC contracts

REST is an architectural style using resource representations, uniform interfaces, stateless requests and cache semantics where suitable. HTTP safe methods are intended not to change requested business state; idempotent methods have the same intended effect under repeats, not necessarily identical responses. POST is not inherently idempotent; give financial commands stable request identities. Use GET receipt, POST acceptance, conditional PATCH/PUT with ETag/If-Match where appropriate. Return Problem Details with stable codes; avoid raw exception text. HTTP 409 can express conflicting request payload or state; 429 admission rejection, 503 transient unavailability/unknown outcome according to documented contract; 504 is gateway timeout, not a universal database timeout code.

gRPC uses service/method contracts, commonly Protocol Buffers, and HTTP/2 in the baseline. It provides unary, server-streaming, client-streaming and bidirectional streaming calls. HTTP status and `grpc-status` are separate; inspect RPC status/trailers. Protobuf fields carry numeric tags; do not reuse retired field numbers or change incompatible wire types. Reserve removed tags/names; use additive fields, compatible semantics, explicit presence where needed. Proto3 defaults can obscure absent versus default unless presence is modeled. JSON transcoding and gRPC-Web are distinct compatibility mechanisms, not identical native streaming support. Avoid floating-point monetary values: use integer minor units plus currency and approved bounds.

| gRPC mode | Example | Recovery |
|---|---|---|
| Unary | Quote or receipt lookup | Deadline, replay-safe read |
| Server streaming | Statement pages | Cursor/resume token |
| Client streaming | Batch ingestion | Per-item identity and durable acknowledgements |
| Bidirectional | Partner status session | Sequence, reconnect, checkpoint, bounded queues |

A gRPC deadline is a call budget; propagation should pass remaining time and cancellation to downstream calls. DeadlineExceeded does not prove a server did not commit. Do not add an independent retry budget at every hop. Microsoft guidance [R19–R21] describes gRPC client deadlines and transport constraints.

### 2.7 WebSockets, SSE and streaming

WebSocket provides a bidirectional framed channel, typically established by HTTP/1.1 upgrade; extended CONNECT is available in compatible HTTP/2/3 stacks. Ping/pong and close handshakes are protocol-level; implement application heartbeat/resume semantics when required. SSE is server-to-client UTF-8 text over HTTP (`text/event-stream`), with event IDs and reconnect behavior in browser EventSource. Client commands use separate requests. SSE proxies may buffer output; disable buffering where supported, flush periodically, use bounded connections and handle disconnects. Last-Event-ID is a resume hint, not a durable guarantee without retained history and authorization. WebSocket concurrent sends must be serialized per socket; keep receives bounded and validate fragmented messages. SignalR is a higher-level abstraction supporting negotiated transports; its default connections do not provide a durable financial message log.

### 2.8 Durable messaging and event ordering

```mermaid
sequenceDiagram
 participant A as Payments
 participant D as SQL
 participant B as Broker
 participant C as Consumer
 A->>D: Commit payment and outbox
 D-->>A: Durable receipt
 A->>B: Relay event with stable EventId
 B-->>A: Publish confirmation
 B->>C: Deliver event
 C->>D: Commit inbox and projection
 D-->>C: Commit confirmed
 C-->>B: ACK
 Note over B,C: ACK loss can cause redelivery
 B->>C: Duplicate EventId
 C->>D: Verify inbox; no duplicate effect
```

Point-to-point queues distribute work among competing consumers; publish-subscribe fans out events to independent subscriptions. Streams retain records with offsets and consumer checkpoints. At-most-once can lose work, at-least-once can duplicate delivery, and exactly-once claims are scoped to a particular protocol/storage boundary. End-to-end financial effects require durable business identity and atomic deduplication at each effect boundary. Ordering is usually scoped to a partition/session/key, not global across independent producers. Redelivery, retries and concurrent handlers can reorder completion even when delivery is ordered. Use per-aggregate version, gap detection and replay; do not assume arrival timestamps establish causality. Poison messages need quarantine and audited replay, not infinite retry.

### 2.9 TLS, mTLS and service identity

TLS 1.3 handshake establishes keys and authenticates server identity using configured trust, hostname and certificate validation. mTLS also authenticates the client certificate. ALPN negotiates application protocol. SNI helps select server certificate; do not treat SNI as authorization. Certificate chain, expiry, SAN, revocation policy and intended usage require validation. Never install a trust-all callback. TLS termination at gateway leaves separate internal hops to protect. Service identity may use managed identities, workload certificates or OAuth client credentials. Scope access tokens to intended audience; mTLS peer authentication does not replace business authorization or tenant membership. Rotate certificates with overlap and test old/new trust bundles; protect private keys in approved stores. Do not put access tokens into URLs, traces or baggage. Disable replay-prone early data for financial writes. See RFC 8446 [R9] and Microsoft certificate authentication [R25].

### 2.10 Deadlines, retries and trace propagation

Use a single end-to-end deadline, monotonic elapsed time inside each process, bounded child budgets, explicit cancellation and distinct connection/attempt/total budgets. Distributed absolute deadlines rely on clock assumptions; gRPC encodes timeout semantics on wire. For custom protocols propagate remaining budget with trusted bounds; never allow an untrusted header to extend server policy. Cancellation is cooperative. A client may abandon a call after commit; authoritative receipt lookup and same-key replay resolve uncertainty. Retry safe reads within budget, honor Retry-After where applicable, use jitter and circuit breakers. For writes only retry under a proven idempotency contract with identical identity/payload. Do not hedge financial writes. W3C Trace Context (`traceparent`, `tracestate`) correlates execution; baggage crosses boundaries and is untrusted metadata, never authentication. Use span links for async work. Business request IDs, event IDs and trace IDs are distinct; trace sampling cannot be a deduplication mechanism.

## 03. Capability comparison matrices

| Requirement | REST/JSON | gRPC/Protobuf | WebSocket | SSE | Durable broker |
|---|---|---|---|---|---|
| Public API | Strong default | Client compatibility review | Specialized | Notifications | Usually internal |
| Typed internal RPC | OpenAPI generated clients | Strong default | Custom | Custom | Versioned schemas |
| Bidirectional live data | Separate calls | Streaming | Strong fit | No | Async event exchange |
| Browser status updates | Polling | gRPC-Web limitations | Supported | Strong fit | Gateway needed |
| Long-running obligation | 202 + durable operation | Durable acceptance contract | Not alone | Not alone | Strong fit |
| Replay | API-defined | API-defined | Custom | Retained cursor | Broker + application semantics |
| Intermediary friendliness | Broad | HTTP/2 support needed | Upgrade/CONNECT support | Buffering/timeouts | Broker-specific |
| Financial completion | Receipt | Receipt | Not inherent | Not inherent | Not inherent |

| Balancing mechanism | Strength | Risk | Verification |
|---|---|---|---|
| DNS rotation | Simple discovery | Cached answers and existing sockets | Churn test |
| L4 load balancer | Efficient connection routing | HTTP/2 connection skew | Per-instance request rate |
| L7 gateway | Request-aware routing | Additional latency, timeout and trust boundary | End-to-end traces |
| Client-side registry | Endpoint-aware selection | Stale membership and client complexity | Removal and retry budgets |
| Consistent hashing | Key locality | Hot partitions and rebalance | Skew and movement |
| Least outstanding | Adapt to unequal work | Feedback instability | Load tests under failure |

| Failure | Safe read | Financial command |
|---|---|---|
| DNS unavailable | Bounded retry or permitted stale read | Reject/defer if not sent; preserve key if uncertain |
| TLS validation failure | Fail closed, investigate trust | Fail closed |
| Connection reset | Retry within budget | Unknown if may have been dispatched |
| HTTP 429 | Respect budget and Retry-After | Same key only; avoid new instruction |
| Deadline exceeded | Return timeout | Verify authoritative outcome |
| Broker ACK lost | Replay stable event | Inbox + transactional effect |
| Stale cache | Approved display only | Never authorize funds |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A{Immediate response required?} -->|No| B[Durable queue or operation resource]
 A -->|Yes| C{Continuous interaction?}
 C -->|No| D{Typed internal RPC and compatible clients?}
 D -->|Yes| E[gRPC unary]
 D -->|No| F[REST HTTP]
 C -->|Yes| G{Bidirectional?}
 G -->|Yes| H[gRPC streaming or WebSocket]
 G -->|No| I[SSE or server streaming]
 B --> J[Stable business identity and recovery]
 E --> J
 F --> J
 H --> J
 I --> J
```

```mermaid
flowchart TD
 A[Dependency call failed] --> B{Can prove no business effect?}
 B -->|No| C[Unknown outcome: verify receipt]
 B -->|Yes| D{Transient and replay safe?}
 D -->|No| E[Reject or escalate]
 D -->|Yes| F{Budget and capacity available?}
 F -->|Yes| G[Bounded retry with original identity]
 F -->|No| H[Defer or fail safely]
 C --> I{Receipt found?}
 I -->|Yes| J[Return committed result]
 I -->|No or unreachable| K[Same-key replay if contract permits; otherwise reconcile]
```

Selection procedure: identify business invariants and trust boundaries first; specify completion and timeout meanings; choose communication style; define contracts and schema compatibility; allocate latency and capacity budgets; design ownership, identity and recovery; verify real intermediary support; measure and approve. No product-level guarantee replaces operation-specific evidence. Prefer boring protocols with supported tooling over bespoke reliable UDP or custom cryptography.

## 05. Practical implementation examples and integrated laboratories

### Lab A — Environment and socket framing

Prerequisites: .NET 10 SDK, Docker, SQL Server tools (`sqlcmd` or SSMS), Redis CLI, curl with appropriate protocol features, optional k6 and Linux network tooling. Work on a disposable workstation, never production. Choose supported package patch versions, record `dotnet --info`, image digests and `dotnet list package`; commit lock files after restore. Commands below use package discovery, not a verified locked build. Set secrets in environment/user secrets, not source. SQL container password must meet policy. SQL Server container support depends on platform/architecture; use supported x86-64 host if required.

```bash
mkdir NetworkLab && cd NetworkLab
dotnet new sln -n NetworkLab
dotnet new web -n Node -f net10.0
dotnet new console -n Wire -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Node Wire Tests
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package StackExchange.Redis
dotnet add Node package Microsoft.Extensions.Http.Resilience --version '10.*'
dotnet add Node package OpenTelemetry.Extensions.Hosting
dotnet add Node package OpenTelemetry.Instrumentation.AspNetCore
dotnet add Node package OpenTelemetry.Instrumentation.Http
dotnet add Node package OpenTelemetry.Exporter.OpenTelemetryProtocol
# Replace floating versions with reviewed exact versions before CI.
```

```bash
# Set LAB_SQL_PASSWORD securely in your local shell before running.
docker run -d --name net-sql -p 127.0.0.1:14333:1433 \
  -e ACCEPT_EULA=Y -e MSSQL_SA_PASSWORD="$LAB_SQL_PASSWORD" \
  mcr.microsoft.com/mssql/server:2022-latest
docker run -d --name net-redis -p 127.0.0.1:16379:6379 redis:7-alpine
# Lab-only Redis without authentication, bound to local interface.
# Wait for SQL readiness; create database using Lab B script.
```

Wire/Program.cs, a self-contained TCP framing test. A length-prefixed message is capped at 4096 bytes. Server uses `ReadExactlyAsync` rather than assuming packet boundaries. The single connection demonstration is not a production protocol server.

```csharp
using System.Buffers.Binary;
using System.Net;
using System.Net.Sockets;
using System.Text;
using var stop = new CancellationTokenSource(TimeSpan.FromSeconds(10));
var ct = stop.Token;
var listener = new TcpListener(IPAddress.Loopback, 0);
listener.Start();
try
{
    var port = ((IPEndPoint)listener.LocalEndpoint).Port;
    var server = ServeAsync();
    using var client = new TcpClient();
    await client.ConnectAsync(IPAddress.Loopback, port, ct);
    await using var stream = client.GetStream();
    var payload = Encoding.UTF8.GetBytes("payment-status-probe");
    var prefix = new byte[4];
    BinaryPrimitives.WriteInt32BigEndian(prefix, payload.Length);
    await stream.WriteAsync(prefix.AsMemory(0, 2), ct);
    await stream.WriteAsync(prefix.AsMemory(2), ct);
    await stream.WriteAsync(payload, ct);
    Console.WriteLine(await server);
}
finally { listener.Stop(); }

async Task<string> ServeAsync()
{
    using var peer = await listener.AcceptTcpClientAsync(ct);
    await using var input = peer.GetStream();
    var prefix = new byte[4];
    await input.ReadExactlyAsync(prefix, ct);
    var length = BinaryPrimitives.ReadInt32BigEndian(prefix);
    if (length is < 1 or > 4096) throw new InvalidDataException();
    var bytes = new byte[length];
    await input.ReadExactlyAsync(bytes, ct);
    return Encoding.UTF8.GetString(bytes);
}
```

Exercise: send a truncated header, invalid length, partial body, or close midway; expect bounded failure, no indefinite read and no business effect. Repeat with UDP `UdpClient` on loopback; send numbered datagrams and observe datagram boundaries. Introduce reordering in a simulator rather than claiming loopback naturally loses packets. Compare captured TCP sequence/acknowledgement with application framing; segmentation offload can change capture appearance. Use `dotnet run --project Wire`.

### Lab B — Authoritative SQL transaction and durable receipt

Run on fresh disposable SQL Server. This fixed-account, single-currency ledger is illustrative, not a full accounting system. Commands use integer minor units (100000 = SGD 1000). Payment request identity is `(TenantId, RequestId)`; production also binds actor and authorized resource. All financial effects commit together. Rejections are not durable receipts in this lab; repeated rejected requests may later succeed if funds change. Use separate approved policy if stable rejection is required.

```sql
CREATE DATABASE NetworkDecisionLab;
GO
ALTER DATABASE NetworkDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE NetworkDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL, BalanceMinor bigint NOT NULL,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId),
 CHECK(OpeningMinor BETWEEN 0 AND 1000000000000),
 CHECK(BalanceMinor BETWEEN 0 AND 1000000000000));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL, AmountMinor bigint NOT NULL,
 CommittedUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,RequestId), CHECK(SourceId<>DestinationId),
 CHECK(AmountMinor BETWEEN 1 AND 1000000000),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL, Leg tinyint NOT NULL,
 AccountId int NOT NULL, SignedMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,RequestId,Leg), CHECK(Leg IN (1,2)),
 CHECK((Leg=1 AND SignedMinor<0) OR (Leg=2 AND SignedMinor>0)),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY, TenantId int NOT NULL,
 RequestId uniqueidentifier NOT NULL, CreatedUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 Owner uniqueidentifier NULL, LeaseUntil datetime2(7) NULL, SentUtc datetime2(7) NULL,
 UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
CREATE INDEX IX_Outbox_Pending ON dbo.Outbox(CreatedUtc,EventId)
 INCLUDE(LeaseUntil) WHERE SentUtc IS NULL;
CREATE TABLE dbo.Inbox(Consumer varchar(64) NOT NULL, EventId uniqueidentifier NOT NULL,
 PRIMARY KEY(Consumer,EventId));
CREATE TABLE dbo.Projection(TenantId int NOT NULL PRIMARY KEY, TransferCount bigint NOT NULL);
INSERT dbo.Account VALUES(1,1,100000,100000),(1,2,50000,50000),(2,1,100000,100000),(2,2,50000,50000);
INSERT dbo.Projection VALUES(1,0),(2,0);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@RequestId uniqueidentifier,@SourceId int,@DestinationId int,
 @AmountMinor bigint,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Outer transaction not supported',1;
 IF @RequestId IS NULL OR @SourceId IS NULL OR @DestinationId IS NULL OR @AmountMinor IS NULL
 OR @SourceId=@DestinationId OR @AmountMinor NOT BETWEEN 1 AND 1000000000
 THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lock int,@resource nvarchar(255)=CONCAT('netlab:',@TenantId,':',CONVERT(varchar(36),@RequestId));
  EXEC @lock=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=3000;
  IF @lock<0 THROW 51002,'Request admission unavailable',1;
  IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
     AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
    THROW 51003,'Request identity conflict',1;
   COMMIT;
   SELECT @RequestId AS RequestId,CAST(1 AS bit) AS Replayed;
   RETURN;
  END;
  DECLARE @first int=CASE WHEN @SourceId<@DestinationId THEN @SourceId ELSE @DestinationId END,
          @second int=CASE WHEN @SourceId<@DestinationId THEN @DestinationId ELSE @SourceId END,
          @dummy bigint;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@first;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@second;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51006,'Injected rollback',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  INSERT dbo.Receipt(TenantId,RequestId,SourceId,DestinationId,AmountMinor)
   VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@AmountMinor),(@TenantId,@RequestId,2,@DestinationId,@AmountMinor);
  INSERT dbo.Outbox(EventId,TenantId,RequestId) VALUES(NEWID(),@TenantId,@RequestId);
  COMMIT;
  SELECT @RequestId AS RequestId,CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
```

The procedure owns the transaction; callers must not wrap it in a transaction or enable implicit transactions. Explicit ordered account locks reduce but cannot eliminate deadlocks. `sp_getapplock` serializes the same request identity inside this database, not across independent primaries. SQL constraints and permission grants protect local invariants. For production restrict app principal to approved procedure execution and authorized read interfaces; the lab uses administrative connection only for disposable setup. Keep failure-injection parameter inaccessible to public users and remove it from deployed procedure. SQL HA durability and authoritative routing are separate requirements; forced failover with data loss can invalidate receipt assumptions.

### Lab C — Two ASP.NET Core nodes, REST and connection reuse

Replace Node/Program.cs with the following. Use only on loopback in Development. No authentication is implemented; the fixed tenant is an explicit lab simplification. The catalog is immutable synthetic reference data, not a balance cache. SQL and Redis connection strings come from configuration. The Redis connection is established lazily; the sample requires Redis to start the application if first resolution fails. Production clients need bounded reconnect supervision.

```csharp
using System.Data;
using System.Diagnostics;
using System.Net;
using Microsoft.Data.SqlClient;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Extensions.Http.Resilience;
using OpenTelemetry.Trace;
using StackExchange.Redis;
using System.Threading.RateLimiting;

var b = WebApplication.CreateBuilder(args);
if (!b.Environment.IsDevelopment()) throw new InvalidOperationException("Lab only");
var sql = b.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection missing");
var redis = b.Configuration.GetConnectionString("Redis") ?? "127.0.0.1:16379";
b.Services.AddSingleton(new PaymentStore(sql));
b.Services.AddSingleton(new SemaphoreSlim(8,8));
b.Services.AddSingleton<IConnectionMultiplexer>(_ => ConnectionMultiplexer.Connect(redis));
b.Services.AddProblemDetails();
b.Services.AddRateLimiter(o => {
    o.RejectionStatusCode = 429;
    o.AddConcurrencyLimiter("bounded", p => {
        p.PermitLimit=32; p.QueueLimit=0;
        p.QueueProcessingOrder=QueueProcessingOrder.OldestFirst;
    });
});
b.Services.AddHttpClient("peer", c => {
    c.BaseAddress = new Uri(b.Configuration["Peer"] ?? "http://127.0.0.1:5102/");
    c.Timeout = Timeout.InfiniteTimeSpan;
    c.DefaultRequestVersion = HttpVersion.Version20;
    c.DefaultVersionPolicy = HttpVersionPolicy.RequestVersionOrLower;
}).ConfigurePrimaryHttpMessageHandler(() => new SocketsHttpHandler {
    PooledConnectionLifetime=TimeSpan.FromMinutes(2),
    PooledConnectionIdleTimeout=TimeSpan.FromMinutes(1),
    ConnectTimeout=TimeSpan.FromMilliseconds(500),
    MaxConnectionsPerServer=16,
    UseCookies=false, AllowAutoRedirect=false
}).SetHandlerLifetime(Timeout.InfiniteTimeSpan)
  .AddStandardResilienceHandler(o => {
      o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(2);
      o.AttemptTimeout.Timeout=TimeSpan.FromMilliseconds(600);
      o.Retry.MaxRetryAttempts=1;
      o.Retry.Delay=TimeSpan.FromMilliseconds(100);
      o.Retry.UseJitter=true;
      o.Retry.DisableForUnsafeHttpMethods();
      o.CircuitBreaker.SamplingDuration=TimeSpan.FromSeconds(10);
      o.RateLimiter.DefaultRateLimiterOptions.PermitLimit=16;
      o.RateLimiter.DefaultRateLimiterOptions.QueueLimit=0;
  });
b.Services.AddOpenTelemetry().WithTracing(t => t
    .AddAspNetCoreInstrumentation().AddHttpClientInstrumentation()
    .AddSource("Bank.NetworkLab").AddOtlpExporter());
var app=b.Build();
app.UseExceptionHandler();
app.Use(async (context,next) => {
    if (context.Connection.RemoteIpAddress is not { } ip || !IPAddress.IsLoopback(ip)) {
        context.Response.StatusCode=403; return;
    }
    await next(context);
});
app.UseRateLimiter();
app.MapGet("/probe", (HttpContext c) => new { node=Environment.ProcessId, protocol=c.Request.Protocol });
app.MapGet("/peer-probe", async (IHttpClientFactory f,CancellationToken ct) => {
    using var client=f.CreateClient("peer");
    using var response=await client.GetAsync("probe",ct);
    response.EnsureSuccessStatusCode();
    return Results.Text(await response.Content.ReadAsStringAsync(ct),"application/json");
}).RequireRateLimiting("bounded");
app.MapGet("/catalog", async (IConnectionMultiplexer mux,CancellationToken ct) => {
    var db=mux.GetDatabase();
    // Immutable fixture only. WaitAsync bounds waiting, not Redis execution.
    RedisValue value=await db.StringGetAsync("netlab:t1:catalog:v1").WaitAsync(ct);
    return Results.Text(value.IsNull ? "Synthetic SGD catalog" : value.ToString());
}).RequireRateLimiting("bounded");
app.MapPost("/payments/{id:guid}", async (Guid id,Transfer body,PaymentStore store,
    SemaphoreSlim gate,HttpContext context,CancellationToken ct) => {
    if(id==Guid.Empty || body.SourceId==body.DestinationId || body.AmountMinor is <1 or >1000000000)
        return Results.Problem(statusCode:400,title:"Invalid instruction");
    if(!await gate.WaitAsync(0,ct)) return Results.Problem(statusCode:503,title:"Admission unavailable");
    using var budget=CancellationTokenSource.CreateLinkedTokenSource(ct);
    budget.CancelAfter(TimeSpan.FromSeconds(4));
    try {
        var replayed=await store.PostAsync(id,body,budget.Token);
        // Simulates a response lost after confirmed commit. NOT a true network fault.
        if(context.Request.Headers["X-Lab-Drop-Ack"]=="1") {
            context.Abort(); return Results.Empty;
        }
        return Results.Ok(new { requestId=id,replayed,status="committed" });
    }
    catch(SqlException ex) when(ex.Number is 51001 or 51003 or 51004 or 51005) {
        return Results.Problem(statusCode:ex.Number==51001?400:409,title:"Instruction rejected",
            extensions:new Dictionary<string,object?> { ["code"]=$"payment.rule.{ex.Number}" });
    }
    catch(Exception ex) when(ex is SqlException or OperationCanceledException) {
        return Results.Problem(statusCode:503,title:"Outcome not established",
            extensions:new Dictionary<string,object?> { ["code"]="payment.outcome_unknown",["requestId"]=id });
    }
    finally { gate.Release(); }
}).RequireRateLimiting("bounded");
app.MapGet("/payments/{id:guid}",async (Guid id,PaymentStore store,SemaphoreSlim gate,CancellationToken ct) => {
    if(!await gate.WaitAsync(0,ct)) return Results.StatusCode(503);
    try { return await store.ExistsAsync(id,ct) ? Results.Ok(new {requestId=id,status="committed"}) : Results.NotFound(); }
    finally { gate.Release(); }
}).RequireRateLimiting("bounded");
app.Run();

public sealed record Transfer(int SourceId,int DestinationId,long AmountMinor);
public sealed class PaymentStore(string connectionString)
{
    private static readonly ActivitySource Source=new("Bank.NetworkLab");
    public async Task<bool> PostAsync(Guid id,Transfer p,CancellationToken ct)
    {
        using var span=Source.StartActivity("payment.post");
        await using var c=new SqlConnection(connectionString);
        await c.OpenAsync(ct);
        await using var cmd=new SqlCommand("dbo.PostTransfer",c) {CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=id;
        cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=p.SourceId;
        cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=p.DestinationId;
        cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=p.AmountMinor;
        await using var r=await cmd.ExecuteReaderAsync(ct);
        if(!await r.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt response");
        return r.GetBoolean(1);
    }
    public async Task<bool> ExistsAsync(Guid id,CancellationToken ct)
    {
        await using var c=new SqlConnection(connectionString);
        await c.OpenAsync(ct);
        await using var cmd=new SqlCommand("SELECT 1 FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@id",c){CommandTimeout=3};
        cmd.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=id;
        return await cmd.ExecuteScalarAsync(ct) is not null;
    }
}
```

Start two processes in separate terminals, with identical authoritative SQL connection strings and different `Peer` configuration. `Max Pool Size=20;Connect Timeout=2;Encrypt=True;TrustServerCertificate=True` is acceptable only for local disposable SQL with a self-signed certificate; production must validate the server certificate. No SQL automatic retry is enabled. Set OTEL_EXPORTER_OTLP_ENDPOINT to an approved local collector or remove exporter during standalone tests. A receipt lookup returning 404 does not prove a concurrent request will not commit later. Never issue a fresh request ID on that basis.

```bash
export ASPNETCORE_ENVIRONMENT=Development
# export ConnectionStrings__Bank='Server=127.0.0.1,14333;Database=NetworkDecisionLab;...'
# Terminal 1
Peer=http://127.0.0.1:5102/ dotnet run --project Node --no-launch-profile --urls http://127.0.0.1:5101
# Terminal 2 (same environment)
Peer=http://127.0.0.1:5101/ dotnet run --project Node --no-launch-profile --urls http://127.0.0.1:5102
```

```bash
K=11111111-1111-4111-8111-111111111111
BODY='{"sourceId":1,"destinationId":2,"amountMinor":12500}'
curl -i http://127.0.0.1:5101/peer-probe
curl -i -X POST http://127.0.0.1:5101/payments/$K -H 'Content-Type: application/json' -H 'X-Lab-Drop-Ack: 1' -d "$BODY"
curl -i http://127.0.0.1:5102/payments/$K
curl -i -X POST http://127.0.0.1:5102/payments/$K -H 'Content-Type: application/json' -d "$BODY"
```

Expected: first call loses response; second node reads committed receipt; replay returns original ID with replayed=true. Balances 87500 and 62500, two postings and one outbox. This demonstrates process independence, not actual database HA. Unexpected adapter errors after dispatch also require client-side unknown-outcome handling. Admission is per replica; two nodes permit 16 SQL operations combined, not a globally enforced cap. Redis cache failure only affects catalog endpoint. Production fallback must be bounded and data-class-specific.

### Lab D — HTTP/1.1, HTTP/2 and HTTP/3 negotiation

Separate protocol host, using local development certificate only. Install/trust a dev certificate using platform-supported `dotnet dev-certs https --trust`, or configure a local CA explicitly. HTTP/3 requires QUIC support (`System.Net.Quic.QuicConnection.IsSupported`), TLS and UDP connectivity; verify platform dependencies such as supported MsQuic packages on Linux. Do not weaken certificate validation to force success.

```csharp
// Separate ASP.NET Core project, Program.cs
using Microsoft.AspNetCore.Server.Kestrel.Core;
var builder=WebApplication.CreateBuilder(args);
builder.WebHost.ConfigureKestrel(k => k.ListenLocalhost(5443, l => {
    l.Protocols=HttpProtocols.Http1AndHttp2AndHttp3;
    l.UseHttps();
}));
var app=builder.Build();
app.MapGet("/probe",(HttpContext c)=>new {protocol=c.Request.Protocol});
app.MapGet("/delay/{ms:int}",async (int ms,CancellationToken ct)=> {
    await Task.Delay(Math.Clamp(ms,0,2000),ct); return Results.Ok();
});
app.Run();
```

```bash
curl -V
curl --http1.1 -v https://localhost:5443/probe
curl --http2 -v https://localhost:5443/probe
curl --http3-only -v https://localhost:5443/probe # only if build supports it
```

Use .NET client `HttpRequestMessage.Version = HttpVersion.Version30` and `VersionPolicy = HttpVersionPolicy.RequestVersionExact` for strict negotiation; use `RequestVersionOrLower` when fallback is a requirement. Observe `response.Version`. Test concurrent delayed requests on reused connections, inspect `ss` and runtime counters. Do not infer HTTP/3 speedup from localhost; compare under controlled RTT and packet loss with same payload and request mix. Verify UDP port exposure separately from TCP in container/network config. A proxy may downgrade its upstream hop even if browser reports h3.

### Lab E — gRPC with Protobuf, deadlines and bounded streaming

Create a separate gRPC server (`dotnet new grpc -n RpcNode -f net10.0`) and a console client (`dotnet new console -n RpcClient -f net10.0`). Add `Grpc.Net.Client`, `Google.Protobuf`, `Grpc.Tools` to client and include the same proto as `GrpcServices="Client"`; server uses `GrpcServices="Server"`. Record actual resolved versions. Replace template service registration with `AddGrpc`/`MapGrpcService<ReceiptRpc>()`, configure TLS HTTP/2 endpoint and approved certificate. In this lab lookup is a synthetic fixture, not authoritative financial status. In production delegate to the same authorized receipt port as REST.

```protobuf
syntax = "proto3";
option csharp_namespace = "Bank.Rpc";
package bank.receipts.v1;
service Receipts {
  rpc GetReceipt (ReceiptRequest) returns (ReceiptReply);
  rpc StreamUpdates (StreamRequest) returns (stream Update);
}
message ReceiptRequest { string request_id = 1; }
message ReceiptReply {
  string request_id = 1;
  string state = 2;
  reserved 3;
  int64 amount_minor = 4;
  string currency = 5;
}
message StreamRequest { int64 after_sequence = 1; }
message Update { int64 sequence = 1; string state = 2; }
```

```csharp
using Bank.Rpc;
using Grpc.Core;
public sealed class ReceiptRpc : Receipts.ReceiptsBase
{
    public override async Task<ReceiptReply> GetReceipt(ReceiptRequest request,ServerCallContext context)
    {
        if(!Guid.TryParse(request.RequestId,out var id))
            throw new RpcException(new Status(StatusCode.InvalidArgument,"Invalid request identity"));
        await Task.Delay(100,context.CancellationToken);
        return new ReceiptReply { RequestId=id.ToString(), State="synthetic", AmountMinor=12500,Currency="SGD" };
    }
    public override async Task StreamUpdates(StreamRequest request,IServerStreamWriter<Update> stream,ServerCallContext context)
    {
        if(request.AfterSequence is <0 or >10)
            throw new RpcException(new Status(StatusCode.InvalidArgument,"Invalid cursor"));
        for(long i=request.AfterSequence+1;i<=10;i++) {
            context.CancellationToken.ThrowIfCancellationRequested();
            await stream.WriteAsync(new Update{Sequence=i,State="synthetic"});
            await Task.Delay(100,context.CancellationToken);
        }
    }
}
```

```csharp
using Bank.Rpc;
using Grpc.Net.Client;
using Grpc.Core;
using var channel=GrpcChannel.ForAddress("https://localhost:5444");
var client=new Receipts.ReceiptsClient(channel);
using var cts=new CancellationTokenSource(TimeSpan.FromSeconds(2));
try {
    var result=await client.GetReceiptAsync(new ReceiptRequest{RequestId=Guid.NewGuid().ToString()},
        deadline:DateTime.UtcNow.AddMilliseconds(500),cancellationToken:cts.Token);
    Console.WriteLine(result.State);
} catch(RpcException ex) when(ex.StatusCode==StatusCode.DeadlineExceeded) {
    Console.WriteLine("Deadline exceeded; no inference about durable effects");
}
using var call=client.StreamUpdates(new StreamRequest{AfterSequence=0},deadline:DateTime.UtcNow.AddSeconds(3));
await foreach(var update in call.ResponseStream.ReadAllAsync()) Console.WriteLine(update.Sequence);
```

Reuse channels in production (DI client factory); do not create a channel per RPC. Reduce deadline to 20 ms to exercise cancellation; server may still run until it observes the token. For downstream gRPC calls use `EnableCallContextPropagation` on client factory in supported ASP.NET Core gRPC contexts, or pass the minimum remaining deadline explicitly. Server streaming writes await transport readiness, but upstream producers still need bounds. A cursor must refer to durable authorized history in a real stream; this ten-item fixture only illustrates sequencing. Contract compatibility test: add optional field with new tag, run old client against new server; reserve removed tags; assert semantic meaning, not just successful decoding.

### Lab F — SSE, WebSocket and bounded backpressure

Add these endpoints to a separate loopback-only web project. The sample streams synthetic updates, not financial receipts. Register `app.UseWebSockets()` before mapping the endpoint. Limit concurrent streams using the concurrency limiter from Lab C or equivalent; stream capacity is separate from payment capacity in production. Authenticate before opening stream, authorize subscription and reevaluate entitlement on reconnect/expiry. Browser cookies require origin/CSRF controls appropriate to the transport; WebSocket origin validation alone is not authentication.

```csharp
app.UseWebSockets();
app.MapGet("/events",async (HttpContext ctx,CancellationToken ct)=> {
    ctx.Response.ContentType="text/event-stream";
    ctx.Response.Headers.CacheControl="no-store";
    var last=ctx.Request.Headers["Last-Event-ID"].ToString();
    var start=long.TryParse(last,out var x) && x is >=0 and <=10 ? x : 0;
    for(long i=start+1;i<=10;i++) {
        await ctx.Response.WriteAsync($"id: {i}\nevent: status\ndata: synthetic-{i}\n\n",ct);
        await ctx.Response.Body.FlushAsync(ct);
        await Task.Delay(150,ct);
    }
});
app.MapGet("/ws",async (HttpContext ctx)=> {
    if(!ctx.WebSockets.IsWebSocketRequest) {ctx.Response.StatusCode=400;return;}
    using var ws=await ctx.WebSockets.AcceptWebSocketAsync();
    using var timeout=CancellationTokenSource.CreateLinkedTokenSource(ctx.RequestAborted);
    timeout.CancelAfter(TimeSpan.FromSeconds(15));
    var ct=timeout.Token;
    var buffer=new byte[1024];
    try {
        while(ws.State==System.Net.WebSockets.WebSocketState.Open) {
            var r=await ws.ReceiveAsync(buffer.AsMemory(),ct);
            if(r.MessageType==System.Net.WebSockets.WebSocketMessageType.Close) {
                await ws.CloseOutputAsync(System.Net.WebSockets.WebSocketCloseStatus.NormalClosure,"bye",ct);break;
            }
            // Reject fragmentation for this intentionally restricted demo protocol.
            if(!r.EndOfMessage || r.MessageType!=System.Net.WebSockets.WebSocketMessageType.Text) {
                await ws.CloseAsync(System.Net.WebSockets.WebSocketCloseStatus.InvalidPayloadData,"Unsupported message",ct);break;
            }
            await ws.SendAsync(buffer.AsMemory(0,r.Count),System.Net.WebSockets.WebSocketMessageType.Text,true,ct);
        }
    } catch(OperationCanceledException) {ws.Abort();}
});
```

`curl -N http://127.0.0.1:PORT/events` shows flushing; reconnect with `-H 'Last-Event-ID: 5'`. WebSocket client (`ClientWebSocket`) connects to local `ws://` development endpoint, sends UTF-8 text and reads complete response. Production uses `wss://`, limits message sizes including fragmentation, and validates payloads; demo echo must never be exposed publicly. SSE finite stream ends; browser may reconnect repeatedly, so production terminal events or client closure policy is needed.

Bounded producer-consumer demonstration (console or test project):

```csharp
using System.Threading.Channels;
using var stop=new CancellationTokenSource(TimeSpan.FromSeconds(10));
var ct=stop.Token;
var q=Channel.CreateBounded<int>(new BoundedChannelOptions(8){FullMode=BoundedChannelFullMode.Wait,SingleWriter=true,SingleReader=true});
async Task Produce(){try{for(int i=0;i<100;i++) await q.Writer.WriteAsync(i,ct);q.Writer.TryComplete();}
catch(Exception e){q.Writer.TryComplete(e);throw;}}
async Task Consume(){await foreach(var i in q.Reader.ReadAllAsync(ct)){await Task.Delay(10,ct);Console.WriteLine(i);}}
await Task.WhenAll(Produce(),Consume());
```

Measure producer wait and queue depth with slow consumer; verify no unbounded growth. In a multi-consumer production pipeline supervise faults, cancel siblings, join all tasks and do not block indefinitely on a failed reader. A Channel is volatile; use a durable broker or job store for accepted financial work.

### Lab G — Outbox/inbox, lease and duplicate delivery

The following local SQL simulator exercises durable publication intent and deduplication without claiming a real broker is installed. `ClaimEvent` returns lease ownership with the event. Simulated publication calls `ApplyEvent` in a separate transaction; completion calls `MarkSent` after consumer commit. Real brokers acknowledge publish and consume separately, and consumers may run elsewhere. This simulator deliberately combines the publication completion after consumer effect; not a real broker protocol. Consumer dedup is atomic with projection increment, and accepts only events from trusted local outbox. For external messages validate sender, schema, tenant, canonical payload hash and event ID before deduplication.

```sql
USE NetworkDecisionLab;
GO
CREATE OR ALTER PROCEDURE dbo.ClaimEvent @Owner uniqueidentifier AS
BEGIN
 SET NOCOUNT ON;
 IF @Owner IS NULL THROW 51100,'Owner required',1;
 ;WITH c AS (
  SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,ROWLOCK,READCOMMITTEDLOCK)
  WHERE SentUtc IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
  ORDER BY CreatedUtc,EventId
 ) UPDATE c SET Owner=@Owner,LeaseUntil=DATEADD(second,20,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.TenantId,inserted.RequestId,inserted.LeaseUntil;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApplyEvent @EventId uniqueidentifier AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51101,'Outer transaction not supported',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @t int;
  SELECT @t=TenantId FROM dbo.Outbox WHERE EventId=@EventId;
  IF @t IS NULL THROW 51102,'Unknown event',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE Consumer='summary-v1' AND EventId=@EventId)
  BEGIN
   INSERT dbo.Inbox VALUES('summary-v1',@EventId);
   UPDATE dbo.Projection SET TransferCount=TransferCount+1 WHERE TenantId=@t;
   IF @@ROWCOUNT<>1 THROW 51103,'Missing projection',1;
  END;
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkSent @EventId uniqueidentifier,@Owner uniqueidentifier AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND Owner=@Owner AND LeaseUntil>SYSUTCDATETIME() AND SentUtc IS NULL;
 IF @@ROWCOUNT<>1 THROW 51104,'Lease lost or event complete',1;
END;
GO
```

Generate a fresh owner UUID for every claim, not a stable worker identity. Claim/mark procedures are intended as autocommit statements. SQL `READPAST` can still block on page locks; test indexing and isolation. `CreatedUtc` is not commit order; the projection count is commutative. For order-sensitive balance projections use per-stream positions assigned atomically with writes and compare expected next version, as in Guide 01. Never use this claim order as global financial sequence.

```sql
DECLARE @o uniqueidentifier=NEWID();
EXEC dbo.ClaimEvent @Owner=@o;
SELECT @o AS Owner;
-- Copy returned event/owner values to separate commands:
-- EXEC dbo.ApplyEvent @EventId='...';
-- EXEC dbo.ApplyEvent @EventId='...'; -- duplicate, no second increment
-- EXEC dbo.MarkSent @EventId='...',@Owner='...';
SELECT * FROM dbo.Projection;
SELECT * FROM dbo.Inbox;
```

Fault tests: stop after claim, let lease expire, reclaim with new owner; original owner cannot mark sent. Stop after ApplyEvent commit before MarkSent, reclaim and apply again, count unchanged. A real broker redelivery after lost ACK follows the same durable dedup principle. A stale worker can still publish an event; consumer idempotency is required. Lease token guards completion only, not external effects. Store attempts, next due, last safe error, dead state and redrive audit in production. Broker choice (Azure Service Bus, RabbitMQ, Kafka) is deferred to messaging guide; compare real durability, ordering and transactions in integration tests.

### Lab H — DNS, Redis, TLS and network diagnostics

Local checks (Linux examples; use equivalent tools on your OS):

```bash
getent ahosts localhost
# For approved test service DNS only:
# dig +noall +answer lab.example.internal A
ss -tanp
ss -ti
curl -s -o /dev/null -w 'dns=%{time_namelookup} connect=%{time_connect} tls=%{time_appconnect} ttfb=%{time_starttransfer} total=%{time_total}\n' https://localhost:5443/probe
openssl s_client -connect localhost:5443 -servername localhost -alpn h2 -verify_hostname localhost -verify_return_error -CAfile lab-ca.pem </dev/null
redis-cli -p 16379 SET netlab:t1:catalog:v1 'Synthetic SGD catalog' EX 60
redis-cli -p 16379 INFO stats
redis-cli -p 16379 INFO replication
redis-cli -p 16379 --latency
```

The openssl example assumes `lab-ca.pem` is an explicitly trusted test CA/certificate file. Timing variables are cumulative; subtract previous milestones to estimate stages on a new connection. Reused connection may report zeros for setup phases; redirects/proxies complicate interpretation. `ss -ti` exposes RTT, cwnd and retransmission information where available; not every OS reports same fields. Use `tcpdump -i lo -w lab.pcap 'tcp port 5443 or udp port 5443'` only on isolated test traffic with permission. TLS encrypts application data; do not export session keys or customer traffic. QUIC encrypts much transport metadata; Wireshark analysis is limited without appropriate lab secrets. Use `dotnet-counters monitor --process-id PID --counters System.Net.Http,System.Net.Sockets,System.Net.NameResolution,System.Runtime` and inspect supported instruments for runtime version. Compare DNS failures, TLS failures, connection acquisition, server processing and body download. Never label every long dependency span as network latency: SQL blocking and app queues also contribute.

Service discovery experiment: use two local hostnames/addresses behind an approved development DNS resolver; change the record and TTL, maintain an established pooled connection, then compare after `PooledConnectionLifetime` expires. Existing requests are not intentionally terminated merely because lifetime elapsed. New connections resolve DNS subject to OS/resolver caching. `IHttpClientFactory` pools handlers; long-lived client plus configured SocketsHttpHandler is another valid strategy [R17–R18]. Do not capture short-lived typed clients in singleton services unless lifetime design explicitly supports it. HTTP/2 multiplexed streams are subject to peer stream limits; `MaxConnectionsPerServer` is not a universal stream concurrency cap. Configure independent admission limits.

mTLS implementation fragment (separate secured host; certificates provisioned by approved lab CA, not included). Require certificate on the dedicated listener, configure ASP.NET Core certificate authentication and validate mapped identity in authorization. Do not allow proxy-forwarded cert headers from arbitrary clients.

```csharp
// Package: Microsoft.AspNetCore.Authentication.Certificate (10.x)
using Microsoft.AspNetCore.Authentication.Certificate;
using Microsoft.AspNetCore.Server.Kestrel.Https;
using System.Security.Cryptography.X509Certificates;
// In builder setup, server cert from secured configuration:
// builder.WebHost.ConfigureKestrel(k => k.ListenLocalhost(5445,l=>l.UseHttps(h=>{
//     h.ServerCertificate=serverCertificate;
//     h.ClientCertificateMode=ClientCertificateMode.RequireCertificate;
// })));
builder.Services.AddAuthentication(CertificateAuthenticationDefaults.AuthenticationScheme)
    .AddCertificate(o=> {
        o.AllowedCertificateTypes=CertificateTypes.Chained;
        o.RevocationMode=X509RevocationMode.Online;
    });
builder.Services.AddAuthorization();
// app.UseAuthentication(); app.UseAuthorization();
// Map endpoints with explicit resource policy and certificate-to-service mapping.
```

This fragment relies on OS trust and configured revocation infrastructure; online revocation checks may be unavailable in isolated environments. Do not disable them without approved policy. Add certificate-to-principal mapping with `OnCertificateValidated` or a reviewed identity service, reject unrecognized certificates, require specific authorization policy. Test no cert, wrong trust root, expired cert, wrong service identity and rollover. Client uses `HttpClientHandler.ClientCertificates.Add(clientCert)` with private key secured; server hostname validation remains enabled. For Entra workload access use appropriate token acquisition library and validate API audience/issuer; never forward a token intended for a different resource.

### Lab I — Concurrency, ambiguous commit and chaos exercises

Reset only a fresh disposable database before independent scenarios. For concurrency execute in two sessions (or two Node processes), same source and different request IDs, both amount 80000. From opening balances, one succeeds and one fails with 51005. Race same key and identical payload: one receipt and two legs total. Race same key with different amount: one winner, one 51003. For deterministic overlap hold the account lock in an independent session, start both requests, release lock within budget, inspect outcomes. If budget expires, retry only original identities; test harness must distinguish timeout from business rejection.

```sql
-- Session A: hold lock (release promptly; disposable lab only)
BEGIN TRAN;
SELECT BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=1 AND AccountId=1;
-- start clients in session B/C, then COMMIT here
COMMIT;
-- Separate rollback test with a fresh identity:
DECLARE @k uniqueidentifier=NEWID();
BEGIN TRY EXEC dbo.PostTransfer 1,@k,1,2,12500,1; END TRY
BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
SELECT * FROM dbo.Receipt WHERE RequestId=@k;
```

| Experiment | Injection | Expected invariant / evidence | Stop condition |
|---|---|---|---|
| Lost acknowledgement | X-Lab-Drop-Ack after commit | Same key replay returns existing receipt | Any duplicate leg |
| Real connection reset | Disposable proxy disconnect response path | Unknown until receipt verification | Uncontrolled retries |
| SQL unavailable | Stop test container | No invented success; bounded admission | Other workloads affected |
| Redis unavailable | Stop Redis | Catalog fails; payment SQL path unaffected | Origin storm |
| Slow reader | Delay stream consumption | Bounded buffering, cancellation | Memory exceeds budget |
| DNS change | Replace approved local endpoint record | New connections move eventually | Unexpected destination |
| TLS cert failure | Present untrusted lab certificate | Fail closed | Any bypass |
| Duplicate delivery | Repeat ApplyEvent | Projection increments once | Projection drift |
| Worker death | Stop before MarkSent | Reclaim and idempotent apply | Lease never recovers |
| Network loss | Isolated namespace netem | Tail latency rises, deadlines enforced | Host/network side effects |

For Linux netem use a dedicated disposable namespace or container interface, not host default route. Example inside an isolated namespace with explicit permission: `tc qdisc add dev eth0 root netem delay 40ms 5ms loss 1%`; cleanup `tc qdisc del dev eth0 root`. This applies egress only; both directions require separate controlled injection. Record exact interface, seed where supported, duration and cleanup. Do not run against production or shared host. For true lost-ACK tests place a fault proxy between client and server, use a test barrier after DB commit, sever response path, verify SQL independently. A simple server abort tests ambiguity at the application boundary but not packet-level timing. Chaos hypothesis: accepted financial identity remains unique and reconciled while response SLO may degrade. Stop on any integrity failure, uncontrolled queue, missing audit evidence or impact outside sandbox.

Reconciliation on quiesced fixture (or a consistent approved snapshot across all queries):

```sql
-- Exact expected signed legs, not just global sum.
SELECT r.TenantId,r.RequestId
FROM dbo.Receipt r
LEFT JOIN dbo.Posting a ON a.TenantId=r.TenantId AND a.RequestId=r.RequestId AND a.Leg=1
LEFT JOIN dbo.Posting b ON b.TenantId=r.TenantId AND b.RequestId=r.RequestId AND b.Leg=2
WHERE a.RequestId IS NULL OR b.RequestId IS NULL OR a.AccountId<>r.SourceId
 OR b.AccountId<>r.DestinationId OR a.SignedMinor<>-r.AmountMinor OR b.SignedMinor<>r.AmountMinor;
SELECT a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor+COALESCE(SUM(p.SignedMinor),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>a.OpeningMinor+COALESCE(SUM(p.SignedMinor),0);
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
 ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId WHERE o.EventId IS NULL;
SELECT p.TenantId,p.TransferCount,COUNT_BIG(i.EventId) AS Applied
FROM dbo.Projection p LEFT JOIN dbo.Outbox o ON o.TenantId=p.TenantId
LEFT JOIN dbo.Inbox i ON i.Consumer='summary-v1' AND i.EventId=o.EventId
GROUP BY p.TenantId,p.TransferCount HAVING p.TransferCount<>COUNT_BIG(i.EventId);
```

All mismatch queries should return zero rows. Also compare receipt payloads against an independently recorded expected instruction manifest (not reconstructed from receipts), and compare all expected event deliveries after drain. Global conservation alone misses wrong-account or wrong-amount postings. Synthetic fixtures are far simpler than full general ledger, fees, FX, settlement and reversals.

### Lab J — Automated verification and performance benchmarking

Example xUnit integration test, run against fresh lab DB and two running nodes. The test asserts stable same-key replay, not just status. Use unique identities per test and reset data between tests; disable concurrent tests sharing mutable fixture. This test deliberately assumes an isolated opening state and uses administrative read connection for independent oracle. Add Microsoft.Data.SqlClient to Tests. Never set LAB_TEST_SQL to a production database.

```csharp
using System.Net.Http.Json;
using Microsoft.Data.SqlClient;
using Xunit;
public sealed class NetworkTests
{
    [Fact]
    public async Task DuplicateAcrossNodesCommitsOnce()
    {
        using var a=new HttpClient{BaseAddress=new Uri("http://127.0.0.1:5101")};
        using var b=new HttpClient{BaseAddress=new Uri("http://127.0.0.1:5102")};
        using var cts=new CancellationTokenSource(TimeSpan.FromSeconds(15));
        var id=Guid.NewGuid();var body=new{sourceId=1,destinationId=2,amountMinor=12500L};
        var calls=await Task.WhenAll(a.PostAsJsonAsync($"/payments/{id}",body,cts.Token),b.PostAsJsonAsync($"/payments/{id}",body,cts.Token));
        try { foreach(var r in calls) r.EnsureSuccessStatusCode(); }
        finally { foreach(var r in calls) r.Dispose(); }
        await using var sql=new SqlConnection(Environment.GetEnvironmentVariable("LAB_TEST_SQL") ?? throw new InvalidOperationException());
        await sql.OpenAsync(cts.Token);
        await using var cmd=new SqlCommand("SELECT COUNT(*) FROM dbo.Posting WHERE TenantId=1 AND RequestId=@id",sql);
        cmd.Parameters.Add("@id",System.Data.SqlDbType.UniqueIdentifier).Value=id;
        Assert.Equal(2,Convert.ToInt32(await cmd.ExecuteScalarAsync(cts.Token)));
        // Extend with exact signed legs, receipt payload, outbox and per-account checks from Lab I.
    }
}
```

Architecture tests after extracting projects: assert Domain assembly has no SqlClient, Redis, ASP.NET Core or Grpc references; Application defines transport-independent ports; Infrastructure implements ports; only host composition root wires transport adapters. Contract tests verify stable HTTP error codes, Protobuf compatibility, status/cursor semantics, trace headers, payload bounds and resource authorization. Use real TLS host tests, not just WebApplicationFactory (in-memory transport does not establish network/TLS behavior). Add Testcontainers for real SQL/Redis and disposable proxy; pin image digests, isolate test DB and ports, tear down on failure. See Backend Guide 18 for fixture patterns.

k6 read-only workload (`probe.js`) avoids exhausting synthetic balances. Separate financial goodput workload should pre-seed sufficient funds, generate unique stable IDs per logical instruction, keep an independent expected manifest and reconcile afterwards. Do not count business rejections as successful financial postings.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{probe:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'60s',preAllocatedVUs:30,maxVUs:100}},thresholds:{http_req_duration:['p(95)<100','p(99)<250'],http_req_failed:['rate<0.01'],dropped_iterations:['count==0']}};
export default function(){const r=http.get(`${__ENV.BASE_URL||'http://127.0.0.1:5101'}/probe`,{timeout:'2s'});check(r,{'200':x=>x.status===200});}
```

Run `k6 run probe.js`. Thresholds are illustrative, not approved production SLOs. Compare cold vs warm connections, direct vs proxy, H1 vs H2 vs H3 using capable clients, JSON vs Protobuf equivalent payload, unary vs batch vs streaming, with/without bounded retries, delay/loss conditions. k6 protocol support depends on version/build; do not assume it can generate HTTP/3. Use dedicated clients for unsupported protocols and document tool/version. Capture offered arrival rate, completed goodput, errors, dropped iterations, timeouts, CPU, allocations, GC, socket counts, retransmission, connection acquisition, SQL waits, Redis errors and queue depth. Warm up separately; repeat runs with fixed resource limits and same workload. Open-loop load avoids hiding saturation through closed-loop client wait, but insufficient load-generator capacity still biases results. Report sample count, test duration, percentiles and confidence/variance; retain artifacts. No measured benchmark values supplied.

## 06. Enterprise banking scenarios

### 6.1 Retail internal transfer

REST command with stable identity, strict monetary validation, current tenant and account authorization, local SQL atomic transaction, receipt lookup. Return committed response only after durable commit; if deadline or response failure, show pending verification. The same request identity may be replayed only with matching payload. Do not let a mobile app create a new ID on network reconnect. Protect maker-checker and daily limits inside authoritative transaction where required; this lab does not implement them (see Backend Guide 16 and Capstone).

### 6.2 Partner payment rail

```mermaid
stateDiagram-v2
 [*] --> Reserved
 Reserved --> SubmissionPending: durable rail reference
 SubmissionPending --> AwaitingConfirmation: send
 AwaitingConfirmation --> Unknown: timeout or reset
 AwaitingConfirmation --> CapturePending: confirmed
 AwaitingConfirmation --> ReleasePending: definitive decline
 Unknown --> CapturePending: authoritative confirmation
 Unknown --> ReleasePending: authoritative rejection
 CapturePending --> Settled: idempotent capture commit
 ReleasePending --> Released: idempotent release commit
 Settled --> [*]
 Released --> [*]
```

A partner TLS-authenticated channel is not proof of settlement. Persist rail reference before network dispatch, verify partner replay and status-query contract, retain reservation on uncertain outcome, reconcile against external authoritative evidence. Capture/release are durable transitions with their own idempotency identities. Do not compensate an unknown payment by releasing funds prematurely. Escalate aged unknown states to authorized operations.

### 6.3 Market data and FX quotes

Streaming gRPC or WebSocket for live indicative rates; sequence numbers, snapshot plus delta and explicit resync on gaps. Do not use stale indicative values as executable quotes. An executable quote has authoritative version, expiry, currency pair and approved amount; commit revalidates against source. UDP may be suitable for specialized multicast feeds with separate loss recovery, not general reliable financial command delivery.

### 6.4 Customer payment status

SSE for one-way UI status updates with polling fallback. Durable status endpoint is authoritative; stream hints may be delayed, duplicated or lost. Authenticate each connection, use tenant-scoped cursor, enforce retention and resume or return reset-required with full snapshot. Never place account identifiers or tokens in query strings unless a reviewed short-lived mechanism explicitly requires it. Rate-limit connections and reconnect storms.

### 6.5 Corporate bulk file and reporting

Large batch uses durable manifest (file digest, approved actor, expected item count/control totals), bounded upload and per-item durable acceptance. Stream transport reduces buffering, not need for checkpoints. If upload fails midstream, resume from verified offset or reupload same immutable file identity. Use asynchronous processing and status resource. Reporting read replicas and caches can use approved bounded freshness; do not query them for available funds.

### 6.6 Multi-region and partner isolation

Separate bulkheads for partner calls, customer commands, notifications and reporting. A single partner outage must not exhaust every API connection/worker. Maintain per-region traffic and dependency budgets, account for deployment surge, enforce one authoritative writer or approved escrow protocol. DNS failover alone cannot prevent split brain; require fencing and verified database role. Keep external data egress allowlisted and audit identity changes. Recovery after failover checks receipt durability, outbox completeness and settlement references before reopening financial admission.

## 07. Performance, security and operations

### 7.1 Worked capacity calculations

| Model | Formula | Worked example | Assumptions |
|---|---|---|---|
| Serialization time | bytes×8 / bit/s | 256 KiB at 20 Mbit/s ≈104.86 ms | No framing or congestion overhead |
| Propagation | distance / speed | 5000 km at 200000 km/s ≈25 ms one-way | Ideal fiber path; real routes longer |
| Bandwidth-delay product | rate × RTT | 100 Mbit/s ×80 ms =1 MB | Steady-state path |
| Window-bound throughput | window / RTT | 64 KiB /80 ms =6.55 Mbit/s | Single effective window |
| Little's Law | L=λW | 800 req/s ×.15 s =120 in-flight | Stable system, matching population |
| SQL occupancy | λ × calls × hold time | 800×1.5×.025=30 connections | Mean occupancy; not pool size |
| HTTP payload rate | λ × bytes | 2000×4096=8.192 MB/s | One payload per operation |
| Connection setup | RTT components | TCP 1 RTT + TLS1.3 1 RTT + request/response 1 RTT ≈120 ms at 40 ms RTT | Cold, no DNS/processing, no resumption |
| Fan-out deadline | p^n | .99^10≈90.44% | Independent calls, all required |
| Retry amplification | sum(p^i), i=0..a-1 | p=.1,a=3 ->1.11 attempts | Independent retryable failures |
| Nested retries | a^layers | 3^3=27 worst-case attempts | Fully nested, no shared budget |
| Backlog drain | B/(μ−λ) | 150000/(750−500)=600 s | Constant rates, μ>λ |
| Queue memory | items×bytes | 10000×4096≈39.06 MiB | Payload only; overhead extra |

TCP+TLS setup example assumes ordinary full TLS 1.3 over TCP and request after handshake; QUIC can integrate transport and cryptographic handshake, commonly reducing setup RTT count, but discovery, validation, loss and protocol negotiation matter. Reuse usually dominates handshake optimization. Do not compare throughput from a single stream to aggregate multiplexed throughput without recording concurrency and payload.

Deadline budget example: 500 ms user request; gateway/admission 40, application validation 30, dependency total 300, serialization/response 50, reserve 80. Two attempts at 100 ms each + jittered backoff max 40 ms leave 60 ms inside dependency total for overhead. This is a design allocation, not additive percentile math. Reject early when remaining budget cannot support safe work. Streaming has separate idle and total duration policies; long-lived connections consume resources even without messages.

M/M/1 illustration: service rate 100/s and arrival 90/s gives mean response 1/(100−90)=100 ms, vs 20 ms at 50/s. Model assumes Poisson arrivals, exponential service times, one server and unlimited queue; production has bounded queues and nonexponential tails. Near saturation, retries magnify load. Set admission to preserve goodput, not maximize raw request count.

### 7.2 SLO, SLA and error budgets

Define eligible requests and success semantics before measuring. Example availability SLO 99.9% over 30 days with 10 million eligible operations permits 10000 bad operations. A 1.44% bad rate burns budget at 14.4×. Use multi-window alerts (e.g., 1h and 5m at 14.4×, 6h and 30m at 6×); tune to traffic. Expose unknown outcomes separately from known rejections and track age to resolution. An HTTP response can meet latency SLO yet fail reconciliation; financial integrity has independent zero-unexplained-discrepancy objective, not an allowed error budget. SLA is contract-specific and not inferred from these example targets.

### 7.3 Security and operational control matrix

| Boundary | Control | Evidence |
|---|---|---|
| Ingress | TLS, request/header/body limits, auth, rate limiter | Invalid token/cert and oversized request tests |
| Service-to-service | Workload identity, audience, mTLS where needed | Certificate rollover and role tests |
| DNS/discovery | Trusted resolver, egress allowlist | Endpoint churn and unauthorized target denial |
| Proxy | Trusted forwarding configuration, hop-specific TLS | Spoofed forwarding header rejection |
| Serialization | Explicit DTO, schema bounds, no arbitrary type activation | Compatibility and malformed input tests |
| Streaming | Connection cap, idle/total deadline, resume authorization | Slow reader and reconnect tests |
| Database | Least privilege, encrypted connection, atomic receipts | Permission checks, reconciliation |
| Broker | Producer/consumer ACL, durable config, poison policy | Redelivery and replay tests |
| Redis | TLS/ACL, scoped keys, derived data only | Cache outage and cross-tenant tests |
| Telemetry | Redaction, retention, bounded cardinality | Secret scan of trace/log exports |

Restrict metric dimensions to route template, protocol, bounded status, service and region; never use payment IDs as metric labels. Trace sampling may hide individual events; receipts and audit are durable independent records. Monitor DNS lookup duration, connection setup, pool queue time, TLS handshake failures, current connections/streams, request duration, retransmission, broker lag, outbox oldest age, dedup hits, unknown outcome age and reconciliation. Use OpenTelemetry instrumentation and W3C propagation, not custom IDs as substitutes for trace context. Correlate SQL dependency spans with current `sys.dm_exec_requests`, Query Store intervals and Extended Events; a dependency span includes network/driver/server time, Query Store aggregates execution and is not per-request trace storage.

### 7.4 Operational runbooks

| Incident | Immediate containment | Diagnosis and recovery | Evidence before closure |
|---|---|---|---|
| DNS failure | Bound retries, fail closed for unknown endpoints | Resolver health, TTL, registry, route | Approved endpoint reachable; no misrouting |
| TLS failure | Do not bypass validation | Chain, SAN, clocks, revocation, rollover | Valid peer identity restored |
| Connection exhaustion | Shed noncritical traffic | Socket/pool counts, churn, NAT, downstream hold times | Stable queues and goodput |
| HTTP/2 skew | Limit overloaded instance | Inspect connection-level balancing, drain/reconnect | Per-instance distribution within budget |
| QUIC unavailable | Approved H2 fallback | UDP path, proxy, ALPN, platform support | Negotiation and latency verified |
| Retry storm | Disable redundant retries, enforce budget | Attempt counts by layer, dependency saturation | Downstream load stabilizes |
| Unknown payment | Preserve request identity | Authoritative receipt, partner status, reconciliation | Outcome established or tracked obligation |
| Broker backlog | Protect write path, bound consumers | Oldest age, partitions, poison messages | Drain and checkpoint verified |
| Streaming slow clients | Apply limits and disconnect policy | Queue memory, per-stream rates | Stable memory and authorized resume |
| Network partition | Fence unsafe writer, protect funds | Routing, database authority, replication durability | No duplicate authority; reconcile |
| Redis outage | Disable uncontrolled origin fallback | Connection state, cache miss amplification | Bounded origin and restored freshness |
| Sensitive trace exposure | Restrict export/access, notify security | Identify fields, retention, affected destinations | Redaction verified, incident actions recorded |

## 08. Best practices and anti-patterns

| ID | Anti-pattern | Corrective engineering standard |
|---|---|---|
| A01 | Treat TCP ACK as payment success | Durable receipt and reconciliation |
| A02 | Treat timeout as rollback | Explicit unknown outcome |
| A03 | New ID after lost response | Same identity and payload |
| A04 | Retry every POST | Replay-safety classification |
| A05 | Hedge financial mutations | No hedging unless rigorously justified and approved |
| A06 | Retry independently at each layer | Shared deadline and retry budget |
| A07 | Infinite dependency timeout | Bounded connect, attempt and total budgets |
| A08 | Ignore cancellation | Propagate cooperative token |
| A09 | Assume cancellation undoes committed work | Verify durable state |
| A10 | One socket read equals message | Explicit bounded framing |
| A11 | UDP assumed reliable | Application semantics or reliable transport |
| A12 | HTTP/2 eliminates all HOL | Account for TCP loss coupling |
| A13 | QUIC eliminates congestion | Measure shared congestion and stream credit |
| A14 | Force HTTP/3 without fallback policy | Verify path and compatibility |
| A15 | Per-request HttpClient/handler | Reuse pooled transport |
| A16 | Infinite DNS connection lifetime | Reviewed lifetime and churn test |
| A17 | DNS rotation guarantees balance | Measure request distribution |
| A18 | Connection limit equals stream limit | Independent stream/admission cap |
| A19 | Unbounded Task.WhenAll | Bounded fan-out |
| A20 | Unbounded streaming buffers | Backpressure and memory limits |
| A21 | Channel treated as durable queue | Durable accepted obligations |
| A22 | ACK before consumer commit | ACK after atomic inbox/effect |
| A23 | Mark outbox sent before publish | Confirm broker acceptance then mark |
| A24 | Exactly-once transport equals exactly-once business | Deduplicate effect boundary |
| A25 | Global order from broker timestamp | Explicit scoped sequence |
| A26 | Ignore missing sequence | Gap detection and replay |
| A27 | Reuse Protobuf tags | Reserve retired numbers |
| A28 | Monetary float/double | Integer minor units or exact decimal |
| A29 | SSE status treated as authoritative | Durable status query |
| A30 | Trust-all TLS callback | Chain and hostname verification |
| A31 | mTLS equals authorization | Map peer and enforce entitlement |
| A32 | Forward token to wrong audience | Resource-specific token |
| A33 | Trust arbitrary forwarding headers | Trusted proxy configuration |
| A34 | Customer IDs in metric labels | Bounded dimensions |
| A35 | Baggage as authorization | Trusted authenticated claims |
| A36 | Redis balance authorizes debit | Authoritative conditional SQL |
| A37 | DNS failover provides fencing | Resource-side authority validation |
| A38 | Compare protocol benchmark with different payloads | Controlled equivalent workload |
| A39 | Average p99 across replicas | Aggregate distributions correctly |
| A40 | Ignore dropped load iterations | Measure offered and completed load |
| A41 | Reconcile only total balance | Verify exact instruction and postings |
| A42 | Deploy debug fault headers | Isolate and remove lab hooks |

## 09. Testing and validation

Use independent fixture state and reproducible seeds. A test outcome is evidence only after execution; these are proposed acceptance scenarios. Separate unit, contract, real-network, real-provider, security, load and chaos suites. Capture test version, runtime, OS, protocol negotiation, topology, input manifest, traces, SQL outputs and resource metrics. Include negative cases as release gates.

| Test | Layer | Expected result |
|---|---|---|
| T01 partial TCP header | Wire | Read completes only after full prefix |
| T02 truncated body | Wire | End-of-stream failure, bounded memory |
| T03 oversized frame | Wire | Reject before allocation |
| T04 UDP reordered fixture | Wire | Sequence detects gaps/reordering |
| T05 DNS record change | Network | New connections follow approved resolution eventually |
| T06 DNS unavailable | Network | Bounded failure, no unexpected target |
| T07 H1 negotiation | Transport | Actual version recorded |
| T08 H2 negotiation | Transport | Actual version recorded |
| T09 H3 unsupported | Transport | Explicit fallback or strict failure |
| T10 UDP blocked | Transport | Approved H2 fallback |
| T11 reused connection | Transport | No unnecessary handshakes |
| T12 stream limit reached | Transport | Bounded queue/admission |
| T13 expired TLS cert | Security | Fail closed |
| T14 wrong hostname | Security | Fail closed |
| T15 untrusted client cert | Security | Denied |
| T16 valid cert wrong role | Security | Denied |
| T17 rollover | Security | Approved overlap only |
| T18 wrong token audience | Security | Denied |
| T19 spoofed tenant | Security | No cross-tenant effect |
| T20 oversized JSON | Contract | Rejected by configured limit |
| T21 invalid amount | Domain | Rejected, no effects |
| T22 Protobuf additive field | Contract | Old client compatible |
| T23 removed tag reuse | Contract | CI compatibility gate rejects |
| T24 deadline exceeded | RPC | Bounded client wait, uncertainty retained |
| T25 cancellation propagation | RPC | Server observes token where supported |
| T26 SSE reconnect | Streaming | Resume after authorized cursor |
| T27 expired cursor | Streaming | Reset/snapshot contract |
| T28 slow consumer | Streaming | Bounded memory and policy applied |
| T29 fragmented unsupported WS | Streaming | Close safely in demo |
| T30 excessive connections | Streaming | Admission rejected |
| T31 duplicate REST key | SQL/API | Single receipt and two exact postings |
| T32 changed payload same key | SQL/API | Conflict |
| T33 competing debits | SQL | No overdraft |
| T34 failure after debit | SQL | Full rollback |
| T35 lost acknowledgement | API | Same identity recovers receipt |
| T36 SQL timeout | API | Unknown until verified |
| T37 Redis unavailable | API | Payment unaffected; catalog policy |
| T38 duplicate event | Messaging | One projection effect |
| T39 lease expired | Messaging | Stale owner cannot mark |
| T40 consumer crash after commit | Messaging | Redelivery harmless |
| T41 poison event | Messaging | Quarantine in production extension |
| T42 out-of-order event | Messaging | Gap policy for ordered projection |
| T43 trace propagation | Telemetry | Parent/child relationship preserved |
| T44 sensitive baggage | Security | Dropped/redacted per policy |
| T45 retry budget exhausted | Resilience | Bounded total attempts |
| T46 dependency saturation | Load | Admission protects goodput |
| T47 packet loss | Chaos | Tail impact measured, invariants preserved |
| T48 process termination | Chaos | Durable receipt/outbox recover |
| T49 reconciliation mismatch | Finance | Alert even when total balanced |
| T50 architecture dependency | Build | Forbidden transport dependencies rejected |
| T51 deployment surge | Load | Aggregate pools within DB budget |
| T52 long soak | Load | No uncontrolled memory/socket growth |
| T53 protocol downgrade | Security | Minimum approved policy enforced |
| T54 HA forced failover | DR | Authority and durability checked before reopening |

Benchmark evidence worksheet (fill only after running): workload/version; topology; CPU/memory limits; protocol negotiated; RTT/loss; payload bytes; offered rate; completed goodput; p50/p95/p99; error/unknown/rejection rates; attempts per operation; CPU; GC; connections; queue length; SQL logical reads/waits; reconciliation discrepancies. Compare baseline and candidate over repeated runs, hold correctness and security constant. A change is accepted only if target improvements are measurable and no approved guardrail regresses. No benchmark result is fabricated here.

## 10. Production readiness checklist

- [ ] Business completion defined independently of transport ACK.
- [ ] Stable request identity and payload equivalence contract approved.
- [ ] Receipt durability and authoritative read routing verified.
- [ ] Unknown outcomes represented explicitly in client and operations.
- [ ] Financial writes cannot be hedged by default.
- [ ] Reconciliation covers exact accounts, amounts and directions.
- [ ] Protocol choice documented per interaction.
- [ ] HTTP version negotiation tested end-to-end and per hop.
- [ ] QUIC fallback and UDP connectivity verified where applicable.
- [ ] DNS TTL and pooled connection lifetime validated.
- [ ] Discovery endpoints constrained to approved targets.
- [ ] Load balancing measured with long-lived connections.
- [ ] Connection, stream and request concurrency budgets explicit.
- [ ] Aggregate pools account for replica and deployment surge.
- [ ] Queue limits and load shedding behavior tested.
- [ ] Connect, attempt, idle and total deadlines defined.
- [ ] Cancellation propagated and business semantics documented.
- [ ] Retry owner, max attempts, jitter and budget approved.
- [ ] Circuit breaker thresholds and recovery tested.
- [ ] HTTP/gRPC error contracts stable and sanitized.
- [ ] Protobuf compatibility checks automated.
- [ ] Frame, header, payload and decompression bounds enforced.
- [ ] Streaming resume and retention policy implemented.
- [ ] Slow reader/reconnect storm tests pass.
- [ ] Broker durability and acknowledgement semantics verified.
- [ ] Outbox and inbox effect boundaries tested.
- [ ] Duplicate and out-of-order delivery policies documented.
- [ ] Poison handling and audited redrive implemented.
- [ ] TLS peer/hostname validation enabled on every protected hop.
- [ ] mTLS identity mapping and authorization verified where used.
- [ ] Certificate/key rotation and revocation policy tested.
- [ ] Replay-prone early data disabled for financial commands.
- [ ] Tenant and resource authorization verified at every boundary.
- [ ] Secrets excluded from source, URL, logs and baggage.
- [ ] W3C context propagation and sampling verified.
- [ ] Metrics cardinality and telemetry retention bounded.
- [ ] Dependency and business SLOs defined separately.
- [ ] Unknown outcomes and oldest backlog alerts operational.
- [ ] Real network fault and partial failure tests executed.
- [ ] Load, stress and soak evidence reviewed.
- [ ] SQL concurrency and rollback tests executed.
- [ ] Failover authority and RPO/RTO tested.
- [ ] Lab-only fault switches removed and access audited.
- [ ] Runbooks rehearsed and ownership assigned.
- [ ] ADR and exception approvals recorded.

## 11. Architecture Decision Record

**ADR-DS-002 — Adopt explicit communication semantics, bounded transport and durable financial recovery**

Status: Proposed. Owners: architecture, payments, security, platform and operations. Context: Phase 02 reference banking backend evolves toward independently deployed components; networks introduce latency, ambiguity and partial failure. Decision:

| Concern | Default |
|---|---|
| Public synchronous API | REST/JSON over TLS; versioned contract |
| Internal typed RPC | gRPC/Protobuf over HTTP/2 when justified |
| HTTP/3 | Optional after compatibility and network evidence |
| Live updates | SSE one-way, WebSocket or gRPC streaming when bidirectional |
| Long-running obligations | Durable messaging and status resource |
| Transport reuse | IHttpClientFactory or reviewed long-lived handler/channel |
| Discovery | Trusted stable endpoint, explicit DNS lifetime and balancing |
| Overload | Bounded concurrency, queues and rate admission |
| Recovery | One budget, safe retry, jitter, circuit breaker |
| Money commands | SQL-authoritative transaction and stable receipt |
| Uncertain outcome | Verify/replay same identity; reconcile |
| Integration | Outbox/inbox, scoped sequence and dedup |
| Security | TLS, workload identity, resource authorization; mTLS where justified |
| Telemetry | OpenTelemetry and W3C Trace Context, bounded dimensions |

Alternatives: bespoke TCP/UDP protocol (reject unless specialized requirements justify lifecycle cost); all gRPC (reject for broad browser/public compatibility without evidence); all synchronous RPC (reject for long-running obligations); all broker (reject for immediate decisions where synchronous contract is appropriate); global active-active financial writes (reject without proven consistency/escrow and recovery). Consequences: more explicit contracts and operational evidence; additional durable storage and recovery tooling; lower risk of accidental duplicate effects and cascading failures. Trade-offs: availability may be sacrificed when authoritative financial state is unreachable; streaming needs stateful reconnect and limits; independent services require version compatibility and trace propagation. Review triggers: partner protocol mandates, observed tail latency, independent scaling requirements, network topology changes, new regulatory/security requirements, failover evidence or contract incompatibility. Success criteria: all mandatory tests pass, no unexplained financial discrepancy, bounded overload/retry behavior, SLO evidence and reviewed security controls.

Reusable ADR template: identifier/status/date/owners; context and invariants; alternatives and evidence; selected protocol and deployment; completion, identity, ordering and consistency semantics; deadline and retry budgets; trust and authorization; capacity and observability; failure/recovery matrix; migration and rollback; test evidence; consequences; review trigger and approval.

## 12. Official technical references

Selected references [R1, R4, R8, R17, R18, R20, R21] were surfaced by web research during authoring; other links are authoritative starting points for further reading and were not individually verified. Use the .NET 10 version selector and check current security patches and package compatibility before implementation. RFCs are primary protocol specifications; product guarantees depend on deployed versions and configuration.

| Ref | Official source |
|---|---|
| R1 | [RFC 9000 — QUIC transport](https://www.rfc-editor.org/rfc/rfc9000) |
| R2 | [RFC 9001 — Using TLS to secure QUIC](https://www.rfc-editor.org/rfc/rfc9001) |
| R3 | [RFC 9002 — QUIC loss detection and congestion control](https://www.rfc-editor.org/rfc/rfc9002) |
| R4 | [RFC 9114 — HTTP/3](https://www.rfc-editor.org/rfc/rfc9114) |
| R5 | [RFC 9293 — TCP](https://www.rfc-editor.org/rfc/rfc9293) |
| R6 | [RFC 768 — UDP](https://www.rfc-editor.org/rfc/rfc768) |
| R7 | [RFC 9110 — HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110) |
| R8 | [RFC 9113 — HTTP/2](https://www.rfc-editor.org/rfc/rfc9113) |
| R9 | [RFC 8446 — TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446) |
| R10 | [RFC 9112 — HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112) |
| R11 | [RFC 1034 — DNS concepts](https://www.rfc-editor.org/rfc/rfc1034) |
| R12 | [RFC 1035 — DNS implementation](https://www.rfc-editor.org/rfc/rfc1035) |
| R13 | [RFC 6455 — WebSocket](https://www.rfc-editor.org/rfc/rfc6455) |
| R14 | [RFC 9204 — QPACK](https://www.rfc-editor.org/rfc/rfc9204) |
| R15 | [RFC 9457 — Problem Details](https://www.rfc-editor.org/rfc/rfc9457) |
| R16 | [W3C Trace Context](https://www.w3.org/TR/trace-context/) |
| R17 | [Microsoft — HttpClient guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines) |
| R18 | [Microsoft — IHttpClientFactory](https://learn.microsoft.com/en-us/dotnet/core/extensions/httpclient-factory) |
| R19 | [Microsoft — gRPC deadlines and cancellation](https://learn.microsoft.com/en-us/aspnet/core/grpc/deadlines-cancellation?view=aspnetcore-10.0) |
| R20 | [Microsoft — gRPC client](https://learn.microsoft.com/en-us/aspnet/core/grpc/client?view=aspnetcore-10.0) |
| R21 | [Microsoft — gRPC configuration](https://learn.microsoft.com/en-us/aspnet/core/grpc/configuration?view=aspnetcore-10.0) |
| R22 | [Microsoft — HTTP/3 in Kestrel](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/kestrel/http3?view=aspnetcore-10.0) |
| R23 | [Microsoft — HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience) |
| R24 | [Microsoft — ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0) |
| R25 | [Microsoft — Certificate authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/certauth?view=aspnetcore-10.0) |
| R26 | [Microsoft — WebSockets](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/websockets?view=aspnetcore-10.0) |
| R27 | [Microsoft — Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels) |
| R28 | [Microsoft — Distributed tracing](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing) |
| R29 | [Microsoft — Networking telemetry](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/telemetry/overview) |
| R30 | [Microsoft — SQL Server connection pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling) |
| R31 | [Microsoft — EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) |
| R32 | [Microsoft — Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection) |
| R33 | [Microsoft — Service Bus transfers and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement) |
| R34 | [Microsoft — Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry) |
| R35 | [Microsoft — Circuit breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker) |
| R36 | [Microsoft — Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead) |
| R37 | [Microsoft — Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga) |
| R38 | [Protocol Buffers — proto3 language guide](https://protobuf.dev/programming-guides/proto3/) |
| R39 | [gRPC — core concepts](https://grpc.io/docs/what-is-grpc/core-concepts/) |
| R40 | [WHATWG HTML — Server-sent events](https://html.spec.whatwg.org/multipage/server-sent-events.html) |
| R41 | [OpenTelemetry — Context propagation](https://opentelemetry.io/docs/concepts/context-propagation/) |
| R42 | [Redis — replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/) |
| R43 | [Kubernetes — Services](https://kubernetes.io/docs/concepts/services-networking/service/) |
| R44 | [Testcontainers for .NET](https://dotnet.testcontainers.org/) |
| R45 | [Grafana k6 documentation](https://grafana.com/docs/k6/latest/) |
| R46 | [RFC 5681 — TCP congestion control](https://www.rfc-editor.org/rfc/rfc5681) |
| R47 | [RFC 7301 — ALPN](https://www.rfc-editor.org/rfc/rfc7301) |
| R48 | [W3C Baggage](https://www.w3.org/TR/baggage/) |

**Validation status:** Markdown structure and local links checked during authoring. .NET SDK and Docker were not present in the authoring environment; C# compilation, live SQL, Redis, TLS/QUIC, gRPC, Mermaid rendering, chaos and benchmarks have not been executed. Separate protocol snippets require the indicated projects/configuration; a complete production identity system, real broker, HA topology and external rail adapter are not delivered. All numerical results are worked models or expected fixture outcomes, not measurements.
