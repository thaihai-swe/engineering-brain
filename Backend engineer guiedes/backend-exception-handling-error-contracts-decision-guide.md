# Backend Engineering Handbook — Guide 12: Exception Handling & Error Contracts

**Status:** Proposed engineering standard | **Baseline:** C# 14 / .NET 10 / ASP.NET Core 10 / EF Core 10 / SQL Server 2022 (compatibility 160) | **Scope:** enterprise banking and general backend systems.

Companion guides: [Architecture](backend-architecture-design-patterns-decision-guide.md), [DDD](backend-domain-driven-design-decision-guide.md), [API design](backend-api-design-architecture-decision-guide.md), [Data access](backend-application-data-access-patterns-decision-guide.md), [Transactions](backend-application-transaction-management-decision-guide.md), [CQRS](backend-cqrs-command-processing-decision-guide.md), [Events](backend-domain-events-event-sourcing-decision-guide.md), [Validation](backend-application-validation-decision-guide.md).

> Educational laboratory, not a certified banking implementation. Examples are authored, not compiled or executed. All measurements below are models or experiment instructions. Never run failure injection against production without an approved exercise.

## 01 — Core principles and mental models

### 1.1 Failure is part of a contract

A failure has at least four independent dimensions: business meaning, technical cause, certainty of durable effects, and recovery policy. An HTTP timeout says nothing definitive about whether a debit committed. A SQL uniqueness violation may mean a duplicate request, an unrelated constraint violation, or a bug. A retryable transport failure does not make the business operation safe to repeat.

Define the business outcome first: rejected (known no effect), committed (durable receipt), pending (durable workflow accepted), unknown (effect not yet established). Treat unavailable dependencies as technical conditions, not business rejection. Preserve the original operation identity across attempts. An operator must be able to answer: what did the customer request, what committed, what was published, what did the external system do, and what remains unresolved?

### 1.2 Exceptions vs Result types

Exceptions unwind the call stack until a compatible handler is found; `finally` blocks run during ordinary unwinding. They are useful for unexpected faults and violated programming contracts, where normal continuation is unsafe. Results make expected alternate outcomes explicit in a method signature. Neither is a replacement for transaction rollback. Avoid using exceptions as the ordinary branch in a high-frequency rejection path; avoid converting every exception to a Result and losing diagnosis.

| Situation | Representation | Rationale |
|---|---|---|
| Insufficient funds | Result | Expected business decision |
| Invalid amount | Validation Result | Caller can correct input |
| Stale user edit | Conflict Result after translation | Caller can reload |
| Missing required dependency | Exception | Invalid application setup |
| Unexpected null in invariant | Exception | Programming defect |
| SQL connectivity failure | Exception at adapter; classified boundary outcome | Preserve cause and retry policy |
| Cancellation | OperationCanceledException | Cooperative termination, not ordinary failure |
| Unknown payment commit | Explicit Unknown outcome or typed exception translated at boundary | Prevent duplicate effects |

### 1.3 Taxonomy and stable codes

Codes belong to the application contract, not the CLR exception class, SQL error number or localized message. Never make clients parse English text. Keep a registry with owner, first version, HTTP/gRPC mapping, retry policy, exposure classification and deprecation policy. A new code should be handled by old clients through a documented fallback category.

| Code | Category | HTTP | gRPC | Recovery |
|---|---|---:|---|---|
| request.invalid | Validation | 400 | InvalidArgument | Correct input |
| payment.amount_invalid | Semantic | 422 | InvalidArgument | Correct input |
| auth.required | Identity | 401 | Unauthenticated | Authenticate |
| auth.denied | Access | 403 | PermissionDenied | Obtain permission |
| account.not_found | Concealed/missing | 404 | NotFound | Check identity |
| payment.insufficient_funds | Business | 409 | FailedPrecondition | New business decision |
| payment.limit_exceeded | Business | 409 | FailedPrecondition | Reevaluate limit |
| request.key_conflict | Idempotency | 409 | AlreadyExists | Do not reuse key for new payload |
| account.version_conflict | Concurrency | 409 or 412 with If-Match | Aborted | Reload / reevaluate |
| request.throttled | Admission | 429 | ResourceExhausted | Respect retry delay |
| dependency.unavailable | Technical | 503 | Unavailable | Bounded safe retry |
| dependency.timeout | Technical | 504 when acting as gateway | DeadlineExceeded | Check operation semantics |
| payment.outcome_unknown | Uncertain | 503 (lab policy) | Unknown | Verify same request identity |
| internal.unexpected | Defect | 500 | Internal | Incident investigation |

HTTP 202 requires genuine durable acceptance of ongoing work, not merely a lost acknowledgement. HTTP 504 is specifically a gateway timeout. Client disconnect may produce no response; 499 is a nonstandard proxy convention, not a public contract. Do not claim a failed payment if commit is uncertain.

### 1.4 Financial correctness

For a simplified same-currency transfer of 125 SGD: debit A by 125, credit B by 125, persist two signed postings summing to zero, durable receipt and outbox in one transaction. In production, accounting direction is determined by account type and debit/credit conventions, not just signed customer balances. Verify each account and journal, not only the global total. Reversals are new authorized postings referencing the original operation; never delete a committed journal to hide a failure.

## 02 — Architecture and internal mechanisms

### 2.1 Boundaries and propagation

```mermaid
flowchart TD
    A[HTTP or gRPC adapter] --> B[Application use case]
    B --> C[Domain decision: Result]
    B --> D[Infrastructure port]
    D --> E[SQL or remote service]
    E -->|Provider exception| D
    D -->|Classified failure with cause| B
    B -->|Result or exception| F[Transport error mapper]
    F --> G[Safe public contract]
    F --> H[Restricted diagnostics]
```

Domain has no dependency on HTTP status codes, EF Core or SqlClient. Application owns use cases and error semantics. Infrastructure translates only recognizable provider-specific conditions, with operation context. Transport maps known failures to external protocol contracts. Unexpected exceptions are observed at a process boundary. Do not log the same stack at every layer; distinguish attempt events from one terminal outcome. A handler must not use singleton fields for per-request state.

### 2.2 Exception hierarchy and stack trace preservation

Use `ArgumentException` for bad programmer arguments, `InvalidOperationException` for illegal API state, `OperationCanceledException` for cooperative cancellation. Avoid throwing `System.Exception` or manually throwing runtime exceptions such as `NullReferenceException`. Custom types are useful when a caller can act differently; a separate type per error code is rarely necessary. Avoid obsolete binary serialization patterns in new exceptions.

```csharp
public sealed class LedgerInvariantException : Exception
{
    public LedgerInvariantException(string message) : base(message) { }
    public LedgerInvariantException(string message, Exception inner)
        : base(message, inner) { }
}
```

```csharp
try { await store.SaveAsync(ct); }
catch (IOException) { throw; } // original throw location preserved
// Anti-pattern: catch (IOException ex) { throw ex; }
```

Wrap only to add meaningful abstraction context: `throw new PostingStoreException("Posting store failed", ex);` retains the original as InnerException. When rethrowing later outside the catch, use `ExceptionDispatchInfo.Capture(ex).Throw()`. Never replace the cause with `new Exception(ex.Message)`. Stack trace and messages can contain sensitive paths and data; keep them out of responses.

Exception filters (`catch (SqlException ex) when (ex.Number == 1205)`) evaluate before stack unwinding. Use side-effect-free predicates; exceptions thrown by a filter are treated as a failed filter. MVC exception filters handle a narrower MVC action pipeline than global exception middleware; neither handles independent background jobs or every exception after response streaming begins.

### 2.3 Async, cancellation and timeout

An async Task method normally captures exceptions into its returned Task. Await it; avoid `async void` outside required event handlers and avoid `.Result`/`.Wait()` in server code. Use `await using` for async-disposable resources. Cancellation is cooperative: requesting it does not prove the remote system stopped. Distinguish the caller token, an internal deadline and provider command timeout. An aborted wait (`WaitAsync`) does not necessarily stop underlying work.

```csharp
using var deadline = CancellationTokenSource.CreateLinkedTokenSource(requestCt);
deadline.CancelAfter(TimeSpan.FromSeconds(2));
try { await dependency.ReadAsync(deadline.Token); }
catch (OperationCanceledException) when (requestCt.IsCancellationRequested)
{ throw; }
catch (OperationCanceledException) when (deadline.IsCancellationRequested)
{ throw new TimeoutException("Read deadline exceeded"); }
```

The example is for a read. For mutations, a deadline or cancellation after submission can mean unknown outcome. Do not use the already-canceled HTTP token for a separate durable recovery job; persist reconciliation intent or let the caller retry with the original key. Do not detach unsupervised tasks from the request scope.

