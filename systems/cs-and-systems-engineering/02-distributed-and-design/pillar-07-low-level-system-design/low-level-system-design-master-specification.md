---
status: learning
tags: [systems, cs-and-systems-engineering, distributed-and-design]
updated: 2026-12
---

> **Navigation:** [⬅️ Previous: Pillar 6: High-Level System Design (HLD)](../pillar-06-high-level-system-design/high-level-system-design-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 7 Roadmap](low-level-system-design-roadmap.md) | [Next: Pillar 8: Linux Systems Programming & Observability ➡️](../pillar-08-linux-systems-and-observability/linux-systems-observability-roadmap.md)

---

# 📘 MASTER COMPUTER SCIENCE & SYSTEMS ENGINEERING ROADMAP — PART 4
## PILLAR 7: LOW-LEVEL SYSTEM DESIGN (LLD / OOD & CLEAN ENGINEERING)
## PILLAR 8: LINUX SYSTEMS PROGRAMMING, OBSERVABILITY & CONTAINER INTERNALS
## PILLAR 9: BEHAVIORAL, ENGINEERING LEADERSHIP & STAFF INTERVIEW COMMUNICATION
### 🧭 THE GRAND SYSTEM DESIGN DECISION COMPASS & FINAL ROADMAP SYNTHESIS

> **Author:** Big Tech Principal Software Engineer, Staff Systems Architect & Engineering Educator  
> **Target Audience:** Staff / Principal Software Engineers, Systems Architects, SRE Leads, Infrastructure Engineers, and Engineering Candidates targeting L6/L7+ roles at Tier-1 Tech Companies.  
> **Pedagogical Alignment:** Rigorous 5W1H Taxonomies, Visual State Machines, GoF Patterns in High-Throughput Production, Complete C# / C / eBPF Implementations, Linux Kernel Internals, Container Primitives, Site Reliability Mathematical Models, SRE Multi-Burn Rate Alerting, and Staff-Level Leadership Frameworks.

---

```
========================================================================================================================
             MASTER LOW-LEVEL ARCHITECTURE, KERNEL INTERNALS & SRE OBSERVABILITY TOPOLOGY
========================================================================================================================

 [ CLIENT / INGRESS ]       Mobile Clients / SPAs / Microservices ──► REST / gRPC API Gateway (RFC 7807 / Idempotency)
                                    │                                                      ▲
                                    ▼                                                      │
 [ LOW-LEVEL DESIGN ]       Clean Architecture / Domain-Driven Design (DDD)               │
                            ┌────────────────────────────────────────────────────────────┐ │
                            │ Domain Entities ◄── Value Objects ◄── Aggregates          │ │
                            │        ▲                     ▲                             │ │
                            │ Domain Services      Domain Event Dispatcher (Observer)    │ │
                            │        ▲                     ▲                             │ │
                            │ Repositories (Ports) ◄── Adapter Pipelines (GoF Structural) │ │
                            │ Interceptor Middleware Chain (GoF Chain of Responsibility) │ │
                            └────────────────────────────────────────────────────────────┘ │
                                    │                                                      │
                                    ▼                                                      │
 [ CONCURRENCY RUNTIME ]    ThreadPool / WorkerPool / ActiveObject (C# TaskScheduler)    │
                            Lock-Free CAS Primitives / ReaderWriterLockSlim / TokenBucket │
                                    │                                                      │
                                    ▼                                                      │
 [ USER-SPACE APPS ]        Application Binaries (.NET CLR, Go Runtime, JVM, Rust Engine) │
                                    │                                                      │
                                    ├─── Syscall Interface (strace / ltrace / libc) ───────┤
                                    ▼                                                      ▼
 [ LINUX KERNEL CORE ]      Namespaces (PID, NET, MNT, IPC, UTS, USER) ──► cgroups v2 (CFS Quota / OOM)
                            OverlayFS (Merged / Upper / Work / Lower)  ──► OCI Container Runtime (runc / containerd)
                            VFS Storage Drivers / Page Cache          ──► epoll Event Notification Engine
                                    │                                                      ▲
                                    ▼                                                      │
 [ KERNEL OBSERVABILITY ]   eBPF Bytecode Engine (BPF Verifier + JIT) ──► BPF Maps (Hash / RingBuffer)
                            Kprobes / Uprobes / Tracepoints           ──► Linux perf & FlameGraphs
                                    │                                                      ▲
                                    ▼                                                      │
 [ SRE PLATFORM ]           Three Pillars: Prometheus (Metrics) + Vector (Logs) + OpenTelemetry (Traces)
                            SLI / SLO Multi-Window Multi-Burn Rate Alerting Engine ──► P99.9 Tail Latency Optimization
========================================================================================================================
```

---

# 🏛️ PILLAR 7: LOW-LEVEL SYSTEM DESIGN (LLD / OOD & CLEAN ENGINEERING)

High-Level System Design (HLD) defines the coarse topology of services, networks, caches, and storage engines. Low-Level System Design (LLD), in contrast, governs the internal execution fabric of each binary. It defines how memory, threads, abstractions, domain boundaries, and interfaces interact within a single process space.

A flawed HLD results in bottlenecks across the network; a flawed LLD results in CPU cache thrashing, deadlocks, memory leaks, unmaintainable spaghetti code, brittle ABI/API breakage, and catastrophic regressions under production load. Low-Level Design is the craft of structuring code such that it is simultaneously **computationally efficient**, **thread-safe**, **extensible without modification**, and **semantically aligned with the business domain**.

---

## 1. 🧭 5W1H Taxonomy: Object-Oriented Design & Structural Extensibility

```
┌─────────────────┬────────────────────────────────────────────────────────────────────────────────────────────────┐
│ DIMENSION       │ PRODUCTION ENGINE PROFILE: LOW-LEVEL OBJECT-ORIENTED DESIGN                                   │
├─────────────────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHAT         │ • The rigorous partitioning of responsibilities, data structures, and behavioral contracts     │
│                 │   inside a process runtime using object-oriented, functional, and clean architectural patterns. │
│                 │ • Encompasses SOLID design principles, GoF design patterns, Domain-Driven Design (DDD),        │
│                 │   thread-safe concurrency patterns, and robust API contracts.                                  │
├─────────────────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHO          │ • Systems Software Engineers, Backend Core Developers, Framework Authors, and LLD Interviewees │
│                 │   who must prove mastery over object lifecycles, memory invariants, and design trade-offs.     │
├─────────────────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN         │ • During microservice core implementation, internal library and SDK authoring, high-throughput  │
│                 │   middleware construction, refactoring legacy monolithic codebases, and LLD coding rounds.    │
├─────────────────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE        │ • Within single-process execution boundaries: Application layers, domain logic kernels, cache  │
│                 │   controllers, I/O multiplexers, RPC client wrappers, and database data-access layers (DAL).   │
├─────────────────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY          │ • Maintainability: Codebases outlive their original authors. Decoupled code isolates bugs.     │
│                 │ • Testability: Clean boundaries allow hermetic unit testing without spinning up infrastructure.│
│                 │ • Extensibility: New business rules must be added via extension, never by mutating tested core.│
│                 │ • Performance: Correct encapsulation eliminates redundant allocations, locks, and abstractions│
├─────────────────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW          │ • Mechanics: Interface polymorphism, composition over inheritance, inversion of control (IoC), │
│                 │   domain aggregates enforcing invariants, lock striping, and deterministic resource disposal.  │
│                 │ • Verification: Comprehensive unit testing suites, mutation testing, static code analysis      │
│                 │   (SonarQube, Roslyn analyzers), and concurrency race detection (ThreadSanitizer).             │
└─────────────────┴────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 2. 🧱 SOLID Principles in Real-World Production Systems

The SOLID principles, formulated by Robert C. Martin ("Uncle Bob"), are not mere academic guidelines; they are architectural invariants designed to prevent structural decay ("code rot") in long-lived production systems.

```
========================================================================================================================
                                     SOLID PRINCIPLES ARCHITECTURAL MATRIX
========================================================================================================================

  PRINCIPLE       CORE INVARIANT                       PRODUCTION FAILURE MODE               ARCHITECTURAL RESOLUTION
 ───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  S - Single      A class must have only ONE reason   "God Object" antipattern; changing    Extract domain aggregates;
      Responsibility to change (one actor/boundary).   payment logic breaks invoicing code.  separate business from I/O.
 ───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  O - Open/       Open for extension, CLOSED for      Modifying massive switch/if-else      Strategy Pattern, Plugin
      Closed      modification.                        blocks when adding a new tenant/type. architecture, Middleware chain.
 ───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  L - Liskov      Subtypes must be substitutable      Subclass throws NotSupportedException Virtual base contracts with
      Substitution for their base types transparently. or violates base class invariants.   strict invariant preservation.
 ───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  I - Interface   Clients should not be forced to     Fat interfaces requiring empty/dummy  Role Interfaces (ISP);
      Segregation depend on methods they do not use.  method implementations in adapters.    small, focused interfaces.
 ───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  D - Dependency  High-level modules must NOT depend  High-level payment processor imports  Dependency Injection (DI),
      Inversion   on low-level modules; both depend   concrete AWS DynamoDB client directly. Hexagonal Ports and Adapters.
                  upon abstractions.
