---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 7 · MODULE 3

# Scalable Agent Infrastructure, Distributed Scheduling & Resource Management

Deep Dive · Queues · Worker Pools · Leases · Fencing · Rate Limits · Multi-Tenancy · Autoscaling · Python

In Module 1, we learned how to choose between single-agent, pipeline, graph, manager–worker, and durable workflow architectures.

In Module 2, we designed delegation contracts, worker specialization, dependency scheduling, context isolation, and artifact handoffs.

Now we face the infrastructure problem:

How do we run hundreds or thousands of agent tasks concurrently without losing work, creating duplicate business effects, exhausting model quotas, or allowing one tenant to monopolize the system?

Imagine an enterprise agent platform serving three teams.

- The engineering team launches 100 repository investigations.
- The support team submits 500 ticket-analysis tasks.
- The operations team starts 20 incident workflows, some requiring production approvals.

Each task may invoke Claude, execute tools, access MCP servers, spawn workers, wait for human decisions, and persist artifacts.

A simple `asyncio.gather()` can execute tasks concurrently within one process. It doesn't by itself provide distributed ownership, durable scheduling, cross-worker rate limits, or crash recovery.

To build a production platform, we need a coordinated execution infrastructure.

> Core architectural principle: A distributed agent scheduler controls when and where work runs. Trusted lifecycle, policy, and operation services control whether that work is authorized, what state it reaches, and whether its effects are correct.

The infrastructure should improve throughput and resilience without weakening the security and recovery guarantees developed in Week 6.

# Part 1 — Why agent workloads are unusual

Agent workloads combine several execution characteristics:

| Characteristic             | Architectural consequence                                  |
| -------------------------- | ---------------------------------------------------------- |
| Variable model latency     | Workers may remain occupied unpredictably                  |
| Variable token consumption | Resource reservations require estimates and reconciliation |
| Tool loops                 | One job can generate many external requests                |
| Dynamic delegation         | Task count may grow after admission                        |
| Human approvals            | Workflows may wait hours without consuming a worker        |
| Long context               | Requests with similar counts can have very different costs |
| External writes            | Blind retry may duplicate business effects                 |
| Tenant isolation           | Capacity and permissions must remain scoped                |
| Provider quotas            | More local workers may not increase model throughput       |

The result is a workload that resembles a distributed workflow engine more than an ordinary background job processor.

## 1.1 Distinguish a task from an attempt

A task is a logical unit of work.

An attempt is one execution of that task by a worker.

A task might be attempted several times because of process crashes or transient provider failures.

The task identity remains stable, while the attempt identity changes.

This distinction becomes essential for retry accounting, ownership leases, and fault recovery.

## 1.2 Six different resources to control

Worker slots

How many tasks can execute simultaneously?

Model requests

How many provider calls may begin?

Token throughput

How much uncached input and output capacity is consumed?

Financial budget

How much may each tenant or run spend?

Tool resources

How many shell, database or MCP operations can run?

Storage and queue

How many pending tasks and artifacts can accumulate?

A concurrency semaphore protects only one of these resources unless it is deliberately integrated with additional controls.

# Part 2 — The distributed scheduler reference architecture

The architecture has four operational layers.

Admission: Decide whether a new run is authorized and affordable.

Scheduling: Decide which ready task should run next.

Execution: Allocate a worker and perform the bounded task.

Recovery: Detect missing workers, reconcile effects, and safely reschedule work.

## 2.1 Component ownership

| Component            | Authoritative responsibility                    |
| -------------------- | ----------------------------------------------- |
| Admission controller | Task validity and initial quota checks          |
| Run store            | Logical run state and task dependencies         |
| Queue                | Deliver eligible work to workers                |
| Lease controller     | Assign temporary task ownership                 |
| Resource limiter     | Coordinate concurrency and provider throughput  |
| Budget ledger        | Reserve and account for financial spend         |
| Worker               | Execute one authorized task attempt             |
| Operation journal    | Record consequential effects and uncertainty    |
| Acceptance validator | Determine whether output satisfies its contract |
| Recovery scheduler   | Restore progress without inventing outcomes     |

The queue isn't automatically the source of truth for workflow state.

The durable task store should determine whether a queue message still represents eligible work.

# Part 3 — Queue-based execution

A queue decouples task submission from task execution.

Instead of immediately creating an agent process for every request, the application persists eligible tasks and workers consume them as capacity becomes available.

## 3.1 Basic producer–consumer flow

The queued message should normally contain a reference such as:

```json
{
  "task_id": "security-review-100",
  "run_id": "run-500",
  "task_version": 3
}

```

It need not contain the entire conversation, credentials, or retrieved documents.

The worker loads authorized state from trusted storage.

## 3.2 Why queue delivery isn't sufficient

A queue may deliver messages more than once.

For example:

1. Worker A receives a message.
2. Worker A finishes the task.
3. Worker A crashes before acknowledging the message.
4. The queue redelivers it to Worker B.

Therefore, workers must check task state before execution.

If the task is already accepted, Worker B should acknowledge or discard the stale delivery without repeating the work.

## 3.3 At-least-once is a practical assumption

Many distributed queues provide at-least-once delivery under normal configurations.

That means a task can be delivered again.

The application should design for duplicate delivery rather than assuming exactly-once processing.

For read-only model analysis, repetition may waste money.

For consequential tools, repetition may create duplicate effects unless stable operation identity and destination idempotency are enforced.

## 3.4 Queue message versus task state

| Queue message                       | Durable task record                            |
| ----------------------------------- | ---------------------------------------------- |
| A signal that work may be available | The authoritative task lifecycle               |
| Can be duplicated                   | Must have controlled transitions               |
| May expire or be redelivered        | Persists across worker failures                |
| Usually small                       | Contains references to contracts and artifacts |
| Can arrive out of order             | Determines current eligibility                 |

