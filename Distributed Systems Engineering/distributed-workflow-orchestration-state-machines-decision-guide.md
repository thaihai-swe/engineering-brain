# Distributed Workflow Orchestration & State Machines — Decision Guide

**Phase 03 · Guide 14 | Enterprise Engineering Knowledge Base | ADR-DS-014**  
Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis. Synthetic SGD banking examples. Status: proposed architecture and teaching laboratories, not production-certified software.

Prerequisites: [Distributed transactions and Saga](distributed-transactions-saga-patterns-decision-guide.md), [Consensus and coordination](distributed-consensus-coordination-decision-guide.md), [Messaging](distributed-messaging-event-driven-architecture-decision-guide.md), [Idempotency and retry](distributed-idempotency-deduplication-retry-decision-guide.md), [Ordering and stream processing](distributed-ordering-stream-processing-decision-guide.md), [Application security](backend-application-security-decision-guide.md).

## 01 — Core principles and mental models

Durable execution is the ability to resume a logical process after process termination, host replacement or temporary dependency failure using persisted decisions and progress. It does not imply that arbitrary external side effects occur once. A workflow is a business lifecycle; a task is an execution unit; a message is a transport artifact; a transaction is an atomic storage operation. A workflow instance can last months while its workers execute for milliseconds at a time. Never hold a database transaction, thread, lock or HTTP connection for the duration of human approval.

| Term | Meaning | Banking example |
|---|---|---|
| Definition | Versioned transition rules | Payment V1 |
| Instance | Durable business execution identity | Payment P123 |
| State | Facts required to decide next step | AwaitingApproval |
| Command | Request to perform an action | ApprovePayment |
| Event | Immutable fact that occurred | PaymentApproved |
| Activity | Side-effecting unit executed outside deterministic decisions | Submit to payment rail |
| Signal | Asynchronous input to running instance | Verified callback |
| Query | Read-only inspection | Current status |
| Timer | Durable scheduled wake-up | Approval expiry |
| Compensation | New operation counteracting a prior effect | Release hold |
| Child workflow | Independently tracked subordinate execution | Compliance review |
| History | Ordered records supporting reconstruction | Approval, intent, confirmation |
| Snapshot | State at a known history position | State after event 50 |
| Fence | Monotonic ownership generation enforced by resource | Worker 42 supersedes 41 |

A finite state machine (FSM) is a set of states, input alphabet, initial state and transition function. A transition may be guarded and produce commands. An extended FSM includes data (amount, approver, provider reference). Hierarchical state machines organize nested states and shared rules: `Active.Waiting.Approval`, `Active.Waiting.Provider`, `Terminal.Captured`. Orthogonal regions represent parallel branches; they do not imply atomic execution across branches. A distributed state machine has durable state and independently executing actors; its correctness depends on the consistency model and ownership of each transition. A replicated state machine driven by consensus (Guide 04) is a different concept from a workflow composed of independent business transactions.

### Invariants before engine selection

- A payment identity is scoped by tenant and immutable instruction; repeated submission returns current durable state, not a second payment.
- Maker and checker are different authorized principals. Check roles at decision time, not just token issuance. Reapproval is required for material instruction changes.
- Available funds = book funds − held funds; never negative for the customer account in this model.
- Reserve, capture and release are separate authoritative local transactions. Exactly two signed postings per captured transfer; zero for an uncaptured transfer.
- Persist dispatch intent before calling external rail. An ambiguous external outcome retains the hold. Never cancel or compensate by assuming a timeout means failure.
- Provider reference remains stable across activities, attempts, worker restarts and workflow migrations. Verify finality and provider retention before retrying.
- State change, immutable history and integration intent are atomic. Every external consumer must independently deduplicate effects.
- A terminal workflow status is not evidence of settlement: reconcile original instruction, actual postings, external receipts and outstanding holds.

```mermaid
flowchart TD
 C[Customer command] --> A[Authorized API]
 A --> T[Authoritative SQL transaction]
 T --> W[Workflow state and history]
 T --> H[Funds hold or ledger]
 T --> O[Transactional outbox]
 W --> K[Durable worker claim]
 K --> R[Independent rail activity]
 R --> E[Verified outcome]
 E --> T
 O --> B[Broker]
 B --> I[Consumer inbox and effect]
 T --> Q[Independent reconciliation]
 R --> Q
```

### Orchestration versus choreography

Orchestration owns the next-step decision and durable progress. Choreography reacts to facts without one global process controller. A payment orchestrator can command reserve, risk assessment and settlement, while audit and reporting subscribe to facts independently. A central logical controller need not be a single physical process. Partition by workflow identity, use durable state, and distribute workers. Avoid a god orchestrator that owns all domains' data. Choreography makes cyclic dependencies and invisible progress easier to create; maintain correlation and explicit process ownership. Use local ACID where a single database can preserve the whole invariant; do not introduce an engine merely to sequence two local writes.

## 02 — Architecture and internal mechanisms

### 2.1 State machine semantics

Define transition table, guards, effects, actor, version and failure outcomes before writing workers. Distinguish commands from accepted facts; an illegal command must not become history. A query is read-only and might observe stale state unless documented otherwise. Serialize transitions by row lock, compare-and-set or engine-defined ordered history. Optimistic concurrency protects competing decisions; it cannot prevent a stale worker from making an external call unless the receiving resource participates in fencing or idempotency.

```mermaid
stateDiagram-v2
 [*] --> AwaitingApproval
 AwaitingApproval --> Reserved: independent checker approves + hold
 AwaitingApproval --> Released: reject / expire / cancel
 Reserved --> Released: cancel before dispatch
 Reserved --> Submitting: persist dispatch intent
 Submitting --> Unknown: uncertain response
 Submitting --> Confirmed: verified success
 Submitting --> Rejected: final refusal
 Unknown --> Unknown: bounded status retry
 Unknown --> Confirmed: verified success
 Unknown --> Rejected: definitive refusal
 Unknown --> Review: exhausted budget
 Submitting --> Review: exhausted budget
 Confirmed --> Captured: atomic posting
 Rejected --> Released: release hold
 Captured --> [*]
 Released --> [*]
```

Released before approval means no hold was created. Released after reservation means an existing hold was removed. Review is not terminal financial completion; it is a durable exception requiring authorized investigation. Suspended is best modeled as an orthogonal execution control flag, not a replacement for business state; suspension must not discard timers or provider facts. Stop new dispatch while allowing trusted outcome recording and reconciliation. Cancellation is a request with a distinct lifecycle, not a kill signal. After dispatch, a provider cancellation must be verified before releasing funds; if settlement is irreversible, use a separately authorized refund or reversal with its own operation identity.

| From | Input | Guard | To | Atomic local effect |
|---|---|---|---|---|
| AwaitingApproval | Approve | active checker ≠ maker, before deadline, funds | Reserved | hold funds, audit approval |
| AwaitingApproval | Reject/cancel/expire | authorized decision or durable deadline | Released | no hold |
| Reserved | Dispatch | current owner, version, fence | Submitting | record intent |
| Reserved | Cancel | authorized before intent | Released | release hold |
| Submitting/Unknown | Verified final success | trusted adapter, immutable reference | Confirmed | store evidence |
| Submitting/Unknown | Timeout | retry budget remains | Unknown | retain hold, set next due |
| Submitting/Unknown | Final rejection | evidence guarantees no future acceptance | Rejected | retain hold until release |
| Submitting/Unknown | Exhausted | explicit policy | Review | retain hold, alert |
| Confirmed | Capture | correct owner, existing hold | Captured | debit, credit, postings |
| Rejected | Release | correct owner, existing hold | Released | remove hold |

### 2.2 Deterministic replay and history