========================================================================================================================
```

### 2.1 Single Responsibility Principle (SRP)
- **Deep Principle:** Responsibility is defined by the *source of change* (actors). If the Billing Department and the Audit Compliance Department both require modifications to an `OrderProcessor` class, SRP is violated.
- **Production Impact:** Splitting `OrderProcessor` into `OrderExecutionEngine`, `BillingNotifier`, and `ComplianceAuditLogger` ensures that regulatory compliance changes cannot inadvertently alter the transactional checkout pipeline.

### 2.2 Open/Closed Principle (OCP)
- **Deep Principle:** The system should accept new features through new code (new classes, plugins, strategies) rather than altering existing, battle-tested code paths.
- **Production Impact:** In an exchange order router, adding support for a new exchange (e.g., NASDAQ, CME, Binance) should involve implementing an `IOrderGateway` interface rather than appending case statements to a 2,000-line routing loop.

### 2.3 Liskov Substitution Principle (LSP)
- **Formal Invariant (Barbara Liskov):** Let $\phi(x)$ be a property provable about objects $x$ of type $T$. Then $\phi(y)$ should be true for objects $y$ of type $S$ where $S$ is a subtype of $T$.
  - **Preconditions** cannot be strengthened in a subtype (a subclass cannot demand stricter validation than the base).
  - **Postconditions** cannot be weakened in a subtype (a subclass cannot guarantee less than the base).
  - **Invariants** of the supertype must be preserved in a subtype.
- **Production Violation:** A `ReadOnlySqlRepository` inheriting from `IRepository` that throws `InvalidOperationException` on `Save()` breaks client code expecting polymorphically safe persistence.

### 2.4 Interface Segregation Principle (ISP)
- **Deep Principle:** Clients should depend only on the minimal subset of methods they consume. Fat interfaces create artificial coupling: changing a signature in a billing method forces recompilation and redeployment of read-only reporting workers.
- **Production Impact:** Prefer `IReader<T>` and `IWriter<T>` over a monolithic `IStorageManager<T>`.

### 2.5 Dependency Inversion Principle (DIP) & ABI Stability
- **Deep Principle:** High-level policies (business rules) should be agnostic of low-level mechanisms (databases, message brokers, network protocols). Abstractions belong to the *caller*, not the implementer.
- **Application Binary Interface (ABI) Stability:** In distributed SDK authoring, violating DIP locks consumers into specific transitive third-party dependencies (e.g., depending directly on a specific version of `Newtonsoft.Json` or `Grpc.Core`), triggering dependency hell and runtime diamond-dependency conflicts.

---

## 3. 🏭 Gang of Four (GoF) Design Patterns in Production

Design patterns are formalized, reusable solutions to commonly occurring structural and behavioral challenges in software engineering. In high-performance systems, patterns must be applied with full awareness of **cache locality**, **virtual method dispatch overhead ($vtable$ lookups)**, and **memory allocation profiles**.

```
========================================================================================================================
                                    GOF PATTERNS IN PRODUCTION ARCHITECTURE
========================================================================================================================

 [ CREATIONAL ]      Factory Method    ──► Dynamic plugin instantiation based on tenant configuration.
                     Abstract Factory  ──► Cross-platform rendering/storage engines (e.g., Linux vs Windows I/O).
                     Builder           ──► Fluent immutable construction of complex domain aggregates / HTTP requests.
                     Singleton         ──► Thread-safe singletons with memory barriers and double-checked locking.

 [ STRUCTURAL ]      Adapter           ──► Legacy protocol bridging (Protobuf to XML, SOAP to JSON-RPC).
                     Decorator         ──► Composable middleware streams (Compression, Encryption, Metrics).
                     Composite         ──► Hierarchical directory trees, AST evaluators, Org structures.
                     Facade            ──► Unified orchestration boundary over complex subsystem micro-libraries.
                     Proxy             ──► Virtual lazy-loading, Dynamic RPC reflection proxies, Circuit-breaker proxies.

 [ BEHAVIORAL ]      Strategy          ──► Dynamic runtime swapping of algorithms (e.g., LZ4 vs Zstandard compression).
                     Observer          ──► In-memory pub/sub, reactive stream pipelines, domain event listeners.
                     State             ──► Explicit finite state machines (e.g., Order: Pending -> Paid -> Shipped).
                     Command           ──► Encapsulated transaction actions supporting undo/redo and Write-Ahead Logs.
                     Chain of Resp.    ──► Interceptor chains for auth, rate limiting, and request validation pipelines.
========================================================================================================================
```

### 3.1 Creational Patterns in Depth

#### A. Singleton Pattern: The Hardware & Memory Barrier Reality
Singletons represent unique system-wide shared resources (e.g., hardware device handle, metrics registry, connection pool). Implementing singletons in concurrent environments requires addressing instruction reordering and memory fences.

```csharp
// PRODUCTION-GRADE THREAD-SAFE LAZY SINGLETON (C# / .NET)
using System;
using System.Threading;

public sealed class MetricsRegistry
{
    // Approach 1: BCL Lazy<T> (Internally implements double-checked locking with full memory barriers)
    private static readonly Lazy<MetricsRegistry> _instance = 
        new Lazy<MetricsRegistry>(() => new MetricsRegistry(), LazyThreadSafetyMode.ExecutionAndPublication);

    public static MetricsRegistry Instance => _instance.Value;

    private MetricsRegistry()
    {
        // Expensive initialization (e.g., allocate pre-sized metric buffers)
    }

    // Approach 2: Explicit Double-Checked Locking (For educational clarity and low-level control)
    private static volatile MetricsRegistry? _manualInstance;
    private static readonly object _lock = new object();

    public static MetricsRegistry GetManualInstance()
    {
        if (_manualInstance == null) // 1st check (lock-free read)
        {
            lock (_lock)
            {
                if (_manualInstance == null) // 2nd check (under lock)
                {
                    // Memory Barrier Nuance:
                    // Without 'volatile' or an explicit memory barrier, the compiler / CPU can reorder:
                    // 1. Allocate memory for MetricsRegistry
                    // 2. Publish pointer to _manualInstance
                    // 3. Execute constructor body
                    // A concurrent thread reading _manualInstance could observe a non-null, partially constructed object!
                    var temp = new MetricsRegistry();
                    Volatile.Write(ref _manualInstance, temp); // Enforces store-release fence
                }
            }
        }
        return _manualInstance;
    }
}
```

#### B. Builder Pattern: Immutable Aggregate Construction
In DDD, entities and aggregates should never exist in an invalid intermediate state. The Builder pattern provides fluent, verified construction while keeping constructors private and objects deeply immutable.

```csharp
public sealed class HttpRequestMessageSpec
{
    public Uri Url { get; }
    public string Method { get; }
    public TimeSpan Timeout { get; }
    public IReadOnlyDictionary<string, string> Headers { get; }

    private HttpRequestMessageSpec(Builder builder)
    {
        Url = builder.Url ?? throw new InvalidOperationException("Url is mandatory.");
        Method = builder.Method;
        Timeout = builder.Timeout;
        Headers = new Dictionary<string, string>(builder.Headers);
    }

    public sealed class Builder
    {
        public Uri? Url { get; private set; }
        public string Method { get; private set; } = "GET";
        public TimeSpan Timeout { get; private set; } = TimeSpan.FromSeconds(30);
        public Dictionary<string, string> Headers { get; } = new(StringComparer.OrdinalIgnoreCase);

        public Builder WithUrl(string url)
        {
            Url = new Uri(url);
            return this;
        }

        public Builder WithMethod(string method)
        {
            Method = method.ToUpperInvariant();
            return this;
        }

        public Builder WithHeader(string key, string value)
        {
            Headers[key] = value;
            return this;
        }

        public Builder WithTimeout(TimeSpan timeout)
        {
            if (timeout <= TimeSpan.Zero) throw new ArgumentOutOfRangeException(nameof(timeout));
            Timeout = timeout;
            return this;
        }

        public HttpRequestMessageSpec Build()
        {
            return new HttpRequestMessageSpec(this);
        }
    }
}
```

---

### 3.2 Structural Patterns in Depth

#### A. Decorator Pattern: Composable Middleware Streams
The Decorator pattern attaches additional responsibilities to an object dynamically. In production runtimes, it forms the backbone of streaming I/O (`GZipStream(CryptoStream(BufferedStream(FileStream)))`) and HTTP middleware interceptors.

```csharp
public interface IDataStream
{
    void Write(ReadOnlySpan<byte> buffer);
    int Read(Span<byte> buffer);
}

// Concrete Base Component
public sealed class RawSocketStream : IDataStream
{
    public void Write(ReadOnlySpan<byte> buffer) { /* Socket send syscall */ }
    public int Read(Span<byte> buffer) { /* Socket recv syscall */ return buffer.Length; }
}

// Decorator Base
public abstract class StreamDecorator : IDataStream
{
    protected readonly IDataStream _inner;
    protected StreamDecorator(IDataStream inner) => _inner = inner ?? throw new ArgumentNullException(nameof(inner));

    public virtual void Write(ReadOnlySpan<byte> buffer) => _inner.Write(buffer);
    public virtual int Read(Span<byte> buffer) => _inner.Read(buffer);
}

// Concrete Decorator: Encryption
public sealed class AesEncryptedStream : StreamDecorator
{
    public AesEncryptedStream(IDataStream inner) : base(inner) { }

    public override void Write(ReadOnlySpan<byte> buffer)
    {
        Span<byte> encrypted = stackalloc byte[buffer.Length + 16]; // Encrypt inline
        // Perform AES-GCM encryption...
        _inner.Write(encrypted);
    }
}