```csharp
Task all = Task.WhenAll(ReadAAsync(ct), ReadBAsync(ct));
try { await all; }
catch
{
    // await surfaces one exception; the task retains all faults.
    foreach (var ex in (IEnumerable<Exception>?)all.Exception?.Flatten().InnerExceptions
             ?? Array.Empty<Exception>())
        RecordSafeFailureCategory(ex);
    throw;
}
```

WhenAll completes after all supplied tasks finish; faults take precedence over cancellation. It does not cancel siblings automatically and does not make parallel writes atomic. Never parallelize operations on one EF DbContext. For independent tasks use separate scopes/contexts and bound fan-out; use a durable workflow for multiple external effects.

### 2.4 ASP.NET Core error handling in .NET 10

Register `AddProblemDetails`, `AddExceptionHandler<T>`, and `UseExceptionHandler` early in the pipeline. Handler registrations are singleton; access request-scoped collaborators through the request boundary only when necessary. Multiple handlers run in registration order until one returns true. Status code pages cover empty error responses, not exceptions. MVC automatic validation produces its own validation responses; unify code extensions deliberately. If headers/body have already started, do not attempt a second JSON document: terminate the stream or use a documented stream-level error frame.

.NET 10 changes handled-exception diagnostics: middleware suppresses its own diagnostics by default when an `IExceptionHandler` returns true. Decide whether the handler emits a single safe diagnostic or middleware diagnostics are enabled with `SuppressDiagnosticsCallback`; avoid accidental loss or duplication. In the lab, the handler emits a safe category metric/log and retains default suppression. Production restricted diagnostic sinks may capture sanitized stack information under explicit policy.

### 2.5 RFC 9457 Problem Details

Use `application/problem+json`. `type` is a stable URI identifying the problem kind, `title` is a short human-readable summary, `status` mirrors the HTTP status, `detail` is safe instance-specific information, `instance` identifies this occurrence (not necessarily a publicly accessible URL). Extensions can contain stable `code`, validation errors, trace identifier and an authorized operation reference. Clients should use the actual HTTP status and stable type/code, not the localized title. Use `about:blank` for generic status semantics if no specific problem type exists. RFC 9457 supersedes RFC 7807.

```json
{
  "type": "https://bank.example/problems/payment-outcome-unknown",
  "title": "Payment outcome not yet established",
  "status": 503,
  "code": "payment.outcome_unknown",
  "traceId": "d31bf7a21d9a4b4f9034a3d080cde177",
  "detail": "Check the payment receipt or retry with the original request key."
}
```

Use real organization-owned problem type URIs in production. Localize human messages using `IStringLocalizer`, a stable culture fallback and supported cultures; never localize codes. Return `Content-Language` where applicable. Redact SQL, exception messages, stack traces, tokens, PAN, account identifiers and personal data. Never expose a receipt belonging to another tenant. Avoid logging raw request bodies or relying on regex alone for redaction.

### 2.6 EF Core and SQL Server exception translation

`DbUpdateConcurrencyException` derives from `DbUpdateException`; catch it first. It indicates an unexpected affected-row count (often rowversion mismatch), not necessarily a deadlock. Reload and merge or reject based on domain rules; never overwrite financial state using client wins. `DbUpdateException` can wrap a SqlException. Inspect typed exceptions and error collections, not localized messages. Translation must be scoped to known operations/constraints.

| SQL Server condition | Typical number | Meaning | Recovery |
|---|---:|---|---|
| Deadlock victim | 1205 | Victim transaction rolled back | Retry whole idempotent operation |
| Lock timeout | 1222 | Statement wait expired | Roll back owned transaction; inspect state |
| Client command timeout | -2 | Provider timeout | Mutation may be unknown |
| Unique index/constraint | 2601 / 2627 | Duplicate key | Verify specific receipt or constraint |
| Constraint violation | 547 | FK or CHECK conflict | Context-specific; do not blindly map |
| Snapshot update conflict | 3960 | Snapshot write conflict | Roll back, reload, reevaluate |
| Azure SQL throttling | 40501 | Service busy | Bounded provider-aware retry |
| Login failure | 18456 | Authentication/configuration | Escalate; not routine retry |

Error codes are examples, not exhaustive. A connection failure after sending a command can be uncertain even if its error code is not classified as transient. `XACT_STATE()` returns 1 (committable), 0 (no transaction), -1 (uncommittable). Only the owner commits/rolls back; an uncommittable transaction cannot roll back to a savepoint. EF execution strategies must wrap the entire explicit transaction when enabled; fresh contexts avoid stale tracked state. Verify successful durable state with `ExecuteInTransactionAsync` verification or an equivalent receipt protocol. Do not layer unbounded retries around the provider strategy.

### 2.7 Resilience patterns

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Open: Failure threshold and minimum throughput
    Open --> HalfOpen: Break duration elapsed
    HalfOpen --> Closed: Probe succeeds
    HalfOpen --> Open: Probe fails
```

Retry addresses short-lived faults; circuit breaker rejects calls when a dependency is persistently unhealthy; timeout bounds waiting; bulkhead and bounded queue protect capacity; fallback offers a genuinely equivalent or clearly degraded result. None makes an unsafe payment safe. A stale cached statement can be labeled stale; a cached available-funds decision or fabricated success is forbidden. Use exponential backoff with jitter and a total time/attempt budget. Honor Retry-After when appropriate. Do not retry authentication, input validation or known permanent business rejection. Avoid hedging mutating requests absent proven idempotency.

### 2.8 Ambiguous commit and distributed failures

```mermaid
sequenceDiagram
    participant C as Client
    participant A as API
    participant D as SQL Server
    C->>A: POST with stable key K
    A->>D: Execute atomic posting K
    D->>D: Commit receipt and journal
    D--xA: Acknowledgement lost
    A-->>C: Unknown outcome (if connected)
    C->>A: Retry same key and payload
    A->>D: Verify or safely replay K
    D-->>A: Existing receipt
    A-->>C: Committed receipt, no duplicate debit
```

A receipt absent on a lagging read replica is not proof of failure. Verify on authoritative primary with appropriate consistency and same tenant/actor scope. If a prior request is still in flight, safe replay must serialize on the key. Never switch to a new idempotency key just because a timeout occurred. On restore/failover, fence writers and reconcile against externally accepted payments before reopening writes. External settlement uncertainty requires stable external reference and authoritative status inquiry; compensation only after definitive failure or authorized business resolution.

### 2.9 Distributed error propagation and poison messages

An internal gRPC service maps application errors to canonical statuses, with safe detail and optional structured metadata. Do not expose raw exception messages. DeadlineExceeded can occur after a server operation committed. For streaming RPCs, final status may arrive after partial results. Propagate deadlines and cancellation with bounded budgets. Service Bus delivery can recur after lock expiry or lost acknowledgement. Complete only after durable consumer commit; abandon transient failures with bounded retry; dead-letter permanent malformed messages or exhausted attempts. Preserve original event ID, causation, reason code and schema version. Keep raw payload in restricted storage, not logs. A DLQ is a quarantine, not successful business completion.

```mermaid
flowchart LR
    A[Receive message] --> B{Schema and authorization valid?}
    B -->|No| Q[Quarantine or DLQ]
    B -->|Yes| C[Begin local transaction]
    C --> D[Inbox dedup and effect]
    D --> E{Commit known?}
    E -->|Yes| F[Acknowledge]
    E -->|No| G[Retry or verify same event ID]
    G --> C
    Q --> H[Approved repair and replay]
```

## 03 — Capability comparison matrices

| Mechanism | Best use | Failure boundary | Common mistake |
|---|---|---|---|
| Result | Expected alternatives | Method/use case | Catch all exceptions into failure |
| Typed exception | Unexpected or actionable technical fault | Call stack | One type per HTTP status |
| Exception filter | Narrow technical classification | Catch clause | Mutating state in predicate |
| MVC filter | Controller-specific policy | MVC execution | Assuming global coverage |
| IExceptionHandler | HTTP exception mapping | Middleware | Writing after response started |
| gRPC interceptor | RPC error mapping | RPC | Leaking detailed errors |
| Worker boundary | Per-message recovery | Consumer | Swallowing errors and acking |
| Database constraint | Durable invariant | Transaction | Parsing SQL message text |
| Reconciliation | Unknown financial effects | Workflow | Assuming absence means rollback |

| Policy | Safe reads | Idempotent writes | Non-idempotent writes |
|---|---|---|---|
| Retry | Usually with budget | With stable key and semantics | No automatic retry |
| Circuit breaker | Yes | Yes | Yes, before admission |
| Fallback | Labeled cache if permitted | Only equivalent durable mechanism | No fabricated success |
| Timeout | Bound wait | Verify uncertainty | Verify uncertainty |
| Hedging | Only measured and bounded | Rare, proven safe | No |

| Logging signal | Cardinality | Content | Destination |
|---|---|---|---|
| Metric | Low | error.code, operation, outcome | Monitoring |
| Trace | High per trace | spans, safe attributes | Trace store |
| Structured log | Controlled | trace ID, code, attempt | Restricted logs |
| Audit | High per business record | actor, authorized action, receipt | Governed durable audit |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[Operation failed] --> B{Expected business alternative?}
    B -->|Yes| C[Return typed Result]
    B -->|No| D{Caller cancellation?}
    D -->|Yes| E[Stop cooperatively; verify if write submitted]
    D -->|No| F{Write outcome uncertain?}
    F -->|Yes| G[Verify receipt or safe replay]
    F -->|No| H{Transient and replay safe?}
    H -->|Yes| I[Bounded whole-operation retry]
    H -->|No| J[Translate recognized fault or escalate]
    G --> K{Authoritative outcome established?}
    K -->|No| L[Pending investigation / unknown]
    K -->|Yes| M[Return durable outcome]
```

