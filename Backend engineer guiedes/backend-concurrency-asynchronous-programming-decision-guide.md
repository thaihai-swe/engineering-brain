# Guide 14 — Concurrency & Asynchronous Programming Decision Guide

**Enterprise Engineering Knowledge Base | Phase 02: Backend Engineering | ADR-BE-014**  
**Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis with StackExchange.Redis.  
**Status:** Proposed engineering standard and educational laboratory; not a production certification. Examples use synthetic SGD minor units. No runtime benchmark results are claimed.

## 01. Core principles and mental models

Concurrency is managing multiple operations whose lifetimes overlap. Parallelism is executing work simultaneously. Asynchrony is representing an operation that may complete later without requiring its caller to block a thread. These properties are independent. A single CPU can interleave concurrent requests, multiple CPU cores can execute independent calculations in parallel, and a database I/O operation may be pending without consuming an application worker thread for its entire duration.

| Concept | Ownership and mechanics | Example |
|---|---|---|
| Process | Isolated address space and OS resources | Kestrel application replica |
| Thread | OS scheduling unit with stack and registers | ThreadPool worker |
| Task | Managed representation of eventual completion | SQL query task |
| Async operation | Suspension and continuation | Awaiting socket I/O |
| Parallel operation | Simultaneous execution | Independent risk calculations |
| Transaction | Database atomicity and isolation boundary | Debit, credit, receipt and outbox |
| Distributed lease | Time-limited coordination permission | Settlement worker assignment |

A task is not a thread. An async method begins synchronously until its first incomplete await; it may complete without suspension. An await does not promise a thread switch, and resuming on another thread does not imply simultaneous execution of a single state machine. Thread IDs are not request identities. Thread-safe individual operations do not guarantee an atomic compound invariant. Local synchronization cannot coordinate independent processes, and neither Redis leases nor application locks replace database transaction constraints.

```mermaid
flowchart TD
 A[HTTP requests] --> B[ThreadPool workers]
 B --> C{Work type}
 C -->|CPU| D[Bounded CPU execution]
 C -->|I/O| E[Async provider operation]
 E --> F[OS or provider completion]
 F --> G[Continuation scheduled]
 D --> H[Response]
 G --> H
```

### 1.1 CPU-bound versus I/O-bound

CPU-bound work requires actual execution capacity: hashing, parsing, compression, simulations. I/O-bound work spends much of its time waiting on sockets, storage or databases. For server-side I/O, use native asynchronous APIs rather than wrapping synchronous operations in Task.Run. Task.Run moves work to the ThreadPool, not to a free CPU; in ASP.NET Core it is generally not a throughput optimization. For expensive CPU work use bounded parallelism, dedicated capacity or a durable asynchronous job. Measure mixed workloads separately. A single request may contain both phases.

### 1.2 Financial correctness model

A transfer of 12,500 minor units from account A (100,000) to B (50,000) must produce A=87,500 and B=62,500, one durable request receipt, two opposing postings and one publication intent. Two concurrent debits of 80,000 from A cannot both succeed. The aggregate total alone is insufficient: incorrect per-account movement can cancel out. Never infer success from task completion alone when a database commit acknowledgement can be lost.

### 1.3 Ownership rules

- Every task has an owner responsible for observing completion, exceptions and cancellation.
- Every queue has a capacity, admission policy, completion policy and failure policy.
- Every mutable object has an owner or synchronization protocol.
- Every database unit of work has one transaction owner and independent context per concurrent operation.
- Every external side effect has a stable identity, a retry budget and a reconciliation path.

## 02. Architecture and internal mechanisms

### 2.1 OS scheduling and ThreadPool

The OS schedules runnable threads onto logical processors. Threads can be running, runnable or waiting; context switches incur scheduling and cache locality costs. The managed pool reuses workers, with global and local work queues and work stealing in typical runtime implementations. The runtime adjusts worker injection using throughput feedback (hill climbing), starvation detection and compensation for certain blocking operations. These are implementation details rather than API guarantees; do not assume a FIFO task order or an exact injection interval. I/O completion mechanisms depend on platform and provider. ThreadPool minimums are not a concurrency cap; raising them can mask blocking, increase memory and worsen downstream saturation. Max worker count is also not a database admission policy.

Starvation occurs when queued work cannot obtain workers promptly, often because existing workers block on `.Result`, `.Wait()`, synchronous I/O or locks. CPU may remain below saturation while queue length and thread count rise. .NET 6+ improved compensation for some blocking task APIs; it does not remove starvation. .NET 10 diagnostics can expose wait events; compare counters and stacks, not just thread counts.

```mermaid
flowchart LR
 Q[Global work queue] --> W1[Worker 1]
 Q --> W2[Worker 2]
 L1[Local queue 1] --> W1
 L2[Local queue 2] --> W2
 L1 -. work stealing .-> W2
 W1 --> CPU[Logical CPUs]
 W2 --> CPU
 IO[Pending I/O] --> Q
```

### 2.2 Async state machine

Compiler-generated state tracks suspension point, awaiters, locals needed after suspension and a method builder. Conceptually the builder starts MoveNext; when the awaiter is incomplete it registers a continuation and returns to the caller. Completion resumes MoveNext, obtains the awaiter result and either advances or completes the task. Exceptions from an async Task method become task faults (including exceptions before the first await); non-async methods returning Task can throw synchronously. Allocation depends on completion path, compiler/runtime and captured values; async does not imply one heap allocation per await.

```mermaid
stateDiagram-v2
 [*] --> Running
 Running --> Running: await already completed
 Running --> Suspended: incomplete await
 Suspended --> Running: continuation
 Running --> Completed: return
 Running --> Faulted: exception
 Running --> Canceled: cancellation recognized
```

```csharp
static async Task<int> ReadLengthAsync(HttpClient client, Uri uri, CancellationToken ct)
{
    using var response = await client.GetAsync(uri, ct).ConfigureAwait(false);
    response.EnsureSuccessStatusCode();
    var bytes = await response.Content.ReadAsByteArrayAsync(ct).ConfigureAwait(false);
    return bytes.Length;
}
```

For real large payloads use response-header completion, size limits and streaming instead of buffering. ConfigureAwait(false) avoids requesting the captured synchronization context or nondefault scheduler; it does not guarantee another thread, suppress ExecutionContext, or make blocking safe. ASP.NET Core normally has no custom request SynchronizationContext. UI frameworks often do. ExecutionContext carries logical ambient data such as AsyncLocal, Activity and culture across supported asynchronous boundaries; mutable objects stored there are not magically copied or thread-safe. Avoid holding HttpContext beyond the request or flowing sensitive ambient data into long-running work. SuppressFlow is specialized and must be undone on the appropriate synchronous flow; never span await with its restore scope. Explicitly pass tenant, user and deadlines to durable jobs.

### 2.3 Tasks, ValueTask and completion ownership

| API | Semantics | Risk |
|---|---|---|
| Task / Task<T> | Reusable awaitable completion | Unobserved detached work |
| ValueTask<T> | May hold inline result, Task or reusable source | Multiple awaits / concurrent consumption unsafe in general |
| Task.Run | Schedule delegate on pool; async overload unwraps | Extra scheduling, CPU contention |
| TaskCompletionSource<T> | Adapt externally signaled operation | Missing completion or inline continuation deadlock |
| Task.WhenAll | Join all tasks, faults retained | Unbounded fan-out, multiple exceptions |
| Task.WhenAny | First completed task, not necessarily successful | Losers still running |
| Parallel.ForEachAsync | Bounded parallel iteration | Default CPU-based degree not necessarily suitable for I/O |

Prefer Task unless profiling justifies ValueTask, particularly when synchronous completion is common. Consume ValueTask once; convert once to Task if sharing is needed. Avoid Task.Factory.StartNew(async ...) unless intentionally handling nested tasks and scheduler behavior. Task.Run cancellation token can prevent starting but does not interrupt an already-running delegate; delegate must cooperate.

```csharp
var completion = new TaskCompletionSource<int>(TaskCreationOptions.RunContinuationsAsynchronously);
// In callback adapters, unsubscribe/dispose registrations on all paths.
completion.TrySetResult(42); // alternatives: TrySetException, TrySetCanceled
int result = await completion.Task;
```

RunContinuationsAsynchronously avoids running registered continuations inline as part of completing the source; it does not mean every subsequent await must suspend. Use TrySet methods when callbacks race. Do not leave a TCS pending on error or cancellation.

```csharp
Task all = Task.WhenAll(tasks);
try { await all; }
catch
{
    if (all.Exception is { } errors)
        foreach (var e in errors.Flatten().InnerExceptions)
            Console.WriteLine(e.GetType().Name); // safe category only
    throw;
}
```

WhenAll completes after all supplied tasks complete; fault takes precedence over cancellation. Await may expose one fault; inspect the aggregate for all. WhenAny returns the winning Task; await it again to observe result/fault. Cancel and observe losing tasks if owned, or intentionally transfer ownership. Do not hedge financial mutations without durable deduplication.

### 2.4 Cancellation, deadlines and timeouts

Cancellation is cooperative, not a thread abort or proof of rollback. Link caller cancellation, shutdown and operation deadlines; distinguish caller abandonment from dependency timeout for diagnostics. An operation may finish even if cancellation is requested. WaitAsync bounds waiting, not the underlying operation. SqlCommand.CommandTimeout is not a complete end-to-end deadline; connection acquisition, retries and network waits require budgets. Cancellation during financial execution can leave an unknown outcome; retry same identity or reconcile. Never dispose a buffer or context still in use by an abandoned task.