// Concrete Decorator: Metrics Telemetry
public sealed class MetricsInstrumentedStream : StreamDecorator
{
    public MetricsInstrumentedStream(IDataStream inner) : base(inner) { }

    public override void Write(ReadOnlySpan<byte> buffer)
    {
        var start = DateTime.UtcNow;
        try
        {
            _inner.Write(buffer);
        }
        finally
        {
            MetricsRegistry.Instance.RecordThroughput(buffer.Length, DateTime.UtcNow - start);
        }
    }
}
```

#### B. Dynamic & Virtual Proxy Pattern
A Proxy controls access to an original object.
- **Virtual Proxy:** Delays instantiation of an expensive object until its first invocation (lazy loading in ORMs).
- **Remote / Dynamic Proxy:** Intercepts invocations to transparently serialize arguments into RPC network packets (e.g., gRPC client stubs, Castle DynamicProxy, or Java `Proxy.newProxyInstance`).

---

### 3.3 Behavioral Patterns in Depth

#### A. State Pattern: Deterministic Finite State Machine
The State pattern allows an object to alter its behavior when its internal state changes. This replaces fragile, bug-prone nested `switch`/`if` blocks with explicit state classes that govern valid transitions.

```
       ┌───────────┐      Submit Payment      ┌──────────┐
       │  Created  │ ───────────────────────► │ Pending  │
       └───────────┘                          └──────────┘
             │                                     │
             │ Cancel                              │ Settle Funds
             ▼                                     ▼
       ┌───────────┐                          ┌──────────┐
       │ Cancelled │                          │ Confirmed│
       └───────────┘                          └──────────┘
```

```csharp
public interface IOrderState
{
    void ProcessPayment(OrderContext context, decimal amount);
    void Cancel(OrderContext context);
    void Ship(OrderContext context);
}

public sealed class OrderContext
{
    public IOrderState CurrentState { get; set; }
    public string OrderId { get; }

    public OrderContext(string orderId)
    {
        OrderId = orderId;
        CurrentState = new CreatedOrderState();
    }

    public void ProcessPayment(decimal amount) => CurrentState.ProcessPayment(this, amount);
    public void Cancel() => CurrentState.Cancel(this);
    public void Ship() => CurrentState.Ship(this);
}

public sealed class CreatedOrderState : IOrderState
{
    public void ProcessPayment(OrderContext context, decimal amount)
    {
        Console.WriteLine($"Authorizing ${amount} for order {context.OrderId}...");
        context.CurrentState = new PendingPaymentState();
    }

    public void Cancel(OrderContext context)
    {
        Console.WriteLine($"Order {context.OrderId} cancelled.");
        context.CurrentState = new CancelledOrderState();
    }

    public void Ship(OrderContext context) =>
        throw new InvalidOperationException("Cannot ship an order that has not been paid!");
}
```

#### B. Command Pattern: Transaction Logs & Undo/Redo Engine
Encapsulates a request as an object, allowing parameterization of clients with queues, requests, and operations. In databases and storage engines, the Command pattern implements the **Write-Ahead Log (WAL)**: each mutation command is serialized, flushed to disk, and executed sequentially, supporting point-in-time recovery and transactional rollback.

---

## 4. 🧵 Concurrency & Thread-Safety Patterns

In multi-core systems, writing safe concurrent code requires moving beyond brute-force global locks, which cause catastrophic lock contention and destroy horizontal scaling.

```
========================================================================================================================
                                CONCURRENCY PATTERN TAXONOMY & MECHANICAL SYMPATHY
========================================================================================================================

  PATTERN                 CORE MECHANISM                        CONTENTION PROFILE     PRODUCTION USE CASE
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Producer-Consumer       Bounded ring buffer or concurrent     Low (isolated at head  Async log flushers, task
                          queue with condition variables.        and tail pointers).    dispatchers, Kafka consumer loop.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Worker Pool             Pre-allocated thread set pulling      Medium (shared work    Web servers (Kestrel, Netty),
                          tasks from a centralized/work-steal q. queue or lock-free).   background computation engines.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Active Object           Decouples method execution from       Zero lock contention   Hardware device controllers,
                          invocation using async message pass.  (single actor thread). trading exchange book sequencers.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Read-Write Lock         Multiple concurrent readers OR        High if write-heavy;   In-memory read-heavy caches,
                          a single exclusive writer.            low if read-heavy.     routing tables, config maps.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Double-Checked Locking  Optimistic volatile read followed     Zero contention after  Lazy singleton initialization,
                          by synchronized fallback check.       initial write.         cached resource factories.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Thread-Local Storage    Thread-specific memory allocation     Zero contention        Scratchpad buffers, RNG seeds,
                          (eliminates cache-line bouncing).     (thread-isolated).     database connection contexts.
========================================================================================================================
```

### 4.1 Producer-Consumer with Backpressure
A bounded blocking queue decouples producing threads from consuming threads. Crucially, in production, the buffer **must be bounded**. An unbounded queue converts transient latency spikes into fatal `OutOfMemoryException` crashes.

```csharp
using System.Threading;
using System.Threading.Channels;
using System.Threading.Tasks;

public sealed class BoundedAsyncQueue<T>
{
    private readonly Channel<T> _channel;

    public BoundedAsyncQueue(int capacity)
    {
        var options = new BoundedChannelOptions(capacity)
        {
            FullMode = BoundedChannelFullMode.Wait, // Applies backpressure: Producer waits when full!
            SingleWriter = false,
            SingleReader = false
        };
        _channel = Channel.CreateBounded<T>(options);
    }

    public async ValueTask EnqueueAsync(T item, CancellationToken ct = default)
    {
        // Suspends producer without blocking OS thread when capacity is reached
        await _channel.Writer.WriteAsync(item, ct);
    }

    public async ValueTask<T> DequeueAsync(CancellationToken ct = default)
    {
        // Consuming thread suspends until an item is available
        return await _channel.Reader.ReadAsync(ct);
    }
}
```

### 4.2 Read-Write Lock & Reader/Writer Starvation
Standard mutual exclusion locks (`Mutex`, `lock(obj)`) serialize all access. When a workload is 99% reads and 1% writes, a Read-Write Lock (`ReaderWriterLockSlim` in C# or `std::shared_mutex` in C++) allows arbitrary concurrent readers while granting exclusive access to writers.
- **Reader Bias (Starvation Risk):** If new readers continuously arrive, a waiting writer can starve indefinitely.
- **Writer Preference:** Modern implementations prioritize waiting writers: when a writer queues up, subsequent readers are blocked until the writer completes, bounding write latency.

### 4.3 Thread-Local Storage & Cache-Line Bouncing
When multiple threads concurrently mutate adjacent variables in memory residing on the same 64-byte CPU cache line, the CPU cache coherence protocol (e.g., MESI/MOESI) repeatedly invalidates cache lines across cores. This phenomenon—**False Sharing**—degrades performance by up to 100x.
- **Solution:** Thread-Local Storage (`ThreadLocal<T>`) assigns completely independent memory allocations to each thread, eliminating cache-line bouncing and lock contention.

---

## 5. 🏛️ Clean Architecture & Domain-Driven Design (DDD)

In enterprise and high-throughput systems, business logic must remain pure and decoupled from frameworks, databases, and UI representations. Domain-Driven Design (DDD) provides the strategic and tactical modeling paradigms, while Clean Architecture (and Hexagonal / Ports and Adapters) provides the structural boundaries.

```
========================================================================================================================
                          CLEAN / HEXAGONAL ARCHITECTURE (PORTS & ADAPTERS)
========================================================================================================================

                 [ DRIVING / INCOMING ADAPTERS ]
                     REST API / gRPC Controller / Kafka Consumer CLI
                                       │
                                       ▼ (Calls Primary Port Interface)
       ┌────────────────────────────────────────────────────────────────────────┐
       │                        APPLICATION CORE                                │
       │                                                                        │
       │   [ APPLICATION SERVICES / USE CASES ]                                 │
       │   - CreateOrderUseCase                                                 │
       │   - ProcessRefundCommandHandler                                        │
       │          │                                                             │
       │          ▼ (Direct dependency inwards)                                 │
       │   [ DOMAIN LAYER (Zero External Dependencies) ]                        │
       │   ┌────────────────────────────────────────────────────────────────┐   │
       │   │  • Aggregates (Order, Customer)                                │   │
       │   │  • Entities & Value Objects (Money, Address, OrderId)          │   │
       │   │  • Domain Services (TaxCalculationPolicy)                     │   │
       │   │  • Domain Events (OrderCreatedEvent, PaymentAuthorizedEvent)   │   │
       │   └────────────────────────────────────────────────────────────────┘   │
       │          ▲                                                             │
       │          │ (Implements Secondary Ports)                                │
       └──────────┼─────────────────────────────────────────────────────────────┘
                  │
                  ▼ (Calls Driven Ports: Interfaces defined in Application Layer)
         [ DRIVEN / OUTGOING ADAPTERS ]
             PostgreSQL Repo (EF Core) / DynamoDB / Stripe Gateway / Redis Cache