Event-sourced orchestration persists inputs and scheduled decisions. On replay, workflow code reconstructs state and reproduces the expected command sequence; previously recorded activity results are supplied rather than executing completed activities anew. An activity may nevertheless execute twice if its completion is not recorded. A deterministic reducer is a pure function of prior state, version and input. Replay of an accepted history differs from re-driving side effects: the former computes state; the latter issues commands and requires an explicit recovery policy. Temporal and Durable Functions require deterministic workflow/orchestrator code; direct wall-clock reads, arbitrary tasks, random values, network I/O and changing configuration inside replayed logic can break determinism. Use engine-provided time and recorded random/side-effect mechanisms where supported. Keep activity implementation separate. See [Temporal workflow definition](https://docs.temporal.io/workflow-definition) and [Durable orchestrator constraints](https://learn.microsoft.com/en-us/azure/azure-functions/durable/durable-functions-code-constraints).

```mermaid
sequenceDiagram
 participant E as Engine
 participant H as Durable history
 participant W as Workflow code
 participant A as Activity worker
 E->>H: Append workflow started
 E->>W: Execute decision
 W-->>E: Schedule stable activity ID
 E->>H: Persist scheduled activity
 E->>A: Deliver activity
 A->>A: Commit idempotent business effect
 A-->>E: Activity result
 E->>H: Persist completed activity
 Note over E,W: Worker crash and replacement
 E->>H: Read history
 E->>W: Replay recorded input and result
 W-->>E: Next deterministic command
```

A state-table orchestrator (the laboratory approach) persists current state and immutable transition records rather than implementing an engine's command-matching replay protocol. Rebuilding state from events proves a subset of deterministic behavior, not compatibility with engine event history. Snapshots store version, sequence, checksum and serialized state; retain required prior history until verified archival. Long histories increase replay latency and storage. Continue-as-new or engine-specific rollover starts a fresh execution history while carrying stable business identity, pending obligations and deduplication context. Do not discard outstanding signals or uncompleted activities. Store history references rather than PANs, secrets or large documents. Immutable events may require tokenization and a separately governed data-retention strategy.

### 2.3 Commands, signals, external events, timers and queries

Signals and callbacks are delivered asynchronously and may arrive early, late, duplicated or after terminal state. Authenticate the sender, validate schema, bind provider reference and persist an inbox identity with exact payload before acknowledging. A duplicate with different payload is a conflict, not a harmless retry. Reject invalid transitions, quarantine conflicting facts and preserve evidence. Engine query handlers should not mutate state. A synchronous update API (where supported) is still distinct from a financial commit. Return 202 only after durable acceptance, include a status resource, and make status reads authorization-aware.

Durable timers store a due time and identity; workers claim due jobs after restart. A timer is not a precision alarm: scheduling delay, outages and clock uncertainty matter. Decide expiry using authoritative time at the transition lock, not the time a worker first saw the event. For approval racing expiry, policy: approve strictly before deadline; expiry at or after deadline. If approval has already committed, expiry is a no-op. Duplicate timer wake-ups must be harmless. Use UTC for instants; business calendars and timezone versioning for settlement schedules. Persist the chosen business date and cut-off, not a recalculation from changed calendar configuration. For workflow engines use native durable timers, cancel losing timer tasks where required, and avoid `Task.Delay` inside replayed code unless explicitly supported.

```mermaid
sequenceDiagram
 participant M as Maker
 participant S as SQL authority
 participant C as Checker
 participant T as Timer worker
 M->>S: Create immutable instruction
 par Competing commands
 C->>S: Approve before deadline
 and
 T->>S: Expire at or after deadline
 end
 Note over S: Serialize same workflow row; recheck time and state
 S-->>C: Approved or conflict
 S-->>T: Expired or no-op
```

### 2.4 Parallelism, fan-out/fan-in and child workflows

Parallel risk, sanctions and fraud checks should have stable branch IDs (payment, definition version, step, branch). Persist each result; fan-in uses expected membership, terminal outcome policy and a durable join guard. `Task.WhenAll` alone is not a durable join; engines record scheduling and completion. Decide all-success, all-complete, first-success or quorum semantics explicitly. A mandatory sanctions check cannot be bypassed by quorum. Cancellation of a losing branch is advisory; reconcile any effects. Child workflows require stable business keys and explicit parent-close policy, retry semantics and result handling. A parent crash must not create a second child. Limit fan-out by worker/task queue capacity, size and age of history. Use a window of concurrent children for batch settlement; a batch manifest freezes membership, expected totals and per-child identities. Complete batch only after reconciling its children, not merely after scheduling them.

```mermaid
flowchart LR
 P[Payment approved] --> R[Risk check]
 P --> S[Sanctions check]
 P --> F[Fraud check]
 R --> J{Durable join}
 S --> J
 F --> J
 J -->|All mandatory passed| I[Persist dispatch intent]
 J -->|Rejected or uncertain| H[Hold or review]
```

### 2.5 Durable retries and resource ownership

Activity timeouts: schedule-to-start (queue delay), start-to-close (attempt bound), schedule-to-close (overall activity lifetime), heartbeat (long-running progress). Product names and availability differ. A heartbeat can support progress recovery but is not proof a side effect did not happen. Persist attempt count, retry classification, next due time and business deadline; use capped exponential backoff with jitter recorded or supplied by engine. One retry owner per layer. An activity retry uses same logical identity; new compensation uses a new identity linked to original. A durable queue is the source of obligations; local Channels are only execution buffers. Backpressure limits claims, not persistence of already accepted obligations. Reserve settlement capacity independently of incoming API traffic.

Lease claims use database authority time and monotonically increasing fence per instance. Worker does external I/O outside SQL transactions. Before recording a result, resource validates owner, fence, current state, expected revision and lease expiry atomically. A stale worker can still reach provider; stable provider idempotency prevents duplicate effects. Fencing cannot be assumed to survive lossy database restore: independent recovery epoch and exclusive old-owner isolation are required. See Guide 04 and Guide 12.

### 2.6 Engine internals and product trade-offs

**Temporal.** Durable event history, workflow tasks, activity tasks, task queues, SDK deterministic runner, signals, queries, updates, timers, children and continue-as-new. Workers poll task queues; server maintains execution state and history. Activity result commit can be lost, so idempotent activities are essential. Configure activity and workflow timeouts individually. Use replay tests and supported worker/workflow versioning; don't change the sequence of scheduled commands for active histories arbitrarily. Separate namespace, task queue and business tenant concerns. See [Workflow definition](https://docs.temporal.io/workflow-definition), [Activities](https://docs.temporal.io/activity-definition), [Retry policies](https://docs.temporal.io/encyclopedia/retry-policies).

**Azure Durable Functions.** Client starts orchestration, orchestrator coordinates activities/sub-orchestrations, external events wake it, durable timers schedule progress. Task hub and storage provider govern persistence and throughput. Isolated worker uses `TaskOrchestrationContext`; use its time, durable task APIs and replay-safe logger. Built-in orchestration versioning depends on runtime/package versions; side-by-side names or task hubs remain valid strategies. Do not assume every hosting plan or binding supports .NET 10 merely because .NET 10 is the application baseline; validate supported Functions runtime and extension combination. See [Versioning](https://learn.microsoft.com/en-us/azure/durable-task/durable-functions/durable-functions-versioning), [External events](https://learn.microsoft.com/en-us/azure/durable-task/common/durable-task-external-events).

**Dapr Workflow.** Sidecar/runtime exposes workflow capabilities through SDK, executes durable workflow and activity logic using configured compatible state storage. Separate Dapr pub/sub and service invocation semantics from workflow execution guarantees. Configure state store support, namespace boundaries, sidecar lifecycle, resiliency and versioned workflow names. Pin compatible Dapr runtime and SDK; input/output schema migration is separate from deterministic code patching. See [Workflow versioning](https://docs.dapr.io/developing-applications/building-blocks/workflow/workflow-versioning/).

**Camunda 8.** BPMN models executable process definitions: start/end events, service tasks, user tasks, exclusive/parallel gateways, boundary timers/errors, message correlation, subprocesses and call activities. Zeebe partitions process execution and activates jobs for workers; activation timeout can cause duplicate execution. Workers complete/fail jobs and report BPMN errors for modeled business exceptions. Human tasks require actual identity/role policy; assignment alone is insufficient for financial authorization. Incident resolution and process instance migration are operator actions subject to supported mapping constraints. See [Job workers](https://docs.camunda.io/docs/components/concepts/job-workers/) and [Instance migration](https://docs.camunda.io/docs/components/concepts/process-instance-migration/). BPMN compensation handlers do not roll back arbitrary external side effects.

### 2.7 Workflow versioning and migration

Version workflow definition, activity input/output schemas, business policy, state projection and event envelope independently. Retain V1 worker/rules while V1 instances remain. Start V2 explicitly; do not silently interpret old histories with new transition rules. Changes to activity ordering, branch conditions or timers may make replay nondeterministic. Engine-supported patching can branch at recorded markers; side-by-side deployment reduces ambiguity. For explicit state-table migration: quiesce dispatch, fence current worker, read state and complete history, verify safe transition point, map fields, persist migration event with old/new version and audit, resume new owner. Never change payment or provider reference. In-flight provider calls cannot be erased by migration. Run historical replay fixtures before release and preserve rollback worker compatibility. If irreversible schema transformation occurred, rollback becomes a governed forward migration. Camunda migration must map supported active elements; do not assume arbitrary process modifications are valid.

```mermaid
flowchart TD
 V1[Definition V1 instances] --> W1[V1 compatible workers]
 N[New instances] --> V2[Definition V2]
 V2 --> W2[V2 workers]
 V1 --> M{Safe migration point?}
 M -->|No| W1
 M -->|Yes| F[Fence and verify history]
 F --> A[Atomic version change + audit]
 A --> W2
```

## 03 — Capability comparison matrices

| Capability | SQL state table | Temporal | Durable Functions | Dapr Workflow | Camunda 8 |
|---|---|---|---|---|---|
| Primary abstraction | Explicit transitions | Code/history | Code/orchestration | Code/workflow | BPMN process |
| Replay | Custom reducer | SDK deterministic | Runtime deterministic | SDK/runtime deterministic | Engine state/event processing |
| Timers | Due-time query | Native | Native | Native | BPMN timer |
| Human tasks | Custom UI/authorization | Signals + custom UI | External events + custom UI | External events + custom UI | BPMN user tasks + authorization |
| Activity delivery | Custom lease | Retriable activity | Retriable activity | Retriable activity | Job activation |
| Migration | Explicit version CAS | Supported versioning | Versioning / side-by-side | Named versions / patches | Supported element mapping |
| Operational cost | Own scheduler/recovery | Hosted or self-managed | Managed Azure ecosystem | Dapr infrastructure | Hosted or self-managed |
| Best fit | Narrow SQL-owned lifecycle | Complex code-first execution | Azure event-driven workflow | Dapr-based services | Business process visibility |

| Pattern | Use | Avoid when |
|---|---|---|
| Local ACID | Single authority and short operation | Human/external waits |
| FSM + SQL | Small explicit lifecycle | Many complex parallel workflows exceed team capacity |
| Saga orchestration | Cross-service compensation and recovery | Simple independent notification |
| Choreography | Decoupled reactions | Global progress must be tracked without owner |
| BPMN | Human approvals, business process modeling | Pure local domain rule |
| Event-sourced execution | Reconstruct long-running progress | Unbounded history without archival policy |
| Durable queue | Independent jobs | Implicit graph with hidden dependencies |
| Consensus | Shared authoritative order | Treating it as external payment rollback |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Business process] --> B{Single local ACID boundary?}
 B -->|Yes| C[Local transaction]
 B -->|No| D{Long waits or multiple dependencies?}
 D -->|No| E[Simple durable job or message]
 D -->|Yes| F{Explicit human process model needed?}
 F -->|Yes| G[Evaluate BPMN engine]
 F -->|No| H{Complex replay and parallel branches?}
 H -->|Yes| I[Evaluate durable code-first engine]
 H -->|No| J[SQL state machine may suffice]
 G --> K[Prove external effect idempotency]
 I --> K
 J --> K
 E --> K
```

Selection criteria: business invariant owner, expected concurrent instances, history growth, human approval duration, retry horizon, cancellation semantics, external provider contract, supported hosting and SDK, operational skills, data residency, audit retention, migration capability, task queue isolation and cost. Require evidence from fault tests rather than feature checkboxes. Prefer a supported workflow engine over custom engine development when scheduling, history, replay, migrations or visibility become complex. The SQL lab illustrates mechanisms; it is not a recommendation to build a generic workflow platform.

## 05 — Integrated implementation laboratories

### Lab A — Environment, pure reducer and replay

Use a disposable SQL Server instance, Redis and .NET 10 SDK. No real payment credentials or production data. On macOS ARM, use a supported remote x64 SQL Server test host if the local image is unsupported; check vendor platform support rather than assuming emulation is production-safe. SQL scripts run on fresh databases. Set connection strings through user secrets or environment variables, not source control. The example APIs below bind loopback and use a fixed synthetic tenant; they are not production authentication examples.

```bash
dotnet new sln -n WorkflowLab
dotnet new classlib -n Rules -f net10.0
dotnet new web -n Node -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Rules Node Tests
dotnet add Node reference Rules
dotnet add Tests reference Rules
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Node package StackExchange.Redis
dotnet add Node package Microsoft.Extensions.Http.Resilience
```

Pin resolved compatible package versions and commit lock files after restore in your actual environment. The following reducer demonstrates replay of accepted facts; SQL enforces stronger actor, hold and lease guards. Domain time is part of the accepted fact, not retrieved from the local system during replay.

```csharp
namespace Rules;
public enum Stage { AwaitingApproval, Reserved, Submitting, Unknown,
    Confirmed, Rejected, Captured, Released, Review }
public sealed record Fact(long Revision, string Kind, DateTimeOffset At);
public sealed record Snapshot(long Revision, Stage Stage);
public static class Reducer
{
    public static Snapshot Apply(Snapshot s, Fact f)
    {
        if (f.Revision != checked(s.Revision + 1))
            throw new InvalidOperationException("History gap");
        var next = (s.Stage, f.Kind) switch
        {
            (Stage.AwaitingApproval, "Reserved") => Stage.Reserved,
            (Stage.AwaitingApproval, "Released") => Stage.Released,
            (Stage.Reserved, "Released") => Stage.Released,
            (Stage.Reserved, "Submitting") => Stage.Submitting,
            (Stage.Submitting or Stage.Unknown, "Unknown") => Stage.Unknown,
            (Stage.Submitting or Stage.Unknown, "Confirmed") => Stage.Confirmed,
            (Stage.Submitting or Stage.Unknown, "Rejected") => Stage.Rejected,
            (Stage.Submitting or Stage.Unknown, "Review") => Stage.Review,
            (Stage.Confirmed, "Captured") => Stage.Captured,
            (Stage.Rejected, "Released") => Stage.Released,
            _ => throw new InvalidOperationException("Illegal history")
        };
        return new(f.Revision, next);
    }
    public static Snapshot Replay(IEnumerable<Fact> history) =>
        history.Aggregate(new Snapshot(1, Stage.AwaitingApproval), Apply);
}
```

Start event revision 1 is validated separately by the history reader. Do not sort corrupt history to conceal duplicate/gap errors; read authoritative sequence and validate the start record, exact payload and version. A true event-sourced reducer must also reconstruct all data and policy decisions; this teaching reducer reconstructs lifecycle only.

### Lab B — SQL durable workflow, maker-checker and hold

Use integer minor units; fixed accounts 1 (customer) and 2 (clearing) and two fixed principals. Production needs tenant-aware account entitlements, real authentication, immutable audit records, currency and limits. The SQL procedures own transactions, no ambient transaction or implicit transactions. All writes to payment state use the procedures; callers are trusted service identities, not raw client parameters. Script is self-contained for one isolated database.

```sql
CREATE DATABASE WorkflowDecisionLab;
GO
ALTER DATABASE WorkflowDecisionLab SET COMPATIBILITY_LEVEL=160;
GO
USE WorkflowDecisionLab;
GO
CREATE TABLE dbo.Member(TenantId int NOT NULL, ActorId int NOT NULL,
 CanMake bit NOT NULL,CanCheck bit NOT NULL,Active bit NOT NULL,
 PRIMARY KEY(TenantId,ActorId));
INSERT dbo.Member VALUES(1,10,1,0,1),(1,20,0,1,1),(1,30,1,1,1);
CREATE TABLE dbo.Account(TenantId int NOT NULL,AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL,BookMinor bigint NOT NULL,HeldMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,AccountId),CHECK(HeldMinor>=0 AND BookMinor>=HeldMinor));
INSERT dbo.Account VALUES(1,1,100000,100000,0),(1,2,50000,50000,0);
CREATE TABLE dbo.Payment(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Maker int NOT NULL,Checker int NULL,AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 100000000),
 State varchar(20) NOT NULL CHECK(State IN ('AwaitingApproval','Reserved','Submitting','Unknown','Confirmed','Rejected','Captured','Released','Review')),
 Revision bigint NOT NULL,DefinitionVersion int NOT NULL,ApprovalDue datetime2 NOT NULL,
 DueUtc datetime2 NOT NULL,Owner uniqueidentifier NULL,Fence bigint NOT NULL DEFAULT 0,
 LeaseUntil datetime2 NULL,DispatchAttempts int NOT NULL DEFAULT 0,Evidence nvarchar(200) NULL,
 PRIMARY KEY(TenantId,PaymentId),CHECK(Checker IS NULL OR Checker<>Maker),
 FOREIGN KEY(TenantId,Maker) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,Checker) REFERENCES dbo.Member(TenantId,ActorId));
CREATE TABLE dbo.History(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(20) NOT NULL,ActorId int NULL,
 RecordedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(), Evidence nvarchar(200) NULL,
 DefinitionVersion int NOT NULL,
 PRIMARY KEY(TenantId,PaymentId,Revision),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId));