Decision gates: identify owner of commit; classify whether operation was submitted; determine whether effects are known; verify retry safety; choose transport mapping; preserve diagnosis; reconcile unknowns. Do not use a single `IsTransient` flag to decide whether a payment can be repeated. Separate retryability of cause from replayability of operation.

For choosing exceptions vs Results, measure call frequency and caller needs. Return Results for ordinary rejection and stable conflict outcomes. Throw on unexpected state corruption and infrastructure failures unless the boundary has a deliberate classified outcome. Never use a Result with both success and error fields simultaneously set; use variants.

## 05 — Practical implementation examples and laboratories

### Lab A — Setup and deterministic fixtures

Use a disposable SQL Server 2022 database and .NET 10 SDK. SQL Server credentials belong in user secrets or environment variables, never source control. Run SQL batches in SSMS or sqlcmd (GO is a client separator). Use local synthetic identifiers only. Pin reviewed package versions and commit lock files in a real repository. Commands below select EF Core 10.0.0 as an initial reproducible baseline; update to supported patched versions before production.

```bash
dotnet new web -n ErrorLab -f net10.0
cd ErrorLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
dotnet add package Microsoft.Extensions.Http.Resilience --version 10.0.0
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version 10.0.0
```

```sql
CREATE DATABASE ErrorDecisionLab;
GO
ALTER DATABASE ErrorDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ErrorDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL, OwnerId int NOT NULL,
 Balance bigint NOT NULL CHECK(Balance >= 0), Memo nvarchar(100) NOT NULL DEFAULT N'',
 Version rowversion NOT NULL,
 PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, ActorId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL, Amount bigint NOT NULL CHECK(Amount>0),
 TransferId uniqueidentifier NOT NULL UNIQUE,
 PRIMARY KEY(TenantId,ActorId,RequestId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK(SourceId<>DestinationId));
CREATE TABLE dbo.Posting(
 TransferId uniqueidentifier NOT NULL REFERENCES dbo.Receipt(TransferId),
 TenantId int NOT NULL, AccountId int NOT NULL, Delta bigint NOT NULL CHECK(Delta<>0),
 PRIMARY KEY(TransferId,AccountId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier PRIMARY KEY, TransferId uniqueidentifier NOT NULL UNIQUE REFERENCES dbo.Receipt(TransferId),
 CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(), SentAt datetime2 NULL);
INSERT dbo.Account(TenantId,AccountId,OwnerId,Balance) VALUES
 (1,1,10,100000),(1,2,20,50000),(2,1,10,100000),(2,2,20,50000);
```

Amounts are SGD minor units; fixtures deliberately simplify account status, overdraft, FX, compliance, and settlement. Do not allow ordinary application roles direct balance updates in production. Grant execution on vetted procedures and narrowly scoped read permissions. The lab uses a privileged setup identity only for exercises.

### Lab B — Atomic posting and error semantics

Transaction-owned application lock serializes duplicate request keys, and deterministic account locking prevents a common reverse-transfer deadlock. The procedure rejects ambient transactions to keep ownership explicit. Business rejections throw stable custom SQL numbers at the persistence boundary; application translates these to Results. Success receipts only are persisted here; rejected commands can be reevaluated later, a deliberate contract choice. Production may require durable rejection receipts and explicit policy versions.

```sql
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int, @ActorId int, @RequestId uniqueidentifier,
 @SourceId int, @DestinationId int, @Amount bigint,
 @Fault tinyint=0
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Unexpected ambient transaction',1;
 SET XACT_ABORT ON;
 IF @TenantId IS NULL OR @ActorId IS NULL OR @RequestId IS NULL
 OR @SourceId IS NULL OR @DestinationId IS NULL OR @Amount IS NULL
 OR @TenantId<=0 OR @ActorId<=0 OR @SourceId<=0 OR @DestinationId<=0
 OR @SourceId=@DestinationId OR @Amount<=0 OR @Amount>150000
 THROW 51001,'Invalid instruction',1;
 DECLARE @TransferId uniqueidentifier, @OldSource int, @OldDestination int, @OldAmount bigint;
 DECLARE @LockResult int, @Key nvarchar(255)=CONCAT('transfer:',@TenantId,':',@ActorId,':',@RequestId);
 BEGIN TRY
  BEGIN TRAN;
  EXEC @LockResult=sys.sp_getapplock @Resource=@Key,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
  IF @LockResult<0 THROW 51008,'Request lock unavailable',1;
  SELECT @TransferId=TransferId,@OldSource=SourceId,@OldDestination=DestinationId,@OldAmount=Amount
  FROM dbo.Receipt WHERE TenantId=@TenantId AND ActorId=@ActorId AND RequestId=@RequestId;
  IF @TransferId IS NOT NULL
  BEGIN
   IF @OldSource<>@SourceId OR @OldDestination<>@DestinationId OR @OldAmount<>@Amount
    THROW 51002,'Request payload conflict',1;
   COMMIT;
   SELECT @TransferId AS TransferId, CAST(1 AS bit) AS Replayed;
   RETURN;
  END;
  DECLARE @Low int=CASE WHEN @SourceId<@DestinationId THEN @SourceId ELSE @DestinationId END;
  DECLARE @High int=CASE WHEN @SourceId>@DestinationId THEN @SourceId ELSE @DestinationId END;
  DECLARE @Dummy bigint;
  SELECT @Dummy=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@Low;
  IF @@ROWCOUNT<>1 THROW 51003,'Account unavailable',1;
  SELECT @Dummy=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@High;
  IF @@ROWCOUNT<>1 THROW 51003,'Account unavailable',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@ActorId)
   THROW 51003,'Account unavailable',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51004,'Insufficient funds',1;
  IF @Fault=1 THROW 51090,'Injected failure before credit',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51003,'Account unavailable',1;
  SET @TransferId=NEWID();
  INSERT dbo.Receipt(TenantId,ActorId,RequestId,SourceId,DestinationId,Amount,TransferId)
   VALUES(@TenantId,@ActorId,@RequestId,@SourceId,@DestinationId,@Amount,@TransferId);
  INSERT dbo.Posting VALUES(@TransferId,@TenantId,@SourceId,-@Amount),(@TransferId,@TenantId,@DestinationId,@Amount);
  INSERT dbo.Outbox(EventId,TransferId) VALUES(NEWID(),@TransferId);
  IF @Fault=2 THROW 51091,'Injected failure before commit',1;
  COMMIT;
  IF @Fault=3 THROW 51092,'Injected lost acknowledgement after commit',1;
  SELECT @TransferId AS TransferId, CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Fault 3 simulates the application-visible uncertainty after commit; it is not a real network fault. Never expose `@Fault` on public endpoints. SQL arithmetic overflow must roll back rather than wrap. The replay path uses tenant/actor/key and payload equality; production additionally defines authorization revocation policy for receipt access. Lock resource strings use canonical typed IDs. An application lock timeout is not a confirmed deadlock; classify separately.

### Lab C — Application contract, SqlClient adapter and HTTP boundary

Place the following in separate files or one Program.cs (types after top-level statements). This is a small single-project lab; production splits Domain/Application/Infrastructure/API assemblies. Use integer minor units to eliminate rounding ambiguity; public systems should document JSON number precision and use strings for larger values when needed.

```csharp
public sealed record TransferInput(Guid RequestId, int SourceId, int DestinationId, long Amount);
public sealed record TransferCommand(int TenantId, int ActorId, TransferInput Input);
public sealed record Receipt(Guid TransferId, bool Replayed);
public sealed record Error(string Code, int Status, string Title);
public abstract record TransferResult
{
    private TransferResult() { }
    public sealed record Accepted(Receipt Receipt) : TransferResult;
    public sealed record Rejected(Error Error) : TransferResult;
    public sealed record Unknown : TransferResult;
}
public interface IPostingStore
{
    Task<TransferResult> PostAsync(TransferCommand command, CancellationToken ct);
}
public sealed class TransferHandler(IPostingStore store)
{
    public Task<TransferResult> HandleAsync(TransferCommand command, CancellationToken ct)
    {
        var x = command.Input;
        if (x.RequestId == Guid.Empty || x.SourceId <= 0 || x.DestinationId <= 0 ||
            x.SourceId == x.DestinationId || x.Amount is <= 0 or > 150000)
            return Task.FromResult<TransferResult>(new TransferResult.Rejected(
                new("request.invalid",400,"Invalid transfer instruction")));
        return store.PostAsync(command, ct);
    }
}
```

```csharp
using Microsoft.Data.SqlClient;
using System.Data;