========================================================================================================================
```

### 5.1 Tactical DDD Building Blocks

```
┌─────────────────────┬─────────────────────────────────────────────────┬──────────────────────────────────────────┐
│ TACTICAL ELEMENT    │ DEFINING CHARACTERISTICS                        │ PRODUCTION EXAMPLE                       │
├─────────────────────┼─────────────────────────────────────────────────┼──────────────────────────────────────────┤
│ 1. Value Object     │ Immutable; no identity; equality determined by  │ `Money(decimal Amount, Currency Unit)`   │
│                     │ structural attribute values; self-validating.   │ `EmailAddress(string Value)`             │
├─────────────────────┼─────────────────────────────────────────────────┼──────────────────────────────────────────┤
│ 2. Entity           │ Distinct identity that persists across state    │ `User(UserId Id, string FullName)`       │
│                     │ mutations; equality determined by ID.           │ Identity remains identical through edits.│
├─────────────────────┼─────────────────────────────────────────────────┼──────────────────────────────────────────┤
│ 3. Aggregate Root   │ Cluster of entities and value objects treated   │ `Order` root managing `List<OrderItem>`. │
│                     │ as a transactional invariant boundary.          │ External objects may only reference root.│
├─────────────────────┼─────────────────────────────────────────────────┼──────────────────────────────────────────┤
│ 4. Domain Service   │ Stateless business logic that naturally spans   │ `FundTransferService(Account from,       │
│                     │ multiple aggregate roots.                       │                      Account to, Money m)`│
├─────────────────────┼─────────────────────────────────────────────────┼──────────────────────────────────────────┤
│ 5. Domain Event     │ Record of a significant domain state change     │ `OrderPlacedDomainEvent(OrderId,         │
│                     │ that has already occurred (past tense).         │                         CustomerId, Ts)` │
├─────────────────────┼─────────────────────────────────────────────────┼──────────────────────────────────────────┤
│ 6. Repository (Port)│ Interface defining collection-like abstraction  │ `IOrderRepository.GetByIdAsync(id)`      │
│                     │ for aggregate retrieval and persistence.        │ Pure domain interface; adapter in infra. │
└─────────────────────┴─────────────────────────────────────────────────┴──────────────────────────────────────────┘
```

#### Production C# Domain Implementation: Value Object & Aggregate Root
```csharp
// IMMUTABLE VALUE OBJECT
public readonly record struct Money
{
    public decimal Amount { get; }
    public string Currency { get; }

    public Money(decimal amount, string currency)
    {
        if (amount < 0) throw new ArgumentException("Amount cannot be negative.", nameof(amount));
        if (string.IsNullOrWhiteSpace(currency) || currency.Length != 3) 
            throw new ArgumentException("Currency must be a valid 3-letter ISO code.", nameof(currency));
        
        Amount = amount;
        Currency = currency.ToUpperInvariant();
    }

    public static Money operator +(Money a, Money b)
    {
        if (a.Currency != b.Currency)
            throw modern.InvalidOperationException($"Cannot add {a.Currency} to {b.Currency}");
        return new Money(a.Amount + b.Amount, a.Currency);
    }
}

// AGGREGATE ROOT ENFORCING TRANSACTIONAL INVARIANTS
public sealed class Order
{
    public Guid Id { get; }
    private readonly List<OrderItem> _items = new();
    public IReadOnlyCollection<OrderItem> Items => _items.AsReadOnly();
    public OrderStatus Status { get; private set; }

    // Domain Events queue
    private readonly List<object> _domainEvents = new();
    public IReadOnlyCollection<object> DomainEvents => _domainEvents.AsReadOnly();

    public Order(Guid id)
    {
        Id = id;
        Status = OrderStatus.Draft;
    }

    public void AddItem(string productSku, Money unitPrice, int quantity)
    {
        if (Status != OrderStatus.Draft)
            throw new InvalidOperationException("Cannot add items to a finalized order.");
        if (quantity <= 0)
            throw new ArgumentOutOfRangeException(nameof(quantity), "Quantity must be positive.");

        _items.Add(new OrderItem(productSku, unitPrice, quantity));
    }

    public void Checkout()
    {
        if (_items.Count == 0)
            throw new InvalidOperationException("Cannot checkout an empty order.");
        
        Status = OrderStatus.Submitted;
        _domainEvents.Add(new OrderSubmittedDomainEvent(Id, DateTime.UtcNow));
    }

    public void ClearDomainEvents() => _domainEvents.Clear();
}
```

---

## 6. 🌐 API & Schema Design Best Practices

A well-designed API is a formal contract between distributed entities. Flawed schema designs trigger backward compatibility breaks, cascading network overhead, and security vulnerabilities.

### 6.1 The Richardson Maturity Model

```
┌──────────────┬─────────────────────────────┬─────────────────────────────────────────────────────────────────┐
│ LEVEL        │ NAME                        │ PRODUCTION REALITY                                              │
├──────────────┼─────────────────────────────┼─────────────────────────────────────────────────────────────────┤
│ Level 0      │ The Swamp of POX            │ Single URI (e.g., `/api`), single HTTP POST verb, XML/JSON body │
│              │ (Plain Old XML/JSON)        │ containing action names (e.g., SOAP or naive JSON-RPC).         │
├──────────────┼─────────────────────────────┼─────────────────────────────────────────────────────────────────┤
│ Level 1      │ Resources                   │ Individual URIs for distinct resources (`/orders`, `/users/42`),│
│              │                             │ but still using uniform verbs (e.g., POST for everything).       │
├──────────────┼─────────────────────────────┼─────────────────────────────────────────────────────────────────┤
│ Level 2      │ HTTP Verbs & Status Codes   │ Semantic HTTP verbs (GET, POST, PUT, PATCH, DELETE) and standard│
│              │                             │ status codes (200 OK, 201 Created, 404 Not Found, 409 Conflict).│
├──────────────┼─────────────────────────────┼─────────────────────────────────────────────────────────────────┤
│ Level 3      │ HATEOAS                     │ Hypermedia As The Engine Of Application State: Responses contain│
│              │                             │ hypermedia controls (`links`) directing client to valid actions.│
└──────────────┴─────────────────────────────┴─────────────────────────────────────────────────────────────────┘
```

### 6.2 Distributed Idempotency (`Idempotency-Key`)
When a client sends a mutating request (e.g., `POST /payments`), network timeouts or packet drops leave the client uncertain whether the request succeeded. Re-transmitting the request risks double-charging the customer.
- **Protocol Contract:** The client generates a unique UUID `Idempotency-Key` and attaches it to the HTTP header.
- **Server Execution Engine:**
  1. Server hashes the `(TenantId, Idempotency-Key)`.
  2. Server attempts an atomic `SET key status NX EX 86400` in Redis.
  3. If key exists with status `PROCESSING`, return `409 Conflict` (request currently inflight).
  4. If key exists with status `COMPLETED`, return the cached response payload immediately without re-executing business logic.
  5. If key was newly set, execute payment within a database transaction, update Redis key to `COMPLETED` storing the HTTP response body and status code, and return to caller.

```
 Client                               Server / API Gateway                         Redis State Cache
   │                                           │                                           │
   │─── POST /charges (Idemp-Key: 9b1deb4d) ──►│                                           │
   │                                           │─── SETNX idemp:9b1deb4d "PROCESSING" ────►│
   │                                           │◄── OK (Key Acquired) ─────────────────────│
   │                                           │                                           │
   │                                           ├─── [Execute Payment Database WAL]         │
   │                                           │                                           │
   │                                           │─── SET idemp:9b1deb4d "COMPLETED:{body}" ─►│
   │                                           │◄── OK ────────────────────────────────────│
   │◄── 200 OK (Charge Succeeded) ─────────────│                                           │
   │                                           │                                           │
   │ [Network Drops Packet! Client Retries!]   │                                           │
   │─── POST /charges (Idemp-Key: 9b1deb4d) ──►│                                           │
   │                                           │─── GET idemp:9b1deb4d ───────────────────►│
   │                                           │◄── "COMPLETED:{body}" ────────────────────│
   │◄── 200 OK (Instant Cached Response!) ─────│ (ZERO RE-EXECUTION OF PAYMENT GATEWAY!)   │
```

### 6.3 Pagination Engineering: Offset Cliff vs Keyset Pagination

```
========================================================================================================================
                              PAGINATION ARCHITECTURAL COMPARISON: OFFSET VS KEYSET
========================================================================================================================

  CHARACTERISTIC           OFFSET-BASED (`LIMIT 20 OFFSET 1000000`)     KEYSET-BASED (`WHERE id > 1000000 LIMIT 20`)
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Database Complexity      $O(N)$ — Engine scans and discards 1M rows!  $O(\log N)$ — B-Tree index seek directly
                           Causes severe I/O thrashing and query timeouts. to the cursor key.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Stability / Drift        Unstable! If rows are inserted/deleted       Completely stable. No duplicate items or
                           during pagination, rows shift between pages. skipped items across client scrolling.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Deep Paging Scalability  Fails completely at scale (Latency Cliff).   Consistent sub-millisecond response time
                                                                        whether fetching page 1 or page 100,000.
 ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
  Random Page Access       Supports jumping directly to page 500.       Does not support arbitrary page jumping
                                                                        (requires sequential cursor traversal).