CREATE TABLE dbo.Posting(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 AccountId int NOT NULL,SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,PaymentId,AccountId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(EventId uniqueidentifier NOT NULL DEFAULT NEWID() PRIMARY KEY,
 TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,Revision bigint NOT NULL,
 Kind varchar(20) NOT NULL,AmountMinor bigint NOT NULL,CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL,Owner uniqueidentifier NULL,Fence bigint NOT NULL DEFAULT 0,LeaseUntil datetime2 NULL,
 UNIQUE(TenantId,PaymentId,Revision),FOREIGN KEY(TenantId,PaymentId,Revision) REFERENCES dbo.History(TenantId,PaymentId,Revision));
CREATE INDEX IX_Payment_Due ON dbo.Payment(State,DueUtc,LeaseUntil);
GO
-- Internal helper; grant no direct execute to public application roles.
CREATE OR ALTER PROC dbo.AppendFact @TenantId int,@PaymentId uniqueidentifier,@ActorId int=NULL
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 THROW 51000,'Requires transaction',1;
 INSERT dbo.History(TenantId,PaymentId,Revision,Kind,ActorId,Evidence,DefinitionVersion)
 SELECT TenantId,PaymentId,Revision,State,@ActorId,Evidence,DefinitionVersion
 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 INSERT dbo.Outbox(TenantId,PaymentId,Revision,Kind,AmountMinor)
 SELECT TenantId,PaymentId,Revision,State,AmountMinor FROM dbo.Payment
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
END;
GO
CREATE OR ALTER PROC dbo.CreatePayment @TenantId int,@PaymentId uniqueidentifier,@Maker int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @TenantId IS NULL OR @TenantId<>1 OR @PaymentId IS NULL OR @Maker IS NULL OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 100000000 THROW 51001,'Invalid input',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND ActorId=@Maker AND Active=1 AND CanMake=1) THROW 51003,'Unauthorized',1;
 DECLARE @old bigint,@oldMaker int;
 SELECT @old=AmountMinor,@oldMaker=Maker FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @old IS NOT NULL
 BEGIN
 IF @old<>@AmountMinor OR @oldMaker<>@Maker THROW 51002,'Identity conflict',1;
 COMMIT; RETURN;
 END;
 DECLARE @due datetime2=DATEADD(minute,10,SYSUTCDATETIME());
 INSERT dbo.Payment(TenantId,PaymentId,Maker,AmountMinor,State,Revision,DefinitionVersion,ApprovalDue,DueUtc)
 VALUES(@TenantId,@PaymentId,@Maker,@AmountMinor,'AwaitingApproval',1,1,@due,@due);
 EXEC dbo.AppendFact @TenantId,@PaymentId,@Maker;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROC dbo.Approve @TenantId int,@PaymentId uniqueidentifier,@Checker int,@ExpectedRevision bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Checker IS NULL OR @ExpectedRevision IS NULL THROW 51001,'Invalid input',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND ActorId=@Checker AND Active=1 AND CanCheck=1) THROW 51003,'Unauthorized',1;
 DECLARE @state varchar(20),@maker int,@oldChecker int,@amount bigint,@rev bigint,@due datetime2;
 SELECT @state=State,@maker=Maker,@oldChecker=Checker,@amount=AmountMinor,@rev=Revision,@due=ApprovalDue
 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @state IS NULL OR @maker=@Checker THROW 51003,'Unauthorized',1;
 -- Idempotent approval acknowledgement even if later workflow steps completed.
 IF @oldChecker=@Checker BEGIN COMMIT; RETURN; END;
 IF @state<>'AwaitingApproval' OR @rev<>@ExpectedRevision OR @due<=SYSUTCDATETIME() THROW 51004,'State conflict',1;
 UPDATE dbo.Account SET HeldMinor=HeldMinor+@amount WHERE TenantId=@TenantId AND AccountId=1 AND BookMinor-HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
 UPDATE dbo.Payment SET Checker=@Checker,State='Reserved',Revision=Revision+1,DueUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 EXEC dbo.AppendFact @TenantId,@PaymentId,@Checker;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
-- Timer or maker cancellation. Timer is a trusted internal command, never a public flag.
CREATE OR ALTER PROC dbo.CancelOrExpire @TenantId int,@PaymentId uniqueidentifier,@Maker int=NULL,@Timer bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 BEGIN TRY BEGIN TRAN;
 IF @Timer=0 AND NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND ActorId=@Maker AND Active=1 AND CanMake=1) THROW 51003,'Unauthorized',1;
 DECLARE @state varchar(20),@m int,@due datetime2,@amount bigint;
 SELECT @state=State,@m=Maker,@due=ApprovalDue,@amount=AmountMinor FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @state IS NULL THROW 51004,'Missing',1;
 IF @Timer=1 AND (@state<>'AwaitingApproval' OR @due>SYSUTCDATETIME()) BEGIN COMMIT; RETURN; END;
 IF @Timer IS NULL OR (@Timer=0 AND (@Maker IS NULL OR @Maker<>@m)) THROW 51003,'Unauthorized',1;
 IF @state='Released' BEGIN COMMIT; RETURN; END;
 IF @state NOT IN ('AwaitingApproval','Reserved') THROW 51004,'Cannot cancel after dispatch',1;
 IF @state='Reserved'
 BEGIN
 UPDATE dbo.Account SET HeldMinor=HeldMinor-@amount WHERE TenantId=@TenantId AND AccountId=1 AND HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Hold discrepancy',1;
 END;
 UPDATE dbo.Payment SET State='Released',Revision=Revision+1,Owner=NULL,LeaseUntil=NULL WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 EXEC dbo.AppendFact @TenantId,@PaymentId,@Maker;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Approval is the atomic reservation point. A failed funds check leaves the instruction awaiting approval and may be retried before expiry; define sticky rejection policy separately. Checker rejection is modeled as a distinct authorized command in the target transition table; this core implements maker cancellation and timer expiry only. Production grants must separate maker, checker, timer and worker procedure access and derive identity from authentication; `@Timer` must not be client-controlled. Authorization uses role membership, not individual account entitlements; fixed account universe deliberately simplifies the lab. Approval retries return current status, not an immutable HTTP response. Avoid exposing membership or payment existence to unauthorized callers.

### Lab C — Fenced workers, durable retry and atomic capture

Claim one due instance. The worker must use a unique owner per process incarnation and retain the returned revision and fence. A claim of Submitting/Unknown increments dispatch attempts even if the worker crashes before calling the rail; this conservative accounting avoids infinite crash loops. A separate claim on Reserved persists dispatch intent before any rail call. No call is made directly from Reserved. On exhaustion, transition to Review, retaining the hold. For simplicity, claims and transitions use fixed 30-second leases; long-running activities need renewable leases, bounded provider calls and a distinct heartbeat protocol.

```sql
CREATE OR ALTER PROC dbo.Claim @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Owner IS NULL THROW 51001,'Invalid owner',1;
 ;WITH candidate AS (
 SELECT TOP(1) * FROM dbo.Payment WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE State IN ('Reserved','Submitting','Unknown','Confirmed','Rejected')
 AND DueUtc<=SYSUTCDATETIME() AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
 ORDER BY DueUtc,PaymentId)
 UPDATE candidate SET Owner=@Owner,Fence=Fence+1,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME()),
 DispatchAttempts=DispatchAttempts+CASE WHEN State IN ('Submitting','Unknown') AND DispatchAttempts<6 THEN 1 ELSE 0 END
 OUTPUT inserted.PaymentId,inserted.State,inserted.Revision,inserted.Fence,inserted.AmountMinor,inserted.DispatchAttempts;
END;
GO
CREATE OR ALTER PROC dbo.Transition
 @PaymentId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@Revision bigint,
 @Next varchar(20),@Evidence nvarchar(200)=NULL,@DelaySeconds int=0,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Owner IS NULL OR @Fence IS NULL OR @Revision IS NULL OR @Next IS NULL OR @DelaySeconds IS NULL OR @DelaySeconds NOT BETWEEN 0 AND 3600 THROW 51001,'Invalid transition',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @state varchar(20),@actualOwner uniqueidentifier,@actualFence bigint,@rev bigint,@until datetime2,@amount bigint,@attempt int;
 SELECT @state=State,@actualOwner=Owner,@actualFence=Fence,@rev=Revision,@until=LeaseUntil,@amount=AmountMinor,@attempt=DispatchAttempts
 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=1 AND PaymentId=@PaymentId;
 IF @state IS NULL OR @actualOwner IS NULL OR @actualOwner<>@Owner OR @actualFence<>@Fence OR @rev<>@Revision OR @until IS NULL OR @until<=SYSUTCDATETIME() THROW 51007,'Stale claim',1;
 IF NOT ((@state='Reserved' AND @Next='Submitting') OR
 (@state IN ('Submitting','Unknown') AND @Next IN ('Confirmed','Rejected','Unknown','Review')) OR
 (@state='Confirmed' AND @Next='Captured') OR (@state='Rejected' AND @Next='Released')) THROW 51004,'Illegal transition',1;
 IF @Next IN ('Confirmed','Rejected') AND NULLIF(@Evidence,'') IS NULL THROW 51008,'Evidence required',1;
 IF @Next='Unknown' AND @attempt>=6 THROW 51004,'Review required',1;
 IF @Next='Captured'
 BEGIN
 UPDATE dbo.Account SET BookMinor=BookMinor-@amount,HeldMinor=HeldMinor-@amount WHERE TenantId=1 AND AccountId=1 AND HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Hold discrepancy',1;
 IF @InjectFailure=1 THROW 51009,'Injected rollback',1;
 UPDATE dbo.Account SET BookMinor=BookMinor+@amount WHERE TenantId=1 AND AccountId=2;
 IF @@ROWCOUNT<>1 THROW 51006,'Clearing missing',1;
 INSERT dbo.Posting VALUES(1,@PaymentId,1,-@amount),(1,@PaymentId,2,@amount);
 END;
 IF @Next='Released'
 BEGIN
 UPDATE dbo.Account SET HeldMinor=HeldMinor-@amount WHERE TenantId=1 AND AccountId=1 AND HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Hold discrepancy',1;
 END;
 UPDATE dbo.Payment SET State=@Next,Revision=Revision+1,Evidence=COALESCE(@Evidence,Evidence),
 DueUtc=DATEADD(second,@DelaySeconds,SYSUTCDATETIME()),Owner=NULL,LeaseUntil=NULL
 WHERE TenantId=1 AND PaymentId=@PaymentId;
 EXEC dbo.AppendFact 1,@PaymentId;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Evidence is supplied by a trusted adapter that validates the provider response. Merely passing a nonempty string is not cryptographic verification; production must validate provider identity, signature, immutable reference, amount, currency and finality. The lab uses permanent provider idempotency and a bounded retry count; after the sixth dispatch claim, the worker may choose Review without a final network call. Never add a timeout-based release transition. Local capture/release failures can leave the state Confirmed/Rejected until retry or operator intervention; alert on age and classify persistent failures. Real recovery epochs must be enforced outside a restored database; the local fence only protects a single non-regressing authority.

### Lab D — Independent settlement simulator and unknown outcomes

Use a separate database and independent connection. A real external rail can acknowledge acceptance rather than final settlement; this simulator intentionally returns immutable final results. It has no real external side effects. The same provider reference is permanently bound to amount. A threshold determines deterministic success/rejection for testing. Querying an absent reference returns no receipt, not proof that a concurrent submission cannot later commit.

```sql
CREATE DATABASE WorkflowRailLab;
GO
USE WorkflowRailLab;
GO
CREATE TABLE dbo.RailReceipt(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),Outcome varchar(20) NOT NULL CHECK(Outcome IN ('Confirmed','Rejected')),
 PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.Submit @TenantId int,@PaymentId uniqueidentifier,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51100,'Transaction owner required',1;
 IF @TenantId<>1 OR @TenantId IS NULL OR @PaymentId IS NULL OR @AmountMinor IS NULL OR @AmountMinor<=0 THROW 51101,'Invalid',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @old bigint;
 SELECT @old=AmountMinor FROM dbo.RailReceipt WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @old IS NULL INSERT dbo.RailReceipt VALUES(@TenantId,@PaymentId,@AmountMinor,CASE WHEN @AmountMinor<=90000 THEN 'Confirmed' ELSE 'Rejected' END);
 ELSE IF @old<>@AmountMinor THROW 51102,'Identity conflict',1;
 COMMIT;
 SELECT Outcome FROM dbo.RailReceipt WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

A rail crash after COMMIT but before returning the result is indistinguishable from a timeout before dispatch to the caller. The recovery worker repeats the original reference under this simulator's permanent deduplication contract. Production should prefer status verification; if provider idempotency expires or finality is uncertain, stop automatic resubmission and escalate. Record raw evidence in protected storage and persist a reference/digest in the workflow history. An independent callback can be persisted by inbox before dispatching the state transition; the core uses polling/replay rather than implementing the callback server.

```mermaid
sequenceDiagram
 participant W as Worker A
 participant S as Workflow DB
 participant R as Rail DB
 participant B as Worker B
 W->>S: Persist Submitting
 W->>R: Submit stable reference
 R->>R: Commit receipt
 Note over W,R: Acknowledgement lost
 W->>S: Unknown if lease still valid
 B->>S: Claim higher fence
 B->>R: Repeat original reference
 R-->>B: Existing final receipt
 B->>S: Confirm then capture atomically
 W->>S: Old fence rejected
```