public sealed class SqlPostingStore(string connectionString) : IPostingStore
{
    public async Task<TransferResult> PostAsync(TransferCommand command, CancellationToken ct)
    {
        await using var db = new SqlConnection(connectionString);
        await db.OpenAsync(ct); // no operation submitted yet
        await using var sql = new SqlCommand("dbo.PostTransfer", db)
        { CommandType = CommandType.StoredProcedure, CommandTimeout = 10 };
        sql.Parameters.Add("@TenantId",SqlDbType.Int).Value=command.TenantId;
        sql.Parameters.Add("@ActorId",SqlDbType.Int).Value=command.ActorId;
        sql.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=command.Input.RequestId;
        sql.Parameters.Add("@SourceId",SqlDbType.Int).Value=command.Input.SourceId;
        sql.Parameters.Add("@DestinationId",SqlDbType.Int).Value=command.Input.DestinationId;
        sql.Parameters.Add("@Amount",SqlDbType.BigInt).Value=command.Input.Amount;
        try
        {
            await using var reader=await sql.ExecuteReaderAsync(ct);
            if (!await reader.ReadAsync(ct)) return new TransferResult.Unknown();
            var receipt=new Receipt(reader.GetGuid(0),reader.GetBoolean(1));
            // Consume remaining results to surface late server errors.
            while(await reader.NextResultAsync(ct)) while(await reader.ReadAsync(ct)) { }
            return new TransferResult.Accepted(receipt);
        }
        catch(SqlException ex) when(ex.Number is 51001 or 51002 or 51003 or 51004)
        {
            return new TransferResult.Rejected(ex.Number switch
            {
                51001 => new("request.invalid",400,"Invalid transfer instruction"),
                51002 => new("request.key_conflict",409,"Request key already used"),
                51003 => new("account.not_found",404,"Account unavailable"),
                _ => new("payment.insufficient_funds",409,"Insufficient funds")
            });
        }
        catch(SqlException ex) when(ex.Number==1205) { throw; } // known victim, outer retry owner
        catch(SqlException) { return new TransferResult.Unknown(); } // conservative after submission
        catch(OperationCanceledException) { return new TransferResult.Unknown(); }
    }
}
```

The conservative adapter deliberately treats unclassified post-submission SQL failures as uncertain. It does not silently classify them as successful. Production needs restricted telemetry for the original exception, explicit classification for known rollback codes, bounded authoritative verification, and durable investigation for unresolved requests. The simple code does not log SQL error messages. A failure while opening the connection is not a submitted write; handle separately. For precise retry policy, preserve typed infrastructure cause in a safe internal diagnostic record.

```csharp
using System.Diagnostics;
using Microsoft.AspNetCore.Diagnostics;
using Microsoft.AspNetCore.Mvc;
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;

public static class ErrorHttp
{
    public static ProblemDetails Problem(HttpContext context, Error error)
    {
        var p=new ProblemDetails { Status=error.Status, Title=error.Title,
            Type="https://bank.example/problems/"+error.Code };
        p.Extensions["code"]=error.Code;
        p.Extensions["traceId"]=Activity.Current?.TraceId.ToString() ?? context.TraceIdentifier;
        return p;
    }
}
public sealed class GlobalErrors(IProblemDetailsService problems, ILogger<GlobalErrors> log)
    : IExceptionHandler
{
    public async ValueTask<bool> TryHandleAsync(HttpContext context, Exception exception, CancellationToken ct)
    {
        if(context.Response.HasStarted || context.RequestAborted.IsCancellationRequested) return false;
        Error error=exception switch
        {
            BadHttpRequestException b when b.StatusCode is >=400 and <500 => new("request.invalid",b.StatusCode,"Invalid request"),
            DbUpdateConcurrencyException => new("account.version_conflict",409,"Concurrent modification"),
            SqlException s when s.Number==1205 => new("dependency.unavailable",503,"Temporarily unavailable"),
            _ => new("internal.unexpected",500,"Unexpected server error")
        };
        log.Log(error.Status>=500?LogLevel.Error:LogLevel.Warning,
            "Request failed {ErrorCode} {TraceId} {ExceptionType}",error.Code,
            Activity.Current?.TraceId.ToString() ?? context.TraceIdentifier,exception.GetType().Name);
        context.Response.StatusCode=error.Status;
        var pd=ErrorHttp.Problem(context,error);
        if(!await problems.TryWriteAsync(new ProblemDetailsContext { HttpContext=context, ProblemDetails=pd }))
            await context.Response.WriteAsJsonAsync(pd, options:null, contentType:"application/problem+json", cancellationToken:ct);
        return true;
    }
}
```

```csharp
// Program.cs top-level statements (place before types if combined).
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Mvc;
var builder=WebApplication.CreateBuilder(args);
var cs=builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection missing");
builder.Services.AddProblemDetails();
builder.Services.AddExceptionHandler<GlobalErrors>();
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o=>
{
    o.Authority=builder.Configuration["Auth:Authority"] ?? throw new InvalidOperationException("Authority missing");
    o.Audience=builder.Configuration["Auth:Audience"] ?? throw new InvalidOperationException("Audience missing");
});
builder.Services.AddAuthorization();
builder.Services.AddScoped<IPostingStore>(_=>new SqlPostingStore(cs));
builder.Services.AddScoped<TransferHandler>();
var app=builder.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.UseAuthentication(); app.UseAuthorization();
app.MapPost("/transfers",async (TransferInput input, TransferHandler handler, HttpContext http, CancellationToken ct)=>
{
    if(!int.TryParse(http.User.FindFirst("tenant_id")?.Value,out int tenant)||tenant<=0||
       !int.TryParse(http.User.FindFirst("actor_id")?.Value,out int actor)||actor<=0)
        return (IResult)Results.Forbid();
    var result=await handler.HandleAsync(new(tenant,actor,input),ct);
    return result switch
    {
        TransferResult.Accepted a => Results.Ok(a.Receipt),
        TransferResult.Rejected r => Results.Json(ErrorHttp.Problem(http,r.Error),statusCode:r.Error.Status,contentType:"application/problem+json"),
        _ => Results.Json(ErrorHttp.Problem(http,new("payment.outcome_unknown",503,"Check receipt or retry original request key")),statusCode:503,contentType:"application/problem+json")
    };
}).RequireAuthorization();
app.Run();
public partial class Program { }
```

Configure a real test identity provider with signed tokens, trusted numeric tenant/actor claims, issuer/audience validation and appropriate scopes. The lab uses authentication plus source ownership inside SQL; production must add payment-specific authorization, destination rules, anti-fraud and approval requirements. A disconnected client may never receive the unknown result. Receipt lookup can be implemented as a primary read with the same tenant/actor/key predicate and resource authorization; absence is not proof of rollback. Safe POST replay is implemented. Status code pages and auth challenges may require custom mapping to guarantee a uniform error contract. Test content negotiation and the fallback writer; the example deliberately prioritizes a JSON contract.

### Lab D — EF Core exception translation and optimistic concurrency

Map SQL rowversion as a concurrency token. Keep the update endpoint separate from posting; do not make balances editable through the ORM. This experiment changes only a memo. Use two independent contexts to reproduce a stale update.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class AccountMemo
{
    public int TenantId {get;set;}
    public int AccountId {get;set;}
    public string Memo {get;set;}="";
    public byte[] Version {get;set;}=[];
}
public sealed class BankDb(DbContextOptions<BankDb> options):DbContext(options)
{
    public DbSet<AccountMemo> Accounts=>Set<AccountMemo>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var e=b.Entity<AccountMemo>();
        e.ToTable("Account","dbo");
        e.HasKey(x=>new{x.TenantId,x.AccountId});
        e.Property(x=>x.Version).IsRowVersion();
        e.Property(x=>x.Memo).HasMaxLength(100);
    }
}
```