========================================================================================================================
```

### 6.4 API Error Representation: RFC 7807 Problem Details
Never invent ad-hoc error formats (`{ "err": "Something broke" }`). Production APIs adhere to **RFC 7807 Problem Details for HTTP APIs** (`Content-Type: application/problem+json`):

```json
{
  "type": "https://api.system.internal/errors/insufficient-balance",
  "title": "Insufficient Account Balance",
  "status": 402,
  "detail": "Account 'acc_9871' has a balance of $12.50, which is insufficient for transaction amount $50.00.",
  "instance": "/orders/ord_54321/payments",
  "errorCode": "ACC_INSUFFICIENT_FUNDS",
  "timestamp": "2026-11-03T14:22:18.412Z",
  "invalidParams": [
    {
      "name": "amount",
      "reason": "Exceeds available credit line."
    }
  ]
}
```

---

## 7. 💻 Canonical LLD Interview Problems: Architecture & Implementation

Low-Level System Design interviews test an engineer's ability to translate ambiguous requirements into clean, modular, extensible, and thread-safe object models. Below are four canonical LLD problems modeled to Staff-level production standards in C#.

---

### Problem 1: Design an In-Memory Cache (LRU / LFU with O(1) Operations & Thread-Safety)

#### Architectural Requirements & Design Patterns
- **Requirements:**
  1. $O(1)$ amortized `Get` and `Put` operations.
  2. Pluggable eviction policy (Least Recently Used - LRU, Least Frequently Used - LFU).
  3. Thread safety under high concurrent read/write contention.
  4. TTL-based passive and active expiration.
- **Design Patterns:** Strategy Pattern (for eviction algorithms), Doubly Linked List + Hash Map (for LRU/LFU tracking), Reader-Writer Lock (for concurrency control).

#### Class Diagram
```
┌────────────────────────────────────────────────────────┐
│                   ICache<TKey, TValue>                 │
├────────────────────────────────────────────────────────┤
│ + Get(key: TKey) : TValue                              │
│ + Put(key: TKey, value: TValue, ttl: TimeSpan?) : void │
│ + Remove(key: TKey) : bool                             │
└────────────────────────────────────────────────────────┘
                            ▲
                            │ implements
┌────────────────────────────────────────────────────────┐
│             ThreadSafeLruCache<TKey, TValue>           │
├────────────────────────────────────────────────────────┤
│ - _capacity: int                                       │
│ - _map: Dictionary<TKey, LinkedListNode<CacheItem>>    │
│ - _lruList: LinkedList<CacheItem>                      │
│ - _rwLock: ReaderWriterLockSlim                        │
├────────────────────────────────────────────────────────┤
│ + Get(key: TKey) : TValue                              │
│ + Put(key: TKey, value: TValue, ttl: TimeSpan?) : void │
│ - EvictLeastRecentlyUsed() : void                      │
└────────────────────────────────────────────────────────┘
```

#### Production C# Implementation
```csharp
using System;
using System.Collections.Generic;
using System.Threading;

public interface ICache<TKey, TValue> : IDisposable where TKey : notnull
{
    bool TryGet(TKey key, out TValue value);
    void Put(TKey key, TValue value, TimeSpan? ttl = null);
    bool Remove(TKey key);
    int Count { get; }
}

public sealed class ThreadSafeLruCache<TKey, TValue> : ICache<TKey, TValue> where TKey : notnull
{
    private sealed class CacheEntry
    {
        public TKey Key { get; }
        public TValue Value { get; set; }
        public long ExpiryTicks { get; set; } // 0 means no expiration

        public CacheEntry(TKey key, TValue value, long expiryTicks)
        {
            Key = key;
            Value = value;
            ExpiryTicks = expiryTicks;
        }

        public bool IsExpired(long currentTicks) => ExpiryTicks > 0 && currentTicks > ExpiryTicks;
    }

    private readonly int _capacity;
    private readonly Dictionary<TKey, LinkedListNode<CacheEntry>> _index;
    private readonly LinkedList<CacheEntry> _lruList;
    private readonly ReaderWriterLockSlim _lock;

    public ThreadSafeLruCache(int capacity)
    {
        if (capacity <= 0) throw new ArgumentOutOfRangeException(nameof(capacity), "Capacity must be positive.");
        _capacity = capacity;
        _index = new Dictionary<TKey, LinkedListNode<CacheEntry>>(capacity);
        _lruList = new LinkedList<CacheEntry>();
        _lock = new ReaderWriterLockSlim(LockRecursionPolicy.NoRecursion);
    }

    public int Count
    {
        get
        {
            _lock.EnterReadLock();
            try { return _index.Count; }
            finally { _lock.ExitReadLock(); }
        }
    }

    public bool TryGet(TKey key, out TValue value)
    {
        long now = DateTime.UtcNow.Ticks;

        // Upgradeable read lock allows reading first, and upgrading to write lock ONLY if eviction is needed
        _lock.EnterUpgradeableReadLock();
        try
        {
            if (!_index.TryGetValue(key, out var node))
            {
                value = default!;
                return false;
            }

            if (node.Value.IsExpired(now))
            {
                // Key expired; acquire write lock to purge
                _lock.EnterWriteLock();
                try
                {
                    _lruList.Remove(node);
                    _index.Remove(key);
                }
                finally { _lock.ExitWriteLock(); }

                value = default!;
                return false;
            }

            // Move accessed node to head of LRU list (requires write lock)
            _lock.EnterWriteLock();
            try
            {
                _lruList.Remove(node);
                _lruList.AddFirst(node);
            }
            finally { _lock.ExitWriteLock(); }

            value = node.Value.Value;
            return true;
        }
        finally
        {
            _lock.ExitUpgradeableReadLock();
        }
    }

    public void Put(TKey key, TValue value, TimeSpan? ttl = null)
    {
        long expiryTicks = ttl.HasValue ? DateTime.UtcNow.Add(ttl.Value).Ticks : 0;

        _lock.EnterWriteLock();
        try
        {
            if (_index.TryGetValue(key, out var existingNode))
            {
                // Update in-place and move to head
                existingNode.Value.Value = value;
                existingNode.Value.ExpiryTicks = expiryTicks;
                _lruList.Remove(existingNode);
                _lruList.AddFirst(existingNode);
                return;
            }

            // Evict least recently used (tail) if at capacity
            if (_index.Count >= _capacity)
            {
                var tail = _lruList.Last;
                if (tail != null)
                {
                    _index.Remove(tail.Value.Key);
                    _lruList.RemoveLast();
                }
            }

            var entry = new CacheEntry(key, value, expiryTicks);
            var newNode = _lruList.AddFirst(entry);
            _index[key] = newNode;
        }
        finally
        {
            _lock.ExitWriteLock();
        }
    }

    public bool Remove(TKey key)
    {
        _lock.EnterWriteLock();
        try
        {
            if (_index.TryGetValue(key, out var node))
            {
                _lruList.Remove(node);
                _index.Remove(key);
                return true;
            }
            return false;
        }
        finally
        {
            _lock.ExitWriteLock();
        }
    }

    public void Dispose()
    {
        _lock.Dispose();
    }
}
```

---

### Problem 2: Design an Elevator System (State Pattern & SCAN Scheduling)

#### Architectural Requirements & Design Patterns
- **Requirements:**
  1. Multiple elevator cars serving $N$ floors.
  2. Support internal floor requests (passengers pressing destination inside car) and external hall calls (passengers pressing Up/Down on a floor).
  3. Optimized scheduling algorithm: **LOOK / SCAN** (Elevator continues in current direction serving all requests until no requests remain in that direction, then reverses).
  4. Real-time state transitions: `Idle`, `MovingUp`, `MovingDown`, `DoorsOpen`.
- **Design Patterns:** State Pattern (Elevator Car dynamic states), Strategy Pattern (Dispatcher assignment heuristic), Observer Pattern (Floor display notifications).

#### Class Diagram & State Flow
```
                      ┌──────────────────────┐
        ┌────────────►│      IdleState       │◄───────────┐
        │             └──────────────────────┘            │
   No requests             │             │           No requests
        │          Request │             │ Request        │
        │          Upwards │             │ Downwards      │
        │                  ▼             ▼                │
┌───────────────┐     ┌─────────┐   ┌───────────┐     ┌───────────────┐
│ MovingUpState │ ──► │  Arrive │   │   Arrive  │ ◄── │MovingDownState│
└───────────────┘     └─────────┘   └───────────┘     └───────────────┘
                             │             │
                             ▼             ▼
                      ┌──────────────────────┐
                      │    DoorsOpenState    │
                      └──────────────────────┘
```

#### Production C# Implementation
```csharp
using System;
using System.Collections.Generic;
using System.Linq;

public enum Direction { None, Up, Down }
public enum CarState { Idle, MovingUp, MovingDown, DoorsOpen }

public sealed class HallCall
{
    public int Floor { get; }
    public Direction Direction { get; }

    public HallCall(int floor, Direction direction)
    {
        Floor = floor;
        Direction = direction;
    }
}

public sealed class ElevatorCar
{
    public int Id { get; }
    public int CurrentFloor { get; private set; }
    public Direction CurrentDirection { get; private set; }
    public CarState State { get; private set; }

    // Requests tracked as sorted boolean bitmasks/sets
    private readonly SortedSet<int> _upStops = new();
    private readonly SortedSet<int> _downStops = new();

    public ElevatorCar(int id, int initialFloor = 1)
    {
        Id = id;
        CurrentFloor = initialFloor;
        CurrentDirection = Direction.None;
        State = CarState.Idle;
    }

    public void AddDestination(int floor)
    {
        if (floor > CurrentFloor)
            _upStops.Add(floor);
        else if (floor < CurrentFloor)
            _downStops.Add(floor);
        else
            OpenDoors(); // Already at target floor
        
        EvaluateState();
    }