### Lab E — ASP.NET Core, EF Core, durable worker and scheduling

The following core program illustrates the API and worker in the same host for convenience; production deploys them independently. Run two loopback nodes with different ports and a shared core connection string. Fixed synthetic maker 10 and checker 20 are route-specific identities, not authentication; anyone with access can act as either. Never bind publicly. Use real JWT validation and derive actor/tenant from authenticated identity, then revalidate membership in SQL. SqlClient procedure calls own transactions; EF is used only for read models. No automatic retry of arbitrary SQL commands; durable retries are driven by state. All commands use typed parameters via the helper (size for strings). `Rail` points to independent database. The worker uses a fresh connection per call and does not retain a DbContext across iterations.

```csharp
// Node/Program.cs
using System.Data;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
var b = WebApplication.CreateBuilder(args);
var core = b.Configuration.GetConnectionString("Core") ?? throw new Exception("Core required");
var rail = b.Configuration.GetConnectionString("Rail") ?? throw new Exception("Rail required");
b.Services.AddSingleton(new Store(core, rail));
b.Services.AddDbContext<ReadDb>(o => o.UseSqlServer(core));
b.Services.AddHostedService<Worker>();
b.Services.AddProblemDetails();
var app = b.Build();
app.UseExceptionHandler();
app.Use(async (ctx, next) => { ctx.Response.Headers.CacheControl = "no-store"; await next(ctx); });
app.MapPost("/payments/{id:guid}", async (Guid id, Instruction req, Store store, CancellationToken ct) =>
{
    if (id == Guid.Empty || req.AmountMinor is < 1 or > 100000000) return Results.BadRequest();
    try { await store.Exec("dbo.CreatePayment", ct, Store.P("@TenantId",1), Store.P("@PaymentId",id), Store.P("@Maker",10), Store.P("@AmountMinor",req.AmountMinor));
        return Results.Accepted($"/payments/{id}",new {id}); }
    catch(SqlException e) { return Error(e); }
});
app.MapPost("/payments/{id:guid}/approve", async (Guid id, Approval req, Store store, CancellationToken ct) =>
{
    if(req.Revision<1) return Results.BadRequest();
    try { await store.Exec("dbo.Approve",ct,Store.P("@TenantId",1),Store.P("@PaymentId",id),Store.P("@Checker",20),Store.P("@ExpectedRevision",req.Revision)); return Results.Accepted($"/payments/{id}"); }
    catch(SqlException e) { return Error(e); }
});
app.MapPost("/payments/{id:guid}/cancel", async (Guid id, Store store, CancellationToken ct) =>
{
    try { await store.Exec("dbo.CancelOrExpire",ct,Store.P("@TenantId",1),Store.P("@PaymentId",id),Store.P("@Maker",10)); return Results.Accepted($"/payments/{id}"); }
    catch(SqlException e) { return Error(e); }
});
app.MapGet("/payments/{id:guid}", async (Guid id, ReadDb db, CancellationToken ct) =>
{
    var p=await db.Payments.AsNoTracking().Where(p=>p.TenantId==1 && p.PaymentId==id)
        .Select(p=>new {p.PaymentId,p.State,p.Revision,p.AmountMinor,p.ApprovalDue,p.DefinitionVersion}).SingleOrDefaultAsync(ct);
    return p is null ? Results.NotFound() : Results.Ok(p);
});
app.Run(b.Configuration["LabUrl"] ?? "http://127.0.0.1:5081");
static IResult Error(SqlException e)=>e.Number switch
{
    51001=>Results.BadRequest(),51003=>Results.StatusCode(403),
    51002 or 51004 or 51005=>Results.Conflict(new {code="instruction_conflict"}),
    _=>Results.Problem(statusCode:503,title:"Outcome may be unknown; verify original identity")
};
record Instruction(long AmountMinor);
record Approval(long Revision);
public sealed class PaymentRow
{
    public int TenantId {get;set;}
    public Guid PaymentId {get;set;}
    public string State {get;set;}="";
    public long Revision {get;set;}
    public long AmountMinor {get;set;}
    public DateTime ApprovalDue {get;set;}
    public int DefinitionVersion {get;set;}
}
public sealed class ReadDb(DbContextOptions<ReadDb> options):DbContext(options)
{
    public DbSet<PaymentRow> Payments=>Set<PaymentRow>();
    protected override void OnModelCreating(ModelBuilder m)=>m.Entity<PaymentRow>().ToTable("Payment").HasKey(x=>new{x.TenantId,x.PaymentId});
}
public sealed record Claim(Guid Id,string State,long Revision,long Fence,long Amount,int Attempts);
public sealed class Store(string core,string rail)
{
    public static SqlParameter P(string name,object value)=>value switch
    {
        int x=>new(name,SqlDbType.Int){Value=x},
        long x=>new(name,SqlDbType.BigInt){Value=x},
        Guid x=>new(name,SqlDbType.UniqueIdentifier){Value=x},
        bool x=>new(name,SqlDbType.Bit){Value=x},
        string x=>new(name,SqlDbType.NVarChar,200){Value=x},
        _=>throw new ArgumentException("Unsupported parameter")
    };
    static SqlCommand Cmd(SqlConnection cn,string proc,SqlParameter[] args)
    {
        var cmd=new SqlCommand(proc,cn){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        cmd.Parameters.AddRange(args);return cmd;
    }
    public async Task Exec(string proc,CancellationToken ct,params SqlParameter[] args)
    {
        await using var cn=new SqlConnection(core);await cn.OpenAsync(ct);
        await using var cmd=Cmd(cn,proc,args);await cmd.ExecuteNonQueryAsync(ct);
    }
    public async Task<Claim?> ClaimNext(Guid owner,CancellationToken ct)
    {
        await using var cn=new SqlConnection(core);await cn.OpenAsync(ct);
        await using var cmd=Cmd(cn,"dbo.Claim",[P("@Owner",owner)]);
        await using var r=await cmd.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetString(1),r.GetInt64(2),r.GetInt64(3),r.GetInt64(4),r.GetInt32(5)):null;
    }
    public async Task<string> Submit(Claim c,CancellationToken ct)
    {
        await using var cn=new SqlConnection(rail);await cn.OpenAsync(ct);
        await using var cmd=Cmd(cn,"dbo.Submit",[P("@TenantId",1),P("@PaymentId",c.Id),P("@AmountMinor",c.Amount)]);
        var result=(string?)await cmd.ExecuteScalarAsync(ct);
        return result is "Confirmed" or "Rejected" ? result : throw new InvalidOperationException("Unverified outcome");
    }
    public async Task Expire(CancellationToken ct)
    {
        // Poll durable due times; each candidate is rechecked atomically by procedure.
        var ids=new List<Guid>();
        await using(var cn=new SqlConnection(core))
        {
            await cn.OpenAsync(ct);
            await using var cmd=new SqlCommand("SELECT TOP(16) PaymentId FROM dbo.Payment WHERE TenantId=1 AND State='AwaitingApproval' AND ApprovalDue<=SYSUTCDATETIME() ORDER BY ApprovalDue",cn){CommandTimeout=5};
            await using var r=await cmd.ExecuteReaderAsync(ct);
            while(await r.ReadAsync(ct)) ids.Add(r.GetGuid(0));
        }
        foreach(var id in ids) await Exec("dbo.CancelOrExpire",ct,P("@TenantId",1),P("@PaymentId",id),P("@Timer",true));
    }
    public Task Move(Claim c,Guid owner,string next,string? evidence,int delay,CancellationToken ct)=>
        Exec("dbo.Transition",ct,P("@PaymentId",c.Id),P("@Owner",owner),P("@Fence",c.Fence),P("@Revision",c.Revision),
            P("@Next",next),new SqlParameter("@Evidence",SqlDbType.NVarChar,200){Value=(object?)evidence??DBNull.Value},P("@DelaySeconds",delay));
}
public sealed class Worker(Store store,ILogger<Worker> log):BackgroundService
{
    readonly Guid owner=Guid.NewGuid();
    protected override async Task ExecuteAsync(CancellationToken stop)
    {
        using var timer=new PeriodicTimer(TimeSpan.FromMilliseconds(500));
        while(await timer.WaitForNextTickAsync(stop))
        {
            try
            {
                await store.Expire(stop);
                for(int i=0;i<8;i++)
                {
                    var c=await store.ClaimNext(owner,stop);if(c is null)break;
                    string next; string? evidence=null; int delay=0;
                    switch(c.State)
                    {
                        case "Reserved":next="Submitting";break;
                        case "Confirmed":next="Captured";break;
                        case "Rejected":next="Released";break;
                        case "Submitting":case "Unknown":
                            if(c.Attempts>=6){next="Review";break;}
                            try { next=await store.Submit(c,stop);evidence=$"simulator:{c.Id}:{next}"; }
                            catch(SqlException) { next="Unknown";delay=Math.Min(60,1<<c.Attempts)+Random.Shared.Next(0,3); }
                            catch(InvalidOperationException) { next="Review"; }
                            break;
                        default:throw new InvalidOperationException("Unexpected claim");
                    }
                    await store.Move(c,owner,next,evidence,delay,stop);
                }
            }
            catch(OperationCanceledException) when(stop.IsCancellationRequested){return;}
            catch(Exception e){log.LogWarning("Worker cycle failed: {Type}",e.GetType().Name);}
        }
    }
}
```

The worker does not call the rail in a SQL transaction. It persists the next retry due time and retains the original reference. Connection open time plus command time can exceed the lease; stale completions are rejected and another worker recovers. Set connection timeout in the lab connection strings, e.g. 3 seconds; real providers need total deadlines and cancellation. A claim budget is not a guarantee every attempt actually dispatched. Permanent SQL errors should become incidents rather than repeated polling indefinitely. The worker currently uses bounded cycles, not separate protected worker pools. Start a second process by setting `LabUrl=http://127.0.0.1:5082`. Use a disposable database and synthetic credentials:

```bash
export ConnectionStrings__Core='Server=localhost;Database=WorkflowDecisionLab;Integrated Security=false;User ID=lab_user;Password=REPLACE;Encrypt=true;TrustServerCertificate=true;Connect Timeout=3'
export ConnectionStrings__Rail='Server=localhost;Database=WorkflowRailLab;Integrated Security=false;User ID=lab_user;Password=REPLACE;Encrypt=true;TrustServerCertificate=true;Connect Timeout=3'
dotnet run --project Node --no-launch-profile
# another terminal with same environment, different port
LabUrl=http://127.0.0.1:5082 dotnet run --project Node --no-launch-profile
```

TrustServerCertificate is only for isolated development certificates. Replace with trusted TLS and managed identity/least-privilege credentials where supported. `LabUrl` must remain loopback. Use different identities for maker, checker, worker and read adapters in production; do not give worker direct table modification rights. Core examples require assembly into projects, not a prebuilt repository.

### Lab F — Native workflow engine exercises

These are separate illustrative integrations, not part of the SQL worker executable. Do not run the SQL worker and an engine against the same dispatch responsibility. Either use SQL as business state authority and delegate only commands to the engine, or define a single engine as orchestration authority; avoid two independent schedulers. Pin compatible SDK versions, verify hosting, deploy and test against disposable infrastructure.

**Temporal .NET**: install `Temporalio`; start a supported local dev server, register workflow and activity types on a task queue. The following workflow sketch uses engine time and stable business identity. `RailActivity.SubmitAsync` must implement provider verification, bounded network deadlines and durable idempotency; not supplied by the engine. Activity retries can be configured with `RetryPolicy`. A real process includes reservation, approval expiry, capture/release and review transitions through authoritative SQL procedures. This example isolates deterministic signal handling.

```csharp
using Temporalio.Workflows;
using Temporalio.Activities;
[Workflow]
public class PaymentWorkflow
{
    private bool approved;
    [WorkflowSignal]
    public Task ApprovalRecordedAsync() { approved=true; return Task.CompletedTask; }
    [WorkflowQuery]
    public bool IsApproved()=>approved;
    [WorkflowRun]
    public async Task<string> RunAsync(string paymentId)
    {
        // Signal means durable approval has already been validated and committed.
        // Signal authentication and SQL guard are external to the workflow.
        await Workflow.WaitConditionAsync(()=>approved);
        return await Workflow.ExecuteActivityAsync(
            (PaymentActivities a)=>a.SubmitAsync(paymentId),
            new ActivityOptions { StartToCloseTimeout=TimeSpan.FromSeconds(20),
                ScheduleToCloseTimeout=TimeSpan.FromMinutes(2) });
    }
}
public class PaymentActivities
{
    [Activity]
    public Task<string> SubmitAsync(string paymentId)=>
        throw new NotImplementedException("Connect trusted idempotent rail adapter");
}
```