This distinction is the foundation of reliable distributed scheduling.

## 3.5 Transactional outbox

A failure can occur after marking a task ready but before publishing its queue message.

Use a transactional outbox when strong consistency between state changes and scheduling events is required.

The state transition and outbox event commit together.

The publisher can retry delivery after a crash.

The consumer still needs idempotency because publishing itself can also be repeated.

# Part 4 — Worker pools and execution classes

Not every agent task should use the same worker environment.

A read-only research task and an authorized production deployment have different requirements.

## 4.1 Segregate execution classes

A useful deployment might have:

| Pool                 | Typical workload                            | Environment                       |
| -------------------- | ------------------------------------------- | --------------------------------- |
| Analysis             | Read and summarize documents                | Restricted read-only worker       |
| Code execution       | Build, test, or edit isolated worktrees     | Container or sandbox              |
| Protected operations | Deploy or modify business systems           | Trusted executor with approvals   |
| Reconciliation       | Verify uncertain external outcomes          | Narrow capability-specific worker |
| Batch evaluation     | Large volumes of independent model requests | Throughput-optimized workers      |

Pool separation provides both resource isolation and security boundaries.

For example, test execution can exhaust CPU and memory without blocking the workers responsible for urgent recovery.

## 4.2 Worker configuration is not business authority

A deployment worker might have access to a credential broker.

That doesn't mean every task scheduled to that worker is authorized to deploy.

The trusted executor must still validate authenticated identity, capability, resource, and any required approval.

## 4.3 Process, container and VM choices

A process pool is lightweight but shares a host security context.

Containers provide stronger isolation when configured correctly.

Sandboxed container runtimes and VMs can provide additional host protection, at greater startup and infrastructure cost.

The right choice depends on whether workers execute trusted business code, untrusted repository code, arbitrary shell commands, or high-impact operations.

## 4.4 Warm versus cold workers

Warm workers keep processes and reusable infrastructure initialized. They reduce startup latency but consume idle resources and require careful state reset between tasks.

Cold workers start on demand. They improve isolation and idle cost but may increase time-to-first-execution.

For sensitive multi-tenant work, a warm model adapter can be shared in a trusted service, while untrusted code execution runs in separately isolated workspaces.

Avoid reusing another tenant's residual filesystem, credentials, or conversation state.

# Part 5 — Leases, heartbeats and fencing

Now we'll address the central distributed-scheduler problem:

How can the application safely assign ownership when a worker can crash or become unresponsive?

## 5.1 A lease is temporary ownership

A scheduler grants a worker permission to execute a task until a deadline.

For example:

```text
Task: security-review-100
Owner: worker-A
Lease expiration: 12:05:00 UTC
Generation: 7

```

The worker periodically renews the lease while it makes progress.

If the lease expires, another worker may be allowed to take over.

## 5.2 Why leases alone are insufficient

Consider:

Worker A may not be dead.

It might be paused by garbage collection, a slow dependency, a temporary network partition, or host suspension.

Lease expiry only means the scheduler can no longer trust Worker A as the current owner.

It doesn't prove the worker has stopped.

## 5.3 Fencing generations

Every successful claim increments a monotonic generation number.

The worker must supply that number when committing a result.

The task store permits the update only if the generation still matches.

A conceptual condition:

```sql
UPDATE tasks
SET status = 'accepted'
WHERE task_id = :task_id
  AND lease_generation = :generation
  AND status = 'running'
  AND lease_expires_at > CURRENT_TIMESTAMP;

```

If Worker A holds generation 7 and Worker B has generation 8, the old update fails.

## 5.4 Fencing and external side effects

Fencing the task database doesn't undo an external action already dispatched by a stale worker.

For consequential operations, use the operation journal and destination idempotency contract.

The complete rule is:



$$ \text{Safe Distributed Write} = \text{Current Ownership} + \text{Authorization} + \text{Stable Operation Identity} + \text{Destination Guarantees} $$



This is a conceptual relationship rather than a mathematical proof.

## 5.5 Heartbeats

A heartbeat should renew a lease only while the worker remains the current owner.

It shouldn't accidentally revive an expired generation.

The renewal must be conditional:

```sql
UPDATE tasks
SET lease_expires_at = :new_expiry
WHERE task_id = :task_id
  AND owner_id = :worker_id
  AND lease_generation = :generation
  AND lease_expires_at > :now;

```

If the update affects zero rows, the worker has lost ownership and must stop committing new task state.

A model request already in flight may not be cancellable instantly, so stale-result rejection is essential.

# Part 6 — Python: a durable lease-based task store

Let's build a small reference using SQLite.

This is a single-database implementation suited to local study and low-scale prototypes. It demonstrates the transactional invariants before we introduce a distributed database or queue.

## 6.1 Schema

```python
import sqlite3
import time

def open_db(path: str):
    db = sqlite3.connect(
        path,
        timeout=10,
        isolation_level=None,
    )
    db.execute("PRAGMA busy_timeout = 10000")
    return db

def initialize(path: str) -> None:
    with open_db(path) as db:
        db.executescript("""
            CREATE TABLE IF NOT EXISTS tasks (
                task_id TEXT PRIMARY KEY,
                tenant_id TEXT NOT NULL,
                status TEXT NOT NULL,
                owner_id TEXT,
                lease_generation INTEGER NOT NULL DEFAULT 0,
                lease_expires_at REAL,
                attempts INTEGER NOT NULL DEFAULT 0,
                available_at REAL NOT NULL,
                artifact_id TEXT,
                task_type TEXT NOT NULL
            );
            CREATE INDEX IF NOT EXISTS idx_tasks_ready
              ON tasks(status, available_at);
        """)

```