    public void StepSimulation()
    {
        if (State == CarState.DoorsOpen)
        {
            Console.WriteLine($"[Car {Id}] Doors closing at Floor {CurrentFloor}.");
            State = CarState.Idle;
            EvaluateState();
            return;
        }

        if (CurrentDirection == Direction.Up)
        {
            CurrentFloor++;
            Console.WriteLine($"[Car {Id}] Moved Up to Floor {CurrentFloor}.");
            if (_upStops.Contains(CurrentFloor))
            {
                _upStops.Remove(CurrentFloor);
                OpenDoors();
            }
        }
        else if (CurrentDirection == Direction.Down)
        {
            CurrentFloor--;
            Console.WriteLine($"[Car {Id}] Moved Down to Floor {CurrentFloor}.");
            if (_downStops.Contains(CurrentFloor))
            {
                _downStops.Remove(CurrentFloor);
                OpenDoors();
            }
        }
        
        EvaluateState();
    }

    private void OpenDoors()
    {
        State = CarState.DoorsOpen;
        Console.WriteLine($"[Car {Id}] Doors OPENED at Floor {CurrentFloor}.");
    }

    private void EvaluateState()
    {
        if (CurrentDirection == Direction.Up)
        {
            if (_upStops.Any(f => f >= CurrentFloor)) return; // Continue Up
            if (_downStops.Count > 0 || _upStops.Count > 0)
            {
                CurrentDirection = Direction.Down; // Reversal (SCAN/LOOK algorithm)
                State = CarState.MovingDown;
                return;
            }
        }
        else if (CurrentDirection == Direction.Down)
        {
            if (_downStops.Any(f => f <= CurrentFloor)) return; // Continue Down
            if (_upStops.Count > 0 || _downStops.Count > 0)
            {
                CurrentDirection = Direction.Up; // Reversal
                State = CarState.MovingUp;
                return;
            }
        }
        else // Idle
        {
            if (_upStops.Count > 0 && _upStops.Min > CurrentFloor)
            {
                CurrentDirection = Direction.Up;
                State = CarState.MovingUp;
            }
            else if (_downStops.Count > 0 && _downStops.Max < CurrentFloor)
            {
                CurrentDirection = Direction.Down;
                State = CarState.MovingDown;
            }
            else
            {
                CurrentDirection = Direction.None;
                State = CarState.Idle;
            }
        }
    }
}

// ELEVATOR DISPATCHER CONTROLLER (LOOK / SCAN DISPATCH HEURISTIC)
public sealed class ElevatorDispatcher
{
    private readonly List<ElevatorCar> _cars;

    public ElevatorDispatcher(int carCount)
    {
        _cars = Enumerable.Range(1, carCount).Select(id => new ElevatorCar(id)).ToList();
    }

    public void DispatchHallCall(HallCall call)
    {
        // Heuristic: Find elevator with minimum cost distance and compatible direction
        ElevatorCar bestCar = _cars
            .OrderBy(car => CalculateProximityScore(car, call))
            .First();

        Console.WriteLine($"[Dispatcher] Assigned Hall Call {call.Floor} ({call.Direction}) to Car {bestCar.Id}.");
        bestCar.AddDestination(call.Floor);
    }

    private int CalculateProximityScore(ElevatorCar car, HallCall call)
    {
        int distance = Math.Abs(car.CurrentFloor - call.Floor);
        // Bonus if car is already moving in matching direction towards floor
        if (car.CurrentDirection == call.Direction)
        {
            if ((call.Direction == Direction.Up && car.CurrentFloor <= call.Floor) ||
                (call.Direction == Direction.Down && car.CurrentFloor >= call.Floor))
            {
                return distance; // Highly optimal path
            }
        }
        if (car.State == CarState.Idle) return distance + 5; // Idle penalty
        return distance + 20; // Reversal penalty
    }

    public void StepAll()
    {
        foreach (var car in _cars) car.StepSimulation();
    }
}
```

---

### Problem 3: Design a High-Performance Rate Limiter Library

#### Architectural Requirements & Design Patterns
- **Requirements:**
  1. Microsecond-latency in-memory rate limiting.
  2. Implement **Token Bucket** algorithm with atomic decrements and background token replenishment.
  3. Zero heap allocations on the hot path (`struct` with lock-free atomic `Interlocked.CompareExchange`).
  4. Extensible to multi-tier keys (IP, TenantId, ApiKey).
- **Design Patterns:** Strategy Pattern (`IRateLimiterStrategy`), Thread-Safe Atomic Struct.

#### Class Diagram
```
┌────────────────────────────────────────────────────────┐
│                   IRateLimiter                         │
├────────────────────────────────────────────────────────┤
│ + ShouldAllow(key: string, tokensRequested: int) : bool│
└────────────────────────────────────────────────────────┘
                            ▲
                            │ implements
┌────────────────────────────────────────────────────────┐
│             LockFreeTokenBucketLimiter                 │
├────────────────────────────────────────────────────────┤
│ - _buckets: ConcurrentDictionary<string, TokenState>   │
│ - _refillRatePerSecond: double                         │
│ - _maxBurstCapacity: long                              │
├────────────────────────────────────────────────────────┤
│ + ShouldAllow(key: string, tokensRequested: int) : bool│
└────────────────────────────────────────────────────────┘
```

#### Production C# Implementation (Lock-Free Hot-Path)
```csharp
using System;
using System.Collections.Concurrent;
using System.Diagnostics;
using System.Threading;

public interface IRateLimiter
{
    bool Allow(string key, int tokens = 1);
}

public sealed class LockFreeTokenBucketRateLimiter : IRateLimiter
{
    // High-resolution timestamp ticks per second
    private static readonly double TicksPerSecond = (double)Stopwatch.Frequency;

    private readonly struct BucketState
    {
        public readonly double AvailableTokens;
        public readonly long LastRefillTimestamp;

        public BucketState(double availableTokens, long lastRefillTimestamp)
        {
            AvailableTokens = availableTokens;
            LastRefillTimestamp = lastRefillTimestamp;
        }
    }

    private readonly double _refillRatePerSec;
    private readonly double _burstCapacity;
    private readonly ConcurrentDictionary<string, BoxedBucket> _buckets = new();

    // Box wrapper to allow atomic CAS replacement of BucketState reference
    private sealed class BoxedBucket
    {
        public BucketState State;
        public BoxedBucket(BucketState state) => State = state;
    }

    public LockFreeTokenBucketRateLimiter(double refillRatePerSec, double burstCapacity)
    {
        _refillRatePerSec = refillRatePerSec;
        _burstCapacity = burstCapacity;
    }

    public bool Allow(string key, int tokens = 1)
    {
        var bucket = _buckets.GetOrAdd(key, _ => 
            new BoxedBucket(new BucketState(_burstCapacity, Stopwatch.GetTimestamp())));

        SpinWait spin = new SpinWait();
        while (true)
        {
            BucketState current = Volatile.Read(ref bucket.State);
            long now = Stopwatch.GetTimestamp();

            // Calculate elapsed time and replenished tokens
            double elapsedSeconds = (now - current.LastRefillTimestamp) / TicksPerSecond;
            double replenished = elapsedSeconds * _refillRatePerSec;
            double currentTokens = Math.Min(_burstCapacity, current.AvailableTokens + replenished);

            if (currentTokens < tokens)
            {
                return false; // Rate limit exceeded!
            }

            // Tentative new state
            BucketState next = new BucketState(currentTokens - tokens, now);

            // Lock-Free Atomic Compare-And-Swap (CAS)
            if (Interlocked.CompareExchange(ref bucket.State, next, current) == current)
            {
                return true; // Token acquired successfully!
            }

            spin.SpinOnce(); // Contention detected; spin briefly before retrying
        }
    }
}
```

---

### Problem 4: Design a Concurrent Distributed/Local Task Scheduler

#### Architectural Requirements & Design Patterns
- **Requirements:**
  1. Submit delayed and periodic tasks (`Schedule(task, delay)`).
  2. Priority-driven execution (Higher priority tasks execute first upon trigger).
  3. Bounded worker thread pool consuming tasks without busy-waiting.
  4. Graceful cancellation via `CancellationToken`.
- **Design Patterns:** Priority Queue (Min-Heap by trigger timestamp), Producer-Consumer Pattern, Worker Pool.

#### Class Diagram & Execution Topology
```
 [ Client Threads ] ──► ScheduleAsync(ScheduledTask)
                               │
                               ▼
            ┌──────────────────────────────────────┐
            │   Priority Queue (Min-Heap by Time)  │
            │   Guarded by Monitor / Condition Var │
            └──────────────────────────────────────┘
                               │
                               ▼ Task Available / Timer Woken
            ┌──────────────────────────────────────┐
            │           Task Dispatcher            │
            └──────────────────────────────────────┘
                               │
             ┌─────────────────┼─────────────────┐
             ▼                 ▼                 ▼
      [ Worker 1 ]       [ Worker 2 ]       [ Worker N ]
```

#### Production C# Implementation
```csharp
using System;
using System.Collections.Generic;
using System.Threading;
using System.Threading.Tasks;

public sealed class ScheduledTask : IComparable<ScheduledTask>
{
    public Guid Id { get; } = Guid.NewGuid();
    public DateTime ExecutionTime { get; }
    public int Priority { get; } // Higher number = higher priority
    public Func<CancellationToken, Task> Action { get; }
    public CancellationTokenSource Cts { get; } = new();