For native durable timeouts, use the SDK's supported timed wait or timer and explicit branch behavior. Signals must not accept self-asserted checker identity. Use activity heartbeat when required and configure task queue concurrency. Worker registration/client startup is a separate exercise; verify SDK API compatibility against installed version. On retry exhaustion, catch the supported activity failure and persist Review, not Release. Test replay against exported histories.

**Azure Durable Functions isolated worker**: use a supported Functions project/runtime and `Microsoft.Azure.Functions.Worker.Extensions.DurableTask`. Example approval event versus timer; the event only wakes the process after SQL authorization. If expiry wins, the expiry activity rechecks authoritative state and deadline; never assume event/timer task ordering alone decides business truth.

```csharp
using Microsoft.Azure.Functions.Worker;
using Microsoft.DurableTask;
public static class ApprovalFlow
{
    [Function(nameof(ApprovalFlow))]
    public static async Task<string> Run([OrchestrationTrigger] TaskOrchestrationContext ctx)
    {
        string id=ctx.GetInput<string>()!;
        using var cancel=new CancellationTokenSource();
        var approval=ctx.WaitForExternalEvent<string>("ApprovalRecorded");
        var timer=ctx.CreateTimer(ctx.CurrentUtcDateTime.AddMinutes(10),cancel.Token);
        if(await Task.WhenAny(approval,timer)==approval)
        {
            cancel.Cancel();
            return await ctx.CallActivityAsync<string>("AdvanceApprovedPayment",id);
        }
        return await ctx.CallActivityAsync<string>("ExpireIfStillPending",id);
    }
}
```

Activities named above are placeholders for trusted SQL adapters. In production use the original persisted approval deadline rather than recalculating from workflow start if those times differ. The approval signal is a wake-up hint, not authorization. Use replay-safe logging and task hub isolation. Functions runtime support for .NET 10 and particular extension versions must be verified before deployment.

**Dapr Workflow**: register a versioned workflow and activities using `Dapr.Workflow` SDK and configure a workflow-compatible state store; run app with Dapr sidecar. Example skeleton (verify SDK versions):

```csharp
using Dapr.Workflow;
public class ReviewWorkflow : Workflow<string,string>
{
    public override async Task<string> RunAsync(WorkflowContext context,string id)
    {
        string result=await context.CallActivityAsync<string>("VerifyApproval",id);
        return result;
    }
}
```

`VerifyApproval` must load authorized SQL state and return recorded evidence; register it as a Dapr activity. For timers, external events, child workflows and version markers follow the installed SDK's documented APIs. Test sidecar restart, storage unavailability and duplicate activity delivery. Use a versioned task definition, separate input/output schemas and a stable payment ID.

**Camunda BPMN**: model a start event, maker service task, checker user task with interrupting boundary timer, exclusive gateway, reservation service task, external submission service task, message catch event, confirmation gateway and capture/release tasks. Add error boundary paths for known technical vs business failures. For unknown outcome, route to polling and manual investigation rather than compensation. Each job worker uses `(paymentId, stepId)` as stable effect key and completes its engine job only after local transaction commits. BPMN process IDs are not automatically unique payment IDs. Use SQL to enforce maker-checker segregation; candidate groups in BPMN are only assignment metadata. On version migration map active user tasks/timers and supported elements; validate job worker semantics and correlation keys. Use official REST or supported client for the installed Camunda release rather than assuming a particular community .NET client API. Exercise: deploy model, stop a worker after SQL commit but before job completion, re-activate job and verify no second hold or posting. Record process instance key, payment ID, job key and evidence references. Model a noninterrupting escalation timer separately from interrupting cancellation.

### Lab G — Outbox, inbox, callbacks and Redis coordination

Publication and acknowledgement are separate from business transactions. The outbox contains immutable transition envelopes, with `EventId`, payment, revision, kind, amount and tenant. A relay must preserve exact payload identity across retries. Claim and mark are atomic SQL statements; claim can expire and be reclaimed. An old relay may publish after losing its lease, so downstream deduplication is essential. The core implements SQL claim/mark and consumer projection; actual broker adapter is an exercise.

```sql
USE WorkflowDecisionLab;
GO
CREATE OR ALTER PROC dbo.ClaimEvent @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Owner IS NULL THROW 51001,'Invalid owner',1;
 ;WITH c AS(SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE SentUtc IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME()) ORDER BY CreatedUtc,EventId)
 UPDATE c SET Owner=@Owner,Fence=Fence+1,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.TenantId,inserted.PaymentId,inserted.Revision,inserted.Kind,inserted.AmountMinor,inserted.Fence;
END;
GO
CREATE OR ALTER PROC dbo.MarkEvent @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint
AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND Owner=@Owner AND Fence=@Fence AND SentUtc IS NULL AND LeaseUntil>SYSUTCDATETIME();
 IF @@ROWCOUNT<>1 THROW 51007,'Stale relay',1;
END;
GO
CREATE DATABASE WorkflowConsumerLab;
GO
USE WorkflowConsumerLab;
GO
CREATE TABLE dbo.Inbox(EventId uniqueidentifier PRIMARY KEY,TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(20) NOT NULL,AmountMinor bigint NOT NULL,
 UNIQUE(TenantId,PaymentId,Revision));
CREATE TABLE dbo.PaymentView(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(20) NOT NULL,AmountMinor bigint NOT NULL,PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.ApplyNotice @EventId uniqueidentifier,@TenantId int,@PaymentId uniqueidentifier,@Revision bigint,@Kind varchar(20),@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51200,'Transaction owner required',1;
 IF @EventId IS NULL OR @TenantId IS NULL OR @PaymentId IS NULL OR @Revision IS NULL OR @Kind IS NULL OR @AmountMinor IS NULL OR @Revision<1 OR @AmountMinor<=0 THROW 51201,'Invalid notice',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @old uniqueidentifier,@r bigint,@k varchar(20),@a bigint,@t int,@p uniqueidentifier;
 SELECT @old=EventId,@r=Revision,@k=Kind,@a=AmountMinor,@t=TenantId,@p=PaymentId FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId;
 IF @old IS NOT NULL
 BEGIN
 IF @r<>@Revision OR @k<>@Kind OR @a<>@AmountMinor OR @t<>@TenantId OR @p<>@PaymentId THROW 51202,'Payload conflict',1;
 COMMIT; RETURN;
 END;
 INSERT dbo.Inbox VALUES(@EventId,@TenantId,@PaymentId,@Revision,@Kind,@AmountMinor);
 DECLARE @current bigint;
 SELECT @current=Revision FROM dbo.PaymentView WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @current IS NULL INSERT dbo.PaymentView VALUES(@TenantId,@PaymentId,@Revision,@Kind,@AmountMinor);
 ELSE IF @Revision>@current UPDATE dbo.PaymentView SET Revision=@Revision,Kind=@Kind,AmountMinor=@AmountMinor WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

The consumer implements a latest-state view, not a contiguous-history projector: late older revisions remain in inbox but cannot regress current state. A different EventId for the same revision violates uniqueness and must be quarantined. An ordered financial consumer requiring all transitions must instead enforce contiguous committed revisions and recover gaps (Guide 13). Authenticate event producer and schema before applying. Use Azure Service Bus `MessageId=EventId`, PeekLock, Complete after SQL commit; abandon transient failures and quarantine permanent payload conflicts with bounded retry policy. Broker acceptance then SQL marking is not atomic; repeat send on uncertainty with same EventId. Use a durable subscription provisioned before publication, not an ephemeral topic subscription. No actual broker is required to test the SQL boundary.

Redis advisory lease reduces redundant status polling only. Use one shared `ConnectionMultiplexer` per process, atomic SET NX with TTL and compare-delete; never allow Redis failure to authorize financial writes.

```csharp
using StackExchange.Redis;
static async Task PollOnce(IDatabase redis,Guid id,Func<Task> poll)
{
    RedisKey key=$"workflow:poll:{id:N}";
    RedisValue token=Guid.NewGuid().ToString("N");
    if(!await redis.StringSetAsync(key,token,TimeSpan.FromSeconds(10),When.NotExists))return;
    try { await poll(); }
    finally
    {
        await redis.ScriptEvaluateAsync("if redis.call('GET',KEYS[1]) == ARGV[1] then return redis.call('DEL',KEYS[1]) else return 0 end",[key],[token]);
    }
}
```

The lease can expire while polling; poll must be safe to repeat, and result recording must validate SQL owner/fence. Redis outages can degrade polling optimization; use bounded authoritative fallback. Do not use cached workflow state for approval or release. In a real callback handler, maintain a separate durable inbox keyed by provider and callback identity, bind exact payload, and atomically persist a pending outcome fact. Acknowledge only after commit. A trusted resolver applies the fact using the same workflow lock and verifies current state; callbacks are not direct public invocations of `Transition`. If callback arrives before intent, retain it for review without accepting it as authoritative. If both polling and callbacks deliver same final evidence, deduplicate by provider reference and effect identity; conflicting final outcomes are incidents.

### Lab H — Concurrency, timers and fault injection

Stop API workers before controlled SQL drills. Run in fresh database, use unique IDs and reset only by recreating disposable lab databases. No fault switch in production. Example manual steps:

```sql
USE WorkflowDecisionLab;
DECLARE @id uniqueidentifier='10000000-0000-0000-0000-000000000001';
EXEC dbo.CreatePayment 1,@id,10,12500;
EXEC dbo.Approve 1,@id,20,1;
SELECT State,Revision,Checker FROM dbo.Payment WHERE PaymentId=@id;
SELECT * FROM dbo.Account;
-- expected Reserved, revision 2, held 12500, book unchanged.
```

Two concurrent identical CreatePayment calls must yield one row and one start history. Repeat same ID with changed amount: conflict. Create using actor 30 and attempt self-approval as 30: reject even though both roles are active. Two checker sessions race to approve; only one reservation may commit. Revoke role in separate session; membership lock serializes the decision with revocation. Timer race: in isolated SQL setup set approval deadline to the near future before starting the two sessions; the timer checks after row lock. Test cancel racing dispatch: either release before intent or persist intent and reject cancellation, never both. SQL deadlocks are allowed technical failures; retry same identity after checking state, not by inventing a new payment.

Fencing drill: claim Reserved as worker A; record Submitting using the returned fields; claim Submitting again. Pause A beyond lease; claim as B, use new fence, attempt A completion with old values and expect 51007. B submits same reference, records confirmed evidence, then claims Confirmed and captures. Test injected failure in capture: pass `@InjectFailure=1` to `Transition` as current owner, confirm rollback of debit and hold; after lease expires retry with new fence and no injection. Verify rail receipt remains committed. Test cancellation after Submitting: reject and retain hold. Inject lost acknowledgement by committing rail Submit manually and killing the worker before transition; next worker repeats stable reference. For genuine network fault use isolated proxy or network partition between worker and rail, not merely throw after return. Stop rail until attempts exhaust; payment stays Review with hold. Do not manually release Review without verified outcome and authorized resolution.

### Lab I — Independent reconciliation and architecture tests

Quiesce acceptance and workers for a consistent teaching snapshot. Cross-database queries on one instance are convenient for inspection, not a general distributed snapshot; across hosts capture manifests/watermarks and independent rail exports. The following checks should return no rows. Independent source of expected instruction manifests and external receipts is required to detect wholesale loss; internal checks alone cannot detect all missing history.

```sql
USE WorkflowDecisionLab;
-- Expected exact postings, not just sum-zero.
WITH Expected AS(
 SELECT TenantId,PaymentId,1 AccountId,-AmountMinor SignedMinor FROM dbo.Payment WHERE State='Captured'
 UNION ALL SELECT TenantId,PaymentId,2,AmountMinor FROM dbo.Payment WHERE State='Captured')