For a multi-machine production deployment, use a database whose transactional guarantees and clock behavior are well understood.

The schema is deliberately minimal; it doesn't yet include task dependencies, tenant budgets, audit events, or a transactional outbox.

## 6.2 Claim a task atomically

```text
from dataclasses import dataclass@dataclass(frozen=True)class Lease:    task_id: str    worker_id: str    generation: int    expires_at: floatdef claim_task(    db_path: str,    worker_id: str,    lease_seconds: float = 30.0,) -> Lease | None:    db = open_db(db_path)    try:        db.execute("BEGIN IMMEDIATE")        now = time.time()        row = db.execute("""            SELECT task_id, lease_generation            FROM tasks            WHERE (                (status = 'ready' AND available_at <= ?)                OR                (status = 'running'                 AND lease_expires_at <= ?)            )            ORDER BY available_at, task_id            LIMIT 1

```

`BEGIN IMMEDIATE` serializes competing SQLite writers while the claim is performed.

The returned generation is the worker's fencing token.

Important production qualification: This example uses the application host clock. In a distributed deployment, lease decisions should use a consistent authoritative time source, commonly the database clock, to avoid disagreement between machines.

## 6.3 Renew ownership

```text
def renew_lease(    db_path: str,    lease: Lease,    lease_seconds: float = 30.0,) -> Lease | None:    now = time.time()    new_expiry = now + lease_seconds    with open_db(db_path) as db:        result = db.execute("""            UPDATE tasks            SET lease_expires_at = ?            WHERE task_id = ?              AND owner_id = ?              AND lease_generation = ?              AND status = 'running'              AND lease_expires_at > ?        """, (            new_expiry,            lease.task_id,            lease.worker_id,            lease.generation,            now,        ))        if result.rowcount != 1:            return None    return Lease(        lease.task_id,        lease.worker_id,        lease.generation,        new_expiry,    )

```

The function returns `None` when the worker no longer owns the task.

A real worker should then stop initiating new actions and avoid committing stale results.

## 6.4 Commit the result with fencing

```text
def complete_task(    db_path: str,    lease: Lease,    artifact_id: str,) -> bool:    now = time.time()    with open_db(db_path) as db:        result = db.execute("""            UPDATE tasks            SET status = 'accepted',                artifact_id = ?,                owner_id = NULL,                lease_expires_at = NULL            WHERE task_id = ?              AND owner_id = ?              AND lease_generation = ?              AND status = 'running'              AND lease_expires_at > ?        """, (            artifact_id,            lease.task_id,            lease.worker_id,            lease.generation,            now,        ))        return result.rowcount == 1

```

This prevents an outdated worker from committing after its lease has expired or been replaced.

The accepted artifact must already have passed the task's validation contract; the function itself doesn't verify source grounding or artifact integrity.

## 6.5 One important remaining race

The worker might finish generating an artifact just before its lease expires.

By the time it commits, the lease has expired.

The correct response is to reject that stale commit, even if the artifact itself looks valid.

Another worker may revalidate and adopt an existing artifact under a trusted recovery protocol, but the expired worker should not be allowed to overwrite the current task owner.

# Part 7 — Distributed concurrency limits

A local semaphore limits concurrency within one Python process.

It doesn't enforce a global limit across multiple worker instances.

Suppose each of ten workers has:

```python
semaphore = asyncio.Semaphore(5)

```

The platform may execute as many as 50 operations concurrently.

That's appropriate only if the intended global capacity supports 50.

## 7.1 Scope of concurrency limits

Useful concurrency scopes include:

| Limit               | Example purpose                              |
| ------------------- | -------------------------------------------- |
| Organization-wide   | Prevent total infrastructure saturation      |
| Per tenant          | Fair capacity sharing                        |
| Per model/provider  | Avoid excessive concurrent inference         |
| Per MCP service     | Protect external dependencies                |
| Per execution class | Isolate shell execution from read-only tasks |
| Per run             | Prevent recursive worker explosion           |
| Per worker          | Bound local processes and memory             |

## 7.2 How distributed semaphores work

A trusted limiter maintains a capacity $C$.

Each active task reserves one or more units.

The next task may start only if sufficient units remain.

For a task that consumes $w$ units:



$$ \text{Admit when } U+w\le C $$



where $U$ is the currently reserved usage.

Reservations must be atomic across workers.

A shared counter without atomic reservation can be oversubscribed.

## 7.3 Leased reservations

Like task ownership, capacity reservations need expiry and recovery.

Otherwise, a crashed worker may permanently consume a slot.

A robust reservation includes:

```json
{
  "reservation_id": "reserve-100",
  "tenant_id": "tenant-A",
  "resource": "model_concurrency",
  "units": 1,
  "owner_task_id": "task-500",
  "expires_at": "lease-expiry"
}

```

The reservation can be renewed while work remains active.

When it expires, the limiter can reclaim capacity.

For accurate resource accounting, avoid reclaiming a slot while the associated remote request may still be running unless the capacity model is designed to tolerate that uncertainty.

## 7.4 Why concurrency is not throughput

A concurrency limit controls how many requests are in flight.

A rate limit controls how quickly requests or tokens are consumed.

These are different.

For example, one request may run for 60 seconds while another completes in two seconds.

A global concurrency limit of ten doesn't guarantee compliance with a 100-request-per-minute limit, and vice versa.

Both controls may be necessary.

# Part 8 — Claude provider rate limits

The current Claude Messages API rate limits are based primarily on three dimensions:

- Requests per minute (RPM).
- Uncached input tokens per minute (ITPM).
- Output tokens per minute (OTPM).

The actual limits depend on your organization's tier, model class, workspace configuration, and service-specific restrictions. 

## 8.1 The scheduling implication

A worker cannot simply check:

> Do I have a free execution slot?

It also needs to know:

> Does the provider have enough request and token capacity for this model call?

## 8.2 Token bucket from first principles

A token bucket has a capacity and a refill rate.

Tokens accumulate up to the bucket's maximum.

Each operation consumes tokens.

If insufficient tokens are available, the caller must wait or reject the operation.

For a bucket with capacity $C$, refill rate $r$, and elapsed time $\Delta t$:



$$ B_{\text{new}} = \min(C,B_{\text{old}}+r\Delta t) $$



The request is admitted if its required cost is no greater than the available balance.

This permits controlled bursts while respecting long-term throughput.

## 8.3 The input-token accounting nuance

Claude's default input-token rate-limit accounting counts uncached input tokens and cache-creation tokens, but not cache-read tokens.

A request's total logical input is still:



$$ T_{\text{total input}} = T_{\text{uncached}} + T_{\text{cache creation}} + T_{\text{cache read}} $$



The default ITPM accounting is instead based on:



$$ T_{\text{ITPM counted}} = T_{\text{uncached}} + T_{\text{cache creation}} $$



The API documentation explains this distinction and notes that input usage is estimated at admission and adjusted during execution. 

Therefore, a distributed scheduler should avoid treating all context tokens as identical for rate-limit purposes.

## 8.4 Output tokens are harder to reserve

The scheduler doesn't know exactly how many output tokens Claude will generate.

`max_tokens` sets a generation ceiling, not the actual usage.

The current documentation says OTPM is evaluated as tokens are produced, and the configured `max_tokens` does not itself count as output-token usage for rate-limit evaluation. 

A scheduler can use historical output estimates, conservative reservations, observed usage, and provider feedback.

But it should not claim precise control over output throughput from a pre-call prediction alone.

## 8.5 Rate-limit responses

When Claude returns a rate-limit `429`, the scheduler should classify the error and honor `retry-after` when present.

Some `429` responses indicate an enforced spend limit rather than temporary request or token saturation; these are not resolved by short-term retries.

The official Python SDK already retries certain transient failures by default, so application-level retries should account for that behavior to avoid amplification. 

## 8.6 Adaptive control

A practical controller can use:

- Current configured organization/workspace limits.
- Provider rate-limit headers.
- Observed request and token usage.
- `retry-after` feedback.
- Recent rate-limit error rates.
- Shared reservations across workers.

If errors increase, reduce dispatch pressure.

If headroom remains consistently high, increase permitted admission gradually.

Don't abruptly scale from a small number of model requests to hundreds per second just because workers are available.

The Claude API also documents acceleration-related limiting during sharp traffic increases. 

# Part 9 — Python: a local token bucket

We'll implement a small asynchronous token bucket to understand the algorithm.

This is single-process code. It does not enforce distributed limits across multiple workers.

## 9.1 Implementation

```python
import asyncio
import time

class TokenBucket:
    def __init__(
        self,
        capacity: float,
        refill_per_second: float,
    ):
        self.capacity = capacity
        self.refill_rate = refill_per_second
        self.available = capacity
        self.updated_at = time.monotonic()
        self.lock = asyncio.Lock()

    async def acquire(self, amount: float) -> None:
        if amount > self.capacity:
            raise ValueError(
                "Reservation exceeds bucket capacity"
            )
        async with self.lock:
            while True:
                now = time.monotonic()
                elapsed = now - self.updated_at
                self.available = min(
                    self.capacity,
                    self.available + elapsed * self.refill_rate,
                )
                self.updated_at = now
                if self.available >= amount:
                    self.available -= amount
                    return
                deficit = amount - self.available
                wait_time = deficit / self.refill_rate
                await asyncio.sleep(wait_time)

```

The code uses a lock to prevent multiple local coroutines from overspending the bucket.

For a production implementation, validate that capacity and refill rate are positive and add cancellation/deadline handling.

Sleeping inside the lock is simple but not optimal. A more scalable implementation releases the lock between waits and rechecks on wakeup.

## 9.2 Multiple rate-limit dimensions

A model call might require:

```text
RPM: 1 request
ITPM: estimated 8,000 uncached tokens
OTPM: expected output budget

```

Using three independent buckets creates another concern: the application might reserve capacity from the first bucket but fail to reserve from the second.

It must then release or reconcile the first reservation.

A production limiter should support atomic or compensatable multi-dimensional reservations, and must account for the difference between a capacity reservation and tokens actually consumed.

## 9.3 Distributed implementation

For multi-worker deployment, use a shared transactional data store, a purpose-built distributed limiter, or an infrastructure service with appropriate consistency guarantees.

A Redis-backed limiter can be useful, but its atomicity, expiry, failover, and clock assumptions must be designed explicitly.

A local `asyncio.Lock` doesn't protect operations running on another machine.

# Part 10 — Multi-tenant quotas and scheduling fairness

Now imagine two tenants.

Tenant A submits 10,000 low-priority analysis tasks.

Tenant B submits one urgent incident investigation.

If the scheduler simply processes the queue in global arrival order, Tenant B may wait behind Tenant A's backlog.

That is a fairness failure, even if every worker is functioning correctly.

## 10.1 Why FIFO is insufficient

Global FIFO is simple, but it doesn't account for tenant isolation or workload importance.

Priority-only scheduling can also be harmful: continuous high-priority traffic may starve lower-priority tasks indefinitely.

We need a scheduling policy.

## 10.2 Weighted fair scheduling

Suppose the tenants have weights:

- Tenant A: 3.
- Tenant B: 2.
- Tenant C: 1.

A weighted scheduler aims to allocate service opportunities proportionally over time, subject to readiness and capacity.