```csharp
using var deadline = CancellationTokenSource.CreateLinkedTokenSource(requestAborted, stoppingToken);
deadline.CancelAfter(TimeSpan.FromSeconds(2));
await ProcessAsync(deadline.Token); // implementation must honor token
```

### 2.5 .NET memory model and data races

Compilers and CPUs may reorder operations subject to language/runtime memory guarantees. Visibility is different from atomicity and ordering. Unsynchronized reads can observe stale values; compound read-modify-write is not atomic even if each individual read and write is. `count++` comprises read, add, write. Use synchronization rather than timing assumptions. Volatile.Read provides acquire ordering; Volatile.Write provides release ordering. Neither makes compound invariants atomic. Interlocked supplies atomic operations such as Increment, Exchange and CompareExchange. Locks provide mutual exclusion and synchronization across correctly participating callers. Safe publication of immutable snapshots can use Volatile.Write/Read; the object graph must not be mutated after publication. Avoid relying on architecture-specific atomicity for arbitrary structs or multi-field state.

```csharp
public sealed record Quote(long Revision, decimal Rate);
public sealed class Quotes
{
    private Quote _current = new(0, 1m);
    public Quote Read() => Volatile.Read(ref _current);
    public void Publish(Quote quote) => Volatile.Write(ref _current, quote);
    // Multiple writers require a CAS loop if revisions must monotonically increase.
}
```

CAS loops can suffer contention and ABA (value changes away and back); use versioned identities where appropriate. False sharing occurs when independent frequently written variables share a cache line. Measure contention, cache locality and allocation before optimizing with lock-free code. Immutability must be deep enough for the ownership contract; records and readonly references do not freeze nested mutable collections.

### 2.6 Synchronization primitives

| Primitive | Ownership | Async waiting | Best fit |
|---|---|---|---|
| lock / System.Threading.Lock | Thread-affine exclusive | No | Short synchronous critical section |
| Monitor | Thread-affine exclusive, condition signaling | No | Wait/Pulse condition coordination |
| Interlocked | Atomic scalar operations | N/A | Counters, CAS |
| Volatile | Publication ordering | N/A | Single immutable reference |
| SemaphoreSlim | Permit-based, not thread-affine | Yes | Local concurrency bulkhead |
| ReaderWriterLockSlim | Thread-affine read/write modes | No | Measured read-heavy short sections |
| Mutex | OS-backed, potentially cross-process | No | Local machine coordination |
| ConcurrentDictionary | Thread-safe collection operations | N/A | Concurrent key/value access |
| Channel<T> | Async producer/consumer coordination | Yes | Bounded pipeline |

In C# 13+ (including C# 14), lock over statically typed System.Threading.Lock uses EnterScope semantics; lock over ordinary object uses Monitor. Do not cast a Lock to object to lock it through a different mechanism. Never await inside a lock body or hold Monitor/ReaderWriterLockSlim/Mutex across an await. Use private lock objects, not this, interned strings or public types. Monitor.Wait releases and reacquires the monitor; always recheck condition in a while loop. Pulse is a notification, not stored permission. ReaderWriterLockSlim upgradeable read is restricted; avoid unsupported recursion and measure overhead. Mutex abandoned ownership indicates potentially inconsistent shared state; it is not a distributed lock.

```csharp
private readonly System.Threading.Lock _gate = new();
private long _a = 100, _b = 50;
public bool TryMove(long n)
{
    lock (_gate)
    {
        if (n <= 0 || _a < n) return false;
        long nextB = checked(_b + n);
        _a -= n; _b = nextB;
        return true;
    }
}
```

SemaphoreSlim does not guarantee fairness, is local to a process and must not be disposed while used. Release only after successfully acquiring a permit. ConcurrentDictionary.GetOrAdd value factories may execute multiple times; never put irreversible side effects in them. ConcurrentQueue is thread-safe but not a bounded async queue. Immutable collections can reduce reader coordination, but atomic updates to shared roots still require a protocol.

### 2.7 Channels, bounded concurrency and backpressure

```mermaid
flowchart LR
 P[Producers] --> A{Admission}
 A -->|accepted| Q[Bounded channel]
 A -->|overload| R[Wait within budget or reject]
 Q --> C1[Consumer 1]
 Q --> C2[Consumer 2]
 C1 --> D[Dependency bulkhead]
 C2 --> D
 D --> S[SQL / service]
```

BoundedChannelFullMode.Wait supports backpressure; DropWrite, DropNewest and DropOldest intentionally discard items under pressure and are appropriate only for explicitly lossy data. TryWrite with Wait mode returns false on full channel; WriteAsync can wait, so unlimited waiting producers can still consume memory. Bound admission before the queue. Channel completion is not durable acknowledgement; process failure loses in-memory work. Financial commands require durable receipts/job storage before acceptance. Use separate bulkheads for dependencies or traffic classes so a stalled reporting service cannot consume all payment capacity. Avoid holding one permit while waiting indefinitely for another.

### 2.8 Deadlock, livelock and starvation

Deadlock requires circular waiting under applicable resource conditions: mutual exclusion, hold-and-wait, no preemption, circular wait. Async deadlocks can occur even without blocking threads (two tasks waiting on each other). Livelock means actors keep reacting without progress, for example repeated optimistic collisions; jitter and bounded retries help. Starvation means a participant repeatedly fails to obtain resources. Prevent cycles using global lock order, short critical sections and avoiding external calls under locks. SQL Server deadlock victims are rolled back by the engine; retry a complete replay-safe transaction, never just its final statement.

```mermaid
flowchart LR
 A[Task A owns lock X] -->|waits for Y| B[Task B owns lock Y]
 B -->|waits for X| A
```

### 2.9 Async streams

IAsyncEnumerable<T> permits asynchronous iteration and natural pull-based flow. It does not imply parallel enumeration or bounded internal buffering. Pass cancellation with WithCancellation, use EnumeratorCancellation on async iterator token, dispose enumerators via await foreach. Streaming an EF query keeps a context/reader/connection occupied; avoid nested commands on it, and do not hold a transaction while sending slow network output. Page large queries when connection occupancy matters.

### 2.10 Database and distributed concurrency

DbContext and SqlConnection/SqlCommand instances are not safe for parallel operations. Use one context per independent operation, await before reuse, dispose promptly. Context pooling and physical connection pooling are independent. A pooled connection is not a free SQL worker. Multiple app replicas multiply pool ceilings and per-process semaphores. SQL Server locking, rowversion, snapshot conflicts, range locks and conditional DML enforce different invariants; read committed snapshot does not make check-then-write atomic. Cross-row rules require an appropriate serialized protocol.

Distributed coordination has network partitions, lease expiration, clock uncertainty and failover. A Redis SET NX PX lease with random owner token plus atomic compare-and-delete prevents deleting a successor's lease, but cannot prevent a paused old holder from resuming. A fencing token is a monotonically increasing grant number validated by the resource that accepts effects. Redis INCR alone can regress on asynchronous failover; use a durable authoritative counter and resource-side enforcement. If the destination cannot reject stale tokens, fencing cannot protect it. For financial mutations prefer SQL transactions and durable idempotency.

```mermaid
sequenceDiagram
 participant A as Worker A
 participant R as Lease coordinator
 participant B as Worker B
 participant S as SQL resource
 A->>R: acquire token 41
 Note over A: paused beyond lease
 B->>R: acquire token 42
 B->>S: effect with fence 42
 S-->>B: accepted
 A->>S: delayed effect with fence 41
 S-->>A: rejected
```

## 03. Capability comparison matrices

| Workload | Default | Alternative | Avoid |
|---|---|---|---|
| HTTP SQL read | Await provider | Bounded parallel independent reads | Task.Run around sync DB |
| CPU calculation | Sequential until measured | Parallel.For / bounded workers | Unlimited per-request fan-out |
| Multiple independent I/O calls | WhenAll for small bounded set | Parallel.ForEachAsync | Thousands of eager tasks |
| High volume work | Bounded Channel | Durable broker | Unbounded queue |
| Shared counter | Interlocked | Lock for compound rules | volatile ++ |
| Shared immutable config | Atomic publication | Immutable collections | Mutable singleton |
| Awaitable local gate | SemaphoreSlim | Channel admission | Monitor across await |
| Financial account mutation | SQL transaction | EF optimistic update with invariants | Process lock or Redis-only lock |
| Cross-process job ownership | Durable lease and fence | Broker exclusive ownership with dedup | Unfenced TTL lock |

| Failure | Signal | Correct action |
|---|---|---|
| Thread starvation | rising queue/thread count, blocking stacks | remove blocking, bound admission |
| CPU saturation | CPU near capacity, runnable work | reduce CPU demand, scale measured capacity |
| Pool exhaustion | connection open latency, timeout | shorten occupancy, cap fan-out |
| SQL deadlock | 1205, deadlock graph | consistent order, bounded full retry |
| Optimistic conflict | row count zero / EF concurrency exception | reload and reevaluate |
| Cancellation | token requested | cooperate, verify durable effects |
| Lease expiry | lost ownership | reject stale effect at resource |
| Queue overload | full queue, oldest age | reject or durable defer |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A[Operation] --> B{Mutates financial state?}
 B -->|Yes| C[Authoritative transaction and idempotency]
 B -->|No| D{CPU or I/O?}
 D -->|CPU| E{Measured parallel benefit?}
 E -->|No| F[Sequential]
 E -->|Yes| G[Bounded CPU parallelism]
 D -->|I/O| H[Native async]
 H --> I{Independent operations?}
 I -->|No| J[Sequential await]
 I -->|Yes| K[Bounded fan-out with separate resources]
 C --> L{Cross-service effects?}
 L -->|Yes| M[Durable outbox and idempotent consumer]
 L -->|No| N[Commit receipt]