```csharp
var opts=new DbContextOptionsBuilder<BankDb>().UseSqlServer(cs).Options;
await using var a=new BankDb(opts);
await using var b=new BankDb(opts);
var first=await a.Accounts.SingleAsync(x=>x.TenantId==1&&x.AccountId==1);
var stale=await b.Accounts.SingleAsync(x=>x.TenantId==1&&x.AccountId==1);
first.Memo="First writer";
await a.SaveChangesAsync();
stale.Memo="Second writer";
try { await b.SaveChangesAsync(); }
catch(DbUpdateConcurrencyException)
{
    // Return a conflict or reevaluate against a fresh version.
    await b.Entry(stale).ReloadAsync();
    Console.WriteLine("Conflict; current memo: "+stale.Memo);
}
```

Run only against fixture data with initial memo not already equal to First writer; otherwise no update may be generated. Expected SQL contains both key and original rowversion in WHERE. Inspect with development-only EF command logging (sensitive data logging off). Do not use the example to add entities: required account columns are intentionally not mapped. In production use a scoped repository that verifies owner and tenant, validates memo length and uses an explicit original version from If-Match. A global exception handler mapping concurrency to 409 is a generic fallback; a conditional HTTP update maps to 412 when its precondition fails.

```csharp
try { await db.SaveChangesAsync(ct); }
catch(DbUpdateConcurrencyException) { throw; }
catch(DbUpdateException ex) when(ex.InnerException is SqlException sql && sql.Number is 2601 or 2627)
{
    // Only translate after verifying which uniqueness contract failed.
    throw new InvalidOperationException("Unexpected uniqueness conflict",ex);
}
```

For explicit EF transactions with retries, use the execution strategy as the outer owner. This example assumes a separate operation with a durable unique receipt, not the transaction-owning posting procedure:

```csharp
// Pattern sketch: operation owns the transaction and implements durable replay.
await using var bootstrap=await factory.CreateDbContextAsync(ct);
var strategy=bootstrap.Database.CreateExecutionStrategy();
await strategy.ExecuteAsync(async () =>
{
    await using var fresh=await factory.CreateDbContextAsync(ct);
    await using var tx=await fresh.Database.BeginTransactionAsync(ct);
    await ApplyOrVerifyReceiptAsync(fresh,stableRequestId,ct);
    await fresh.SaveChangesAsync(ct);
    await tx.CommitAsync(ct);
});
```

`ApplyOrVerifyReceiptAsync` is a required application implementation, not a framework API. It must serialize conflicting request keys, compare payload, and persist a unique receipt together with the mutation. Alternatively use EF's transaction execution verification API. Never run the transaction-owning procedure inside this transaction. EnableRetryOnFailure must be consciously configured; provider retries cannot repair non-idempotent application operations.

### Lab E — Retry, timeout, circuit breaker and asynchronous failures

Add a safe read client with .NET resilience extensions. Use package-compatible APIs and test exact retry behavior.

```csharp
using Microsoft.Extensions.Http.Resilience;
builder.Services.AddHttpClient("ReferenceData",c=>
{
    c.BaseAddress=new Uri("https://reference.example.invalid/");
    c.Timeout=Timeout.InfiniteTimeSpan; // resilience handler owns timeout
}).AddStandardResilienceHandler(o=>
{
    o.Retry.DisableForUnsafeHttpMethods();
    o.Retry.MaxRetryAttempts=2;
    o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(5);
    o.AttemptTimeout.Timeout=TimeSpan.FromSeconds(1);
    o.CircuitBreaker.SamplingDuration=TimeSpan.FromSeconds(10);
    o.CircuitBreaker.MinimumThroughput=10;
    o.CircuitBreaker.FailureRatio=0.5;
    o.CircuitBreaker.BreakDuration=TimeSpan.FromSeconds(15);
});
```

This URL is a placeholder. Replace with a local fault-injecting HTTP stub. Unsafe methods are disabled for retries even if a particular PUT is idempotent; opt in deliberately per contract. Circuit break thresholds are illustrative and must be tuned to traffic volume. Test 503 then success, continuous 503, slow response, 400, client cancellation, and open circuit. A 400 must not trigger retry. Count attempts rather than only final success.

A simple bounded SQL deadlock retry example (use only for the replay-safe posting adapter):

```csharp
static async Task<TransferResult> RetryDeadlockAsync(
    IPostingStore store, TransferCommand cmd, CancellationToken ct)
{
    for(int attempt=1;;attempt++)
    {
        ct.ThrowIfCancellationRequested();
        try { return await store.PostAsync(cmd,ct); }
        catch(Microsoft.Data.SqlClient.SqlException ex)
            when(ex.Number==1205 && attempt<3)
        {
            await Task.Delay(TimeSpan.FromMilliseconds(50*(1<<attempt)+Random.Shared.Next(50)),ct);
        }
    }
}
```

This is an optional decorator, not registered in the core lab. Use a total deadline and distinguish pre-submission cancellation from post-submission uncertainty. Do not add this decorator on top of another retry owner without a joint budget. No retry of an unknown result without explicit replay policy.

Async experiment: run two functions that throw after different delays; hold the `Task.WhenAll` task, await it, inspect `Exception.Flatten().InnerExceptions.Count`, and verify two failures are recorded without double-counting the request. Repeat with one canceled task and one successful task; verify cancellation. Test a fault plus cancellation (faulted aggregate). Use separate contexts for parallel data access.

### Lab F — Multi-session concurrency and error numbers

Execute in the disposable database. Reset data between experiments or use new request IDs and account fixture balances. First demonstrate deliberate deadlock using direct memo changes, not financial mutations. Open two SSMS sessions; execute each batch within the five-second overlap window. A barrier-based integration harness is more deterministic than manual delays.

Session A:
```sql
USE ErrorDecisionLab;
SET XACT_ABORT ON;
BEGIN TRY
 BEGIN TRAN;
 UPDATE dbo.Account SET Memo=N'A first' WHERE TenantId=1 AND AccountId=1;
 WAITFOR DELAY '00:00:05';
 UPDATE dbo.Account SET Memo=N'A second' WHERE TenantId=1 AND AccountId=2;
 COMMIT;
END TRY
BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS TxState;
END CATCH;
```

Session B:
```sql
USE ErrorDecisionLab;
SET XACT_ABORT ON;
SET DEADLOCK_PRIORITY LOW;
BEGIN TRY
 BEGIN TRAN;
 UPDATE dbo.Account SET Memo=N'B first' WHERE TenantId=1 AND AccountId=2;
 WAITFOR DELAY '00:00:05';
 UPDATE dbo.Account SET Memo=N'B second' WHERE TenantId=1 AND AccountId=1;
 COMMIT;
END TRY
BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS TxState;
END CATCH;
SET DEADLOCK_PRIORITY NORMAL;
```

Expected overlapping execution: one victim receives 1205; both sessions end without an open transaction. Inspect the system_health Extended Events deadlock report; verify graph resources and victim. Correct both sessions to lock in ascending key order, then repeat. Ordered locks reduce this pattern, not all possible deadlocks. Inspect `sys.dm_exec_requests` and `sys.dm_tran_locks` with appropriate permissions. Never kill production sessions without incident procedure and rollback impact assessment.

Competing debits: on fresh fixtures execute these simultaneously (distinct keys, same authorized source):

```sql
-- Session A
EXEC dbo.PostTransfer 1,10,'00000000-0000-0000-0000-000000000101',1,2,80000;
-- Session B (separate connection)
EXEC dbo.PostTransfer 1,10,'00000000-0000-0000-0000-000000000102',1,2,80000;
```

Expected one success, one 51004; remaining source 20000, destination 130000, exactly one new receipt and two postings. Which writer wins is nondeterministic. Repeat with the same request key and identical payload: both callers may get the same transfer ID, exactly one effect. Repeat with same key but different amount: one winner, one 51002. Never assert order of arrival as order of commit.

Lock timeout test: hold an explicit update lock on account 1 in session A. In B set `LOCK_TIMEOUT 1000` and execute posting with a fresh key. Observe error or configured application-lock timeout as applicable, then roll back A and restore `SET LOCK_TIMEOUT -1`. Check no partial receipt. A timeout is distinct from a deadlock; verify state instead of assuming the whole transaction rolled back.

### Lab G — Failure injection and ambiguous commits

Use fresh fixtures or record baseline counts before each independent scenario. Test the procedure directly to access its lab-only fault argument.

```sql
-- Fault after debit: no committed effects.
BEGIN TRY
 EXEC dbo.PostTransfer 1,10,'00000000-0000-0000-0000-000000000201',1,2,12500,1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
-- Fault after postings but before commit: no committed effects.
BEGIN TRY
 EXEC dbo.PostTransfer 1,10,'00000000-0000-0000-0000-000000000202',1,2,12500,2;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
-- Fault after commit: durable receipt exists despite exception.
BEGIN TRY
 EXEC dbo.PostTransfer 1,10,'00000000-0000-0000-0000-000000000203',1,2,12500,3;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
EXEC dbo.PostTransfer 1,10,'00000000-0000-0000-0000-000000000203',1,2,12500;
SELECT * FROM dbo.Receipt WHERE TenantId=1 AND ActorId=10;
```