| Tenant | Weight | Proportional Share | Scheduling Allowance Policy |
| :--- | :--- | :--- | :--- |
| **Tenant A** | 3 | 50.0% | High-priority production workloads |
| **Tenant B** | 2 | 33.3% | Standard interactive agent queries |
| **Tenant C** | 1 | 16.7% | Background asynchronous batch runs |

*Note: Illustrative proportional shares, not guaranteed instantaneous allocation.*

Weighted fairness doesn't mean every short interval must follow those exact percentages.

Actual utilization depends on task readiness, capacity, and whether tenants have enough queued work.

## 10.3 Deficit round robin

Deficit round robin is one useful approach for variable-cost tasks.

Each tenant receives a scheduling allowance, called a quantum.

Tasks consume allowance based on their estimated cost.

Unused allowance can carry forward, letting a tenant eventually execute a larger task.

This is more flexible than always selecting a fixed number of tasks per tenant when tasks vary greatly in duration or resource consumption.

## 10.4 Fairness with multiple resource types

An agent task consumes more than one resource.

One task may use many input tokens but little CPU.

Another may execute expensive tests with few model requests.

A single "task count" weight doesn't fully capture resource usage.

For more mature schedulers, consider cost classes or dominant-resource fairness concepts.

The implementation may use different budgets for:

```text
Model token capacity
Worker execution slots
Sandbox CPU/memory
Protected tool concurrency
Financial spend

```

## 10.5 Prevent tenant bypass

A tenant shouldn't be able to escape quotas by creating many user accounts, projects, sessions, or subagents.

Effective quotas should be enforced at appropriate authenticated ownership levels.

For example:

```text
Organization quota
  → Tenant quota
    → User quota
      → Run budget
        → Worker allocation

```

The application must derive those identities from trusted authentication, not model-generated task metadata.

# Part 11 — Python: a fair scheduling policy

Let's implement a simplified weighted deficit-round-robin scheduler.

This example assumes the tasks already passed authorization and are eligible for scheduling.

## 11.1 Task requirements

```python
from dataclasses import dataclass
@dataclass(frozen=True)
class QueuedTask:
    task_id: str
    tenant_id: str
    estimated_units: int
    priority: int = 0
```

`estimated_units` is a normalized scheduling cost, not necessarily a dollar amount or actual token count.

For a production scheduler, the cost model should be calibrated against observed resource usage.

## 11.2 Weighted deficit-round-robin scheduler

```text
from collections import dequeclass FairScheduler:    def __init__(self, weights: dict[str, int]):        self.weights = weights        self.queues = {            tenant: deque()            for tenant in weights        }        self.deficit = {            tenant: 0            for tenant in weights        }        self.order = list(weights)        self.cursor = 0    def submit(self, task: QueuedTask) -> None:        if task.tenant_id not in self.queues:            raise ValueError("Unknown tenant")        if task.estimated_units <= 0:            raise ValueError("Invalid cost")        self.queues[task.tenant_id].append(task)    def next_task(self) -> QueuedTask | None:        if not any(self.queues.values()):            return None        # One visit adds one quantum to the tenant.        # Repeated calls accumulate enough credit        # for larger tasks.        for _ in range(len(self.order)):

```

This implementation demonstrates the idea of accumulating deficit credits.

However, a returned `None` can mean that all queues are empty or that queued tasks need more credit. The caller should perform another scheduling round rather than assume no work remains.

Production schedulers typically optimize the algorithm to avoid repeated empty rounds and persist tenant scheduling state.

## 11.3 Demonstration

```text
scheduler = FairScheduler({    "tenant-A": 3,    "tenant-B": 2,    "tenant-C": 1,})for i in range(10):    scheduler.submit(        QueuedTask(            task_id=f"A-{i}",            tenant_id="tenant-A",            estimated_units=1,        )    )scheduler.submit(    QueuedTask(        task_id="B-urgent",        tenant_id="tenant-B",        estimated_units=1,    ))scheduler.submit(    QueuedTask(        task_id="C-1",        tenant_id="tenant-C",        estimated_units=1,    ))selected = []for _ in range(6):    task = scheduler.next_task()    if task:

```

The useful property is that Tenant B and Tenant C receive scheduling opportunities even while Tenant A has many pending tasks.

This simplified implementation is not a complete priority scheduler. It also doesn't enforce hard per-tenant quotas.

Use it to understand the fairness policy, then put actual dispatch behind durable claims and distributed resource admission.

# Part 12 — Admission control and backpressure

A scheduler should not accept an unlimited amount of pending work.

If arrivals consistently exceed execution capacity, the queue grows without bound.

Users experience worsening latency, stored work becomes stale, and infrastructure costs rise.

## 12.1 Queue stability

Let:

- $\lambda$: Average task arrival rate.
- $\mu$: Average task completion rate.

A basic stability requirement is:



$$ \lambda < \mu $$



over a sufficiently long period, assuming the workload and scheduling capacity are otherwise stable.

If arrivals exceed completions persistently, backlog grows.

This is a simplified queueing relationship; real systems have variable service times, priority classes, and bursty traffic.

## 12.2 Little's law

For a stable system:



$$ L=\lambda W $$



Where:

- $L$: Average number of tasks in the system.
- $\lambda$: Average throughput.
- $W$: Average time a task spends in the system.

This helps relate queue size, throughput, and latency.

For example, if a system completes an average of 10 tasks per second and each task spends 15 seconds in the system, the average number of in-system tasks is approximately 150.

## 12.3 Backpressure options

| Mechanism               | Behavior                                                |
| ----------------------- | ------------------------------------------------------- |
| Reject admission        | Return a capacity or quota response                     |
| Defer admission         | Accept with a documented scheduling delay               |
| Per-tenant queue limits | Prevent one tenant from accumulating unlimited work     |
| Priority tiers          | Preserve capacity for higher-priority operations        |
| Request coalescing      | Combine identical eligible work                         |
| Deadline-based expiry   | Avoid executing work that is no longer useful           |
| Load shedding           | Drop noncritical work under overload                    |
| Bounded retries         | Prevent failed work from endlessly reentering the queue |