```

Selection procedure: first identify invariants and authority; determine whether operations are independent; set a deadline and capacity budget; choose local or durable ownership; specify overload and cancellation behavior; define observable success and failure; test under contention and faults before tuning. Example weighted architecture scoring (1 poor, 5 strong, illustrative): correctness 40%, recovery 25%, throughput 20%, simplicity 15%. For payments, SQL transaction + receipt scores 5/5/4/4 = 4.65; local lock + SQL independent writes 1/1/3/4 = 1.85; Redis-only coordination 1/2/4/3 = 2.15. Scores are illustrative, and any correctness veto overrides weighted totals.

## 05. Practical implementation examples and laboratories

### Lab A — Environment and deterministic race

Use a disposable development database and loopback-only API; do not run starvation, deadlock or chaos workloads on production. Install .NET 10 SDK, SQL Server 2022, sqlcmd or SSMS and a local Redis instance. Use current patched 10.0.x packages, lock exact resolved versions in source control. The following shell commands select major versions for learning; review restore output before running.

```bash
dotnet new web -n ConcurrencyLab -f net10.0
cd ConcurrencyLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package StackExchange.Redis
dotnet new console -n RaceLab -f net10.0 -o ../RaceLab
```

Use the console project for this deterministic two-thread example (both read before either writes):

```csharp
int value = 0;
using var barrier = new Barrier(2);
void LostUpdate() { int observed = value; barrier.SignalAndWait(); value = observed + 1; }
var a = new Thread(LostUpdate); var b = new Thread(LostUpdate);
a.Start(); b.Start(); a.Join(); b.Join();
Console.WriteLine(value); // expected 1, not 2
value = 0;
Parallel.For(0, 100_000, _ => Interlocked.Increment(ref value));
Console.WriteLine(value); // expected 100000
```

The Barrier deliberately synchronizes the read phase; it does not serialize the writes. Repeat with a private lock around the entire read-modify-write (remove the barrier from inside that lock). Record expected and actual values. Add a two-field invariant and show why independently atomic counters cannot guarantee conservation. Do not use Thread.Sleep as correctness synchronization.

### Lab B — Starvation and async state machines

Add these endpoints to the web project only for local diagnostics (remove before deployment):

```csharp
app.MapGet("/lab/block", () => { Task.Delay(200).GetAwaiter().GetResult(); return "ok"; });
app.MapGet("/lab/async", async (CancellationToken ct) => { await Task.Delay(200, ct); return "ok"; });
```

Run `dotnet run --urls http://127.0.0.1:5080`. In separate shells install tools and monitor the correct process ID:

```bash
dotnet tool install --global dotnet-counters
dotnet tool install --global dotnet-stack
dotnet tool install --global dotnet-trace
dotnet-counters ps
dotnet-counters monitor --process-id PID --counters System.Runtime
dotnet-stack report --process-id PID
dotnet-trace collect --process-id PID --duration 00:00:20
```

Use a load generator such as `bombardier -c 100 -d 30s http://127.0.0.1:5080/lab/block` and repeat on `/lab/async`; restart between runs, warm up, then compare thread count, queue length, CPU, throughput and percentiles. Tool metric naming varies by version. Expected: blocking consumes workers during waits; async does not require a worker for the full delay. No fixed speedup promised. Inspect stacks for task blocking and distinguish from CPU saturation. Add a CPU endpoint with controlled fixed work and observe why async alone does not reduce CPU time.

### Lab C — Bounded asynchronous pipeline

This complete console example demonstrates bounded buffering, cancellation, worker fault supervision and completion. It is not a durable payment queue.

```csharp
using System.Threading.Channels;
using var stop = new CancellationTokenSource(TimeSpan.FromSeconds(10));
var ct = stop.Token;
var channel = Channel.CreateBounded<int>(new BoundedChannelOptions(32)
{
    FullMode = BoundedChannelFullMode.Wait,
    SingleWriter = true, SingleReader = false,
    AllowSynchronousContinuations = false
});
int processed = 0, active = 0, peak = 0;
async Task Worker()
{
    try
    {
        await foreach (int item in channel.Reader.ReadAllAsync(ct))
        {
            int n = Interlocked.Increment(ref active);
            int old;
            do { old = Volatile.Read(ref peak); if (n <= old) break; }
            while (Interlocked.CompareExchange(ref peak, n, old) != old);
            try { await Task.Delay(10, ct); Interlocked.Increment(ref processed); }
            finally { Interlocked.Decrement(ref active); }
        }
    }
    catch { stop.Cancel(); throw; }
}
async Task Produce()
{
    Exception? failure = null;
    try { for (int i = 0; i < 1000; i++) await channel.Writer.WriteAsync(i, ct); }
    catch (Exception e) { failure = e; stop.Cancel(); throw; }
    finally { channel.Writer.TryComplete(failure); }
}
var consumers = Enumerable.Range(0, 4).Select(_ => Worker()).ToArray();
await Task.WhenAll(consumers.Append(Produce()));
Console.WriteLine($"Processed={processed}, peak={peak}");
```

Expected processed=1000, peak<=4 on successful completion. Inject a worker failure for item 25; cancellation stops the producer and other workers, and WhenAll observes termination. In a real durable worker, claim with lease, process, commit then acknowledge; canceled work must remain recoverable. Test capacity 1, 32 and 256 and vary consumers. Measure queue residence and throughput rather than only worker execution. For HTTP admission, TryWrite can reject with 429 or 503 depending on contract; never return durable acceptance for this volatile channel.

### Lab D — SQL Server authoritative financial transaction

Run once in a fresh disposable instance. `GO` is a client batch separator. Enable actual execution plans in SSMS when analyzing. No direct application DML is required on money tables. Amounts are integer minor units and accounts are synthetic.

```sql
CREATE DATABASE ConcurrencyDecisionLab;
GO
ALTER DATABASE ConcurrencyDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ConcurrencyDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor >= 0),
 Version rowversion NOT NULL,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL, Amount bigint NOT NULL CHECK(Amount>0),
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,RequestId),
 CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL, Line tinyint NOT NULL CHECK(Line IN(1,2)),
 AccountId int NOT NULL, Amount bigint NOT NULL CHECK(Amount<>0),
 PRIMARY KEY(TenantId,RequestId,Line),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
INSERT dbo.Account(TenantId,AccountId,BalanceMinor) VALUES(1,1,100000),(1,2,50000),(2,1,100000),(2,2,50000);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int, @RequestId uniqueidentifier, @SourceId int, @DestinationId int,
 @Amount bigint, @FailAfterDebit bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Procedure owns transaction',1;
 IF @TenantId IS NULL OR @TenantId<=0 OR @RequestId IS NULL OR @SourceId IS NULL OR @DestinationId IS NULL
 OR @SourceId=@DestinationId OR @Amount IS NULL OR @Amount<=0 OR @Amount>100000000
 THROW 51001,'Invalid command',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lockResult int, @resource nvarchar(255)=CONCAT('transfer:',@TenantId,':',CONVERT(char(36),@RequestId));
  EXEC @lockResult=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=3000;
  IF @lockResult<0 THROW 51002,'Request lock unavailable',1;
  IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
      AND SourceId=@SourceId AND DestinationId=@DestinationId AND Amount=@Amount)
    THROW 51003,'Request payload conflict',1;
   COMMIT; SELECT @RequestId AS RequestId, CAST(1 AS bit) AS Replayed; RETURN;
  END;
  DECLARE @low int=IIF(@SourceId<@DestinationId,@SourceId,@DestinationId),
          @high int=IIF(@SourceId>@DestinationId,@SourceId,@DestinationId), @dummy bigint;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@low;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@high;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@Amount
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @FailAfterDebit=1 THROW 51006,'Injected failure',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@Amount WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  INSERT dbo.Receipt VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@Amount);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@Amount),(@TenantId,@RequestId,2,@DestinationId,@Amount);
  INSERT dbo.Outbox(TenantId,RequestId) VALUES(@TenantId,@RequestId);
  COMMIT;
  SELECT @RequestId AS RequestId, CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Locks are acquired on exact composite account keys in ascending order; this reduces cycles among compliant transfer writers, not all possible deadlocks. The request application lock serializes retries of the same key. The unique constraint remains a durable backstop. No external calls occur inside the transaction. In production validate account-level entitlement, currency, status, limits and business date; enforce an authorization protocol for mutable entitlements. Remove fault flags, grant execute-only permissions and independently reconcile. This is an internal transfer, not complete accounting or external settlement. Do not expose the procedure as a public endpoint without authentication.

### Lab E — ASP.NET Core, EF Core and bounded SQL access

Replace Program.cs in ConcurrencyLab with the following local-only implementation. Set `ConnectionStrings__Bank` to a protected local development connection string. No hardcoded credentials. The lab intentionally fixes tenant 1 and has no production authentication. Use loopback only. The per-process bulkhead has 16 permits and rejects rather than accumulating an unbounded wait queue; four replicas allow up to 64 concurrent operations. Do not register independent gates for every request.

```csharp
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;
using System.Data;
using System.Runtime.CompilerServices;