    public ScheduledTask(DateTime executionTime, int priority, Func<CancellationToken, Task> action)
    {
        ExecutionTime = executionTime;
        Priority = priority;
        Action = action;
    }

    public int CompareTo(ScheduledTask? other)
    {
        if (other == null) return 1;
        int timeCmp = ExecutionTime.CompareTo(other.ExecutionTime);
        if (timeCmp != 0) return timeCmp;
        return other.Priority.CompareTo(Priority); // Higher priority first
    }
}

public sealed class ConcurrentTaskScheduler : IDisposable
{
    private readonly object _gate = new();
    private readonly PriorityQueue<ScheduledTask, ScheduledTask> _queue = new();
    private readonly CancellationTokenSource _shutdownCts = new();
    private readonly Thread[] _workers;
    private bool _isDisposed;

    public ConcurrentTaskScheduler(int workerCount = 4)
    {
        _workers = new Thread[workerCount];
        for (int i = 0; i < workerCount; i++)
        {
            _workers[i] = new Thread(WorkerLoop)
            {
                IsBackground = true,
                Name = $"SchedulerWorker-{i}"
            };
            _workers[i].Start();
        }
    }

    public void Schedule(TimeSpan delay, int priority, Func<CancellationToken, Task> action)
    {
        var task = new ScheduledTask(DateTime.UtcNow.Add(delay), priority, action);
        lock (_gate)
        {
            _queue.Enqueue(task, task);
            Monitor.Pulse(_gate); // Wake worker if earlier task arrived
        }
    }

    private void WorkerLoop()
    {
        while (!_shutdownCts.IsCancellationRequested)
        {
            ScheduledTask? taskToExecute = null;

            lock (_gate)
            {
                while (_queue.Count == 0 && !_shutdownCts.IsCancellationRequested)
                {
                    Monitor.Wait(_gate); // Sleep until a task is enqueued
                }

                if (_shutdownCts.IsCancellationRequested) return;

                var nextTask = _queue.Peek();
                TimeSpan waitTime = nextTask.ExecutionTime - DateTime.UtcNow;

                if (waitTime <= TimeSpan.Zero)
                {
                    taskToExecute = _queue.Dequeue();
                }
                else
                {
                    // Sleep until execution time or until a pulsed earlier task arrives
                    Monitor.Wait(_gate, waitTime);
                }
            }

            if (taskToExecute != null && !taskToExecute.Cts.IsCancellationRequested)
            {
                _ = ExecuteTaskSafelyAsync(taskToExecute);
            }
        }
    }

    private async Task ExecuteTaskSafelyAsync(ScheduledTask task)
    {
        try
        {
            await task.Action(task.Cts.Token).ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"[Scheduler] Task {task.Id} faulted: {ex.Message}");
        }
    }

    public void Dispose()
    {
        if (_isDisposed) return;
        _isDisposed = true;
        _shutdownCts.Cancel();
        lock (_gate) Monitor.PulseAll(_gate);
        foreach (var worker in _workers) worker.Join(1000);
        _shutdownCts.Dispose();
    }
}
```

---

## 8. 🔬 Pillar 7: 5-Dimension Core Operations Deep-Dive

---

### Operation 1: Thread-Safe O(1) LFU (Least Frequently Used) Cache Eviction Engine

#### Dimension 1: Contract & Latency Complexity
- **Contract:** Maintain key-value items with capacity $C$. Upon capacity exhaustion, evict the item with the minimum access frequency ($minFreq$). If multiple items share the minimum frequency, evict the least recently used item among them.
- **Time Complexity:**
  - `Get(key)`: $O(1)$ amortized worst-case.
  - `Put(key, value)`: $O(1)$ amortized worst-case.
  - `Evict()`: $O(1)$ strictly deterministic.
- **Space Complexity:** $O(C)$ heap memory. Each key resides in exactly one frequency list node.

#### Dimension 2: Step-by-Step Algorithmic Logic & Complete Production C# Code
1. Maintain a hash map `_nodeMap` from `TKey` to `LfuNode`.
2. Maintain a hash map `_freqListMap` from `frequency (int)` to a `DoublyLinkedList<LfuNode>`.
3. Maintain an integer `_minFreq`, representing the lowest frequency currently present in the cache.
4. On `Get(key)`:
   - Retrieve `node` from `_nodeMap`.
   - Remove `node` from its current frequency list `_freqListMap[node.Freq]`.
   - If that list becomes empty and `node.Freq == _minFreq`, increment `_minFreq = _minFreq + 1`.
   - Increment `node.Freq++`.
   - Append `node` to `_freqListMap[node.Freq]`.
5. On `Put(key, value)`:
   - If key exists: update value, call `Get(key)` logic to increment frequency.
   - If key is new:
     - If count $\ge C$: retrieve list at `_freqListMap[_minFreq]`, remove its tail (least recently used among minimum frequency), remove tail key from `_nodeMap`.
     - Create new node with `Freq = 1`.
     - Set `_minFreq = 1`.
     - Insert into `_nodeMap` and `_freqListMap[1]`.

```csharp
using System;
using System.Collections.Generic;
using System.Threading;

public sealed class ThreadSafeLfuCache<TKey, TValue> where TKey : notnull
{
    private sealed class Node
    {
        public TKey Key { get; }
        public TValue Value { get; set; }
        public int Frequency { get; set; }
        public Node? Prev { get; set; }
        public Node? Next { get; set; }

        public Node(TKey key, TValue value)
        {
            Key = key;
            Value = value;
            Frequency = 1;
        }
    }

    private sealed class DoublyLinkedList
    {
        public Node Head { get; }
        public Node Tail { get; }
        public int Count { get; private set; }

        public DoublyLinkedList()
        {
            Head = new Node(default!, default!);
            Tail = new Node(default!, default!);
            Head.Next = Tail;
            Tail.Prev = Head;
        }

        public void AddFirst(Node node)
        {
            node.Next = Head.Next;
            node.Prev = Head;
            Head.Next!.Prev = node;
            Head.Next = node;
            Count++;
        }

        public void Remove(Node node)
        {
            node.Prev!.Next = node.Next;
            node.Next!.Prev = node.Prev;
            node.Prev = null;
            node.Next = null;
            Count--;
        }

        public Node RemoveLast()
        {
            if (Count == 0) throw new InvalidOperationException("List is empty.");
            var last = Tail.Prev!;
            Remove(last);
            return last;
        }
    }

    private readonly int _capacity;
    private readonly Dictionary<TKey, Node> _nodeMap;
    private readonly Dictionary<int, DoublyLinkedList> _freqMap;
    private readonly ReaderWriterLockSlim _rwLock;
    private int _minFreq;

    public ThreadSafeLfuCache(int capacity)
    {
        if (capacity <= 0) throw new ArgumentOutOfRangeException(nameof(capacity));
        _capacity = capacity;
        _nodeMap = new Dictionary<TKey, Node>(capacity);
        _freqMap = new Dictionary<int, DoublyLinkedList>();
        _rwLock = new ReaderWriterLockSlim(LockRecursionPolicy.NoRecursion);
        _minFreq = 0;
    }

    public bool TryGet(TKey key, out TValue value)
    {
        _rwLock.EnterWriteLock(); // Mutates frequency lists
        try
        {
            if (!_nodeMap.TryGetValue(key, out var node))
            {
                value = default!;
                return false;
            }

            IncrementFrequency(node);
            value = node.Value;
            return true;
        }
        finally
        {
            _rwLock.ExitWriteLock();
        }
    }

    public void Put(TKey key, TValue value)
    {
        _rwLock.EnterWriteLock();
        try
        {
            if (_nodeMap.TryGetValue(key, out var existing))
            {
                existing.Value = value;
                IncrementFrequency(existing);
                return;
            }

            if (_nodeMap.Count >= _capacity)
            {
                // Evict LRU from min frequency list
                var minList = _freqMap[_minFreq];
                var evicted = minList.RemoveLast();
                _nodeMap.Remove(evicted.Key);
            }

            var newNode = new Node(key, value);
            _nodeMap[key] = newNode;
            _minFreq = 1;

            if (!_freqMap.TryGetValue(1, out var oneList))
            {
                oneList = new DoublyLinkedList();
                _freqMap[1] = oneList;
            }
            oneList.AddFirst(newNode);
        }
        finally
        {
            _rwLock.ExitWriteLock();
        }
    }

    private void IncrementFrequency(Node node)
    {
        int oldFreq = node.Frequency;
        var oldList = _freqMap[oldFreq];
        oldList.Remove(node);

        if (oldFreq == _minFreq && oldList.Count == 0)
        {
            _minFreq++;
        }

        node.Frequency++;
        if (!_freqMap.TryGetValue(node.Frequency, out var newList))
        {
            newList = new DoublyLinkedList();
            _freqMap[node.Frequency] = newList;
        }
        newList.AddFirst(node);
    }
}
```

#### Dimension 3: Visual State Transition & Frequency Doubly Linked List

```
========================================================================================================================
                                     LFU CACHE FREQUENCY TOPOLOGY (O(1) PROMOTION)