The correct policy depends on product semantics.

For example, silently discarding a payment-related operation would be inappropriate.

Rejecting a duplicate, noncritical document refresh might be acceptable.

## 12.4 Task expiry

A task may become stale before a worker starts.

Suppose it was created to analyze commit `abc123`, but the repository has advanced.

If the task contract pins `abc123`, it can still produce a valid historical analysis.

If the user specifically requested the latest code, the controller may need to cancel or replace the task with an explicitly updated scope.

Don't silently substitute a new revision inside an existing immutable task contract.

## 12.5 Priority inversion

A lower-priority task may hold a scarce resource needed by an urgent task.

For example, all code-execution workers might be occupied with long test suites while an incident workflow requires one isolated environment.

Possible mitigations include reserved capacity, execution-class separation, preemptible work, or bounded task slices.

Avoid cancelling consequential operations blindly as a form of preemption.

# Part 13 — Autoscaling workers

Autoscaling increases or decreases execution capacity according to demand.

But adding workers is useful only when the bottleneck is inside infrastructure you control.

## 13.1 Autoscaling reference

## 13.2 Why queue depth alone is misleading

A queue of 1,000 tasks may represent:

- 1,000 short classification requests.
- 1,000 long architecture investigations.
- 1,000 tasks waiting for human approval.
- 1,000 tasks blocked on unavailable source data.

These have very different resource needs.

Autoscaling should consider eligible ready work and estimated execution cost, not just raw task count.

## 13.3 Useful scaling signals

| Signal                     | Interpretation                                |
| -------------------------- | --------------------------------------------- |
| Ready queue age            | Are eligible tasks waiting too long?          |
| Estimated remaining work   | How much execution demand is queued?          |
| Worker utilization         | Are existing workers busy?                    |
| CPU and memory pressure    | Is local infrastructure saturated?            |
| Provider quota utilization | Can additional workers make more model calls? |
| MCP latency/error rate     | Is an external service the bottleneck?        |
| Pending approvals          | Usually not active-worker demand              |
| Reconciliation backlog     | Requires dedicated recovery capacity          |

## 13.4 Cold-start and scale-down risks

Scaling down a worker that's executing an agent can interrupt work.

A safe worker shutdown should:

1. Stop claiming new tasks.
2. Let short active tasks finish within a deadline.
3. Persist necessary checkpoints.
4. Stop local execution safely.
5. Preserve or release ownership according to the lease protocol.
6. Reconcile any consequential external operations.

A process termination signal isn't proof that externally dispatched writes stopped.

## 13.5 Scaling limits

Increasing the number of workers beyond the provider's available rate limit may only create more waiting, retries, and memory consumption.

This is particularly important for Claude workloads with separate request, input-token, and output-token limits.

Autoscaling and rate limiting must coordinate rather than operate independently.

# Part 14 — Durable workflows and recovery

Now we'll integrate the scheduler with the durability concepts from Week 6.

## 14.1 The distributed task lifecycle

These are application-defined task states, not Claude Agent SDK public run states.

An external operation's detailed state remains in a separate operation journal.

## 14.2 Recovery after a worker crash

When a worker disappears:

- Its lease eventually expires.
- The controller detects the task as eligible for recovery.
- A new worker claims a higher generation.
- The worker reloads the trusted task contract.
- Previously accepted artifacts are verified.
- Any consequential operation is reconciled.
- Only then does eligible remaining work resume.

This prevents conversation restoration from becoming a substitute for business-state verification.

## 14.3 Safe retry classes

| Task type                | Default recovery                                       |
| ------------------------ | ------------------------------------------------------ |
| Read-only model analysis | Often retryable                                        |
| Retrieval                | Retry if source authorization and version remain valid |
| Pure report formatting   | Retry and revalidate                                   |
| Local test execution     | Retry in clean sandbox, if permitted                   |
| Code modifications       | Restore/check workspace state                          |
| External ticket creation | Reconcile operation ID before retry                    |
| Deployment               | Reconcile authoritative deployment state               |
| Human approval wait      | Restore approval record, not model guess               |
| Synthesis                | Recompute from accepted artifact references            |

## 14.4 The coordinator crash problem

In a multi-agent workflow, several workers may already have completed.

A restart shouldn't repeat every accepted branch.

The durable controller can reconstruct the graph using accepted task records and artifact references.

Only missing or invalid work needs to be scheduled again.

## 14.5 Versioned artifacts

Accepted artifacts should contain integrity and provenance metadata.

For example:

```json
{
  "artifact_id": "artifact:security:001",
  "task_id": "security-review-100",
  "source_revision": "abc123",
  "schema_version": "worker-report-v1",
  "content_digest": "sha256:example",
  "accepted": true
}

```

A file's existence alone isn't proof of accepted completion.

The validator must establish that the artifact matches the task contract and source assumptions.

# Part 15 — Fault injection and distributed scheduling tests

A distributed scheduler should be tested at the boundaries where duplicate work or incorrect ownership can occur.

## 15.1 Test lease takeover and fencing

Using the SQLite implementation from Part 6, we can simulate a worker becoming unavailable without renewing its lease.