Expected errors 51090, 51091, 51092 respectively. First two keys absent; third key present once and replay returns original ID. On fresh initial balances: 87500 and 62500. For a true acknowledgement-loss test, use a disposable network proxy, instrument commit observation independently, cut the connection after server commit but before client response, then replay. Timing is hard to guarantee; classify runs using authoritative evidence, not the exception type. Inject failures before open, before send, while executing, during commit acknowledgement, after response serialization, and after broker publish. Check each outcome against the contract.

### Lab H — Consumer inbox, poison events and gRPC mapping

This SQL example projects one receipt into a local processed-transfer table, assuming events are trusted and their identity is verified against the outbox. Separate databases would use a validated event contract instead of a foreign key to producer tables.

```sql
CREATE TABLE dbo.Inbox(EventId uniqueidentifier NOT NULL PRIMARY KEY, ProcessedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.TransferProjection(TransferId uniqueidentifier NOT NULL PRIMARY KEY, Amount bigint NOT NULL);
GO
CREATE OR ALTER PROCEDURE dbo.ConsumeTransfer @EventId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51100,'Unexpected ambient transaction',1;
 BEGIN TRY
  BEGIN TRAN;
  IF EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId)
  BEGIN COMMIT; RETURN; END;
  INSERT dbo.TransferProjection(TransferId,Amount)
   SELECT r.TransferId,r.Amount FROM dbo.Outbox o JOIN dbo.Receipt r ON r.TransferId=o.TransferId WHERE o.EventId=@EventId;
  IF @@ROWCOUNT<>1 THROW 51101,'Unknown event',1;
  INSERT dbo.Inbox(EventId) VALUES(@EventId);
  COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Deliver one actual outbox ID twice; expect one projection and inbox row. Simulate consumer crash after commit by deliberately omitting acknowledgement; redelivery returns without duplicate effect. For real Service Bus use PeekLock and explicit completion after commit, renew lock for bounded processing, classify malformed events before mutation, dead-letter using safe reason codes, and retain correlation. On uncertain commit replay the same EventId. DLQ replay needs an approved schema repair or compatible consumer, original identity and audit. Never advance an ordered projection checkpoint over an unprocessed poison event without an explicit gap policy and reconciliation.

For gRPC adapters, add `Grpc.AspNetCore` in a separate extension project and map application codes, not raw provider errors:

```csharp
// Adapter helper; invoke only for a classified application error.
static Grpc.Core.RpcException ToRpc(Error e)
{
    var status=e.Code switch
    {
        "request.invalid"=>Grpc.Core.StatusCode.InvalidArgument,
        "account.not_found"=>Grpc.Core.StatusCode.NotFound,
        "payment.insufficient_funds"=>Grpc.Core.StatusCode.FailedPrecondition,
        "request.key_conflict"=>Grpc.Core.StatusCode.AlreadyExists,
        "account.version_conflict"=>Grpc.Core.StatusCode.Aborted,
        "payment.outcome_unknown"=>Grpc.Core.StatusCode.Unknown,
        "dependency.unavailable"=>Grpc.Core.StatusCode.Unavailable,
        _=>Grpc.Core.StatusCode.Internal
    };
    return new(new Grpc.Core.Status(status,e.Title),new Grpc.Core.Metadata{{"error-code",e.Code}});
}
```

Use a contract-defined safe title; external RPC callers still need request identity. An interceptor can centralize unexpected error translation, but must preserve intentional RpcException and cancellation semantics. Do not enable detailed errors in production. Integration exercise: create a service exposing the transfer command and assert mapping, deadlines, repeated stable keys and authorization in an actual gRPC client.

### Lab I — Reconciliation and architecture tests

Reconcile by receipt and by account. These queries return anomalies; run after workload quiescence or under a consistent snapshot to avoid false mismatches across statements. Opening balance is fixture-specific.

```sql
SELECT r.TransferId
FROM dbo.Receipt r LEFT JOIN dbo.Posting p ON p.TransferId=r.TransferId
GROUP BY r.TransferId,r.TenantId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.AccountId)<>2 OR COALESCE(SUM(p.Delta),0)<>0
 OR SUM(CASE WHEN p.TenantId=r.TenantId AND p.AccountId=r.SourceId AND p.Delta=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.TenantId=r.TenantId AND p.AccountId=r.DestinationId AND p.Delta=r.Amount THEN 1 ELSE 0 END)<>1;
SELECT r.TransferId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o ON o.TransferId=r.TransferId WHERE o.EventId IS NULL;
SELECT a.TenantId,a.AccountId,a.Balance
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.Balance
HAVING a.Balance<>CASE WHEN a.AccountId=1 THEN 100000 ELSE 50000 END+COALESCE(SUM(p.Delta),0);
```

For production reconciliation, use independently sourced control totals, clearing statements, event delivery status and external payment references. Record investigation state and adjustments as authorized entries. Protect audit logs from ordinary application modification. A SQL ledger feature can improve tamper evidence but not prove correct business rules.

Architecture extension: split Domain, Application, Infrastructure, API into separate projects. Domain and Application must not reference ASP.NET Core, EF Core or SqlClient; Application can depend on Domain; Infrastructure implements Application ports; API composes them. Unit tests should inspect project-reference graph in CI, not merely namespaces. Example xUnit assembly test after splitting:

```csharp
[Fact]
public void Domain_has_no_outer_framework_dependency()
{
    var names=typeof(LedgerInvariantException).Assembly.GetReferencedAssemblies()
        .Select(x=>x.Name??"");
    Assert.DoesNotContain(names,n=>n.StartsWith("Microsoft.EntityFrameworkCore")||
        n.StartsWith("Microsoft.AspNetCore")||n.StartsWith("Microsoft.Data.SqlClient")||
        n.StartsWith("Bank.Infrastructure"));
}
```

Add tests that domain APIs expose no HTTP status types. The small core lab's Error record includes transport status for brevity; in the split production architecture replace it with a transport-neutral code/category and map status in API only. The single-project lab does not itself enforce assembly separation.

### Lab J — Testing and performance harness

Create an xUnit project outside the web project directory and reference the web project. Test `TransferHandler` with an injected fake posting store (count calls and return a known result). Invalid amounts must return rejection without calling persistence. Test each SQL custom number mapping with a real database scenario, not fabricated SqlException objects. Use WebApplicationFactory with test authentication, assert the actual status, content type, code, and absence of sensitive fields. Use actual SQL Server for locking, rowversion, constraints and commit semantics; EF InMemory does not model these.

A minimal exception-vs-result microbenchmark can be written using BenchmarkDotNet (separate project, pin package version):

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<FailureBench>();
[MemoryDiagnoser]
public class FailureBench
{
    [Params(0,1,10,100)] public int FailurePercent {get;set;}
    [Benchmark] public int Results()
    {
        int sum=0;
        for(int i=0;i<1000;i++) if(TryRule(i,out int x)) sum+=x;
        return sum;
    }
    [Benchmark] public int Exceptions()
    {
        int sum=0;
        for(int i=0;i<1000;i++) try { sum+=Rule(i); } catch(RuleRejectedException) { }
        return sum;
    }
    private bool TryRule(int i,out int x){x=i;return i%100>=FailurePercent;}
    private int Rule(int i)=>i%100<FailurePercent?throw new RuleRejectedException():i;
    private sealed class RuleRejectedException:Exception { }
}
```

Run Release outside debugger. Verify identical sums, warmup, allocation rate, p95 where applicable, runtime version, CPU and sample count. Microbenchmarks do not predict full API latency. For system benchmark run fixed arrival rates, compare healthy versus transient faults versus permanent faults; record offered load, successful logical operations, attempts, queue length, p50/p95/p99, SQL waits, allocation/GC, unknown outcomes and reconciliation differences. Do not include test fault hooks in production API. Stop when error budget, database utilization or backlog limits are exceeded.

## 06 — Enterprise scenarios

| Scenario | Failure | Required handling | Verification |
|---|---|---|---|
| Internal transfer | Insufficient funds | Result, known no debit | Receipt absent, balance unchanged |
| Mobile payment | Lost HTTP response | Same key replay | One transfer ID and journal |
| External rail | Timeout after submission | Unknown, inquire using external reference | Rail status and settlement statement |
| Customer profile | Stale rowversion | Conflict, refresh | No lost update |
| Card authorization | Dependency unavailable | Fail closed or approved risk policy | No fabricated approval |
| Statement query | Read replica unavailable | Labeled stale cache if permitted | Timestamp and freshness SLA |
| Settlement batch | Partial downstream completion | Durable workflow and reconciliation | Every item accounted for |
| Fraud screening | Timeout | Hold/pending, not automatically approved | Policy and screening audit |
| Event projection | Poison event | Quarantine and controlled replay | Checkpoint and inbox integrity |
| Regional failover | Commit visibility uncertain | Fence writers, reconcile external receipts | No duplicate settlement |