========================================================================================================================

  _freqMap:
  
  Freq = 1 ──► [ Head ] ◄──► [ Node K3 ] ◄──► [ Head ] (minFreq = 1)
                                   ▲
                                   │ (Put K4 arrives; Capacity Full; Tail evicted!)
  Freq = 2 ──► [ Head ] ◄──► [ Node K2 ] ◄──► [ Node K1 ] ◄──► [ Tail ]
                                                     ▲
                                                     │ (Get K1 called!)
                                                     │
                                                     ▼ (Promoted to Freq 3 in O(1)!)
  Freq = 3 ──► [ Head ] ◄──► [ Node K1 ] ◄──► [ Tail ]
========================================================================================================================
```

#### Dimension 4: Invariant Preservation Proof
*LFU $O(1)$ MinFreq Correctness Proof:*
1. **Lemma:** $\forall t$, `_minFreq` is the minimum frequency of any node present in `_nodeMap`.
2. **Base Case:** Cache is empty, `_minFreq = 0`. First `Put` adds node with `Freq = 1`. `_minFreq` is set to $1$. Invariant holds.
3. **Inductive Step (Put New Key):** When a new key is inserted, its frequency is always $1$. Thus, the minimum frequency of the cache unconditionally becomes $1$. Setting `_minFreq = 1` preserves the invariant.
4. **Inductive Step (Get Existing Key):** When a key $K$ with frequency $F$ is accessed, its frequency becomes $F+1$. If $F > \text{\_minFreq}$, `_minFreq` is unaffected. If $F == \text{\_minFreq}$, we check if `_freqMap[F].Count == 0`. If other nodes remain in `_freqMap[F]`, minimum frequency is still $F$. If `_freqMap[F].Count == 0`, all nodes previously at frequency $F$ have been promoted to at least $F+1$. Since only key $K$ was touched, no other node could have frequency lower than $F+1$. Thus, the new minimum frequency is strictly $F+1 = \text{\_minFreq} + 1$.
5. **Conclusion:** `_minFreq` is maintained across all mutations in $O(1)$ time without searching. $\blacksquare$

#### Dimension 5: Edge Case Matrix

| Failure / Edge Case | System Behavior | Mitigation |
| :--- | :--- | :--- |
| **Capacity = 0** | Cache cannot store any items. | Guard check in constructor throws `ArgumentOutOfRangeException`. |
| **Frequency Overflow ($2^{31}-1$)** | Access count wraps to negative in 32-bit int. | Frequency counter declared as 64-bit `long` or saturated with a maximum ceiling cap. |
| **Concurrent Reader Thrashing** | Cache read promotes node, requiring write lock. | Use striping or upgradeable read locks; isolate frequency counters into atomic arrays. |

---

### Operation 2: Resilient Middleware Pipeline with Chain of Responsibility & Circuit Breaker

#### Dimension 1: Contract & Latency Complexity
- **Contract:** Intercept incoming HTTP/RPC requests through an extensible, ordered chain of handlers (Authentication $\to$ Rate Limiting $\to$ Circuit Breaker $\to$ Core Execution).
- **Latency Overhead:** Sub-microsecond overhead per middleware step ($< 2 \mu\text{s}$ per interceptor).
- **Failure Contract:** If downstream dependency failure rate exceeds $50\%$ in a sliding window, Circuit Breaker trips to `Open` state, failing fast in $0\text{ ms}$ without consuming network or worker threads.

#### Dimension 2: Step-by-Step Algorithmic Logic & Complete Production C# Code

```csharp
using System;
using System.Diagnostics;
using System.Threading;
using System.Threading.Tasks;

public sealed class HttpContext
{
    public string RequestPath { get; set; } = string.Empty;
    public string ClientId { get; set; } = string.Empty;
    public int ResponseStatusCode { get; set; } = 200;
    public string ResponseBody { get; set; } = string.Empty;
}

public delegate Task RequestDelegate(HttpContext context);

public interface IMiddleware
{
    Task InvokeAsync(HttpContext context, RequestDelegate next);
}

// 1. AUTHENTICATION MIDDLEWARE
public sealed class AuthenticationMiddleware : IMiddleware
{
    public async Task InvokeAsync(HttpContext context, RequestDelegate next)
    {
        if (string.IsNullOrEmpty(context.ClientId))
        {
            context.ResponseStatusCode = 401;
            context.ResponseBody = "Unauthorized: ClientId header missing.";
            return; // Terminate chain
        }
        await next(context);
    }
}

// 2. CIRCUIT BREAKER MIDDLEWARE
public enum CircuitState { Closed, Open, HalfOpen }

public sealed class CircuitBreakerMiddleware : IMiddleware
{
    private readonly int _failureThreshold;
    private readonly TimeSpan _openDuration;
    private int _consecutiveFailures;
    private long _circuitOpenTimestamp;
    private CircuitState _state = CircuitState.Closed;
    private readonly object _lock = new();

    public CircuitBreakerMiddleware(int failureThreshold = 5, TimeSpan? openDuration = null)
    {
        _failureThreshold = failureThreshold;
        _openDuration = openDuration ?? TimeSpan.FromSeconds(10);
    }

    public async Task InvokeAsync(HttpContext context, RequestDelegate next)
    {
        lock (_lock)
        {
            if (_state == CircuitState.Open)
            {
                if (Stopwatch.GetTimestamp() - _circuitOpenTimestamp > _openDuration.TotalSeconds * Stopwatch.Frequency)
                {
                    _state = CircuitState.HalfOpen; // Trial probe
                }
                else
                {
                    context.ResponseStatusCode = 503;
                    context.ResponseBody = "Service Unavailable: Circuit breaker is OPEN.";
                    return; // Fail-fast!
                }
            }
        }

        try
        {
            await next(context);

            lock (_lock)
            {
                if (_state == CircuitState.HalfOpen)
                {
                    _state = CircuitState.Closed;
                    _consecutiveFailures = 0;
                }
            }
        }
        catch (Exception)
        {
            lock (_lock)
            {
                _consecutiveFailures++;
                if (_consecutiveFailures >= _failureThreshold)
                {
                    _state = CircuitState.Open;
                    _circuitOpenTimestamp = Stopwatch.GetTimestamp();
                }
            }
            throw;
        }
    }
}

// 3. PIPELINE BUILDER
public sealed class MiddlewarePipelineBuilder
{
    private readonly List<Func<RequestDelegate, RequestDelegate>> _components = new();

    public MiddlewarePipelineBuilder Use(IMiddleware middleware)
    {
        _components.Add(next => context => middleware.InvokeAsync(context, next));
        return this;
    }

    public RequestDelegate Build(RequestDelegate finalHandler)
    {
        RequestDelegate current = finalHandler;
        for (int i = _components.Count - 1; i >= 0; i--)
        {
            current = _components[i](current);
        }
        return current;
    }
}
```

#### Dimension 3: Visual Middleware Execution Pipeline & Circuit Breaker Transition

```
========================================================================================================================
                    CHAIN OF RESPONSIBILITY & CIRCUIT BREAKER PIPELINE
========================================================================================================================

 Request ──► [ Auth Middleware ] ──► [ Rate Limiter ] ──► [ Circuit Breaker ] ──► [ Downstream Service ]
                   │                        │                     │
             401 Unauthorized         429 Too Many          503 Fail Fast
             (Terminates Chain)       (Terminates Chain)    (Circuit is OPEN!)

 CIRCUIT BREAKER STATE TRANSITIONS:
 
                  Normal Operations (Failures < Threshold)
              ┌──────────────────────────────────────────────┐
              ▼                                              │ Success
       ┌──────────────┐         Failures >= 5         ┌──────────────┐
       │    CLOSED    │ ────────────────────────────► │     OPEN     │
       └──────────────┘                               └──────────────┘
              ▲                                              │
              │                                              │ Sleep Window (10s) Expires
              │                 Probe Request                ▼
              └──────────────────────────────────────── ┌──────────────┐
                                                        │  HALF-OPEN   │
                                                        └──────────────┘
========================================================================================================================
```

#### Dimension 4: Invariant Preservation Proof
*Fail-Fast Invariant Proof:*
1. Let $T_{\text{open}}$ be the timestamp when failure count exceeds threshold $K$.
2. For any request arriving at $t \in [T_{\text{open}}, T_{\text{open}} + \Delta_{\text{timeout}})$, the circuit condition evaluates to `CircuitState.Open`.
3. The request delegate `next(context)` is bypassed unconditionally, and status code $503$ is returned immediately.
4. Hence, downstream load during outage is provably zero ($L_{\text{downstream}} = 0$). $\blacksquare$

#### Dimension 5: Edge Case Matrix

| Edge Case | Failure Scenario | Architectural Remedy |
| :--- | :--- | :--- |
| **Half-Open Stampede** | Hundreds of concurrent requests flood the probe simultaneously. | Allow exactly one probe request through (`Interlocked.CompareExchange`); queue or reject others. |
| **Async Thread Hijacking** | Middleware throws unhandled async exception outside `try-catch`. | Enclose pipeline execution within top-level `GlobalExceptionMiddleware`. |
| **Memory Leak in Long-Lived Pipeline** | Middleware capturing transient request-scoped services. | Register middlewares as singletons or resolve via scoped ServiceProvider factories. |

---



---

> **Navigation:** [⬅️ Previous: Pillar 6: High-Level System Design (HLD)](../pillar-06-high-level-system-design/high-level-system-design-roadmap.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📋 Pillar 7 Roadmap](low-level-system-design-roadmap.md) | [Next: Pillar 8: Linux Systems Programming & Observability ➡️](../pillar-08-linux-systems-and-observability/linux-systems-observability-roadmap.md)