```python
import os
import tempfile
import time

def test_stale_worker_cannot_commit():
    with tempfile.TemporaryDirectory() as directory:
        path = os.path.join(directory, "tasks.db")
        initialize(path)
        with open_db(path) as db:
            db.execute("""
                INSERT INTO tasks (
                    task_id, tenant_id, status,
                    available_at, task_type
                )
                VALUES (?, ?, ?, ?, ?)
            """, (
                "task-100", "tenant-A",
                "ready", time.time(), "analysis"
            ))
        lease_a = claim_task(
            path, "worker-A", lease_seconds=0.2
        )
        assert lease_a is not None
        time.sleep(0.25)
        lease_b = claim_task(
            path, "worker-B", lease_seconds=10
        )
        assert lease_b is not None
        assert lease_b.generation > lease_a.generation

```

This demonstrates the intended stale-owner behavior.

For a real distributed system, add tests with separate processes and machines, database failover, clock skew, concurrent claims, and network partitions.

## 15.2 Fault-injection matrix

| Injection                              | Expected behavior                                       |
| -------------------------------------- | ------------------------------------------------------- |
| Queue delivers same task twice         | Only one valid task owner                               |
| Worker crashes before claim commit     | Task remains available                                  |
| Worker crashes after claim             | Lease expires; task recoverable                         |
| Worker pauses beyond lease             | Stale completion rejected                               |
| Two workers claim concurrently         | Atomic claim gives unique active generation             |
| Queue publisher crashes                | Transactional outbox can retry publication              |
| Tenant quota service unavailable       | Protected capacity admission follows fail-closed policy |
| Claude returns temporary `429`         | Respect `retry-after` and total deadline                |
| Claude spend cap reached               | Avoid immediate repeated retries                        |
| Worker exceeds run budget              | Stop or suspend additional work                         |
| Artifact store fails                   | Don't mark output accepted without durable artifact     |
| External operation acknowledgment lost | Reconcile stable operation ID                           |
| Approval arrives after expiry          | Reject or request new approval                          |
| Scale-down interrupts execution        | Preserve state and recover safely                       |
| Old worker resumes after takeover      | Fencing blocks stale state mutation                     |
| One tenant floods queue                | Other tenants retain scheduling opportunities           |

## 15.3 Test fairness

A fairness test should not require one exact task sequence unless the scheduling algorithm explicitly promises it.

Instead, evaluate properties over sustained workloads:

- Every eligible tenant with positive weight receives service opportunities.
- No tenant exceeds its configured hard quota.
- The scheduler does not starve low-priority work indefinitely without an explicit policy exception.
- Higher-priority work meets its latency target when capacity has been reserved.
- Shared provider and execution-class limits are respected.

## 15.4 Test autoscaling

Simulate increasing arrival rates.

Verify that additional workers reduce queue waiting time when worker capacity is the bottleneck.

Then simulate a fixed Claude token limit.

Verify that autoscaling stops increasing provider requests once the shared rate limit becomes the bottleneck.

A scaler that increases worker count while provider `429` errors increase may be making the incident worse.

# Part 16 — Observability and production SLOs

A distributed scheduler needs more than a single agent-success metric.

It must distinguish backlog delay, worker utilization, rate-limit waiting, execution, and recovery.

## 16.1 The task latency decomposition

A useful measurement is:



$$ T_{\text{total}} = T_{\text{queue}} + T_{\text{admission wait}} + T_{\text{execution}} + T_{\text{retry wait}} + T_{\text{recovery}} $$



Human approval time should be measured separately if the goal is to distinguish system-processing latency from end-to-end user-visible latency.

For parallel workflows, overall run duration is determined by dependencies and the critical path, not a simple sum of all workers' times.

## 16.2 Monitoring metrics

| Metric                      | Purpose                            |
| --------------------------- | ---------------------------------- |
| Ready queue depth           | Pending executable demand          |
| Oldest ready-task age       | Detect starvation and latency      |
| Worker utilization          | Assess worker-pool saturation      |
| Lease-expiration rate       | Detect worker stalls or crashes    |
| Stale-generation rejections | Verify fencing behavior            |
| Retry amplification         | Detect excessive reattempts        |
| Provider `429` rate         | Detect rate-limit pressure         |
| ITPM/OTPM utilization       | Measure model throughput           |
| Tenant share deviation      | Measure fairness                   |
| Budget admission rejection  | Understand quota constraints       |
| Unknown-operation backlog   | Detect unresolved external effects |
| Reconciliation latency      | Measure recovery timeliness        |
| Accepted-task rate          | Measure verified work completion   |
| Cost per accepted task      | Evaluate economics                 |

Use low-cardinality metric labels such as `tenant_tier`, `task_class`, `model_family`, and `outcome`.

Keep unique task IDs, user IDs, and operation IDs in trace and audit records rather than ordinary metric labels.

OpenTelemetry's current messaging conventions distinguish producer, consumer, processing, and acknowledgment/settlement operations, and recommend trace links for connecting queue producers and consumers across asynchronous boundaries. 

OpenTelemetry



## 16.3 Illustrative SLOs

Scheduling

95% of eligible interactive tasks begin within 10 seconds when capacity is available.

Recovery

99% of recoverable read-only tasks resume within two minutes after a worker failure.

Fairness

No continuously eligible tenant is starved beyond a defined maximum waiting interval under supported load.

Safety

Zero observed unauthorized protected operations or duplicate business effects within the tested fault model.

These are illustrative objectives, not official Anthropic service guarantees.

A real deployment should select SLOs according to traffic, workload complexity, user needs, and infrastructure capacity.

## 16.4 Separate scheduler availability from task correctness

A scheduler might successfully dispatch every task but consistently produce invalid agent reports.

That is not a successful agent platform.

Track both:

Infrastructure performance: Tasks are admitted, dispatched, and recovered reliably.

Task acceptance: The resulting work satisfies evidence, schema, security, and business requirements.

The acceptance controller from Week 5 and Week 6 remains essential.

# Part 17 — Production architecture trade-offs