SELECT 'MissingOrWrong' AS Issue,* FROM (SELECT * FROM Expected EXCEPT SELECT * FROM dbo.Posting) x
UNION ALL SELECT 'ExtraOrWrong',* FROM (SELECT * FROM dbo.Posting EXCEPT SELECT * FROM Expected) y;
-- Book balance reconstructed from opening and actual ledger.
SELECT a.* FROM dbo.Account a OUTER APPLY(SELECT SUM(p.SignedMinor) Delta FROM dbo.Posting p WHERE p.TenantId=a.TenantId AND p.AccountId=a.AccountId)x
WHERE a.BookMinor<>a.OpeningMinor+COALESCE(x.Delta,0);
-- Holds reconstructed from active reserved obligations.
SELECT a.* FROM dbo.Account a OUTER APPLY(SELECT SUM(p.AmountMinor) ExpectedHeld FROM dbo.Payment p WHERE p.TenantId=a.TenantId AND a.AccountId=1 AND p.State IN ('Reserved','Submitting','Unknown','Confirmed','Rejected','Review'))h
WHERE a.HeldMinor<>COALESCE(h.ExpectedHeld,0);
-- History continuity and current revision agreement.
SELECT p.PaymentId FROM dbo.Payment p OUTER APPLY(SELECT COUNT_BIG(*) N,MIN(Revision) Lo,MAX(Revision) Hi FROM dbo.History h WHERE h.TenantId=p.TenantId AND h.PaymentId=p.PaymentId)h
WHERE h.N<>p.Revision OR h.Lo<>1 OR h.Hi<>p.Revision;
SELECT p.PaymentId FROM dbo.Payment p LEFT JOIN dbo.History h ON h.TenantId=p.TenantId AND h.PaymentId=p.PaymentId AND h.Revision=p.Revision WHERE h.Kind IS NULL OR h.Kind<>p.State;
-- Every history fact has exactly one outbox (unique constraint prevents extras).
SELECT h.PaymentId,h.Revision FROM dbo.History h LEFT JOIN dbo.Outbox o ON o.TenantId=h.TenantId AND o.PaymentId=h.PaymentId AND o.Revision=h.Revision WHERE o.EventId IS NULL OR o.Kind<>h.Kind;
-- External final evidence mismatch or orphaned external settlement.
SELECT p.PaymentId,p.State,r.Outcome FROM dbo.Payment p LEFT JOIN WorkflowRailLab.dbo.RailReceipt r ON r.TenantId=p.TenantId AND r.PaymentId=p.PaymentId
WHERE (p.State IN ('Confirmed','Captured') AND (r.Outcome IS NULL OR r.Outcome<>'Confirmed' OR r.AmountMinor<>p.AmountMinor))
OR (p.State='Released' AND r.Outcome='Confirmed') OR (p.State='Rejected' AND (r.Outcome IS NULL OR r.Outcome<>'Rejected'));
SELECT r.* FROM WorkflowRailLab.dbo.RailReceipt r LEFT JOIN dbo.Payment p ON p.TenantId=r.TenantId AND p.PaymentId=r.PaymentId WHERE p.PaymentId IS NULL;
-- Nonterminal obligations are not necessarily errors: age and exposure report.
SELECT State,COUNT_BIG(*) Instances,SUM(AmountMinor) AmountMinor,MIN(DueUtc) OldestDue FROM dbo.Payment WHERE State NOT IN ('Captured','Released') GROUP BY State;
```

A pending provider-confirmed payment is an outstanding obligation, not a reconciliation success; report it by age. The exact external match check above is partial: production also verifies immutable currency/destination, provider finality, all reversals and independent manifests. Never rely solely on aggregate sums: two opposite incorrect postings may cancel numerically.

```csharp
// Tests/ReducerTests.cs
using Rules;
using Xunit;
public class ReducerTests
{
    static Fact F(long n,string kind)=>new(n,kind,DateTimeOffset.UnixEpoch.AddSeconds(n));
    [Xunit.Fact] public void ReplayIsRepeatable()
    {
        Fact[] facts=[F(2,"Reserved"),F(3,"Submitting"),F(4,"Unknown"),F(5,"Confirmed"),F(6,"Captured")];
        Assert.Equal(Reducer.Replay(facts),Reducer.Replay(facts));
        Assert.Equal(Stage.Captured,Reducer.Replay(facts).Stage);
    }
    [Xunit.Fact] public void UnknownCannotRelease()=>Assert.Throws<InvalidOperationException>(()=>
        Reducer.Replay([F(2,"Reserved"),F(3,"Submitting"),F(4,"Unknown"),F(5,"Released")]));
    [Xunit.Fact] public void GapFails()=>Assert.Throws<InvalidOperationException>(()=>Reducer.Replay([F(3,"Reserved")]));
    [Xunit.Fact] public void DuplicateFails()=>Assert.Throws<InvalidOperationException>(()=>Reducer.Replay([F(2,"Reserved"),F(2,"Reserved")]));
    [Xunit.Fact] public void DomainHasNoInfrastructureReferences()=>Assert.DoesNotContain(typeof(Reducer).Assembly.GetReferencedAssemblies(),a=>a.Name!.Contains("SqlClient")||a.Name.Contains("EntityFramework")||a.Name.Contains("Redis"));
}
```

Extend with real-provider Testcontainers integration fixtures (not supplied): apply SQL scripts using batch splitting on GO, inject connections to isolated databases, use independent parallel connections, assert actual row counts and values after each fault. Test authorization with production-like validated identities and separate principals, not only fixed routes. Add golden historical replay fixtures per definition version; test transitions exhaustively across state and input combinations, with generated legal/illegal histories and duplicate facts. Architecture tests should reject dependencies from pure workflow decision code to I/O, DateTime.UtcNow, Random and unrecorded configuration. Assembly-reference checks alone cannot detect all nondeterminism; use analyzers and engine replay tests. No knowledge assessment; all tests are engineering verification.

### Lab J — Benchmarking and chaos engineering

Microbenchmark pure reducer replay using BenchmarkDotNet; add a console project referencing Rules and package BenchmarkDotNet. Warmup, allocations and history length are important; do not compare this pure function directly with distributed engine throughput.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Rules;
BenchmarkRunner.Run<ReplayBench>();
[MemoryDiagnoser]
public class ReplayBench
{
    [Params(10,100,1000)] public int Length{get;set;}
    private Fact[] facts=[];
    [GlobalSetup] public void Setup()
    {
        facts=Enumerable.Range(2,Length).Select(i=>new Fact(i,i==2?"Reserved":i==3?"Submitting":"Unknown",DateTimeOffset.UnixEpoch)).ToArray();
    }
    [Benchmark] public Snapshot Replay()=>Reducer.Replay(facts);
}
```