var builder = WebApplication.CreateBuilder(args);
var cs = builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Missing Bank connection string");
builder.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(cs));
builder.Services.AddSingleton(new DbBulkhead(16));
builder.Services.AddSingleton(new TransferStore(cs));
var app = builder.Build();
if (!app.Environment.IsDevelopment()) throw new InvalidOperationException("Local lab only");
app.MapGet("/accounts/{id:int}", async (int id, IDbContextFactory<BankDb> factory, DbBulkhead gate, CancellationToken ct) =>
{
    if (!await gate.Permits.WaitAsync(0, ct)) return Results.StatusCode(503);
    try
    {
        await using var db = await factory.CreateDbContextAsync(ct);
        var row = await db.Accounts.AsNoTracking().Where(a => a.TenantId == 1 && a.AccountId == id)
            .Select(a => new AccountView(a.AccountId,a.BalanceMinor,a.Version)).SingleOrDefaultAsync(ct);
        return row is null ? Results.NotFound() : Results.Ok(row);
    }
    finally { gate.Permits.Release(); }
});
app.MapPost("/transfers", async (TransferRequest cmd, TransferStore store, DbBulkhead gate, CancellationToken ct) =>
{
    if (cmd.RequestId == Guid.Empty || cmd.Amount <= 0 || cmd.Amount > 100000000 || cmd.SourceId == cmd.DestinationId)
        return Results.BadRequest();
    if (!await gate.Permits.WaitAsync(0, ct)) return Results.StatusCode(503);
    try
    {
        var receipt = await store.PostAsync(cmd, ct);
        return Results.Ok(receipt);
    }
    catch (SqlException e) when (e.Number is 51003 or 51005) { return Results.Conflict(new { code = e.Number == 51003 ? "request.conflict" : "payment.insufficient_funds" }); }
    catch (SqlException e) when (e.Number == 51004) { return Results.NotFound(); }
    catch (SqlException e) when (e.Number == 51001) { return Results.BadRequest(); }
    catch (SqlException) { return Results.Problem(statusCode:503,title:"Outcome not established",detail:"Verify receipt or replay original request identity."); }
    finally { gate.Permits.Release(); }
});
app.MapGet("/receipts/{id:guid}", async (Guid id, TransferStore store, DbBulkhead gate, CancellationToken ct) =>
{
    if (!await gate.Permits.WaitAsync(0,ct)) return Results.StatusCode(503);
    try { return await store.ExistsAsync(id,ct) ? Results.Ok(new { requestId=id, committed=true }) : Results.NotFound(); }
    finally { gate.Permits.Release(); }
});
app.MapGet("/lab/block", () => { Task.Delay(200).GetAwaiter().GetResult(); return "ok"; });
app.MapGet("/lab/async", async (CancellationToken ct) => { await Task.Delay(200,ct); return "ok"; });
app.Run("http://127.0.0.1:5080");
public sealed record TransferRequest(Guid RequestId,int SourceId,int DestinationId,long Amount);
public sealed record TransferReceipt(Guid RequestId,bool Replayed);
public sealed record AccountView(int AccountId,long BalanceMinor,byte[] Version);
public sealed class Account { public int TenantId {get;set;} public int AccountId {get;set;} public long BalanceMinor {get;set;} public byte[] Version {get;set;}=[]; }
public sealed class BankDb(DbContextOptions<BankDb> options):DbContext(options)
{
    public DbSet<Account> Accounts => Set<Account>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        b.Entity<Account>().ToTable("Account","dbo").HasKey(x=>new{x.TenantId,x.AccountId});
        b.Entity<Account>().Property(x=>x.Version).IsRowVersion();
    }
}
public sealed class DbBulkhead(int count):IDisposable
{
    public SemaphoreSlim Permits {get;}=new(count,count);
    public void Dispose()=>Permits.Dispose();
}
public sealed class TransferStore(string cs)
{
    public async Task<TransferReceipt> PostAsync(TransferRequest r,CancellationToken ct)
    {
        await using var conn=new SqlConnection(cs);
        await conn.OpenAsync(ct);
        await using var cmd=new SqlCommand("dbo.PostTransfer",conn){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=r.RequestId;
        cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=r.SourceId;
        cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=r.DestinationId;
        cmd.Parameters.Add("@Amount",SqlDbType.BigInt).Value=r.Amount;
        await using var reader=await cmd.ExecuteReaderAsync(ct);
        if (!await reader.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return new(reader.GetGuid(0),reader.GetBoolean(1));
    }
    public async Task<bool> ExistsAsync(Guid id,CancellationToken ct)
    {
        await using var conn=new SqlConnection(cs); await conn.OpenAsync(ct);
        await using var cmd=new SqlCommand("SELECT COUNT(*) FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@id",conn);
        cmd.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=id;
        return (int)(await cmd.ExecuteScalarAsync(ct))! == 1;
    }
}
```

Start with `ASPNETCORE_ENVIRONMENT=Development dotnet run --no-launch-profile`. Submit the same JSON twice using a fixed UUID and inspect receipts. `404` on receipt lookup is not proof that an in-flight command will not commit; safe replay with original payload is the recovery path. Cancellation and non-SQL exceptions can also yield an unknown outcome; production middleware must implement Guide 12 error contracts and avoid returning raw exceptions. The direct store has no automatic retry by design. For error 1205 use a bounded whole-operation retry with jitter and stable identity; coordinate retry budget with caller and provider. Do not enable generic retries for unrelated permanent failures. Connection strings should use encryption and proper certificate validation outside disposable local infrastructure.

### Lab F — EF Core independent parallelism, rowversion and async streams

Incorrect (same context): `await Task.WhenAll(db.Accounts.ToListAsync(ct), db.Accounts.CountAsync(ct));` may throw or cause undefined behavior. Correct: separate contexts, independent operations and shared admission budget. Avoid returning a tracked entity from a disposed context. The following helper can be added to the lab as a separate class, not called from an already-held gate.

```csharp
public static class ParallelReads
{
 public static async Task<IReadOnlyDictionary<int,long>> ReadAsync(int[] ids, IDbContextFactory<BankDb> factory, DbBulkhead gate, CancellationToken ct)
 {
    var results = new System.Collections.Concurrent.ConcurrentDictionary<int,long>();
    await Parallel.ForEachAsync(ids.Distinct(), new ParallelOptions{MaxDegreeOfParallelism=4,CancellationToken=ct}, async (id, token)=>
    {
        await gate.Permits.WaitAsync(token);
        try
        {
            await using var db=await factory.CreateDbContextAsync(token);
            results[id]=await db.Accounts.Where(a=>a.TenantId==1 && a.AccountId==id).Select(a=>a.BalanceMinor).SingleAsync(token);
        }
        finally { gate.Permits.Release(); }
    });
    return results;
 }
 public static async IAsyncEnumerable<AccountView> StreamAsync(IDbContextFactory<BankDb> factory,
    [EnumeratorCancellation] CancellationToken ct=default)
 {
    await using var db=await factory.CreateDbContextAsync(ct);
    await foreach(var row in db.Accounts.AsNoTracking().Where(a=>a.TenantId==1).OrderBy(a=>a.AccountId)
       .Select(a=>new AccountView(a.AccountId,a.BalanceMinor,a.Version)).AsAsyncEnumerable().WithCancellation(ct))
        yield return row;
 }
}
```

For simple batches prefer one set-based query with IN predicate rather than one command per account. Bound input length and concurrent callers; the helper's per-call degree does not by itself bound all waiting callers. The stream helper needs caller-owned admission for its entire enumeration. Independent reads need not share a consistent snapshot. For an optimistic concurrency experiment create a separate nonfinancial table with rowversion (do not edit money outside PostTransfer); load one row in two contexts, commit one update, then observe DbUpdateConcurrencyException in the other. Reload and reapply intent, never overwrite blindly. ExecuteUpdate bypasses tracking and requires an explicit version predicate and affected-row validation.

### Lab G — Multi-session SQL tests and reconciliation

Start with fresh fixtures for independent experiments (use a separate disposable database per test or restore a known backup). In two SSMS windows run concurrently:

```sql
-- Session A
EXEC dbo.PostTransfer 1,'11111111-1111-1111-1111-111111111111',1,2,80000;
-- Session B (execute in a different window)
EXEC dbo.PostTransfer 1,'22222222-2222-2222-2222-222222222222',1,2,80000;
```

Expected one commits, one 51005; A=20000 B=130000; one receipt, two postings, one outbox. Retry winner identity with same arguments: replay. Retry it with changed amount: 51003. In a fresh database inject `@FailAfterDebit=1` for a valid transfer: balances and all other tables unchanged. Simulate lost HTTP response by discarding a successful result and replaying original key; this is not a real network fault, use a controlled proxy for commit-ack chaos. Test independent tenant 2 using the same key; tenant scope isolates requests. For a real deadlock exercise use unrelated scratch rows so financial integrity is not damaged:

```sql
CREATE TABLE dbo.DeadlockScratch(Id int PRIMARY KEY, N int NOT NULL);
INSERT dbo.DeadlockScratch VALUES(1,0),(2,0);
-- Session A
BEGIN TRAN; UPDATE dbo.DeadlockScratch SET N=N+1 WHERE Id=1;
WAITFOR DELAY '00:00:05'; UPDATE dbo.DeadlockScratch SET N=N+1 WHERE Id=2; COMMIT;
-- Session B, start within five seconds
BEGIN TRAN; UPDATE dbo.DeadlockScratch SET N=N+1 WHERE Id=2;
WAITFOR DELAY '00:00:05'; UPDATE dbo.DeadlockScratch SET N=N+1 WHERE Id=1; COMMIT;
```

Run setup separately. Expected one 1205 victim if overlap creates the cycle; timing is not guaranteed. Inspect system_health Extended Events deadlock graph. Clean up open transactions in both sessions. Repeat both sessions with the same lock order: blocking may occur but this particular cycle should disappear.

```sql
-- Per-account expected opening balance plus signed movements.
SELECT a.TenantId,a.AccountId,a.BalanceMinor,
 CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END + COALESCE(SUM(p.Amount),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor
HAVING a.BalanceMinor <> CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END + COALESCE(SUM(p.Amount),0);
-- Expected zero rows: verify each receipt, not just grand total.
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.Line)<>2 OR COALESCE(SUM(p.Amount),0)<>0
 OR SUM(CASE WHEN p.Line=1 AND p.AccountId=r.SourceId AND p.Amount=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.Line=2 AND p.AccountId=r.DestinationId AND p.Amount=r.Amount THEN 1 ELSE 0 END)<>1;
SELECT r.* FROM dbo.Receipt r LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId WHERE o.RequestId IS NULL;
```

Run against a quiescent or consistent snapshot to avoid false mismatches during concurrent commits. Reconciliation assumptions are fixed opening balances and no other writers.

### Lab H — Redis lease and SQL fencing

Use Redis only as an advisory efficiency gate. The following local lab uses SQL as actual authority for one settlement job. SQL grants monotonically increasing tokens on each eligible lease acquisition. The effect verifies the current fence and expiry atomically; durable job identity prevents double completion. Redis can fail without weakening the SQL protocol. Keep the job state and business effect in the same local transaction; external payment providers need independent idempotency and reconciliation.

```sql
CREATE TABLE dbo.JobLease(
 JobId int PRIMARY KEY, Fence bigint NOT NULL DEFAULT 0,
 ExpiresUtc datetime2 NOT NULL DEFAULT '20000101', Completed bit NOT NULL DEFAULT 0);
INSERT dbo.JobLease(JobId) VALUES(1);
GO
CREATE OR ALTER PROCEDURE dbo.AcquireJob @JobId int AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.JobLease SET Fence=Fence+1, ExpiresUtc=DATEADD(second,5,SYSUTCDATETIME())
 OUTPUT inserted.Fence,inserted.ExpiresUtc
 WHERE JobId=@JobId AND Completed=0 AND ExpiresUtc<=SYSUTCDATETIME();
END;
GO
CREATE OR ALTER PROCEDURE dbo.CompleteJob @JobId int,@Fence bigint AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.JobLease SET Completed=1 WHERE JobId=@JobId AND Fence=@Fence
 AND Completed=0 AND ExpiresUtc>SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Applied;
END;
GO
```

The completion bit is the only modeled effect. For a real effect, lock/validate the lease row and persist effect plus completion in one transaction; lease validity is evaluated at the serialized decision boundary. Do not hold an external call inside this transaction. In session A acquire token, wait beyond expiry, then in B acquire next token. Attempt completion with A token before B: expected Applied=0; B token before expiry: Applied=1. A replay is also rejected. Restore lease authority carefully after disaster recovery: a restored lower counter cannot safely coexist with old workers or an independently restored resource; fence old writers and establish a new epoch.

```csharp
// Optional advisory Redis gate. Reuse one ConnectionMultiplexer per application.
using StackExchange.Redis;
using var mux = await ConnectionMultiplexer.ConnectAsync("localhost:6379");
var redis = mux.GetDatabase();
RedisKey key="lab:job:1";
RedisValue owner=Guid.NewGuid().ToString("N");
if (await redis.StringSetAsync(key,owner,TimeSpan.FromSeconds(5),when:When.NotExists))
{
    try { /* AcquireJob in SQL, perform bounded work, CompleteJob with SQL fence. */ }
    finally
    {
        await redis.ScriptEvaluateAsync(
            "if redis.call('GET',KEYS[1]) == ARGV[1] then return redis.call('DEL',KEYS[1]) else return 0 end",
            new RedisKey[]{key},new RedisValue[]{owner});
    }
}
```

This Redis snippet is intentionally an advisory adapter exercise; connect the SQL procedures with parameterized SqlCommand using the same pattern as Lab E. Cleanup errors should be recorded without masking the original failure; TTL provides eventual release, not correctness. Test Redis restart, delayed holder, failed compare-delete and network partition. Never use DEL without verifying ownership. Redis cluster multi-key scripts require keys in the same hash slot. No claim of global consensus or failover safety is made for this gate.

### Lab I — Cancellation, bulkheads and async ownership

Implement a two-second deadline for a read with linked tokens, then test a cooperative delay and a noncooperative simulated operation. A WaitAsync timeout must not discard the underlying task: keep it owned and observe completion, or use a supervised worker. For first-success fan-out, do not confuse first completed with first successful. Test failures on both branches of WhenAll and confirm both are recorded. Use a TCS gate to force a worker to pause at a critical point instead of relying on random sleeps. For a bounded service dependency, acquire SemaphoreSlim before I/O and release in finally; reject on zero-timeout admission or limit number of queued callers. Separate read/reporting and payment budgets in production, reserving enough DB capacity for critical paths.

### Lab J — Architecture, load and chaos experiments

Create a separate xUnit project targeting net10.0 and reference application/domain assemblies after splitting the local lab. Test domain has no EF/Redis/ASP.NET references, application depends only on ports, infrastructure owns DbContext and SQL, composition root registers singleton gates. Use assembly reference inspection as a coarse guard, plus Roslyn analyzers/code review for forbidden calls. Verify no `.Result`, `.Wait()` or `async void` in production request paths; allow only documented event handlers and isolated diagnostics. Add tests using barriers/TCS for deterministic concurrency, cancellation before/after acquire and exception cleanup. Run database integration against disposable SQL Server, not EF InMemory. Inject failures before debit, after debit, after commit, before outbox dispatch, after broker acknowledgement, before inbox commit. Record known versus unknown outcomes and reconcile. Use controlled Redis stop/restart and SQL blocking in isolated environment with abort thresholds; do not kill production sessions or disable safeguards.

## 06. Enterprise scenarios

### 6.1 Payments and ledger

A customer submits an idempotent transfer. Authentication and resource-level authorization precede execution; the trusted tenant and actor identity are not accepted from arbitrary request fields. A bounded payment admission gate protects the SQL connection pool. The handler invokes a short transaction-owning procedure. The procedure serializes request identity and account access, validates current available funds, posts both sides, persists receipt and outbox, and commits. A lost acknowledgement is resolved with the original request identity. The outbox relay publishes asynchronously; a destination inbox and local transaction protect duplicate processing. Reporting uses a read model and must never authorize a debit based on stale projections.

```mermaid
sequenceDiagram
 participant C as Client
 participant A as API
 participant S as SQL Server
 participant W as Outbox worker
 participant B as Broker
 C->>A: Transfer with stable key
 A->>A: Authorization and admission
 A->>S: Execute atomic command
 S->>S: Debit credit receipt outbox
 S-->>A: Committed receipt
 A-->>C: Outcome
 W->>S: Claim durable event
 W->>B: Publish stable event identity
 B-->>W: Acknowledge
 W->>S: Mark sent if lease valid
```

| Scenario | Concurrency boundary | Consistency / recovery |
|---|---|---|
| Internal transfer | SQL transaction, ordered account locks | Atomic, replay-safe |
| Concurrent available funds requests | Conditional update against current balance | Reject overdraft even with stale reads |
| Customer preference edits | EF Core rowversion | Reload, merge only approved fields |
| Settlement worker | Durable job identity, lease and fence | Unknown provider outcomes reconciled |
| Fraud calculation | Bounded CPU workers | Preserve inputs and model version |
| External fraud API | Separate async bulkhead and deadline | Fail closed or approved manual review |
| Statement generation | Durable queue, paged queries | Authorized report snapshot or explicit freshness |
| Live notifications | Bounded channels per connection | Drop only approved noncritical signals |
| Market data updates | Immutable revisioned snapshots | Monotonic publication, stale labels |
| Bulk reconciliation | Partitioned jobs with checkpoints | Restartable, no duplicate effects |
| Tenant isolation | Tenant-aware quotas and SQL predicates | No cross-tenant leakage |
| Disaster recovery | Exclusive writer fencing | Reconcile restored state against external systems |

### 6.2 Hot accounts and partitioning

Independent customers can be processed concurrently, but transfers touching the same account serialize at the conflicting invariant. Partitioning a queue by account ID can improve locality but a two-account transfer spans keys; do not assume a single partition serializes every related operation. SQL remains authoritative. If one ledger account becomes a global bottleneck, consider domain-approved subaccounts and aggregate settlement with explicit accounting rules, not removing locks or sharding balances without a consistency design.

### 6.3 Long-running settlement

Persist Requested, Reserved, Submitted, Unknown, Confirmed or Rejected states. Use durable workers with lease ownership; do not retain an HTTP request, DbContext or lock during remote waits. A rail timeout is not evidence of rejection. Reconcile by provider reference; release reservation only after confirmed failure or authorized compensation. A fencing token protects only resources that validate it. Stable provider idempotency keys protect duplicate submissions where supported. Escalate unresolved cases with evidence and dual approval.

## 07. Performance, security and operations

### 7.1 Capacity models and worked calculations

All numbers below are hypothetical. Use measured distributions and safety margins before production sizing.

| Model | Formula | Example |
|---|---|---|
| Little's Law | L = arrival rate × mean residence time | 800 req/s × 0.15 s = 120 concurrent requests |
| SQL occupied connections | C = R × operations/request × mean occupancy | 800 × 1.5 × 0.025 = 30 connections |
| CPU demand | cores = R × CPU seconds/request | 800 × 0.004 = 3.2 core-seconds/sec |
| CPU target | cores / utilization | 3.2 / 0.70 = 4.57, round up to 5 under ideal assumptions |
| Worker service capacity | workers / mean service time | 16 / 0.04 = 400 jobs/s |
| Queue growth | max(0, arrival − service) × time | (500 − 400) × 30 = 3,000 jobs |
| Drain after burst | backlog / (service − arrival) | 3,000 / (400 − 250) = 20 s |
| Payload memory | queued items × retained bytes | 10,000 × 2 KiB = 19.53 MiB before overhead |
| Pool ceiling | replicas × pools/replica × max pool size | 4 × 1 × 100 = 400 configured slots |
| Retry multiplier | sum(p^i), i=0..attempts−1 | p=.1, 3 attempts: 1.11 attempts/request |

Little's Law applies to stable systems and compatible measurement boundaries; a growing queue is not steady state. Do not equate concurrent requests with threads or connections. If 800 blocking requests/s each hold a worker for 150 ms, the mean blocking worker demand is about 120; true async reduces wait-related occupancy, not actual CPU work. Database connections remain occupied while executing queries even though the caller awaits asynchronously. Four replicas with 16 local permits can issue up to 64 simultaneous operations, not necessarily 64 used connections if work is mixed. Rolling deployments may temporarily increase replica count. Include separate pools, health probes, worker workloads and failover headroom. A connection pool limit is not an admission policy; waiting callers accumulate before pool timeout.

Amdahl's law: ideal speedup S(N)=1/((1−p)+p/N). With 80% parallelizable CPU work on 8 processors, S=1/(.2+.8/8)=3.33, not 8. Actual speedup is lower with scheduling, synchronization, cache misses and uneven work. For I/O concurrency, throughput is limited by dependency capacity and occupancy rather than processor count alone.

An illustrative queue latency budget: 100 ms end-to-end minus 20 ms network/authentication, 40 ms SQL and 10 ms serialization leaves 30 ms for queueing and retry overhead. Do not subtract independent p99 values as if they were deterministic; validate real end-to-end latency distributions. A full 64-item queue with service rate 400/s has a rough fluid-model backlog delay of 160 ms, which may violate that budget. Use smaller queue or reject sooner.

### 7.2 Benchmark methodology

Use identical outputs, fixtures, dependency versions and resource limits. Record SDK, OS, CPU quotas, logical CPUs, SQL compatibility, Redis topology, pool settings and dataset distribution. Warm up JIT, tiered compilation, EF query compilation and connection pools separately from cold start. Use Release build without debugger. Record process CPU, throughput, p50/p95/p99, allocations, GC pauses, thread count, work queue length, SQL command count, logical reads, lock waits, deadlocks and connection acquisition latency. Include correctness assertions during load and after recovery. Compare fixed-arrival-rate tests with closed-loop tests; the latter can hide queueing through coordinated omission. Test hot-key skew, slow dependency, timeout, cancellation and multi-replica rollout. Use repeated trials, report variance and confidence intervals, not a single best run.

| Experiment | Baseline | Alternative | Metrics / evidence | Measured result |
|---|---|---|---|---|
| HTTP delay | blocking wait | native await | queue, workers, latency, throughput | pending |
| Counter | lock | Interlocked | correctness, ns/op, contention | pending |
| CPU job | sequential | bounded parallel | CPU seconds, throughput, tail | pending |
| I/O fan-out | eager WhenAll | bounded workers | active tasks, memory, dependency saturation | pending |
| Queue | unbounded (isolated) | bounded admission | memory, rejection, age | pending |
| SQL reads | N independent commands | set-based query | reads, round trips, pool occupancy | pending |
| SQL concurrency | varying permits | tuned budget | TPS, locks, p99, invariants | pending |
| Settlement | delayed lease owner | SQL fencing | stale-effect rejection | pending |

Optional microbenchmark project: `dotnet new console -f net10.0 -n ConcurrencyBench`; add BenchmarkDotNet and run Release. The example compares uncontended increments, not actual parallel scalability.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<CounterBench>();
[MemoryDiagnoser]
public class CounterBench
{
 private long _value;
 private readonly System.Threading.Lock _gate=new();
 [Benchmark(Baseline=true)] public long Locked(){lock(_gate){return ++_value;}}
 [Benchmark] public long Atomic()=>Interlocked.Increment(ref _value);
}
```

For contention use N fixed worker threads, barrier start, equal iteration count and a shared counter; verify final sum. Avoid measuring thread creation per increment. Compare one shared counter vs per-worker counters aggregated after completion; semantics differ if a globally accurate intermediate count is required. Do not benchmark unsafe increments as a valid competitor. Add async completed vs incomplete Task and ValueTask tests only when ownership and semantics match. For application load, use a controlled arrival-rate tool and record actual accepted and rejected work. Record SQL actual plans plus `SET STATISTICS IO,TIME ON` in isolated tests; compare engine execution with end-to-end duration.

### 7.3 Diagnostics and interpretation

| Signal | Interpretation | Correlate with |
|---|---|---|
| ThreadPool queue length and thread count rising | possible starvation | stacks, CPU, request queue |
| CPU at quota | possible CPU saturation | runnable threads, CPU profile, throttling |
| Monitor contention count | contested synchronous locks | stacks and critical section duration |
| GC heap and allocation rate | memory pressure | queue size, LOH, GC pause time |
| Active requests and rejection count | admission pressure | dependency latency and capacity |
| Connection acquisition latency | pool pressure or connection establishment | pool counters, connection state, SQL waits |
| LCK_M_* | SQL locking waits | blocking chain and transaction age |
| THREADPOOL (SQL Server) | database worker pressure | blocked sessions, parallelism, query load |
| WRITELOG | log flush waits | log disk latency and transaction rate |
| Deadlock graph | cyclic waits | resources, statements, victim |
| Lease expiry / fence rejection | ownership changes | worker pauses, clock, failover |
| Outbox oldest age | publication backlog | broker health, worker capacity |

SQL Server diagnostic starter queries (appropriate permissions; SQL Server 2022 server-level DMVs may require VIEW SERVER PERFORMANCE STATE):

```sql
SELECT session_id,blocking_session_id,status,wait_type,wait_time,open_transaction_count
FROM sys.dm_exec_requests WHERE session_id<>@@SPID;
SELECT TOP(15) wait_type,waiting_tasks_count,wait_time_ms,signal_wait_time_ms
FROM sys.dm_os_wait_stats ORDER BY wait_time_ms DESC;
SELECT session_id,transaction_id FROM sys.dm_tran_session_transactions;
```

Wait statistics are cumulative; take time-window deltas and filter background waits according to investigation. Do not reset shared server counters merely for a benchmark. Use Query Store for plan regressions, Extended Events for deadlocks, and Activity/trace correlation to connect request and SQL timing. Runtime counters and traces may have overhead and sensitive payloads; scope and protect captures. Trace IDs are not idempotency keys. Avoid unbounded tenant/account IDs as metric labels. Measure time using Stopwatch for elapsed intervals; UTC timestamps for event correlation. Use monotonic durations for local deadlines; distributed lease clocks need explicit authority.

### 7.4 Security and privacy

Authenticate and authorize before admission to protected workloads; rate-limit unauthenticated traffic earlier where appropriate. Use per-tenant budgets, bounded request payloads, validated IDs, tenant-scoped keys and independent SQL authorization. Cancellation is not a security boundary. Do not use request-scoped identities after request completion; persist trusted minimal actor context for jobs and recheck revocable permissions as required. Never serialize raw HttpContext or access tokens into jobs. Configure Redis TLS and ACLs, SQL least privilege and protected secrets; no raw account data or credentials in logs. Protect diagnostic dumps (memory may contain secrets). Keep fault-injection endpoints out of release builds. Reject unsafe lease ownership changes and audit manual recovery actions.

### 7.5 Operational runbooks

| Incident | Investigate | Mitigation | Recovery proof |
|---|---|---|---|
| Worker starvation | queue, CPU, blocking stacks | reduce admission, remove sync waits, rollback change | stable queue and latency |
| CPU saturation | profile, quota, hot operations | cap CPU parallelism, optimize, scale | throughput at target utilization |
| SQL pool exhaustion | connection lifetime, pool fragmentation, blocking | reduce fan-out, shorten transactions | acquisition p99 and active connections normalize |
| SQL deadlocks | deadlock XML, lock order, query plans | fix order/indexing; bounded safe retries | lower conflict rate, reconciled postings |
| Queue overload | arrivals, service rate, oldest age | reject or durably defer, isolate traffic | backlog drained without loss |
| Redis unavailable | connection errors, failover, stale lease | bypass advisory gate only if SQL authority still protects | fence tests and no duplicate effect |
| Unknown payment commit | receipt, original request, database availability | verify or replay same key; no new payment | authoritative receipt and posting checks |
| Worker shutdown or crash | in-flight leases, durable queue, outbox | stop intake, drain within grace, reclaim expired work | no orphan obligations, stable checkpoints |
| Poison event | event schema, delivery count, consumer state | quarantine, authorized repair/replay | inbox and projection reconciled |
| Hot tenant | skew, per-tenant queue and lock waits | quotas, measured partition strategy | other tenants meet SLO, no bypass of invariants |

Do not automatically kill blockers, increase max pool size, change isolation, or disable financial constraints as an incident shortcut. Define incident commander, abort threshold, audit trail and rollback. After restoring service reconcile receipts, per-account postings, outbox and external settlement obligations before declaring financial recovery complete.

## 08. Best practices and anti-patterns

| # | Anti-pattern | Correction |
|---|---|---|
| 01 | Task equals thread | Model completion and scheduling separately |
| 02 | Async means parallel | Determine actual independence and execution |
| 03 | Task.Run around sync database I/O | Native asynchronous provider APIs |
| 04 | .Result in request path | Await end-to-end |
| 05 | async void handlers outside events | Return Task and observe it |
| 06 | Fire-and-forget request work | Durable or supervised worker ownership |
| 07 | Task.WhenAll over unbounded input | Bound concurrency and queued input |
| 08 | WhenAny winner assumed successful | Await winner and observe losers |
| 09 | ValueTask consumed repeatedly | Consume once or convert once |
| 10 | TCS never completed on failure | Complete all terminal paths |
| 11 | Inline TCS continuations under lock | RunContinuationsAsynchronously |
| 12 | Cancellation assumed rollback | Verify durable effects |
| 13 | WaitAsync assumed to cancel operation | Retain underlying task ownership |
| 14 | ConfigureAwait(false) assumed new thread | Understand context capture |
| 15 | AsyncLocal mutable shared object | Immutable context or explicit parameters |
| 16 | volatile counter++ | Interlocked or lock |
| 17 | Two atomic fields assumed one invariant | Protect compound state |
| 18 | Lock on public object | Private synchronization object |
| 19 | Await while holding Monitor | Async-compatible permit, short synchronous lock |
| 20 | Monitor.Wait without predicate loop | Recheck condition after wake |
| 21 | Semaphore release without acquisition | finally after successful acquisition |
| 22 | Semaphore per request for global limit | Shared per-process gate |
| 23 | Infinite semaphore wait queue | Bounded admission/deadline |
| 24 | ConcurrentDictionary factory side effects | Pure factory or separate idempotent effect |
| 25 | Unbounded channel for payments | Durable queue plus bounded workers |
| 26 | Drop channel items silently | Explicitly approved loss policy |
| 27 | Channel write acknowledged as durable | Persist receipt before durable acceptance |
| 28 | Parallel operations on one DbContext | Separate independent contexts |
| 29 | Parallel calls share SqlConnection | Independent connections and pool budget |
| 30 | Slow network inside SQL transaction | Short local transaction, durable workflow |
| 31 | App lock protects all replicas | Database enforcement or durable coordination |
| 32 | Redis lock treated as financial authority | SQL invariants and receipts |
| 33 | Redis DEL without ownership check | Atomic compare-and-delete |
| 34 | Lease without resource fencing | Authoritative monotonic fence |
| 35 | Blind deadlock statement retry | Retry whole replay-safe unit |
| 36 | New request ID after timeout | Reuse original identity and payload |
| 37 | ThreadPool minimum as universal fix | Diagnose blocking and resource pressure |
| 38 | Benchmark mean only | Tail latency, throughput, resource and correctness |
| 39 | Shared global tenant gate without quotas | Fairness/isolation policy and bounded limits |
| 40 | Cache or CQRS balance authorizes withdrawal | Current authoritative conditional debit |

## 09. Testing and validation

Use deterministic synchronization primitives instead of hoping random scheduling reproduces a race. Tests should have explicit timeouts, cleanup and independent fixtures. A failed test must not leave blocked workers or open transactions. Stress tests reveal probabilistic failures but do not establish absence of races; combine with reasoning, code review and invariant tests.

### 9.1 Automated test examples

In xUnit, this example verifies the permit invariant even when work throws. The local function captures one shared gate. Do not dispose the gate until all tasks are complete.

```csharp
[Fact]
public async Task Permit_is_returned_after_fault()
{
    using var gate = new SemaphoreSlim(1,1);
    async Task Work()
    {
        await gate.WaitAsync();
        try { throw new InvalidOperationException("injected"); }
        finally { gate.Release(); }
    }
    await Assert.ThrowsAsync<InvalidOperationException>(Work);
    Assert.True(await gate.WaitAsync(TimeSpan.FromSeconds(1)));
    gate.Release();
}
```

```csharp
[Fact]
public async Task Cancellation_of_wait_does_not_cancel_source()
{
    var source=new TaskCompletionSource<int>(TaskCreationOptions.RunContinuationsAsynchronously);
    using var canceled=new CancellationTokenSource();
    canceled.Cancel();
    await Assert.ThrowsAnyAsync<OperationCanceledException>(()=>source.Task.WaitAsync(canceled.Token));
    Assert.False(source.Task.IsCompleted);
    source.SetResult(9);
    Assert.Equal(9,await source.Task);
}
```

For real SQL integration use two independently opened connections and one stable fixture per scenario. Use a start barrier or TCS to release both callers, a bounded cancellation token, collect typed outcomes, assert exactly one successful debit and one insufficient-funds rejection, then run reconciliation SQL. Never assert which caller wins unless controlled by a synchronization hook. Run many random transfers with generated valid and invalid amounts; after quiescence verify nonnegative balances, per-account ledger movement, request identity uniqueness, balanced posting pairs and outbox completeness. Reproduce failures with recorded seed and input sequence; do not assume concurrent order is deterministic. Include independent tenant keys and concurrent same-key payload mismatch.

Architecture test example after production project split (replace assembly names with actual project references):

```csharp
[Fact]
public void Domain_does_not_reference_infrastructure()
{
    var refs=typeof(Bank.Domain.Transfer).Assembly.GetReferencedAssemblies();
    Assert.DoesNotContain(refs,r=>r.Name!.StartsWith("Microsoft.EntityFrameworkCore") ||
       r.Name.StartsWith("StackExchange.Redis") || r.Name.StartsWith("Bank.Infrastructure"));
}
```

This is a template, not compiled against the single-project lab. Add rules for application ownership of ports, no HttpContext in domain, no service locator in handlers, one context per parallel operation and no transaction-owning procedure wrapped by a caller transaction. Assembly tests cannot prove thread safety; supplement analyzers and review.

### 9.2 Test matrix

| ID | Scenario | Required evidence |
|---|---|---|
| T01 | deterministic read/write race | lost update reproduced |
| T02 | Interlocked counter | exact final count |
| T03 | locked compound state | conservation preserved |
| T04 | immutable publication | no partially initialized snapshot |
| T05 | concurrent dictionary factories | no duplicate external effects |
| T06 | Monitor predicate loop | waiter progresses on condition |
| T07 | cancellation before permit | no extra Release |
| T08 | exception after acquire | permit restored |
| T09 | concurrent permit workload | peak <= configured bound |
| T10 | channel full | bounded buffer, declared admission |
| T11 | channel writer completes | consumers terminate |
| T12 | worker fault | producer canceled and faults observed |
| T13 | channel shutdown | no hidden pending tasks |
| T14 | TCS callback race | exactly one terminal completion |
| T15 | WhenAll multiple faults | aggregate inspected |
| T16 | WhenAny faulted winner | fault observed, losers owned |
| T17 | WaitAsync timeout | source remains owned |
| T18 | cancellation propagation | linked token reaches provider |
| T19 | async stream cancellation | enumerator/context disposed |
| T20 | sync-over-async load | stack and queue evidence |
| T21 | CPU saturation load | CPU versus starvation differentiated |
| T22 | EF context parallel misuse | forbidden pattern detected or failure documented |
| T23 | separate EF contexts | independent reads succeed |
| T24 | EF rowversion conflict | stale update rejected |
| T25 | set-based versus fan-out | same results, measured commands |
| T26 | competing debits | one succeeds, no overdraft |
| T27 | duplicate request | original receipt, one effect |
| T28 | changed payload replay | conflict, no mutation |
| T29 | same key different tenant | isolated state |
| T30 | injected post-debit failure | full rollback |
| T31 | lost HTTP acknowledgement | original-key replay |
| T32 | real commit-ack fault | verify unknown result, reconcile |
| T33 | scratch deadlock | victim and graph |
| T34 | consistent lock order | no targeted cycle |
| T35 | Redis lease successor | old owner cannot delete new lease |
| T36 | stale SQL fence | rejected effect |
| T37 | duplicate completion | applied once |
| T38 | Redis restart | no financial invariant bypass |
| T39 | slow SQL | admission bounded, timeout observed |
| T40 | app process kill | durable obligations recoverable |
| T41 | rolling replica increase | aggregate concurrency budget maintained |
| T42 | hot tenant saturation | isolation and fairness verified |
| T43 | authorization bypass attempt | tenant and account access denied |
| T44 | reconciliation | zero unexplained differences |
| T45 | restore / failover | old writers fenced, external effects reconciled |

Chaos plan: isolate synthetic data and nonproduction endpoints, establish baseline, inject one fault at a time, set stop conditions for latency/error rate/queue age, restore dependencies, verify financial state and document findings. Faults include network delay, dropped responses, process termination, expired lease, Redis unavailable, SQL deadlock and CPU restriction. A successful chaos test includes recovery evidence, not just surviving an outage. Broker and cross-region failover tests require infrastructure not included in this lab.

## 10. Production readiness checklist

- [ ] Concurrency, parallelism and asynchronous ownership documented per use case.
- [ ] Native async APIs used for I/O; synchronous dependencies isolated and justified.
- [ ] CPU-heavy work has an explicit capacity budget.
- [ ] No sync-over-async in normal request or worker paths.
- [ ] Every created task is observed or transferred to a supervised owner.
- [ ] TCS adapters complete on all terminal paths.
- [ ] ValueTask consumption contracts reviewed.
- [ ] Cancellation and deadlines propagated and distinguished from rollback.
- [ ] Abandoned waits do not abandon owned work or dispose resources prematurely.
- [ ] Shared mutable state has explicit synchronization and safe publication.
- [ ] No locks held across await; lock ordering reviewed.
- [ ] Semaphore permits restored only after acquisition.
- [ ] Admission and queue sizes bounded, including waiting producers.
- [ ] Queue overload and approved loss policies documented.
- [ ] Background work requiring durability persisted before acknowledgement.
- [ ] Shutdown drains or returns durable work for recovery.
- [ ] Per-dependency and per-tenant bulkheads configured.
- [ ] Aggregate replica concurrency and rollout headroom calculated.
- [ ] DbContext and connections not shared across parallel operations.
- [ ] SQL connection occupancy and pool fragmentation measured.
- [ ] Financial transactions short, atomic and explicitly owned.
- [ ] Conditional debit and constraints enforce authoritative invariants.
- [ ] Stable request identity and payload conflict detection implemented.
- [ ] Deadlock retries bounded and whole-operation replay-safe.
- [ ] Unknown outcomes verified or reconciled using original identity.
- [ ] Outbox/inbox contracts and recovery tested.
- [ ] Redis leases advisory unless resource-side fencing proven.
- [ ] Fencing authority and disaster recovery epoch documented.
- [ ] Tenant/actor identity trusted and account permissions enforced.
- [ ] Secrets, telemetry and dumps protected; diagnostic endpoints removed.
- [ ] ThreadPool, CPU, queue, pool and SQL wait telemetry available.
- [ ] Latency, throughput, resource and correctness benchmarks recorded.
- [ ] Deterministic races, multi-session tests and failure injection passed.
- [ ] Operational runbooks, alert thresholds and rollback plan reviewed.
- [ ] Per-account reconciliation and external settlement obligations verified.
- [ ] ADR approved by architecture, security, operations and financial domain owners.

## 11. Architecture Decision Record (ADR)

### ADR-BE-014 — Selective asynchronous execution and authoritative concurrency

**Status:** Proposed. **Context:** A .NET banking platform needs high throughput for independent reads and durable workflows, while preserving money movement under contention, cancellation and failure. Unbounded fan-out, sync blocking, local-only locks and unfenced leases risk resource exhaustion and duplicate financial effects.

**Decision:** Use async end-to-end for I/O; bounded CPU execution for measured CPU work; explicit task ownership; local synchronization for process-local state only; bounded channels for volatile, explicitly recoverable/noncritical processing; durable queues for business obligations; one DbContext/connection per independent concurrent operation; SQL Server transactions, ordered locking, conditional mutations and durable receipts for financial commands; outbox/inbox for cross-service effects; optional Redis advisory leases with SQL resource fencing for modeled job effects. Use immutable messages and explicit cancellation budgets. Reserve critical payment capacity and cap reporting workloads separately. Reject overload rather than growing unbounded queues. Never authorize funds from caches or eventually consistent projections.

**Alternatives:** synchronous request processing (simple but blocks workers); unbounded async fan-out (simple code but poor admission); global process lock (cannot coordinate replicas); Redis-only locking (stale owner and failover risks); fully distributed event pipeline for every operation (unnecessary operational complexity); database-native set operations (preferred over unnecessary fan-out when equivalent).

**Consequences:** More explicit ownership and admission logic, some overload rejection, durable recovery infrastructure and operational telemetry. Throughput is constrained by real bottlenecks; local contention and SQL hotspots remain measurable concerns. Correctness is prioritized over speculative speed gains. Redis is not authoritative money storage.

**Acceptance criteria:** pass test matrix against production-like infrastructure; prove bounded queues and worker limits; prove stale-token rejection and idempotent replay; demonstrate per-account reconciliation after faults; measure p99/throughput under expected peak and dependency failure; agree on SLOs, queue limits, pool budget and recovery objectives. Example provisional targets for discussion only: p99 payment acceptance <250 ms in normal conditions, no unexplained financial imbalance, no uncontrolled queue growth, bounded retry budget. Targets require workload-specific approval and measurement.

**Review triggers:** new runtime/provider major release, workload shift, replica expansion, repeated starvation/deadlock incidents, new settlement rail, Redis topology change, changes to authorization or database failover strategy. **Rollback:** reduce admission, disable optional parallel read paths and Redis advisory optimization, retain SQL invariants, drain durable work and reconcile. Never roll back by disabling deduplication or constraints.

### Reusable ADR template

- ID / title / status / owners / decision date
- Business invariant and authoritative source
- Workload profile and dependency budget
- Alternatives and trade-off matrix
- Selected concurrency mechanism and ownership
- Queue, cancellation, overload and retry semantics
- Failure outcomes, fencing and reconciliation
- Measured performance and correctness evidence
- Security and privacy review
- Rollout, rollback, monitoring and review triggers

## 12. Official references and handbook connections

Microsoft documentation (version-specific APIs should be checked against installed .NET 10 / EF Core 10 packages; the following links include researched and additional reading):

1. [Asynchronous programming with async and await](https://learn.microsoft.com/en-us/dotnet/csharp/asynchronous-programming/)
2. [Task-based asynchronous pattern](https://learn.microsoft.com/en-us/dotnet/standard/asynchronous-programming-patterns/task-based-asynchronous-pattern-tap)
3. [Managed ThreadPool](https://learn.microsoft.com/en-us/dotnet/standard/threading/the-managed-thread-pool)
4. [Diagnose ThreadPool starvation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation)
5. [Common async/await bugs](https://learn.microsoft.com/en-us/dotnet/standard/asynchronous-programming-patterns/common-async-bugs)
6. [Complete your tasks](https://learn.microsoft.com/en-us/dotnet/standard/asynchronous-programming-patterns/complete-your-tasks)
7. [TaskCompletionSource](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.taskcompletionsource)
8. [ValueTask](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.valuetask)
9. [Task.WhenAll](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.task.whenall)
10. [Task.WhenAny](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.task.whenany)
11. [Parallel.ForEachAsync](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.parallel.foreachasync)
12. [Task.ConfigureAwait](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.task.configureawait)
13. [ExecutionContext](https://learn.microsoft.com/en-us/dotnet/api/system.threading.executioncontext)
14. [Cancellation in managed threads](https://learn.microsoft.com/en-us/dotnet/standard/threading/cancellation-in-managed-threads)
15. [Cancel non-cancelable async operations](https://learn.microsoft.com/en-us/dotnet/standard/asynchronous-programming-patterns/cancel-non-cancelable-async-operations)
16. [Task.WaitAsync](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.task.waitasync)
17. [C# lock statement](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/lock)
18. [System.Threading.Lock](https://learn.microsoft.com/en-us/dotnet/api/system.threading.lock)
19. [Synchronization primitives](https://learn.microsoft.com/en-us/dotnet/standard/threading/overview-of-synchronization-primitives)
20. [Interlocked](https://learn.microsoft.com/en-us/dotnet/api/system.threading.interlocked)
21. [Volatile](https://learn.microsoft.com/en-us/dotnet/api/system.threading.volatile)
22. [Thread-safe collections](https://learn.microsoft.com/en-us/dotnet/standard/collections/thread-safe/)
23. [Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels)
24. [Generate and consume async streams](https://learn.microsoft.com/en-us/dotnet/csharp/asynchronous-programming/generate-consume-asynchronous-stream)
25. [ASP.NET Core performance best practices](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/best-practices?view=aspnetcore-10.0)
26. [DbContext lifetime and configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
27. [EF Core concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
28. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
29. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
30. [SqlClient connection pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling)
31. [Connecting to SQL Server with SqlClient](https://learn.microsoft.com/en-us/sql/connect/ado-net/connecting-to-data-source)
32. [SQL Server transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
33. [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide)
34. [sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
35. [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters)
36. [dotnet-trace](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-trace)
37. [Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead)
38. [Queue-based load leveling](https://learn.microsoft.com/en-us/azure/architecture/patterns/queue-based-load-leveling)

Additional primary documentation: [Redis distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/), [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/), [StackExchange.Redis](https://stackexchange.github.io/StackExchange.Redis/), [BenchmarkDotNet](https://benchmarkdotnet.org/). Redis documentation describes ownership-token and lease patterns; the resource-side SQL fence is a deliberate stronger application protocol in this guide.

Handbook connections (relative links assume files are placed together): [Guide 05 — DI](backend-dependency-injection-ioc-decision-guide.md), [Guide 07 — Data access](backend-application-data-access-patterns-decision-guide.md), [Guide 08 — Transactions](backend-application-transaction-management-decision-guide.md), [Guide 09 — CQRS](backend-cqrs-command-processing-decision-guide.md), [Guide 10 — Events](backend-domain-events-event-sourcing-decision-guide.md), [Guide 11 — Validation](backend-application-validation-decision-guide.md), [Guide 12 — Errors](backend-exception-handling-error-contracts-decision-guide.md), [Guide 13 — Caching](backend-application-caching-strategy-decision-guide.md). See also SQL Server handbook guides on transaction isolation, optimization, observability and HA/DR.

**Validation status:** Document structure and code-fence counts are checked. C# compilation, SQL execution, Redis integration, Mermaid rendering, live load/chaos tests and benchmark measurements are not performed. The core API intentionally runs only on loopback in Development with fixed tenant identity and no authentication. Production identity, account entitlements, full accounting, settlement rail, durable broker, inbox/relay deployment, multi-replica admission control and DR fencing epochs are required extensions. The Redis adapter and EF rowversion experiment are exercises rather than complete deployed subsystems. All capacity figures are models, not observed performance.