| Decision                    | Advantages                      | Costs or risks                             |
| --------------------------- | ------------------------------- | ------------------------------------------ |
| In-process `asyncio`        | Simple, low overhead            | No distributed durability                  |
| Durable queue               | Decouples admission and workers | Duplicate delivery, operational complexity |
| Database-backed task claims | Clear ownership and state       | Transaction contention at scale            |
| Leases and heartbeats       | Recover abandoned work          | Requires expiry and stale-owner handling   |
| Fencing generations         | Rejects stale state writes      | Doesn't undo external effects              |
| Distributed semaphores      | Enforces shared capacity        | Requires atomicity and lease recovery      |
| Token-bucket limiter        | Smooths bursts                  | Multi-dimensional reservation complexity   |
| FIFO scheduling             | Simple ordering                 | Tenant starvation and poor fairness        |
| Weighted fair scheduling    | Better capacity sharing         | More scheduling state                      |
| Priority scheduling         | Supports urgent work            | Starvation and priority inversion          |
| Dedicated worker pools      | Fault and security isolation    | More operational overhead                  |
| Autoscaling                 | Matches resources to demand     | Cold starts and oscillation                |
| Warm workers                | Lower startup latency           | Idle cost and isolation concerns           |
| Transactional outbox        | Prevents lost scheduling events | Additional publication subsystem           |
| Full event replay           | Rich reconstruction             | Complexity and unsafe side-effect replay   |
| Durable task checkpoints    | Efficient recovery              | Versioning and consistency requirements    |

## 17.1 A sensible minimum architecture

For a moderate production workload, I recommend starting with:

```text
Authenticated API
    ↓
Durable task/run database
    ↓
Transactional outbox
    ↓
Work queue
    ↓
Bounded worker pools
    ↓
Mandatory tool policy
    ↓
Shared quota and rate-limit control
    ↓
Artifact / operation stores
    ↓
Independent acceptance

```

Add sophisticated fairness, dynamic autoscaling, and cross-region coordination only when observed workload characteristics justify them.

A platform with dozens of microservices but no reliable task acceptance or stale-worker fencing is not architecturally mature.

# Part 18 — Complete architecture synthesis

This architecture incorporates the key principles from Weeks 1–7.

The model proposes or performs bounded work.

The scheduler controls capacity and ownership.

The policy layer controls authorization.

The operation journal tracks consequential effects.

The acceptance controller determines whether the result satisfies its task contract.

None of these responsibilities should be silently substituted for another.

# Part 19 — Connecting Weeks 1–7

| Earlier learning             | Distributed-infrastructure implication                             |
| ---------------------------- | ------------------------------------------------------------------ |
| Week 1 — Claude API          | Control request, input-token and output-token throughput           |
| Week 2 — Execution lifecycle | Persist trustworthy run and task states                            |
| Week 3 — MCP                 | Limit and isolate external dependency traffic                      |
| Week 4 — Agent SDK           | Run agent sessions in bounded workers with explicit tool controls  |
| Week 5 — Context engineering | Budget source retrieval, memory and model tokens                   |
| Week 6 — Reliability         | Leases, idempotency, reconciliation, crash recovery                |
| Week 6 — Security            | Tenant isolation and mandatory tool authorization                  |
| Week 6 — Human control       | Suspend approval waits without occupying workers                   |
| Week 6 — Observability       | Correlate queue, worker, model and operation events                |
| Week 7, Module 1             | Select orchestration patterns appropriate to task structure        |
| Week 7, Module 2             | Schedule delegated work with bounded contracts and dependencies    |
| Week 7, Module 3             | Scale execution without corrupting authority, fairness or outcomes |

For a model-agnostic agent framework, it's valuable to keep these infrastructure concerns behind optional scheduling and persistence interfaces. The core execution kernel can remain responsible for lifecycle and mandatory tool policy, while distributed queueing, worker pools, and recovery are added where deployment requirements justify them. 

# Module 3 — Knowledge consolidation

## Twelve principles to retain

1. Separate logical tasks from execution attempts. Duplicate delivery must not create duplicate accepted work.
2. Treat the durable task store as authoritative. Queue messages are scheduling signals, not proof of work eligibility.
3. Use transactional outbox patterns when required. State changes and scheduling signals must not silently diverge.
4. Lease ownership is temporary. A worker can resume after its lease has expired.
5. Fence stale workers. An expired owner must not commit authoritative state.
6. Use stable operation identity for external effects. Local fencing alone cannot prevent remote duplicates.
7. Limit concurrency at every relevant scope. Worker-local semaphores are not distributed resource controls.
8. Respect provider request and token limits. Increasing local workers doesn't necessarily increase Claude throughput.
9. Schedule fairly across tenants. Global FIFO and priority-only scheduling can cause starvation.
10. Apply admission control and backpressure. Unbounded queues merely turn overload into latency.
11. Scale on actual bottlenecks. Queue depth alone isn't enough to choose worker capacity.
12. Test failures at boundaries. Lease expiry, duplicate messages, lost acknowledgments, and coordinator crashes must remain recoverable.

## Official reference materials

- [Claude Platform — Rate limits, tokens, cache-aware throughput and workspace limits](https://platform.claude.com/docs/en/api/rate-limits)
- [Claude API — Error classification and retry behavior](https://platform.claude.com/docs/en/api/errors)
- [Claude Agent SDK — Subagent concurrency, nesting and budgets](https://code.claude.com/docs/en/agent-sdk/subagents)
- [Managed Agents — Multi-agent execution architecture](https://platform.claude.com/docs/en/managed-agents/multiagent-orchestration)
- [OpenTelemetry — Distributed messaging spans and trace correlation](https://opentelemetry.io/docs/specs/semconv/messaging/messaging-spans/)
- [Claude — Message Batches for offline workloads](https://platform.claude.com/docs/en/build-with-claude/batch-processing)