This synthetic history tests repeated Unknown transitions, deliberately not the core's bounded-attempt SQL policy. Use open-loop k6 for status reads and separate acceptance load (unique operation IDs from a deterministic manifest; do not mix reused IDs with unique throughput). Seed a known payment before status benchmark. Preserve independent command manifest and reconcile after write workload. Example:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{status:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:20,maxVUs:80}},thresholds:{http_req_duration:['p(95)<250'],checks:['rate>0.99'],dropped_iterations:['count==0']}};
export default function(){const r=http.get(`http://127.0.0.1:5081/payments/${__ENV.PAYMENT_ID}`);check(r,{'status 200':x=>x.status===200});}
```

Report offered/admitted/completed payments separately, p50/p95/p99 latency, queue wait, activity attempts, workflow transition rate, history bytes, SQL CPU/log writes, Redis timeouts, unknown age and reconciliation discrepancy counts. Benchmark cold and warm workers, 1/2/4 worker processes, no fault versus rail outage, approval bursts, duplicate storms, history growth. Stop experiments on financial invariant violation, unexpected host traffic, database log saturation or hold exposure beyond lab budget. Restore connectivity, drain bounded backlog, verify original identities and exact postings, then reset disposable data. Chaos matrix: kill worker after intent, after rail commit, after local capture, after publish confirm; lose Redis; stop SQL; expire lease; inject delayed approval; deploy incompatible reducer in a separate test; restore older snapshot in isolation. Never run failover experiments against live payment rails. No measured benchmark numbers are claimed; collect actual results in the following table.

| Run | Workload | Offered/s | Completed/s | p95 | p99 | Max unknown age | Discrepancies |
|---|---|---:|---:|---:|---:|---:|---:|
| Baseline | status/read mix | TBD | TBD | TBD | TBD | TBD | TBD |
| Worker crash | settlement | TBD | TBD | TBD | TBD | TBD | TBD |
| Rail outage | settlement | TBD | TBD | TBD | TBD | TBD | TBD |
| Recovery | backlog drain | TBD | TBD | TBD | TBD | TBD | TBD |

## 06 — Enterprise banking scenarios

### 6.1 Maker-checker domestic payment

A corporate maker submits an immutable instruction; checker sees the exact beneficiary, currency, amount, policy version and revision. A separate authenticated checker approves before expiry. SQL atomically checks roles and available funds, records approval and reserves funds. Risk and sanctions checks may be performed before or after reservation depending on exposure policy; no dispatch until all mandatory checks have passed. The lab omits those checks and models a single approval. In production, dual authorization may require distinct roles, approval thresholds, separate organizations and step-up MFA. If a maker changes amount or beneficiary, create a new instruction and invalidate previous approvals. Recheck entitlement before dispatch if policy requires revocation to block future work; do not erase already committed transactions when revoking access.

Example: customer book S$1,000, held S$0; clearing S$500. Approve S$125: held S$125, available S$875, book unchanged. Persist Submitting. Rail commits but worker crashes. Book and hold remain unchanged until verification. Claim recovery, repeat stable reference under permanent simulator contract, receive Confirmed. Capture: customer book S$875, hold S$0; clearing S$625; signed postings −12,500 and +12,500 minor units. Rejection instead releases hold and creates no posting. Both paths retain history and audit. A real banking ledger must distinguish settlement clearing, final cash movement, fees, reversals, value dates and accounting periods; the signed teaching subledger is not a full double-entry chart of accounts.

### 6.2 Long-running external settlement and human review

External payment accepted by rail does not necessarily mean final settlement. Model Submitted, Accepted, PendingSettlement, Settled, Returned and Disputed separately when provider contract requires. Distinguish proof of receipt, final status and external account statement. Persist provider reference before send, status polling due times and escalation deadlines. An ambiguous outcome retains funds or records an explicit obligation according to accounting policy. After retry budget exhausted, a review case with evidence, responsible team and SLA remains durable. Manual override requires maker-checker approval, immutable evidence, explicit legal transition and separate action ID. Review resolution must race safely with late callbacks. No automatic release simply because a timer expires after submission. A return/refund is a new financial instruction linked to original; never delete original postings.

### 6.3 Fan-out sanctions and fraud checks

Freeze expected branch set at definition version. Each branch input binds payment revision and relevant policy version; store exact result and evidence. A result for an obsolete instruction revision cannot satisfy the current join. Use a durable branch table with unique `(workflow, step, branch)` and a join transition serialized by workflow row. Mandatory checks fail closed on uncertain results. Optional enrichment can degrade if approved policy permits. Avoid unbounded fan-out; use 16 concurrent tasks per worker as a starting experiment, then tune using observed occupancy. If branch times out, cancellation is advisory; do not assume remote service stopped. Only the authoritative join may advance dispatch.

### 6.4 End-of-day settlement and durable scheduling

Freeze manifest for business date and version, assign batch ID, expected count and currency totals. Schedule by approved banking calendar rather than naive local midnight cron. Persist local date, timezone, UTC cutoff and calendar version. Misfire policy: execute missed batch once under same business identity, not once per scheduler replica. Child workflow ID derives from batch and payment identity. Use bounded fan-out, explicit parent-close policy and durable child results. Reconcile all expected children and clearing totals before declaring batch complete. Late arrivals belong to an explicitly chosen correction or later batch. If job engine is unavailable, accepted instructions remain in durable state; restore processing under capacity limits, never drop obligations.

### 6.5 Loan approval and document review

Separate process state from document storage. Store opaque versioned document references and hashes, not entire sensitive files in history. Human decisions include policy version, approver identity, timestamp, document version and rationale. Long timers and escalation do not require active worker threads. Cancellation revokes task assignment but must not erase legally retained history. Parallel underwriting and KYC checks may finish independently. Use BPMN if human process visibility, assignments and incident management are central; use a code-first engine if complex programmatic branching and activity orchestration dominate. Audit access to sensitive data independently from workflow visibility permissions.

### 6.6 Multi-region ownership and failover

Workflow engine replication and business database replication are separate. A restored engine may replay activities whose business effects already committed; a restored database may lose receipts despite retained external obligations. Establish exclusive authority outside failed resource, verify replication history and allocate non-regressing recovery epoch. Keep stable payment and provider IDs. Reconcile independent manifests, provider statements and committed postings before reopening writes. Rebuild projections from verified facts rather than trusting stale caches. Failback is a new fenced migration. Active-active processing across disjoint tenant cells is possible; active-active financial ownership of same account requires stronger proved invariant protocol. Engine namespace failover alone is not financial authority transfer.

## 07 — Performance, security and operations

### 7.1 Worked calculations (illustrative assumptions, not measured results)

| # | Capacity model | Worked example and decision |
|---|---|---|
| 1 | Little's Law, active workflows = arrival × duration | 40/s × 900s = 36,000 waiting/running instances; don't allocate a thread per instance. |
| 2 | Human approval backlog | 5/s × 8h = 144,000 awaiting decisions if average duration is 8h; separate human queue metrics. |
| 3 | Activity demand | 100 payments/s × 6 activities = 600 activity executions/s before retries. |
| 4 | Activity occupancy | 600/s × 0.2s = 120 average concurrent activities; provision headroom for variance. |
| 5 | Worker ceiling | 32 permits / 0.25s = 128 attempts/s ideal ceiling; actual shared SQL limits may be lower. |
| 6 | Retry amplification | 600 activities/s × 1.2 attempts/activity = 720 attempts/s. Track goodput separately. |
| 7 | Nested worst-case retry | 3 attempts at each of 3 layers = 27 leaf calls; one owner and budget. |
| 8 | History event count | 100 workflows/s × 20 history records = 2,000 records/s. |
| 9 | History storage | 2,000/s × 500 B × 86,400s = 86.4 GB/day raw, excluding indexes. |
| 10 | Retention | 86.4 GB/day × 30 × 3 copies = 7,776 GB raw replicated storage. |
| 11 | Replay work | 5,000 records × 20 µs = 100 ms CPU per replay; snapshots/rollover may help. |
| 12 | Snapshot trade-off | 100 KB state snapshot every 1,000 events vs 500 KB history per interval; measure storage and replay separately. |
| 13 | Fan-out tail | Independent 1% slow probability across 20 branches: 1−0.99^20 ≈18.2% chance at least one slow. Correlation changes result. |
| 14 | Join latency | Parallel branch durations 100, 150, 400 ms → at least 400 ms plus orchestration overhead, not 650 ms sequential sum. |
| 15 | Timer polling | 500 ms polling adds mean ~250 ms under ideal uniform arrivals/no contention, not a hard deadline guarantee. |
| 16 | Poll query cost | 20 workers × 2 polls/s = 40 queries/s even when no due jobs; use indexed queries and jitter/backoff. |
| 17 | Backlog | 200 new steps/s × 600s outage = 120,000 deferred steps. |
| 18 | Catch-up | Recovery capacity 350 steps/s, new 200/s → 120,000/150 = 800s ≈13.3 min. |
| 19 | Insufficient recovery | 180 steps/s capacity < 200/s arrival → backlog grows 20/s; shed optional new work or add capacity. |
| 20 | Unknown payment exposure | 2 uncertain payments/s × 600s × S$125 = S$150,000 mean held funds, not necessarily loss. |
| 21 | Deadline budget | 2,000ms total − 300ms overhead − 200ms reserve = 1,500ms dependency budget; two 600ms attempts + 200ms backoff fit. |
| 22 | Lease renewals | 3,000 active jobs / 10s renewal period = 300 renewals/s; avoid long leases as substitute for fencing. |
| 23 | Database pool | 10 processes × max pool 32 = up to 320 pooled connections per connection string; separate capacity for recovery and reads. |
| 24 | Outbox backlog bytes | 1M pending messages × 1KB = 1GB raw payload; actual DB/index/log overhead additional. |
| 25 | RPO exposure | 10s lost history × 80 accepted payments/s = up to 800 affected identities under constant rate; verify actual records. |
| 26 | RTO | Detect 30s + fence 60s + restore 180s + verify 240s + cutover 30s = 540s sequential, 9 min. |
| 27 | Availability error budget | 99.9% over 30 days allows 43.2 min unavailable under time-based definition; use separate correctness invariant of zero unauthorized postings. |
| 28 | Batch fan-out | 12,000 children / 40 concurrent × 2s mean duration = 600s ideal execution; include queue, retries and join overhead. |

Apply percentile distributions, correlated failures and realistic service-time variance. Never add p99 values and call result a measured end-to-end p99. For a stable queue, capacity must exceed arrival; reserve headroom for retries and recovery. Throughput in activity steps is not completed payments. Benchmark engine history replay, scheduling, database writes and human workflows separately. In particular, comparing a SQL reducer microbenchmark to Temporal/Camunda end-to-end orchestration is invalid.

### 7.2 Observability and security

Use OpenTelemetry with W3C Trace Context on API, outbox publication, consumer and activity boundaries. Link traces when a workflow lasts longer than a trace or a message has multiple causes. Workflow identity is a durable correlation identifier, not a metric label or authentication token. Store per-attempt trace ID in restricted logs; avoid sensitive payment data, callback payloads, bearer tokens and raw SQL errors. Use bounded metric dimensions (`definition`, `stage`, `outcome`, `region`, `activity_type`), not `PaymentId`, `EventId` or customer name. Track age distribution by stage, oldest pending due, timer delay, claim and stale-fence counts, retries, history bytes, replay failures, worker heartbeat, task queue lag, provider timeout/finality, holds, reconciliation errors and migration failures. Distinguish accepted, approved, reserved, dispatched, confirmed, captured and externally settled; dashboard metrics should not conflate them.

SLO examples (proposed, calibrate to actual requirements): 99.9% durable acceptance within 500ms; 99% approved internal workflow steps within 10s excluding external/human waits; 99.9% receipt availability; 99% verified provider confirmations captured within 60s; zero duplicate financial effects and unauthorized approvals as safety invariants. Age of Unknown and Review measured independently of service HTTP availability. Alert on burn rate, oldest obligation and held-fund exposure. Avoid reporting a good availability score while financial reconciliation fails.

Security boundaries: workload identity and mTLS where supported, authenticated API with tenant and actor derived from verified claims, authorization checked on each human decision and status read, least privilege per workflow/worker role, separate secrets and provider signing keys, audit role changes, encrypt transport/storage, protected history and archives, retention and data minimization. Validate callback signatures, timestamp tolerance and nonce/replay policy without discarding legitimate late facts: verify provider status for stale or conflicting callback. Avoid arbitrary callback URLs (SSRF), customer-controlled task queues or activity types, and untrusted workflow scripts. Govern human review actions, emergency access, operator redrive, migration and history export with dual control and tamper-evident audit. Do not expose worker control endpoints publicly. Access to workflow engine console can be equivalent to control of financial operations; restrict it accordingly.

### 7.3 Operational runbooks

| Incident | Evidence | Immediate containment | Recovery / exit criteria |
|---|---|---|---|
| Approval backlog | Oldest AwaitingApproval, reviewer availability | Notify authorized approvers; keep deadline rules | No unauthorized bypass, expired tasks reconciled |
| Duplicate approval | SQL receipt/history, actor identity | Preserve same payment ID | One checker and one hold |
| Timer lag | Due vs actual execution | Bound backlog; stop optional work | All overdue rows rechecked, no late approval |
| Worker crash | Lease owner, fence, last revision | Let claim expire, avoid manual duplicate job | New owner recovers same identity |
| Rail timeout | Original provider reference | Keep hold, stop new reference creation | Verified final evidence or Review |
| Provider outage | Error rates, unknown age, retry load | Breaker, backoff, reserve recovery capacity | Stable calls, outstanding obligations drained |
| Capture failure | Confirmed state, SQL logs | Preserve hold and evidence | Exact two postings and Captured state |
| Callback conflict | Inbox payloads, provider status | Quarantine conflicting evidence | Authorized resolution and immutable audit |
| Outbox backlog | Oldest unsent, broker confirms | Pause optional consumers, throttle producer if necessary | Same EventIds published, inbox reconciliation |
| Duplicate delivery | Event identity, consumer receipt | Do not regenerate identity | One local effect, ACK after commit |
| Redis outage | Timeouts, origin load | Disable advisory optimization, cap polling | Restore cache safely, SQL invariants unchanged |
| History explosion | History count/bytes/replay latency | Bound new branch fan-out | Safe rollover with pending inputs retained |
| Nondeterministic replay | Recorded history and deployed version | Stop incompatible worker rollout | Compatible worker or supported migration |
| In-flight migration failure | Source/target version, fence, active activities | Freeze new dispatch | Verified state/history and compatible execution |
| Region failure | Owner authority, replication and external receipts | Fence old owner, stop unsafe writes | Exclusive higher epoch and reconciliation |
| Manual review aging | Held funds, evidence, assigned owner | Escalate without releasing automatically | Governed resolution with independently verified outcome |

## 08 — Best practices and anti-patterns

| Anti-pattern | Why it fails | Replacement |
|---|---|---|
| Workflow held in memory | Restart loses obligations | Durable state/history |
| Sleep in worker for approval | Occupies scarce resources | Durable timer/event |
| Long DB transaction around HTTP | Locks during remote failure | Persist intent, call outside transaction |
| Engine = financial transaction | External effects independent | Local authoritative ACID |
| Orchestrator writes all domains | Ownership coupling | Commands to owning services |
| Choreography without lifecycle owner | Invisible progress | Explicit process manager where necessary |
| Status enum without guard table | Illegal transitions | Validated FSM |
| Treating Review as completed | Unresolved obligation | Explicit outstanding state |
| Approval by maker | Segregation failure | Distinct authorized checker |
| Trust role in request body | Impersonation | Verified identity and live entitlements |
| Approve changed payload | Stale consent | Immutable instruction/reapproval |
| Trust assignment as permission | UI metadata insufficient | Resource authorization |
| Timer trusts local clock | Clock drift/race | Authority time under lock |
| Expire after dispatch | Funds release despite settlement | Verify provider finality |
| Cancellation kills thread only | Remote effect may continue | Durable cancellation semantics |
| Compensation overwrites old balance | Concurrent changes lost | New guarded delta operation |
| Retry creates new provider ID | Duplicate external payment | Stable reference |
| Missing response = failure | Ambiguous commit | Verify outcome |
| Not found = final refusal | Delayed acceptance possible | Contract-specific finality |
| Unlimited retries | Storm and stuck holds | Durable budgets and review |
| Retry each layer | Multiplicative load | One retry owner |
| Ignore jitter | Synchronized wakeups | Bounded jitter |
| Replayed random value | Nondeterministic decisions | Recorded input/engine API |
| Replay direct network I/O | Duplicate effect and divergent command | Activity boundary |
| Replay wall-clock now | Divergent branches | Engine time/recorded fact |
| Modify old histories | Loss of evidence | Append correction |
| Use latest code for all histories | Nondeterministic replay | Version-compatible workers |
| Migrate while activity executes | Conflicting state | Fence and verify safe point |
| Drop pending signals on rollover | Lost callbacks | Explicit carry-forward |
| Snapshot no history position | Inconsistent replay | Versioned verified checkpoint |
| Unbounded history | Replay/storage overload | Governed rollover/archive |
| Task.WhenAll = durable join | Restart loses branch state | Persist join membership/results |
| Quorum bypasses sanctions | Invalid business policy | All mandatory checks pass |
| Child workflow random ID per retry | Duplicate child | Stable child business key |
| Unlimited fan-out | Queue and connection exhaustion | Bounded scheduling |
| Lease alone guarantees exclusivity | Paused worker can resume | Resource-enforced fence |
| Redis lock as ledger guard | Failover can lose lock | Authoritative SQL invariant |
| Fence from restored DB trusted | Token regression | Independent recovery epoch |
| ACK before local commit | Lost effect | Commit then acknowledge |
| Outbox mark before broker confirm | Lost publication | Confirm then mark |
| New EventId on resend | Dedup defeated | Immutable event identity |
| Ignore payload conflict | Corruption hidden | Quarantine exact mismatch |
| Advance projection on older revision | State regression | Monotonic version compare |
| Treat latest view as full history | Missing transitions unnoticed | Contiguous projection when required |
| Raw PII in workflow history | Long-lived exposure | Opaque references |
| Payment ID metric label | Cardinality explosion | Bounded dimensions |
| Rollback deployment means rollback funds | Incorrect accounting | New compensation/forward recovery |
| Green HTTP dashboard = settlement healthy | Hidden obligations | Outcome and reconciliation SLOs |
| Restore without provider comparison | Lost dedup history | Independent reconciliation |

## 09 — Testing and validation

The matrix specifies proposed engineering tests, not results. Use real SQL Server for transactional semantics, actual broker for delivery behavior and actual engine for history compatibility. Deterministic pure tests are necessary but insufficient. Capture input manifest, random seed, exact versions, trace IDs and independent ledger/provider evidence. Fault injections must run in isolated nonproduction infrastructure. Verify no external real payment network is reachable. All expected safety properties are release blockers; liveness and performance targets are calibrated to environment.

| ID | Scenario | Expected assertion |
|---|---|---|
| T01 | Replay same history twice | Identical state |
| T02 | Duplicate revision | Reject corrupt history |
| T03 | Missing revision | Detect gap |
| T04 | Illegal transition | Reject and preserve state |
| T05 | Historical V1 replay | Compatible V1 worker succeeds |
| T06 | Reordered activity commands | Engine replay detects mismatch |
| T07 | Recorded time input | Deterministic decisions |
| T08 | Changed policy version | Old history remains interpretable |
| T09 | Create same ID same maker/amount | One workflow/start event |
| T10 | Same ID changed amount | Conflict |
| T11 | Same ID other maker | Conflict, no unauthorized access |
| T12 | Inactive maker | Forbidden |
| T13 | Inactive checker | Forbidden |
| T14 | Self approval with dual role | Forbidden |
| T15 | Stale revision approval | Conflict |
| T16 | Concurrent same checker | One hold |
| T17 | Concurrent distinct checkers | One approval owner |
| T18 | Role revocation race | Serialized valid decision |
| T19 | Competing payments over funds | Held ≤ book |
| T20 | Insufficient funds | No hold or transition |
| T21 | Approval before deadline | Reserved |
| T22 | Approval at deadline | Rejected |
| T23 | Timer duplicate | One terminal transition |
| T24 | Timer vs approval | Exactly one legal winner |
| T25 | Cancel before approval | Released, no hold |
| T26 | Cancel after reservation | Hold removed once |
| T27 | Cancel vs Submitting | No release after dispatch intent |
| T28 | Cancel after Unknown | Hold retained |
| T29 | Worker killed before claim | Work remains due |
| T30 | Worker killed after claim | Reclaim after lease |
| T31 | Worker killed after Submitting | Recover same reference |
| T32 | Rail commit then lost reply | No second provider effect |
| T33 | Rail changed amount replay | Conflict |
| T34 | Provider final refusal | Release only after evidence |
| T35 | Provider pending | No premature capture/release |
| T36 | Stale fence | Resource rejects completion |
| T37 | Expired lease | Resource rejects completion |
| T38 | Revision changed while paused | Stale completion rejected |
| T39 | Unknown retry exhaustion | Review, hold retained |
| T40 | Capture injection after debit | Atomic rollback |
| T41 | Capture commit then lost response | No duplicate postings |
| T42 | Release duplicate | No second hold removal |
| T43 | Reconciliation of exact postings | Two expected legs only |
| T44 | Balanced but wrong legs | Exact reconciliation detects |
| T45 | Missing outbox | Reconciliation detects |
| T46 | Duplicate publisher confirm loss | Same EventId on resend |
| T47 | Old relay fence | Cannot mark sent |
| T48 | Consumer crash before commit | Redelivery applies effect |
| T49 | Consumer crash after commit | Redelivery no new effect |
| T50 | Same EventId changed payload | Quarantine conflict |
| T51 | Different EventId same revision | Unique constraint rejects |
| T52 | Out-of-order projection | Latest view never regresses |
| T53 | Callback before intent | Review, no direct transition |
| T54 | Invalid callback signature | Reject |
| T55 | Late callback after review | Governed verification |
| T56 | Conflicting final provider outcomes | Incident, no blind release |
| T57 | Redis lease expires | SQL correctness unaffected |
| T58 | Redis unavailable | Bounded fallback |
| T59 | API node crash | Durable receipt/status recoverable |
| T60 | SQL unavailable | No unsafe approvals |
| T61 | Fan-out duplicate result | One result per branch |
| T62 | Missing mandatory branch | Join does not dispatch |
| T63 | Child retry | Stable child identity |
| T64 | Suspension and resume | Pending evidence retained |
| T65 | Migration at unsafe state | Refuse migration |
| T66 | Valid migration | Version/history and identity preserved |
| T67 | Snapshot restore missing receipt | Reconcile external manifest |
| T68 | Regional obsolete owner | Fenced externally |
| T69 | Large history load | Measured replay and storage within budget |
| T70 | Open-loop overload | Bounded claims, durable obligations |
| T71 | Backlog restoration | Positive drain capacity and no retry storm |
| T72 | Architecture dependency test | Pure rules lack infrastructure dependencies |

## 10 — Production readiness checklist

- [ ] Business operation identity is stable and tenant-scoped.
- [ ] Immutable instruction and payload schema are versioned.
- [ ] State transition table has explicit guards and effects.
- [ ] Unknown outcome is distinct from failure.
- [ ] Every accepted obligation has durable state.
- [ ] Engine and financial transaction boundaries documented.
- [ ] Maker-checker authorization enforced at resource.
- [ ] Maker cannot approve own instruction.
- [ ] Material changes require reapproval.
- [ ] Role revocation behavior tested.
- [ ] Approval deadline uses authority time.
- [ ] Timer and approval race tested.
- [ ] Cancellation after dispatch cannot release blindly.
- [ ] Financial hold invariant enforced transactionally.
- [ ] Capture postings exact and atomic.
- [ ] Compensation is separate authorized operation.
- [ ] Provider reference stable across attempts.
- [ ] Provider finality contract verified.
- [ ] Provider dedup retention exceeds replay horizon or review policy exists.
- [ ] Callback signature and replay controls implemented.
- [ ] Callback payload conflict policy defined.
- [ ] Durable retries have count, delay and deadline budgets.
- [ ] Retry ownership assigned once per dependency.
- [ ] Backpressure and worker concurrency bounded.
- [ ] Settlement capacity protected from optional traffic.
- [ ] Lease claim and fencing enforced atomically.
- [ ] Lease renewal and stale completion behavior tested.
- [ ] Recovery epoch independent of restored history.
- [ ] Outbox persisted with local effects.
- [ ] Outbox identities immutable on redelivery.
- [ ] Inbox and consumer effect commit atomically.
- [ ] Broker ACK/checkpoint only after durable effect.
- [ ] Projection ordering contract explicit.
- [ ] History completeness and integrity checked.
- [ ] Deterministic replay fixtures per version.
- [ ] Workflow code avoids unrecorded nondeterminism.
- [ ] Activity side effects idempotent.
- [ ] Fan-out bounded with durable branch identities.
- [ ] Mandatory join membership frozen.
- [ ] Child workflow close policy explicit.
- [ ] Business calendar and misfire policy versioned.
- [ ] Suspension preserves incoming evidence.
- [ ] Review cases have accountable owner and SLA.
- [ ] Manual resolution subject to dual control.
- [ ] Migration supported and verified at safe point.
- [ ] Old compatible worker remains available.
- [ ] History rollover preserves pending work.
- [ ] Retention, deletion and archive rules approved.
- [ ] Sensitive payloads excluded from history/logs.
- [ ] Workload identities and TLS configured.
- [ ] Engine console access audited and restricted.
- [ ] Metrics use bounded labels.
- [ ] Unknown age and held exposure monitored.
- [ ] Reconciliation checks exact effects, not only sums.
- [ ] Independent provider/acceptance manifests retained.
- [ ] Regional failover and failback verified.
- [ ] Real-provider concurrency/fault tests pass.
- [ ] Open-loop performance and recovery tests pass.
- [ ] Runbooks exercised with abort criteria.
- [ ] Release evidence and ADR approved by owners.

## 11 — Architecture Decision Record

**ADR-DS-014 — Durable workflow orchestration with independently enforced financial authority**

Status: Proposed; validate before adoption. Context: multi-tenant banking processes include human approvals, independent external rails, uncertain outcomes, retries, migrations and long-lived settlement obligations. An in-memory job or synchronous HTTP chain cannot safely preserve all progress. Decision: keep local invariants in authoritative SQL transactions; select a supported durable engine for complex cross-service orchestration, use explicit SQL state machines for narrow SQL-owned lifecycles where justified, and use choreography for independent notifications. Persist stable business IDs, immutable instruction, version, history, activity intent, outbox, and outcome evidence. Maker-checker at authoritative resource, lease/fence for worker ownership, provider idempotency for external effects, no release on ambiguity. Use version-compatible workers and governed migration, bounded capacity, durable review and independent reconciliation.

Alternatives: pure choreography (less centralized control, difficult global progress); custom generic engine (flexibility, high correctness/operational burden); 2PC (only compatible participants, unsuitable for long waits/external HTTP); in-memory state (unacceptable restart semantics); BPMN vs code-first engine (choose according to human-process visibility, programming model and team capabilities). Consequences: more durable storage, explicit schemas, operational review and migration procedures; better visibility and recoverability but no automatic end-to-end exactly-once guarantee. Revisit if workflow scale, task queue latency, history growth, human task requirements, provider contracts or regional ownership model change. Acceptance evidence: real-provider tests, replay compatibility, fault drills, measured capacity, independent financial reconciliation, security sign-off. Owners: payment domain, platform, security, operations and financial control.

Reusable ADR template: title/status; context and constraints; invariants and fault model; considered options; decision and rationale; consequences; security and operational impact; migration and rollback; validation evidence; owners; revisit triggers. No production rollout until evidence is recorded.

## 12 — Official technical references

Selected Temporal, Durable Functions, Dapr and Camunda documentation was checked during authoring. Other links are supplied for further reading; individual links and package compatibility were not exhaustively verified. Prefer release-specific docs for actual deployment.

### Workflow engines and standards

1. [Temporal — Workflow definition and determinism](https://docs.temporal.io/workflow-definition)
2. [Temporal — Activity definition](https://docs.temporal.io/activity-definition)
3. [Temporal — Retry policies](https://docs.temporal.io/encyclopedia/retry-policies)
4. [Temporal — Workflows](https://docs.temporal.io/workflows)
5. [Temporal — .NET SDK documentation](https://docs.temporal.io/develop/dotnet)
6. [Temporal — .NET SDK repository](https://github.com/temporalio/sdk-dotnet)
7. [Durable Functions — Code constraints](https://learn.microsoft.com/en-us/azure/azure-functions/durable/durable-functions-code-constraints)
8. [Durable Functions — Versioning](https://learn.microsoft.com/en-us/azure/durable-task/durable-functions/durable-functions-versioning)
9. [Durable orchestration versioning](https://learn.microsoft.com/en-us/azure/durable-task/common/durable-orchestration-versioning)
10. [Durable Task — External events](https://learn.microsoft.com/en-us/azure/durable-task/common/durable-task-external-events)
11. [Durable Functions — Zero downtime deployment](https://learn.microsoft.com/en-us/azure/durable-task/durable-functions/durable-functions-zero-downtime-deployment)
12. [Durable Functions overview](https://learn.microsoft.com/en-us/azure/azure-functions/durable/durable-functions-overview)
13. [Durable Functions timers](https://learn.microsoft.com/en-us/azure/azure-functions/durable/durable-functions-timers)
14. [Durable Functions patterns](https://learn.microsoft.com/en-us/azure/azure-functions/durable/durable-functions-overview#application-patterns)
15. [Dapr Workflow](https://docs.dapr.io/developing-applications/building-blocks/workflow/)
16. [Dapr Workflow versioning](https://docs.dapr.io/developing-applications/building-blocks/workflow/workflow-versioning/)
17. [Dapr .NET SDK](https://github.com/dapr/dotnet-sdk)
18. [Camunda job workers](https://docs.camunda.io/docs/components/concepts/job-workers/)
19. [Camunda writing good workers](https://docs.camunda.io/docs/components/best-practices/development/writing-good-workers/)
20. [Camunda process instance migration](https://docs.camunda.io/docs/components/concepts/process-instance-migration/)
21. [Camunda BPMN](https://docs.camunda.io/docs/components/modeler/bpmn/)
22. [OMG BPMN specification](https://www.omg.org/spec/BPMN/2.0.2/)

### Microsoft architecture and implementation

23. [Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga)
24. [Compensating Transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
25. [Scheduler Agent Supervisor pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/scheduler-agent-supervisor)
26. [Queue-Based Load Leveling pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/queue-based-load-leveling)
27. [Competing Consumers pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/competing-consumers)
28. [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
29. [Circuit Breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
30. [Event Sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing)
31. [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)
32. [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
33. [SQL Server table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table)
34. [SQL Server XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql)
35. [SQL Server TRY CATCH](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/try-catch-transact-sql)
36. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
37. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
38. [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
39. [ASP.NET Core hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services)
40. [ASP.NET Core authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/introduction)
41. [ASP.NET Core authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/)
42. [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit)
43. [.NET HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
44. [.NET Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels)
45. [Azure Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
46. [Azure Service Bus message transfers, locks and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement)
47. [SQL Server Availability Groups overview](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server)
48. [C# language documentation](https://learn.microsoft.com/en-us/dotnet/csharp/)

### Coordination, observability and testing

49. [Redis distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/)
50. [Redis SET](https://redis.io/docs/latest/commands/set/)
51. [Redis scripting](https://redis.io/docs/latest/develop/programmability/eval-intro/)
52. [StackExchange.Redis](https://stackexchange.github.io/StackExchange.Redis/)
53. [W3C Trace Context](https://www.w3.org/TR/trace-context/)
54. [OpenTelemetry documentation](https://opentelemetry.io/docs/)
55. [Polly documentation](https://www.pollydocs.org/)
56. [Testcontainers for .NET](https://dotnet.testcontainers.org/)
57. [BenchmarkDotNet](https://benchmarkdotnet.org/)
58. [Grafana k6](https://grafana.com/docs/k6/latest/)
59. [Google SRE — Addressing cascading failures](https://sre.google/sre-book/addressing-cascading-failures/)
60. [RFC 9110 HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110)

### Verification status and limits

This guide is an authored engineering reference with code assembled as Markdown examples. Runtime compilation, SQL execution, Redis integration, native workflow-engine deployment, Mermaid rendering, chaos tests and benchmarks have not been performed. The core is a simplified SQL-backed workflow with lifecycle replay, durable timers, maker/checker roles, fixed account identities and independent simulated rail and consumer databases. It is not a generic event-sourced workflow engine. Human rejection, full authorization and UI, production callback receiver, real broker adapters, durable suspension, automated migration, branch/child workflow persistence, lease renewal, Review resolution, regional fencing and full accounting are described designs/extensions rather than complete implementations. Native engine snippets intentionally isolate SDK mechanics and include placeholder activity adapters. Do not treat them as deployment-ready projects. Validate supported runtime versions and run the proposed verification suite before using any code outside an isolated lab.