A bank can choose different error policies for a read-only statement and an available-funds decision. Document the fallback allowed per capability, including data freshness and authorization. For external payment processing, distinguish requested, reserved, submitted, confirmed, rejected, uncertain and reversed states. A timeout from the rail is not confirmation of rejection. If a compensation fails, persist workflow state, retry safely and alert an operator. See Guides 08–10 for outbox, Saga and projection patterns.

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Reserved
    Reserved --> Submitted
    Submitted --> Confirmed: Authoritative success
    Submitted --> Rejected: Authoritative failure
    Submitted --> Unknown: Lost response
    Unknown --> Confirmed: Reconcile success
    Unknown --> Rejected: Reconcile failure
    Unknown --> Review: Cannot establish outcome
    Confirmed --> Settled
    Rejected --> Released
    Settled --> Reversed: Authorized correction
```

## 07 — Performance, security and operations

### 7.1 Quantitative capacity models

At 2,000 logical requests/s and 5% independent retryable failure probability, with at most three attempts, expected attempts = 1 + 0.05 + 0.05² = 1.0525; offered attempt workload = 2,105/s. If three layers each allow three total attempts, worst case is 27 downstream calls per logical request. Correlated outages violate the independent-failure model. With 2,105 attempts/s and mean connection occupancy 40 ms, Little's Law gives 84.2 mean occupied connections; this is not a pool sizing target. If 1% of 500 payments/s become unknown, reconciliation receives 5/s; if it processes 4/s, backlog grows 3,600/hour. These are illustrative calculations, not measurements.

Exception cost includes object allocation, stack capture and unwinding, plus potentially costly logging. Use counters for high-volume expected rejection and sample traces according to policy. Never sample away required financial audit records. Monitor retry amplification, timeout rate, circuit state, connection waits, deadlock rate, unknown outcome age, DLQ age, and discrepancies. Break down by low-cardinality operation and outcome, not account or request ID as metric labels.

### 7.2 Structured observability

Use `ActivitySource` for business operation spans and W3C trace context across HTTP, gRPC and broker headers. ASP.NET Core already creates server activities; add meaningful child spans rather than duplicate server traces. Correlation ID is a tracing aid, not an authorization or idempotency key. Validate any externally provided correlation header length/format or generate a new one. Use structured templates and allowlisted fields. Never pass raw exception messages to public or general-purpose logs. Restrict diagnostic details, control retention and sanitize values before export.

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;
public static class PaymentTelemetry
{
    public static readonly ActivitySource Source=new("Bank.Payments");
    private static readonly Meter Meter=new("Bank.Payments");
    public static readonly Counter<long> Outcomes=Meter.CreateCounter<long>("payment.outcomes");
    public static void Record(string code,string outcome)
        => Outcomes.Add(1,new KeyValuePair<string,object?>("error.code",code),
                         new KeyValuePair<string,object?>("outcome",outcome));
}
```

Configure OpenTelemetry collectors and export only approved attributes. Use bounded error code taxonomy; do not pass arbitrary provider strings into metric tags. Capture attempt metrics separately from terminal business outcomes; include unknown as its own category. Validate .NET 10 diagnostics suppression settings during deployment. Use secure audit retention and access reviews.

### 7.3 Operational runbooks

| Trigger | First action | Recovery | Exit criteria |
|---|---|---|---|
| Spike in 500 | Compare deploy and trace cohorts | Roll back or fix defect; preserve evidence | Error SLO restored |
| SQL deadlocks | Capture deadlock graph | Shorten transactions, order access, tune indexes | Victim rate within budget |
| Timeout surge | Check SQL waits, pools, dependency latency | Reduce admission, fix saturation | Tail latency restored |
| Circuit open | Check dependency health and retry pressure | Allow bounded probes; avoid bypass | Stable closed state |
| Unknown payments | Stop new-key retries | Verify receipts and external status | All cases classified or assigned |
| Poison messages | Quarantine affected event IDs | Repair consumer or data with approval | Replayed and reconciled |
| Sensitive error exposure | Restrict affected sink and access | Rotate exposed secrets if necessary; incident process | Leak contained and verified |
| Failover discrepancy | Fence old writer and pause settlement | Compare durable journal and external evidence | Signed reconciliation and safe reopen |

### 7.4 Benchmark worksheet

| Experiment | Baseline | Variant | p95 | p99 | Attempts/op | Allocations/op | SQL reads | Unknown count | Reconciled? |
|---|---|---|---|---|---|---|---|---|---|
| Expected rejection | Exception | Result | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Retry policy | No retry | Bounded retry | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Load shedding | Unbounded queue | Bounded admission | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Transfer concurrency | Hot account | Distributed keys | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Lost acknowledgement | Single attempt | Stable key replay | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

Use same input distribution and business correctness expectations across variants. Record infrastructure, versions, connection pool, isolation, concurrency, duration and warmup. Capture actual plans for receipt lookup and account updates, `SET STATISTICS IO,TIME ON` in dedicated tests, Query Store and Extended Events. Do not clear production plan cache for experiments.

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Correction |
|---|---|---|
| Catch Exception and return success | Silent data corruption | Explicit outcome classification |
| throw ex | Lost original throw path | throw; |
| Wrap without inner exception | Lost diagnosis | Preserve cause |
| Catch base before derived | Wrong classification | Specific first |
| Exception for every validation | Allocation and obscure flow | Result/notification |
| Result for every system failure | Hidden faults | Preserve technical exception |
| Parse SQL error message | Localization/format fragility | Typed codes and operation context |
| Map all unique errors to duplicate payment | Masked defects | Verify specific receipt |
| Treat all timeout as rollback | Duplicate money movement | Unknown outcome workflow |
| Generate new key on retry | Duplicate effects | Stable request identity |
| Retry every command independently | Broken transaction | Retry whole owned unit |
| Retry at all layers | Multiplicative load | One owner and total budget |
| Retry validation errors | Wasted capacity | Permanent rejection |
| Retry auth failures blindly | Abuse and noise | Renew credentials deliberately |
| Ignore cancellation | Resource waste | Propagate tokens |
| Assume cancellation stops remote work | False failure claims | Verify effects |
| Block async with Result | Thread pool pressure | Await |
| Fire-and-forget task | Lost errors and scope | Supervised durable worker |
| Parallel use of one DbContext | Invalid concurrent access | Separate contexts |
| Log every stack at every layer | Duplicated alerts | Terminal owner and attempt metrics |
| Return raw exception in HTTP | Sensitive disclosure | Safe Problem Details |
| Localize error code | Broken clients | Stable codes |
| Depend on HTTP status alone | Ambiguous semantics | Code and documented contract |
| Return 200 for all failures | Broken protocol | Meaningful status |
| Return 202 for every timeout | False durable acceptance | Explicit uncertainty |
| Swallow consumer exception then ack | Lost event | Commit before ack |
| Infinite poison retries | Partition starvation | Quarantine and escalation |
| Reset checkpoint past gap | Missing projection | Explicit gap handling |
| Use stale balance fallback | Overspending | Authoritative state |
| Compensate unknown rail submission | Double payment or reversal | Verify first |
| Delete history to correct accounting | Audit violation | New correction journal |
| Use trace ID as request key | Wrong identity lifetime | Separate operation key |
| Expose fault switch in API | Abuse risk | Test-only injection |
| Assume global total proves correctness | Hidden per-account mismatch | Detailed reconciliation |
| Suppress diagnostics unintentionally | Blind incidents | Explicit .NET 10 policy |

## 09 — Testing and validation

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Valid transfer | One receipt, two postings, one outbox |
| T02 | Zero amount | 400 and no database call |
| T03 | Negative amount | Rejection without mutation |
| T04 | Above cap | Rejection |
| T05 | Same account | Rejection |
| T06 | Empty request key | Rejection |
| T07 | Invalid authentication | 401, no mutation |
| T08 | Missing tenant claim | 403 |
| T09 | Wrong source owner | Concealed 404 |
| T10 | Cross-tenant source | No data leak |
| T11 | Insufficient funds | 409, unchanged state |
| T12 | Same key same payload | Same transfer identity |
| T13 | Same key changed amount | 409 |
| T14 | Concurrent duplicate | One effect |
| T15 | Competing debits | No overdraft |
| T16 | Deadlock victim | Known rollback and bounded retry |
| T17 | Lock timeout | Owned transaction cleaned up |
| T18 | Rowversion conflict | Stale write rejected |
| T19 | Failure after debit | Complete rollback |
| T20 | Failure before commit | Complete rollback |
| T21 | Failure after commit | Receipt exists; replay stable |
| T22 | Disconnect before submission | No submitted operation |
| T23 | Disconnect after submission | Unknown or durable outcome verified |
| T24 | HTTP 503 then success | Bounded attempts |
| T25 | HTTP 400 | No retry |
| T26 | Open circuit | Calls rejected before downstream send |
| T27 | Unsafe HTTP method | No automatic retry |
| T28 | Request cancellation | Cooperative stop |
| T29 | Deadline | Distinct technical classification |
| T30 | WhenAll two faults | Both retained in task exception |
| T31 | WhenAll fault and cancellation | Faulted task |
| T32 | Exception wrapping | Original inner stack available |
| T33 | Problem Details | Stable code, status and media type |
| T34 | Localization | Stable code across cultures |
| T35 | Redaction | No SQL/PAN/token/stack in response |
| T36 | Response already started | No second response body |
| T37 | Duplicate event | One inbox and projection |
| T38 | Poison event | Quarantined with reason |
| T39 | Consumer commit then lost ack | Safe redelivery |
| T40 | Architecture references | Forbidden dependencies fail CI |
| T41 | Reconciliation | Zero fixture anomalies |
| T42 | Restore/failover drill | Writer fencing and reconciled receipts |

Property-based testing: generate valid minor-unit amounts and transfer sequences with deterministic seeds; assert balance nonnegativity, sum conservation, receipt uniqueness, signed posting correctness and replay idempotency. Generate malformed input and unauthorized tenant/actor combinations. For concurrent tests, synchronize starts using barriers and separate connections; assert invariants regardless of winner. Avoid flaky exact-duration assertions. Contract tests check error code catalog and backward compatibility, including unknown code fallback.

Chaos testing: use a disposable environment, define steady-state hypotheses (no partial posting, no duplicate receipt, bounded retry amplification), establish stop conditions, inject network latency/disconnects, SQL session termination, process crash and broker redelivery one at a time, then combine approved faults. Record fault timestamp, affected operation identities, actual committed evidence and recovery steps. Validate rollback and reconcile before resetting fixtures. Never execute destructive fault experiments in shared environments without approval.

## 10 — Production readiness checklist

- [ ] Error taxonomy owned, versioned and published.
- [ ] Expected rejection represented without losing business meaning.
- [ ] Unexpected faults preserve original cause.
- [ ] Transport-independent domain and application contracts.
- [ ] ASP.NET Core handler ordering verified.
- [ ] .NET 10 handled diagnostics policy verified.
- [ ] Problem Details media type/status/code contract tested.
- [ ] Localization preserves stable codes.
- [ ] No sensitive fields in public errors.
- [ ] Restricted diagnostic retention approved.
- [ ] Authentication and resource authorization independent of validation.
- [ ] Tenant identity derived from trusted claims.
- [ ] Database constraints enforce durable invariants.
- [ ] One transaction owner per unit of work.
- [ ] Stable idempotency key and canonical payload comparison.
- [ ] Unique receipt persisted atomically with business state.
- [ ] Unknown outcome explicitly represented.
- [ ] Authoritative receipt inquiry or safe replay available.
- [ ] Retry budget shared across layers.
- [ ] Deadlock and concurrency policies tested separately.
- [ ] Timeout and cancellation distinctions verified.
- [ ] Circuit breaker and admission thresholds measured.
- [ ] Fallback cannot fabricate success or authorize stale funds.
- [ ] Outbox/inbox and acknowledgement ordering verified.
- [ ] DLQ access, retention and replay procedure approved.
- [ ] Financial per-account reconciliation automated.
- [ ] External settlement reconciliation and compensation authorized.
- [ ] Trace propagation and metric cardinality controlled.
- [ ] Failure injection unavailable in production API.
- [ ] Multi-session tests pass on real SQL Server.
- [ ] Load and chaos exercises pass approved thresholds.
- [ ] Backup/restore and failover fencing rehearsed.
- [ ] Operational runbooks, alert owners and escalation paths assigned.
- [ ] Packages pinned to supported patched releases and scanned.

## 11 — Architecture Decision Record

**ADR-BE-012 — Selective Results, boundary exception translation and durable financial recovery**

Status: proposed. Context: banking APIs and background services need stable errors without obscuring technical faults, preserving privacy and preventing duplicate financial effects under retry. Decision: use typed Results for expected business rejection, exceptions for unexpected faults, transport-specific error mappers, standardized RFC 9457 codes, one retry owner, explicit unknown outcomes, durable receipts and inbox/outbox. Preserve stack and cause internally subject to redaction. Use SQL constraints and transaction ownership for authoritative state. Do not rely on framework exception handling for durable workflow recovery.

Alternatives: exception-only architecture (simple initial implementation, weak expected-outcome visibility); Result-only architecture (explicit flow, risk of masking faults); per-endpoint try/catch (localized but inconsistent); generic retry for all operations (unacceptable financial ambiguity). Consequences: maintain error catalog, adapters, recovery jobs and contract tests; added receipt storage and operational reconciliation; improved client behavior and recovery certainty. Revisit if protocol changes, retry safety changes, or measured error budget indicates new needs. Acceptance: all applicable checklist items, contract tests, multi-session scenarios and reconciliation pass. Owners: application architecture, payments domain, database and SRE teams (proposed roles, not assigned personnel).

Reusable ADR template: title/status/date; context and invariants; options; decision; trade-offs; failure and uncertainty semantics; security and retention; rollout/rollback; evidence and acceptance criteria; owners; revisit conditions.

## 12 — Official references and further reading

Microsoft references (first group verified through documentation search during authoring):

1. [ASP.NET Core error handling](https://learn.microsoft.com/aspnet/core/fundamentals/error-handling?view=aspnetcore-10.0)
2. [.NET 10 handled exception diagnostics change](https://learn.microsoft.com/aspnet/core/breaking-changes/10/exception-handler-diagnostics-suppressed)
3. [Handle errors in ASP.NET Core APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling-api?view=aspnetcore-10.0)
4. [.NET exception best practices](https://learn.microsoft.com/en-us/dotnet/standard/exceptions/best-practices-for-exceptions)
5. [C# exception handling statements](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/exception-handling-statements)
6. [Creating and throwing exceptions](https://learn.microsoft.com/en-us/dotnet/csharp/programming-guide/exceptions/creating-and-throwing-exceptions)
7. [Task cancellation](https://learn.microsoft.com/en-us/dotnet/standard/parallel-programming/task-cancellation)
8. [Task exception handling](https://learn.microsoft.com/en-us/dotnet/standard/asynchronous-programming-patterns/task-exception-handling)
9. [Task.WhenAll](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.task.whenall?view=net-10.0)
10. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
11. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
12. [EF Core concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/modeling/concurrency)
13. [.NET HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
14. [.NET resilience overview](https://learn.microsoft.com/en-us/dotnet/core/resilience/)
15. [gRPC retries](https://learn.microsoft.com/en-us/aspnet/core/grpc/retries?view=aspnetcore-10.0)

Additional official reading links (not independently opened in this authoring pass):

16. [gRPC error handling](https://learn.microsoft.com/en-us/aspnet/core/grpc/error-handling?view=aspnetcore-10.0)
17. [Azure Service Bus dead-letter queues](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues)
18. [Service Bus message transfers, locks and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement)
19. [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide)
20. [XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql)
21. [THROW](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/throw-transact-sql)
22. [SET XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql)
23. [SQL Server application locks](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
24. [ASP.NET Core localization](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/localization?view=aspnetcore-10.0)
25. [.NET distributed tracing instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing-instrumentation-walkthroughs)
26. [.NET logging](https://learn.microsoft.com/en-us/dotnet/core/extensions/logging)
27. [Data redaction in .NET](https://learn.microsoft.com/en-us/dotnet/core/extensions/data-redaction)
28. [Azure compensating transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
29. [Azure retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
30. [Azure circuit breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
31. [RFC 9457 — Problem Details for HTTP APIs](https://www.rfc-editor.org/rfc/rfc9457.html) (IETF normative reference).

**Verification status:** structure and code fences checked programmatically; C# snippets and SQL batches are unexecuted. No .NET SDK or SQL client was available in the authoring environment. Mermaid blocks are not render-tested. Core SQL/HTTP examples are educational; production identity configuration, deployment, real external settlement, broker integration, full diagnostic policy and durable reconciliation workflows are extension work. All performance numbers are illustrative; measurement cells intentionally blank.
