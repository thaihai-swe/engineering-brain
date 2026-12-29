# **Lesson 014 — Concurrency, Parallelism and In-Flight Requests**

## **Phase 02 — Performance, Mathematics and Measurement Fundamentals**

# **1. Lesson Context and Engineering Motivation**

In the previous three lessons, we established the mathematical foundations of performance engineering:

- Lesson 011 — Time, Units, Data Sizes and Engineering Calculations.
- Lesson 012 — Latency, Response Time, Service Time and Waiting Time.
- Lesson 013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS.

We now investigate the third fundamental dimension of system performance: **concurrency**.

Consider an enterprise banking platform with the following operational characteristics.

| Measurement                           | Illustrative value |
| ------------------------------------- | ------------------ |
| Registered customers                  | 10,000,000         |
| Active customer sessions              | 100,000            |
| API throughput                        | 2,546 RPS          |
| Mean API response time                | 80 ms              |
| Average in-flight API requests        | 203.68             |
| Application CPU cores                 | 12                 |
| Average occupied database connections | 23.03              |
| Maximum database connection budget    | 90                 |
| Financial transfer throughput         | 232 TPS            |
| Database CPU cores                    | 8                  |
| Message delivery throughput           | 2,784 messages/s   |

These numbers describe different kinds of concurrency.

Having 100,000 active customer sessions does not mean that the application needs 100,000 threads, database connections or CPU cores.

Similarly, having 200 in-flight requests does not mean that 200 requests are simultaneously executing CPU instructions.

Many requests may be waiting for database results, network responses, locks, connection acquisition or storage operations.

Conceptual concurrency layers. Widths are not proportional to counts, and these populations are not necessarily strict subsets of one another.

The architectural challenge is to support a large logical population using a much smaller collection of physical resources.

This requires understanding the distinction between:

\\[ \boxed{\text{Concurrency}\neq\text{Parallelism}\neq\text{Throughput}} \\]

Concurrency describes overlapping work.

Parallelism describes simultaneous execution.

Throughput describes completed work per unit time.

The goal of concurrency engineering is not to maximize the number of concurrent operations. It is to find a concurrency level that maximizes sustainable useful throughput while controlling latency, contention, resource consumption and correctness.

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisites**

| Previous lesson                  | Relevant foundation                     |
| -------------------------------- | --------------------------------------- |
| 005 — Client-Server Architecture | Request processing and asynchronous I/O |
| 006 — State and Persistence      | Shared state and session ownership      |
| 007 — Correctness and Invariants | Concurrent operation correctness        |
| 010 — Engineering Trade-offs     | Capacity and complexity decisions       |
| 011 — Engineering Calculations   | Time and resource units                 |
| 012 — Latency                    | Service time and waiting time           |
| 013 — Throughput                 | Resource demand and bottleneck laws     |

## **2.2. Learning objectives**

This lesson develops the ability to distinguish logical concurrency from hardware parallelism, calculate in-flight populations using operational performance laws, design bounded worker and connection pools, identify contention and starvation, evaluate parallel execution speedup, and implement safe asynchronous concurrency.

We will also investigate how concurrency affects financial transaction correctness, database capacity, message processing and overload protection.

# **3. Terminology and Foundational Concepts**

## **3.1. Core terminology**

| Concept                | Definition                                                                                   |
| ---------------------- | -------------------------------------------------------------------------------------------- |
| Concurrency            | Multiple operations make progress during overlapping periods                                 |
| Parallelism            | Multiple operations execute simultaneously                                                   |
| Multitasking           | A scheduler manages multiple execution activities                                            |
| Process                | Execution environment with its own virtual address space and resources                       |
| Thread                 | Schedulable execution context within a process                                               |
| Task                   | Logical representation of work or eventual completion                                        |
| Coroutine              | Computation that can suspend and resume                                                      |
| Asynchronous operation | Operation whose completion can be observed later                                             |
| Blocking operation     | Operation that prevents its executing thread from progressing until a condition is satisfied |
| Nonblocking operation  | Operation that does not wait synchronously for completion                                    |
| In-flight request      | Request that has entered but not exited a defined processing boundary                        |
| Outstanding operation  | Submitted operation that has not reached its terminal state                                  |
| Worker pool            | Collection of execution workers available to process work                                    |
| Semaphore              | Synchronization primitive that controls access through permits                               |
| Contention             | Competition for a shared resource                                                            |
| Oversubscription       | More runnable execution work than available execution capacity                               |
| Backpressure           | Feedback that slows producers when consumers lack capacity                                   |
| Admission control      | Policy determining whether new work may enter a system                                       |

## **3.2. Concurrency versus parallelism**

**Sequential execution**

**Concurrent, interleaved execution on one core**

**Parallel execution on two cores**

A single CPU core can support concurrent tasks through interleaving.

Multiple CPU cores can execute multiple tasks simultaneously.

A system can therefore be highly concurrent without providing equivalent CPU parallelism.

## **3.3. Synchronous versus asynchronous execution**

| Property                         | Synchronous                               | Asynchronous                                     |
| -------------------------------- | ----------------------------------------- | ------------------------------------------------ |
| Completion relationship          | Caller proceeds after operation completes | Caller may suspend or continue before completion |
| Result delivery                  | Direct return                             | Task, future, callback or completion event       |
| Thread requirement while waiting | Often blocked for synchronous I/O         | May release the executing thread                 |
| Common C# example                | `stream.Read()`                           | `await stream.ReadAsync()`                       |
| Common Python example            | `time.sleep()`                            | `await asyncio.sleep()`                          |

Synchronous versus asynchronous and blocking versus nonblocking are related but distinct concepts.

An asynchronous API may internally use a worker thread to perform blocking work. Conversely, a synchronous function can perform a short nonblocking computation and return immediately.

The `async` keyword does not guarantee parallelism or nonblocking implementation.

## **3.4. CPU-bound versus I/O-bound workloads**

| Characteristic              | CPU-bound                                       | I/O-bound                                     |
| --------------------------- | ----------------------------------------------- | --------------------------------------------- |
| Dominant resource           | CPU execution                                   | External operation completion                 |
| Examples                    | Encryption, compression, calculations           | Database calls, HTTP requests, disk reads     |
| Main optimization           | Reduce computation or add parallel CPU capacity | Overlap waiting and reduce resource occupancy |
| Typical concurrency ceiling | Near effective CPU capacity                     | Potentially much larger than CPU count        |
| Common risk                 | Oversubscription                                | Excessive outstanding operations              |

A banking request is often a mixed workload: authentication and serialization consume CPU, while database and external fraud-service calls introduce I/O waiting.

# **4. Conceptual Mental Models**

## **4.1. Concurrency as a population of unfinished work**

Incoming operationsAdmission controlWaiting queueExecutingWaiting for I/OCompletedRejected

An operation can remain in flight even when it consumes no CPU time.

A request may pass repeatedly between runnable, executing and waiting states before completion.

## **4.2. Request lifecycle state model**

A request waiting for I/O still occupies logical state and may retain memory, connections or other resources.

Whether it also occupies a worker thread depends on the execution model.

## **4.3. User concurrency versus request concurrency**

| Population                   | Meaning                                             |
| ---------------------------- | --------------------------------------------------- |
| Registered users             | Total identities                                    |
| Daily active users           | Users active during a day                           |
| Concurrent sessions          | Sessions currently considered active                |
| Interactive clients          | Clients alternating between requests and think time |
| In-flight requests           | Requests not yet completed                          |
| Runnable threads             | Threads eligible for CPU scheduling                 |
| Executing threads            | Threads currently executing                         |
| Active database transactions | Transactions within their transaction boundaries    |
| Occupied connections         | Connections currently checked out                   |

These populations cannot be substituted for one another.

A user may have multiple outstanding requests, while thousands of other users may be reading a page without generating any requests.

## **4.4. Resource occupancy is boundary-specific**

Consider one banking transfer:

| Resource               | Occupancy |
| ---------------------- | --------- |
| End-to-end request     | 100 ms    |
| Application CPU        | 5 ms      |
| Database connection    | 35 ms     |
| Database CPU           | 8 ms      |
| Exclusive account lock | 4 ms      |

The operation occupies the request boundary for 100 ms, but it does not occupy every resource for that entire duration.

This distinction is essential for correct capacity planning.

# **5. Mathematical Foundations and Formal Definitions**

## **5.1. Instantaneous concurrency**

Let operation \\(i\\) arrive at time \\(a_i\\) and complete at time \\(c_i\\).

Define:

\\[ I_i(t)= \begin{cases} 1,&a_i\leq t\<c_i\\\ 0,&\text{otherwise} \end{cases} \\]

Instantaneous concurrency:

\\[ \boxed{L(t)=\sum\_{i=1}^{n}I_i(t)} \\]

Average concurrency over observation interval \\(T\\):

\\[ \boxed{ \bar L=\frac{1}{T}\int_0^T L(t)\\,dt } \\]

This is the area under the concurrency curve divided by elapsed time.

## **5.2. Deriving Little's Law**

Suppose all \\(n\\) operations arrive and complete within the measurement interval.

Each operation contributes its response time to the area under the concurrency curve:

\\[ \int_0^T L(t)\\,dt =\sum\_{i=1}^{n}(c_i-a_i) \\]

Therefore:

\\[ \bar L= \frac{\sum_i R_i}{T} \\]

Multiply and divide by \\(n\\):

\\[ \bar L= \frac{n}{T} \frac{\sum_iR_i}{n} \\]

Since:

\\[ X=\frac{n}{T} \\]

and:

\\[ \bar R=\frac{\sum_iR_i}{n} \\]

We obtain:

\\[ \boxed{L=X R} \\]

For long-running stable systems, the same relationship holds under the appropriate conservation and boundary conditions.

Finite observation windows containing partially completed operations require boundary corrections.

## **5.3. Worked concurrency example**

A banking API completes 5,000 requests/s with mean response time 80 ms.

\\[ L=5000(0.08) \\]

\\[ \boxed{L=400\ requests} \\]

If mean response time increases to 300 ms at the same completion throughput:

\\[ L=5000(0.3) \\]

\\[ L=1500 \\]

The system now retains an average of 1,100 additional outstanding requests.

This can increase memory pressure, connection occupancy and timeout risk.

## **5.4. Interactive Little's Law calculator**

Completion throughput

**2,546 RPS**

Mean response time

**80 ms**

Retained memory per request

**64 KiB**

Average in-flight requests

# **203.68**

Estimated retained request memory

# **12.73 MiB**

\\[ L=2546\times 0.08=203.68 \\]

Stable-system mean values. This is not a peak concurrency or total process memory estimate.

## **5.5. Queue concurrency versus service concurrency**

A system's response time can be decomposed into:

\\[ R=W+S \\]

Where:

- \\(W\\): mean queue waiting time.
- \\(S\\): mean service duration.

Applying Little's Law to each boundary:

\\[ L_q=XW \\]

\\[ L_s=XS \\]

Therefore:

\\[ \boxed{L=L_q+L_s} \\]

Example:

\\[ X=2000/s,\quad W=30ms,\quad S=20ms \\]

\\[ L_q=2000(0.03)=60 \\]

\\[ L_s=2000(0.02)=40 \\]

\\[ L=100 \\]

Of the 100 outstanding operations, an average of 60 are waiting and 40 are inside the service boundary.

The service boundary may itself contain additional internal waiting.

## **5.6. Interactive response-time law**

For a closed population of \\(N\\) clients, each alternating between request execution and think time:

\\[ \boxed{N=X(R+Z)} \\]

Therefore:

\\[ X=\frac{N}{R+Z} \\]

Suppose:

- Interactive clients: 10,000.
- Mean response time: 100 ms.
- Mean think time: 9.9 seconds.

\\[ X=\frac{10000}{0.1+9.9} \\]

\\[ X=1000\ RPS \\]

Average in-flight requests:

\\[ L=1000(0.1)=100 \\]

Thus 10,000 interactive clients produce only 100 average in-flight requests under these assumptions.

## **5.7. Resource utilization and occupancy**

For \\(m\\) equivalent resource units and mean resource demand \\(D\\):

\\[ U=\frac{XD}{m} \\]

The average number of occupied units is:

\\[ \boxed{L\_{resource}=XD} \\]

Example:

\\[ X=4000/s,\quad D\_{CPU}=2ms \\]

\\[ L\_{CPU}=4000(0.002)=8 \\]

On 16 equivalent cores:

\\[ U=\frac{8}{16}=50\\% \\]

The system consumes eight core-equivalents on average, regardless of how many asynchronous tasks are outstanding.

## **5.8. Approximate worker sizing for mixed workloads**

Suppose a blocking worker alternates between:

- CPU computation \\(C\\).
- I/O waiting \\(W\\).

The fraction of its time spent computing is:

\\[ f\_{CPU}=\frac{C}{C+W} \\]

To achieve target CPU utilization \\(U\\) on \\(m\\) cores:

\\[ Nf\_{CPU}\approx mU \\]

Rearranging:

\\[ \boxed{ N\approx mU\left(1+\frac{W}{C}\right) } \\]

Example:

\\[ m=8,\quad U=0.75,\quad C=2ms,\quad W=18ms \\]

\\[ N\approx8(0.75)(1+9) \\]

\\[ N\approx60 \\]

Approximately 60 blocking workers could keep six core-equivalents occupied under the idealized model.

This is a starting estimate, not a universal thread-pool sizing rule. It assumes independent work, stable waiting times and sufficient downstream capacity.

Asynchronous I/O changes the relationship between logical concurrency and occupied threads.

# **6. Internal Architecture and Component Mechanisms**

## **6.1. Hardware, operating system and runtime architecture**

Concurrency is implemented across several abstraction layers.

Application requestsTasks and coroutinesRuntime schedulerWorker threadsOperating system schedulerLogical processorsPhysical CPU coresExecution units and cachesAsynchronous I/O subsystemNetwork and storage devicesCompletion notifications

| Layer             | Scheduling unit                   | Responsible component         |
| ----------------- | --------------------------------- | ----------------------------- |
| Application       | Business operation                | Application code              |
| Runtime           | Task or coroutine                 | Runtime scheduler             |
| Operating system  | Thread                            | Kernel scheduler              |
| Processor         | Hardware execution context        | CPU                           |
| Microarchitecture | Instructions and micro-operations | Processor execution engine    |
| I/O subsystem     | Outstanding I/O request           | Kernel, controller and device |

A logical application task is not necessarily mapped permanently to one operating-system thread.

## **6.2. Process architecture**

A process generally owns a virtual address space, executable code, heap, operating-system handles and one or more threads.

Threads within the same process can access shared memory.

Separate processes generally require explicit interprocess communication or shared-memory mechanisms.

This makes processes useful for isolation, but communication and process management introduce additional overhead.

## **6.3. Threads and scheduling**

An operating-system thread has execution state that includes registers, instruction pointer, stack and scheduling information.

A simplified thread lifecycle is:

ReadyRunningWaitingTerminatedScheduledPreemptedBlocking operationCompletion

A runnable thread may wait for a CPU even though it is not blocked on I/O.

Consequently, scheduling delay is different from I/O waiting time.

## **6.4. Context switching**

A context switch may involve:

1. Saving the current thread's execution state.
2. Selecting another runnable thread.
3. Restoring the selected thread's state.
4. Resuming execution.
5. Potentially experiencing additional cache and translation-buffer misses.

The cost is not limited to the scheduler's direct execution time.

Indirect costs may include disrupted cache locality, memory stalls and processor migration.

A simplified overhead model is:

\\[ D\_{effective}=D\_{useful}+n\_{switch}C\_{switch} \\]

Assume:

\\[ D\_{useful}=2ms \\]

\\[ n\_{switch}=20 \\]

\\[ C\_{switch}=5\mu s \\]

Then:

\\[ D\_{effective}=2+20(0.005)=2.1ms \\]

CPU demand increases by 5%.

The assumed context-switch cost is illustrative. Actual costs depend on hardware, kernel, workload and cache behavior.

## **6.5. Hardware parallelism**

Modern processors support several forms of parallel execution.

| Mechanism                     | Description                                               |
| ----------------------------- | --------------------------------------------------------- |
| Multicore execution           | Independent physical CPU cores execute different work     |
| Simultaneous multithreading   | Multiple hardware threads share a physical core           |
| Instruction-level parallelism | Independent instructions overlap within a core            |
| SIMD                          | One instruction operates on multiple data elements        |
| Memory-level parallelism      | Multiple memory requests remain outstanding               |
| Device parallelism            | Storage and network devices process concurrent operations |

Eight logical processors do not necessarily provide eight times the performance of one physical core.

Simultaneous multithreading shares execution resources and may improve utilization, but its benefit depends on the workload.

Cloud CPU quotas introduce another distinction: a process may see several logical processors while being entitled to fewer aggregate CPU-seconds per second.

## **6.6. Tasks and coroutines**

A task represents logical work or eventual completion.

In .NET:

```csharp
Task<string> responseTask =
    httpClient.GetStringAsync(url);

string response = await responseTask;
```

A `Task<string>` is not a dedicated thread.

It represents an operation whose completion produces a string, an exception or cancellation.

In Python:

```python
async def fetch():
    await asyncio.sleep(0.1)
    return "completed"
```

Calling an asynchronous Python function creates a coroutine object. The coroutine must be awaited or scheduled before its body executes.

```python
task = asyncio.create_task(fetch())
result = await task
```

## **6.7. C# asynchronous state machines**

The C# compiler transforms an `async` method into a state machine.

Consider:

```csharp
public async Task<string> GetAccountAsync(
    CancellationToken cancellationToken)
{
    string response =
        await client.GetStringAsync(
            "/accounts/123",
            cancellationToken
        );

    return response;
}
```

Conceptually, the generated machinery includes:

- A state identifier.
- An async method builder.
- Local variables that must survive suspension.
- An awaiter.
- A continuation.
- Completion and exception handling.

Enter async methodStart asynchronousoperationAlready completed?Continue synchronouslySave state and registercontinuationReturn control to callerI/O completionResume state machineObtain resultComplete TaskYesNo

If the awaited operation is already complete, execution may continue synchronously without suspension.

If it is incomplete, the method can suspend without retaining its original worker thread, assuming the underlying operation supports appropriate asynchronous execution.

## **6.8. Python event-loop architecture**

Python's `asyncio` typically schedules coroutines cooperatively on an event-loop thread.

Ready coroutine queueEvent loopExecute coroutineSuspends?Await future or I/OCompletion notificationTask completedYesNo

A coroutine that performs a long CPU-intensive calculation without yielding can block the event loop and delay every other coroutine.

For example:

```python
async def problematic():
    # CPU-intensive work without suspension.
    return sum(i * i for i in range(10_000_000))
```

Declaring this function `async` does not make the calculation parallel or nonblocking.

## **6.9. Operating-system asynchronous I/O mechanisms**

| Platform or mechanism   | General model                             |
| ----------------------- | ----------------------------------------- |
| Linux `epoll`           | Readiness notification                    |
| BSD/macOS `kqueue`      | Event and readiness notification          |
| Linux `io_uring`        | Submission and completion interfaces      |
| Windows IOCP            | I/O completion notification               |
| Runtime worker fallback | Blocking work delegated to worker threads |

Runtime and provider implementations vary.

Not every asynchronous file, network or database API maps directly to a native asynchronous operating-system operation.

We will examine these mechanisms in detail in Lessons 025–030.

# **7. Worker Pools, Thread Pools and Bounded Concurrency**

## **7.1. Thread-per-request architecture**

A traditional blocking server may dedicate one worker thread to each active request.

Incoming requestsRequest dispatcherThread 1Thread 2Thread NBlocking database callBlocking network callCPU computation

If 2,000 requests are outstanding, this model may require a very large number of threads.

The potential costs include stack memory, scheduling overhead, context switching and thread-management overhead.

### **Memory estimation**

Assume an illustrative stack reservation of 1 MiB per thread.

For 2,000 threads:

\\[ M\_{reserved}=2000\times1MiB \\]

\\[ M\_{reserved}=1.953GiB \\]

This is virtual address-space reservation, not necessarily committed physical memory. Stack allocation and commitment depend on the runtime and operating system.

## **7.2. Fixed worker pool**

A fixed worker pool separates queued work from executing work.

The pool limits the number of simultaneously serviced operations.

A bounded queue additionally limits the amount of waiting work.

These are two separate controls:

\\[ L\_{service}\leq Workers \\]

\\[ L\_{queue}\leq QueueCapacity \\]

If every admitted operation occupies exactly one of these states:

\\[ L\_{admitted}\leq Workers+QueueCapacity \\]

## **7.3. .NET ThreadPool**

The .NET ThreadPool manages reusable worker threads.

It supports task execution, continuations and various runtime operations.

Its implementation includes mechanisms such as global and local work queues, work stealing, worker injection and adaptive thread-count management.

Submitted workGlobal work queueWorker 1Worker 2Worker 3Local queue 1Local queue 2Local queue 3Work stealingWork stealingWork stealing

This is a simplified architecture; exact scheduling behavior depends on runtime version and submission path.

The ThreadPool's thread count is not a suitable substitute for a business concurrency limit.

For example, the database may safely support only 50 concurrent expensive queries even when the application runtime can schedule hundreds of workers.

## **7.4. Connection pools**

A connection pool manages reusable connections to an external resource.

For a pool of \\(P\\) connections:

\\[ L\_{connections}\leq P \\]

For average connection occupancy \\(H\\):

\\[ X\_{pool}\leq\frac{P}{H} \\]

Assume:

\\[ P=50,\quad H=25ms \\]

\\[ X\_{pool}\leq2000/s \\]

If lock contention increases connection occupancy to 100 ms:

\\[ X\_{pool}\leq500/s \\]

The number of connections has not changed, but effective capacity has fallen by 75%.

## **7.5. Semaphore-based concurrency control**

A counting semaphore manages a finite number of permits.

Incoming tasksPermit available?Acquire permitWait or rejectExecute protected operationRelease permitYesNo

For a semaphore initialized with \\(K\\) permits:

\\[ 0\leq L\_{protected}\leq K \\]

C#:

```csharp
private readonly SemaphoreSlim _gate =
    new(initialCount: 20, maxCount: 20);

public async Task ExecuteAsync(
    CancellationToken cancellationToken)
{
    await _gate.WaitAsync(cancellationToken);

    try
    {
        await CallDependencyAsync(cancellationToken);
    }
    finally
    {
        _gate.Release();
    }
}
```

Python:

```python
gate = asyncio.Semaphore(20)

async def execute():
    async with gate:
        await call_dependency()
```

The `finally` block or asynchronous context manager ensures permit release when execution fails or is cancelled.

However, a semaphore bounds active protected operations, not necessarily the number of waiting tasks.

Creating one million tasks that wait on a semaphore still creates one million logical tasks.

For full overload protection, combine concurrency limits with bounded queues or explicit admission rejection.

## **7.6. Concurrency limit versus rate limit**

| Control             | Restricts                                       | Unit         |
| ------------------- | ----------------------------------------------- | ------------ |
| Concurrency limiter | Outstanding or active work                      | Operations   |
| Rate limiter        | Work admitted per time interval                 | Operations/s |
| Queue limit         | Waiting work                                    | Operations   |
| Timeout             | Maximum permitted waiting or execution duration | Time         |
| Connection limit    | Occupied connections                            | Connections  |

A rate limit of 1,000 RPS does not guarantee bounded concurrency if response time grows without limit.

A concurrency limit of 100 does not guarantee a particular RPS because service duration may change.

Both controls are useful.

## **7.7. Interactive concurrency and worker capacity calculator**

CPU cores

**8**

CPU demand per operation

**2 ms**

Non-CPU waiting per operation

**18 ms**

Blocking workers

**60**

Target CPU utilization

**75%**

Estimated workers for target utilization

# **60**

Theoretical throughput bound

# **3,000/s**

CPU capacity

## **4,000/s**

Worker-slot capacity

## **3,000/s**

**Modeled bottleneck:** Worker occupancy

Assumes independent operations and constant CPU and waiting demand. Excludes downstream limits and scheduling overhead.

# **8. Fan-Out, Fan-In and Asynchronous Execution Timelines**

## **8.1. Sequential dependency calls**

Consider a banking dashboard that requires:

| Dependency           | Duration |
| -------------------- | -------- |
| Account information  | 40 ms    |
| Transaction history  | 60 ms    |
| Customer preferences | 30 ms    |

Sequential execution:

\\[ T\_{sequential}=40+60+30 \\]

\\[ T\_{sequential}=130ms \\]

If all three operations are independent, they can be executed concurrently.

\\[ T\_{concurrent}\approx\max(40,60,30) \\]

\\[ T\_{concurrent}\approx60ms \\]

Ignoring scheduling and aggregation overhead.

**Sequential dependency execution**

**Concurrent dependency execution**

Concurrent execution reduces the request's critical path but does not eliminate downstream work.

All three dependencies must still perform their operations.

## **8.2. Fan-out amplification**

Suppose each incoming API request initiates \\(f\\) dependency calls.

By the forced-flow law:

\\[ X\_{dependency}=fX\_{API} \\]

For:

\\[ X\_{API}=2000/s,\quad f=5 \\]

\\[ X\_{dependency}=10000/s \\]

If the mean dependency call duration is 50 ms:

\\[ L\_{dependency}=10000(0.05) \\]

\\[ L\_{dependency}=500 \\]

A service processing 2,000 RPS may therefore require 500 outstanding downstream calls.

## **8.3. Fan-in**

Fan-in combines results from multiple concurrent operations.

Banking dashboardAccount serviceHistory servicePreferences serviceAggregate resultsResponse

For an all-results-required operation, the completion time is approximately the maximum dependency duration plus aggregation overhead.

\\[ T\_{fan-in}=\max(T_1,\ldots,T_n)+T\_{aggregation} \\]

If dependency durations are independent and identically distributed with cumulative distribution \\(F(t)\\):

\\[ P(T\_{fan-in}\leq t)=F(t)^n \\]

Suppose each dependency has a 99% probability of completing within 100 ms.

For 20 independent dependencies:

\\[ P(T\_{fan-in}\leq100ms)=0.99^{20} \\]

\\[ \approx81.79\\% \\]

The probability that at least one exceeds 100 ms is approximately 18.21%.

Concurrency can improve typical latency while increasing exposure to tail-latency amplification.

Lesson 018 will investigate this in detail.

## **8.4. Bounded fan-out**

Instead of launching thousands of operations simultaneously, limit the number of active dependency calls.

For \\(n\\) equal-duration independent operations, each taking \\(S\\), with concurrency limit \\(k\\):

\\[ T(n,k)\approx \left\lceil\frac{n}{k}\right\rceil S \\]

Example:

\\[ n=100,\quad k=10,\quad S=50ms \\]

\\[ T\approx10(50)=500ms \\]

Unbounded ideal execution would complete in 50 ms, but require 100 simultaneous service slots.

Bounded execution trades completion time for resource protection.

## **8.5. Interactive fan-out calculator**

Independent dependency calls

**100**

Concurrency limit

**10**

Service duration per call

**50 ms**

Probability each call meets its own threshold

**99%**

Sequential completion time

# **5,000 ms**

Bounded concurrent time

# **500 ms**

Maximum simultaneous calls

## **10**

Probability all calls meet their own threshold

## **36.60%**

Timing assumes equal deterministic service durations. Probability calculation is a separate independent-call model and excludes batch waiting.

# **9. Parallelism, Speedup and Mathematical Scalability Models**

## **9.1. Speedup**

For a fixed workload:

\\[ \boxed{Speedup(p)=\frac{T_1}{T_p}} \\]

Where \\(T_1\\) is execution time with one processing unit and \\(T_p\\) is execution time with \\(p\\) processing units.

Parallel efficiency:

\\[ \boxed{E(p)=\frac{Speedup(p)}{p}} \\]

Suppose a workload takes 100 seconds sequentially and 30 seconds using four cores.

\\[ Speedup(4)=\frac{100}{30}=3.333 \\]

\\[ E(4)=\frac{3.333}{4}=83.33\\% \\]

The remaining efficiency loss may result from serial execution, scheduling, communication, synchronization or workload imbalance.

## **9.2. Amdahl's Law**

Let:

- \\(s\\): serial fraction.
- \\(1-s\\): parallelizable fraction.
- \\(p\\): parallel processing units.

Normalized sequential execution time:

\\[ T_1=s+(1-s)=1 \\]

Parallel execution time:

\\[ T_p=s+\frac{1-s}{p} \\]

Therefore:

\\[ \boxed{ Speedup(p)= \frac{1}{s+(1-s)/p} } \\]

For a workload that is 95% parallelizable:

\\[ s=0.05 \\]

| Cores | Theoretical speedup | Parallel efficiency |
| ----- | ------------------- | ------------------- |
| 1     | 1.00×               | 100%                |
| 2     | 1.90×               | 95.24%              |
| 4     | 3.48×               | 86.96%              |
| 8     | 5.93×               | 74.07%              |
| 16    | 9.14×               | 57.14%              |
| 32    | 12.55×              | 39.22%              |
| 64    | 15.42×              | 24.10%              |

As \\(p\\) approaches infinity:

\\[ \lim\_{p\to\infty}Speedup(p)=\frac{1}{s} \\]

For a 5% serial fraction:

\\[ Speedup\_{max}=20 \\]

Even unlimited parallel hardware cannot eliminate the serial portion of a fixed workload.

## **9.3. Gustafson's Law**

Amdahl's Law assumes a fixed problem size.

Gustafson's Law considers scaled workloads where additional processing capacity is used to solve a larger problem in approximately the same elapsed time.

Let \\(s\\) be the serial fraction of the parallel execution time.

The scaled speedup is:

\\[ Speedup_G(p)=s+p(1-s) \\]

Therefore:

\\[ \boxed{Speedup_G(p)=p-s(p-1)} \\]

For:

\\[ p=32,\quad s=0.05 \\]

\\[ Speedup_G=32-0.05(31) \\]

\\[ Speedup_G=30.45 \\]

The laws answer different questions.

| Amdahl                                                  | Gustafson                                                       |
| ------------------------------------------------------- | --------------------------------------------------------------- |
| How much faster can the same workload finish?           | How much larger a workload can be processed in comparable time? |
| Fixed problem size                                      | Scaled problem size                                             |
| Serial fraction defined relative to sequential workload | Serial fraction defined relative to scaled parallel execution   |

## **9.4. Interactive parallel speedup demonstration**

Parallel processing units

**16**

Serial fraction for each model

**5%**

Amdahl

Gustafson

Ideal scaling

Fixed-workload speedup

# **9.14×**

Scaled-workload speedup

# **15.25×**

Fixed-workload efficiency

## **57.1%**

Amdahl asymptotic ceiling

## **20.00×**

The same numeric serial percentage is applied separately to the two models for illustration; their serial fractions have different definitions.

## **9.5. Universal Scalability Law**

The Universal Scalability Law extends the simple scalability model to include contention and coordination costs.

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(\alpha\\) models contention.
- \\(\beta\\) models coordination or coherency overhead.
- \\(N\\) is the concurrency or resource-count variable.
- \\(C(N)\\) is normalized capacity.

For \\(\beta>0\\) and \\(0\leq\alpha<1\\), the continuous stationary point is:

\\[ \boxed{ N^\*=\sqrt{\frac{1-\alpha}{\beta}} } \\]

This follows by differentiating the normalized capacity function with respect to \\(N\\) and setting its derivative to zero.

Example:

\\[ \alpha=0.03,\quad\beta=0.001 \\]

\\[ N^\*=\sqrt{\frac{0.97}{0.001}} \\]

\\[ N^\*\approx31.14 \\]

Under these illustrative fitted-parameter assumptions, the peak occurs near 31 concurrent units.

0×3×6×9×12×13671106128

Illustrative scalability model, not measured banking-system behavior.

Actual optimal concurrency must be established through controlled measurements and SLO validation.

# **10. Architectural Alternatives and Concurrency Trade-offs**

## **10.1. Execution model comparison**

| Model                   | Best suited to                        | Principal limitation                   |
| ----------------------- | ------------------------------------- | -------------------------------------- |
| Sequential execution    | Dependent operations, small workloads | Cannot overlap independent work        |
| Blocking threads        | Legacy synchronous APIs               | Threads retained during waiting        |
| Fixed worker pool       | Predictable resource control          | Queue waiting and sizing               |
| Asynchronous I/O        | Large numbers of waiting operations   | Downstream saturation remains possible |
| CPU-parallel execution  | Independent computation               | Serial work and coordination overhead  |
| Multiprocessing         | Isolation and CPU parallelism         | IPC and memory overhead                |
| Actor model             | Isolated state ownership              | Mailbox and hot-actor bottlenecks      |
| Data-parallel execution | Large independent datasets            | Memory bandwidth and partition skew    |
| Pipeline execution      | Independent processing stages         | Slowest stage limits throughput        |

## **10.2. Sequential versus asynchronous versus parallel execution**

Consider 100 operations, each requiring:

- 2 ms CPU computation.
- 18 ms external I/O waiting.

Sequential execution:

\\[ T\_{sequential}=100(2+18)=2000ms \\]

The aggregate CPU work is:

\\[ D\_{CPU,total}=100(2)=200ms \\]

On four equivalent cores, the ideal CPU-work lower bound is:

\\[ T\_{CPU,min}=\frac{200}{4}=50ms \\]

Suppose the external dependency permits 10 concurrent I/O operations.

The I/O resource-work lower bound is:

\\[ T\_{IO,min}=\frac{100(18)}{10}=180ms \\]

The overall completion time cannot be less than the largest required resource-work bound:

\\[ T\_{min}\geq\max(50,180) \\]

\\[ T\_{min}\geq180ms \\]

Dependency ordering, pipeline startup and shutdown, scheduling and coordination may increase actual execution time.

The key conclusion is that adding CPU cores cannot eliminate the external I/O capacity constraint.

## **10.3. Actor-based concurrency**

An actor owns its mutable state and processes messages through a mailbox.

Request 1Account actor mailboxRequest 2Request 3Serialized state processingAccount state

Different account actors may execute concurrently, while operations on one actor's state are serialized according to the framework's execution semantics.

This can reduce explicit shared-memory locking.

However:

- A hot actor remains a serialized bottleneck.
- Mailboxes require capacity management.
- Persistence and crash recovery require explicit design.
- Cross-account financial invariants may require coordination across actors.

An actor framework alone does not provide atomic cross-account transfers.

## **10.4. Data parallelism**

Data parallelism divides a dataset into independent partitions.

Transaction datasetPartition 1Partition 2Partition 3Partition 4Worker 1Worker 2Worker 3Worker 4Merge results

If partition processing times are:

\\[ T=[10,10,10,40]ms \\]

Then:

\\[ T\_{parallel}\geq40ms \\]

Total work is 70 ms, but the slowest partition determines the completion boundary.

Speedup:

\\[ Speedup=\frac{70}{40}=1.75 \\]

Efficiency across four workers:

\\[ E=\frac{1.75}{4}=43.75\\% \\]

This is the effect of workload skew.

It appears in parallel database queries, Spark workloads, distributed message consumers and sharded services.

# **11. Performance, Scalability and Capacity Modeling**

## **11.1. Concurrency versus throughput**

For a fixed service duration \\(S\\) and \\(c\\) independent service slots:

\\[ X\_{max}\leq\frac{c}{S} \\]

If each operation takes 10 ms:

| Service slots | Ideal steady-state capacity |
| ------------- | --------------------------- |
| 1             | 100 operations/s            |
| 4             | 400 operations/s            |
| 8             | 800 operations/s            |
| 16            | 1,600 operations/s          |
| 32            | 3,200 operations/s          |
| 64            | 6,400 operations/s          |

Linear scaling requires constant service duration and sufficient independent resource capacity.

In a real system:

\\[ S=S(c) \\]

Therefore:

\\[ X(c)\leq\frac{c}{S(c)} \\]

As contention increases, service duration may increase.

## **11.2. Concurrency versus latency**

Consider an idealized service with maximum throughput of 1,000 operations/s.

Once saturated, if throughput remains constant:

\\[ R=\frac{L}{X} \\]

| Average concurrency | Throughput | Mean response time |
| ------------------- | ---------- | ------------------ |
| 100                 | 1,000/s    | 100 ms             |
| 200                 | 1,000/s    | 200 ms             |
| 500                 | 1,000/s    | 500 ms             |
| 1,000               | 1,000/s    | 1,000 ms           |

After throughput saturates, increasing concurrency primarily increases response time.

If throughput also collapses because of contention, latency can increase even faster.

## **11.3. Introductory queueing model**

For an M/M/1 queue:

- Arrivals follow a Poisson process.
- Service times are exponentially distributed.
- There is one server.
- The system has an unlimited waiting buffer in the classical model.
- Arrival rate must be below service rate for steady state.

Let:

\\[ \rho=\frac{\lambda}{\mu} \\]

Mean response time:

\\[ R=\frac{1}{\mu-\lambda} \\]

Mean number of operations:

\\[ L=\lambda R \\]

Therefore:

\\[ \boxed{L=\frac{\rho}{1-\rho}} \\]

Mean queue population:

\\[ L_q=\frac{\rho^2}{1-\rho} \\]

For a server with mean service duration of 10 ms:

\\[ \mu=100/s \\]

| Arrival rate | Utilization | Mean response time | Mean concurrency |
| ------------ | ----------- | ------------------ | ---------------- |
| 50/s         | 50%         | 20 ms              | 1                |
| 80/s         | 80%         | 50 ms              | 4                |
| 90/s         | 90%         | 100 ms             | 9                |
| 95/s         | 95%         | 200 ms             | 19               |
| 99/s         | 99%         | 1,000 ms           | 99               |

03060901201035608599

This nonlinear behavior explains why operating near saturation can create disproportionate concurrency and latency growth.

The full queueing-theory treatment will appear in Lesson 019 and Phase 08.

## **11.4. Memory capacity and concurrency**

Let:

- \\(M\_{base}\\): baseline process memory.
- \\(m_r\\): average retained memory per in-flight request.
- \\(L\\): in-flight requests.

Then:

\\[ M\_{total}\approx M\_{base}+Lm_r \\]

Suppose:

\\[ M\_{base}=500MiB \\]

\\[ m_r=128KiB \\]

\\[ L=10000 \\]

Then:

\\[ M\_{requests}=10000(128KiB) \\]

\\[ M\_{requests}=1250MiB \\]

\\[ M\_{total}\approx1750MiB \\]

This excludes other workload-dependent memory, allocator fragmentation, GC headroom, thread stacks and kernel resources.

Unbounded concurrency can therefore cause memory exhaustion even when most operations are waiting asynchronously.

## **11.5. Determining optimal concurrency**

There is no universal optimal concurrency value.

Define a feasible concurrency set:

\\[ \mathcal{F}= \left\\{ c: \begin{array}{l} R\_{p99}(c)\leq R\_{SLO}\\\ ErrorRate(c)\leq E\_{max}\\\ Memory(c)\leq M\_{budget}\\\ Correctness(c)=true \end{array} \right\\} \\]

Then choose:

\\[ \boxed{ c^\*=\arg\max\_{c\in\mathcal{F}}Goodput(c) } \\]

Additional operational headroom may justify selecting a lower concurrency than the mathematical optimum.

Consider this illustrative concurrency sweep:

| Concurrency limit | Goodput | p99 latency | Error rate |
| ----------------- | ------- | ----------- | ---------- |
| 16                | 750/s   | 35 ms       | 0.1%       |
| 32                | 1,450/s | 48 ms       | 0.1%       |
| 64                | 2,400/s | 90 ms       | 0.1%       |
| 96                | 2,900/s | 170 ms      | 0.2%       |
| 128               | 3,100/s | 280 ms      | 0.3%       |
| 192               | 3,150/s | 650 ms      | 1.2%       |
| 256               | 2,850/s | 1,400 ms    | 4.0%       |

For a p99 SLO of 300 ms and error ceiling of 0.5%, concurrency 128 provides the highest tested compliant goodput.

Concurrency 96 might be selected as the initial production setting if additional failure and burst headroom is required.

## **11.6. Interactive concurrency operating-point selection**

p99 latency ceiling

**300 ms**

Error-rate ceiling

**0.5%**

Concurrency 16

750/s · 35 ms

Concurrency 32

1,450/s · 48 ms

Concurrency 64

2,400/s · 90 ms

Concurrency 96

2,900/s · 170 ms

Concurrency 128

3,100/s · 280 ms

Concurrency 192

3,150/s · 650 ms

Concurrency 256

2,850/s · 1400 ms

Best compliant tested concurrency

# **128**

Corresponding goodput

# **3,100/s**

Uses illustrative discrete test results. Grey bars indicate configurations outside the selected constraints.

# **12. Correctness, Synchronization and Concurrent State**

Concurrency introduces correctness problems that do not exist in purely sequential execution.

In banking systems, these problems can produce incorrect balances, duplicate payments, inconsistent journals and financial loss.

## **12.1. Race conditions**

Suppose an account has a balance of 100.

Two concurrent requests attempt to withdraw 80.

Without atomic coordination:

| Step | Transaction A      | Transaction B      | Stored balance |
| ---- | ------------------ | ------------------ | -------------- |
| 1    | Read balance = 100 |                    | 100            |
| 2    |                    | Read balance = 100 | 100            |
| 3    | Validate 100 ≥ 80  |                    | 100            |
| 4    |                    | Validate 100 ≥ 80  | 100            |
| 5    | Write balance = 20 |                    | 20             |
| 6    |                    | Write balance = 20 | 20             |

Both withdrawals appear successful, but the account balance reflects only one deduction.

If both payouts occurred, 160 was withdrawn from an account containing only 100.

This is a lost-update and check-then-act race.

## **12.2. Atomicity**

An operation is atomic with respect to other operations when it appears indivisible at the relevant abstraction boundary.

For example:

```csharp
counter++;
```

Conceptually performs:

```plaintext
Read counter
Add one
Write counter
```

Concurrent execution can lose updates.

An atomic increment:

```csharp
Interlocked.Increment(ref counter);
```

provides atomic read-modify-write behavior for the counter.

However, making individual fields atomic does not automatically make a multi-field business invariant atomic.

A financial transfer changes multiple pieces of state and requires a suitable transaction or coordination boundary.

## **12.3. Thread safety**

Thread safety means an implementation preserves its specified behavior under permitted concurrent access.

Common strategies include immutable data, thread confinement, locks, atomic operations, concurrent collections and message passing.

| Strategy              | Mechanism                              | Trade-off                        |
| --------------------- | -------------------------------------- | -------------------------------- |
| Immutability          | Shared state cannot change             | Allocation and copying           |
| Thread confinement    | One execution owner                    | Limited shared access            |
| Mutex                 | Exclusive critical section             | Serialization                    |
| Reader-writer lock    | Concurrent reads                       | Writer coordination              |
| Atomic operation      | Hardware-supported synchronization     | Limited operation scope          |
| Concurrent collection | Internally synchronized data structure | Internal contention              |
| Actor                 | Message-based state ownership          | Mailbox and coordination costs   |
| Database transaction  | Transactional isolation                | Locks, versions and log overhead |

## **12.4. Lock granularity**

Consider a banking application that manages many accounts.

### **Global lock**

Transfer involving account AGlobal lockTransfer involving account BTransfer involving account CAccount updates

All transfers are serialized, even when they access unrelated accounts.

### **Account-level locks**

Operation on account ALock AOperation on account BLock BOperation on account CLock CAccount A stateAccount B stateAccount C state

Independent account operations may execute concurrently.

| Lock granularity      | Benefit                      | Cost                    |
| --------------------- | ---------------------------- | ----------------------- |
| Global                | Simple correctness reasoning | Low concurrency         |
| Account-level         | Independent accounts scale   | Multi-lock coordination |
| Field-level           | Fine-grained concurrency     | Complex invariants      |
| Optimistic versioning | Avoids some blocking         | Conflicts and retries   |

## **12.5. Serialized critical-section capacity**

For an exclusive lock held for mean duration \\(H\\):

\\[ X\_{lock}\leq\frac{1}{H} \\]

If:

\\[ H=4ms \\]

Then:

\\[ X\_{lock}\leq250/s \\]

This limit applies to work contending on that particular serialized resource.

For independent account locks, aggregate throughput may be much higher.

## **12.6. Deadlock**

Suppose two transfers acquire account locks in different orders.

Transaction AAccount lock 1Transaction BAccount lock 2HoldsHoldsWaits forWaits for

The resulting circular wait prevents both transactions from progressing.

A common local locking strategy is to acquire account locks in a globally consistent order.

For accounts with identifiers 100 and 200:

\\[ Lock(100)\rightarrow Lock(200) \\]

Both transfer directions acquire locks in the same order.

This prevents cycles among locks governed by that ordering, but does not automatically prevent every possible deadlock involving other resources.

Database transactions should still handle deadlock-victim errors appropriately.

## **12.7. Cache coherence and false sharing**

Modern multicore processors maintain coherence between caches.

When different cores modify data residing on the same cache line, ownership and invalidation traffic can occur.

False sharing happens when threads modify logically independent variables that happen to occupy the same cache line.

**False sharing**

**Separated writable data**

Cache lines are commonly 64 bytes on many contemporary general-purpose processors, although this is architecture-dependent.

False sharing can reduce CPU-parallel throughput even when application-level locks are absent.

Mitigations include thread-local accumulation, partitioned counters, less frequent shared updates and carefully verified data layout.

We will investigate cache coherence and false sharing more deeply in Lessons 022 and 027.

## **12.8. Financial correctness invariants**

For a transfer from account \\(A\\) to account \\(B\\) with amount \\(x\\):

\\[ Balance_A'=Balance_A-x \\]

\\[ Balance_B'=Balance_B+x \\]

Conservation:

\\[ Balance_A'+Balance_B' =Balance_A+Balance_B \\]

If overdrafts are prohibited:

\\[ Balance_A'\geq0 \\]

For double-entry journal records:

\\[ \sum\_{j\in Transfer}Amount_j=0 \\]

For idempotency:

\\[ Count(CommittedTransfer(idempotencyKey))\leq1 \\]

These invariants must hold across all permitted concurrent executions, not merely when requests execute sequentially.

# **13. Failure Scenarios, Overload Protection and Structured Concurrency**

## **13.1. Oversubscription**

Suppose a process has access to eight effective CPU cores and creates 1,000 continuously runnable CPU-intensive threads.

The scheduler must multiplex these threads across the available cores.

More runnable threads do not create additional CPU capacity.

Potential consequences include increased scheduling delay, context switching, cache disruption and reduced throughput.

Oversubscription is especially harmful when several nested components independently create their own parallel worker pools.

## **13.2. Thread-pool starvation**

Thread-pool starvation occurs when available worker threads cannot execute queued work promptly.

A common cause in asynchronous server applications is synchronously blocking on asynchronous operations.

```csharp
// Anti-pattern in an asynchronous request path.
public string GetAccount()
{
    return GetAccountAsync().Result;
}
```

A better implementation propagates asynchronous execution:

```csharp
public async Task<string> GetAccountAsync(
    CancellationToken cancellationToken)
{
    return await client.GetStringAsync(
        "/accounts/123",
        cancellationToken
    );
}
```

ASP.NET Core generally does not use the classic ASP.NET request synchronization context, but sync-over-async can still cause ThreadPool starvation and, in certain synchronization arrangements, deadlocks.

Incoming requestsWorkers block onasynchronous tasksFewer workers availableContinuations wait in queuesRequest latency increasesMore outstanding requests

Increasing minimum thread counts may mitigate symptoms in some workloads, but it does not eliminate the underlying blocking or downstream bottleneck.

## **13.3. Unbounded asynchronous concurrency**

The following pattern launches all operations at once:

```csharp
await Task.WhenAll(
    requests.Select(ProcessAsync)
);
```

For a small collection, this may be appropriate.

For a collection containing one million operations, it can create excessive task state, memory retention and downstream pressure.

A bounded alternative is:

```csharp
await Parallel.ForEachAsync(
    requests,
    new ParallelOptions
    {
        MaxDegreeOfParallelism = 32,
        CancellationToken = cancellationToken
    },
    async (request, ct) =>
    {
        await ProcessAsync(request, ct);
    }
);
```

The concurrency limit should be based on the downstream service's measured capacity and business requirements.

## **13.4. Backpressure and bounded queues**

Let:

- \\(\lambda\\): admitted arrival rate.
- \\(\mu\\): service capacity.
- \\(Q\\): available queue capacity.

If \\(\lambda>\mu\\):

\\[ GrowthRate=\lambda-\mu \\]

\\[ T\_{fill}=\frac{Q}{\lambda-\mu} \\]

For:

\\[ \lambda=1500/s,\quad\mu=1000/s,\quad Q=2000 \\]

\\[ T\_{fill}=\frac{2000}{500}=4s \\]

A bounded queue provides a finite buffer against bursts.

It cannot compensate for a permanent capacity deficit.

## **13.5. Interactive overload and queue simulator**

Offered arrival rate

**1,500/s**

Service capacity

**1,000/s**

Queue capacity

**2,000**

Observation duration

**10 s**

Time until queue fills

# **4.00 s**

Outstanding queued work

# **2,000**

Rejected operations

## **3,000**

Approximate queue drain duration\*

## **2.00 s**

Deterministic fluid model starting with an empty queue. Excess work is rejected once full. \*Drain duration assumes arrivals stop.

## **13.6. Admission control and bulkheads**

A bulkhead isolates resource capacity between workload classes.

API GatewayTransfer concurrency budgetBalance concurrency budgetReporting concurrencybudgetCritical transaction workersRead workersBackground workers

A large statement-export workload should not be allowed to consume every worker, connection and memory allocation required for critical payment processing.

Bulkheads may be implemented using separate queues, concurrency limiters, connection pools, compute deployments or database workload-management mechanisms.

The isolation boundary must correspond to the resource being protected.

Separate application queues alone cannot fully isolate workloads that saturate the same database CPU or storage resource.

## **13.7. Structured concurrency**

Structured concurrency associates child operations with a parent operation's lifetime.

Its objectives include:

- Children do not accidentally outlive their owning scope.
- Failures are propagated predictably.
- Cancellation is coordinated.
- Resource cleanup is explicit.
- All child completions are accounted for.

Python provides `asyncio.TaskGroup` in Python 3.11 and later.

```python
async with asyncio.TaskGroup() as group:
    account = group.create_task(load_account())
    history = group.create_task(load_history())

result = {
    "account": account.result(),
    "history": history.result()
}
```

If a child fails with a non-cancellation exception, the task group normally cancels its remaining children and waits for their termination before leaving the scope.

In C#, `Task.WhenAll` provides completion aggregation but does not automatically cancel sibling tasks when one fails.

Explicit cancellation and ownership policies are needed to achieve similar structured behavior.

## **13.8. Cancellation and deadlines**

Cancellation is cooperative.

A cancellation request does not prove that an operation stopped immediately.

In a distributed banking system:

DatabaseBanking APIClientDatabaseBanking APIClientClient may not know whether transfer committedSubmit transferExecute transactionCommit transactionClient timeoutCommit result

The client timing out does not undo a committed financial transaction.

The system must use idempotency and authoritative transfer-status lookup to resolve unknown outcomes.

A deadline defines the latest permitted completion time:

\\[ Deadline=t\_{start}+Budget \\]

Remaining budget:

\\[ Budget\_{remaining}=Deadline-t\_{now} \\]

Local elapsed-time budgets should use a monotonic clock. Across machines, propagate a suitable remaining-time or deadline representation while accounting for clock uncertainty.

# **14. Technology Comparison and Implementation Investigation**

## **14.1. C#/.NET versus Python concurrency**

| Mechanism                      | C#/.NET                                  | Python                                                   |
| ------------------------------ | ---------------------------------------- | -------------------------------------------------------- |
| Logical asynchronous operation | `Task`, `ValueTask`                      | Coroutine, `Task`, `Future`                              |
| Asynchronous syntax            | `async` / `await`                        | `async` / `await`                                        |
| Completion aggregation         | `Task.WhenAll`                           | `asyncio.gather`                                         |
| Structured task scope          | Explicit task ownership and cancellation | `asyncio.TaskGroup`                                      |
| Thread pool                    | .NET ThreadPool                          | `ThreadPoolExecutor`                                     |
| CPU-parallel loops             | `Parallel.For`, PLINQ                    | Process pools or suitable native/free-threaded execution |
| Process pool                   | External processes or libraries          | `ProcessPoolExecutor`                                    |
| Semaphore                      | `SemaphoreSlim`                          | `asyncio.Semaphore`                                      |
| Bounded work queue             | `Channel<T>`                             | `asyncio.Queue`                                          |
| Atomic operations              | `Interlocked`                            | Appropriate locks or specialized primitives              |
| Cancellation                   | `CancellationToken`                      | Task cancellation                                        |
| Monotonic timing               | `Stopwatch`                              | `time.perf_counter()`                                    |

## **14.2. Python GIL considerations**

Traditional GIL-enabled CPython permits only one thread at a time to execute Python bytecode within a given interpreter.

Consequently, adding threads to a pure-Python CPU-intensive workload does not generally provide proportional CPU parallelism.

Threads remain useful for blocking I/O and native extensions that release the GIL.

Multiprocessing can execute Python computation across separate processes.

Free-threaded CPython builds and other interpreter implementations have different behavior. Do not assume that every Python installation has the same concurrency characteristics.

## **14.3. ASP.NET Core concurrency architecture**

ASP.NET Core normally handles requests using asynchronous processing and reusable ThreadPool workers.

A conceptual request flow is:

Kestrel network I/OHTTP parsingMiddleware pipelineEndpoint executionAsync database or HTTP callSuspended request stateCompletionContinuation on availableworkerHTTP response

A request can execute on different worker threads at different stages.

Application code should not assume permanent thread affinity across `await` boundaries.

## **14.4. Database concurrency mechanisms**

| Technology        | Relevant concurrency mechanisms                           |
| ----------------- | --------------------------------------------------------- |
| SQL Server        | Locks, latches, row versioning, workers, memory grants    |
| PostgreSQL        | MVCC, backend processes, locks, parallel query workers    |
| MySQL InnoDB      | MVCC, row locks, latches, internal background threads     |
| Redis             | Command execution model, I/O threads, connection handling |
| Kafka             | Partitions, consumer groups, broker request handlers      |
| Azure Service Bus | Concurrent handlers, prefetch, message locks, sessions    |

Database concurrency is not equivalent to application concurrency.

A single database query may use multiple internal parallel workers, while many active transactions may be waiting for one serialized resource.

## **14.5. Observability commands**

.NET runtime diagnostics:

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

Investigate CPU utilization, ThreadPool thread count, queue length, completed work items, allocation rate and garbage collection.

Exact metric names depend on the runtime and diagnostic-tool versions.

Linux diagnostics:

```bash
# Per-thread CPU usage
top -H -p <PID>

# Scheduling and context switches
pidstat -w -t -p <PID> 1

# Per-thread CPU activity
pidstat -u -t -p <PID> 1

# System runnable and blocked processes
vmstat 1

# CPU utilization
mpstat -P ALL 1
```

PostgreSQL active transaction investigation:

```sql
SELECT
    state,
    wait_event_type,
    wait_event,
    COUNT(*) AS sessions
FROM pg_stat_activity
WHERE datname = current_database()
GROUP BY
    state,
    wait_event_type,
    wait_event
ORDER BY sessions DESC;
```

SQL Server active request investigation:

```sql
SELECT
    status,
    wait_type,
    COUNT(*) AS request_count
FROM sys.dm_exec_requests
WHERE session_id <> @@SPID
GROUP BY status, wait_type
ORDER BY request_count DESC;
```

These queries are point-in-time observations. Repeated sampling is necessary to estimate time-weighted average concurrency and identify persistent waits.

# **15. Standalone C#/.NET and Python Implementations**

The implementations in this section are independent laboratories rather than a cumulative project.

## **15.1. C# — Sequential versus bounded asynchronous execution**

Create a console application using .NET 8 or later:

```bash
dotnet new console -n ConcurrencyLab
cd ConcurrencyLab
```

Replace `Program.cs`:

```csharp

using System.Diagnostics;

const int OperationCount = 96;
const int ServiceMs = 10;

static async Task SimulatedIoAsync(
    int serviceMs,
    CancellationToken ct)
{
    await Task.Delay(serviceMs, ct);
}

static async Task RunAsync(
    int count,
    int concurrency,
    int serviceMs,
    CancellationToken ct)
{
    int active = 0;
    int peak = 0;
    int completed = 0;

    var stopwatch = Stopwatch.StartNew();

    await Parallel.ForEachAsync(
        Enumerable.Range(0, count),
        new ParallelOptions
        {
            MaxDegreeOfParallelism = concurrency,
            CancellationToken = ct
        },
        async (_, token) =>
        {
            int current =
                Interlocked.Increment(ref active);

            int observed;

            do
            {
                observed = Volatile.Read(ref peak);

                if (current <= observed)
                    break;
            }
            while (
                Interlocked.CompareExchange(
                    ref peak,
                    current,
                    observed
                ) != observed
            );

            try
            {
                await SimulatedIoAsync(
                    serviceMs,
                    token
                );

                Interlocked.Increment(
                    ref completed
                );
            }
            finally
            {
                Interlocked.Decrement(
                    ref active
                );
            }
        }
    );

    stopwatch.Stop();

    if (completed != count)
        throw new InvalidOperationException(
            "Completion count mismatch."
        );

    if (peak > concurrency)
        throw new InvalidOperationException(
            "Concurrency limit violated."
        );

    Console.WriteLine(
        $"Limit={concurrency,3} " +
        $"Peak={peak,3} " +
        $"Completed={completed,3} " +
        $"Elapsed={stopwatch.Elapsed.TotalSeconds:F4}s " +
        $"Throughput=" +
        $"{completed / stopwatch.Elapsed.TotalSeconds:F2}/s"
    );
}

using var cancellation =
    new CancellationTokenSource(
        TimeSpan.FromSeconds(30)
    );

// Warm-up.
await RunAsync(
    16, 4, ServiceMs, cancellation.Token
);

foreach (int concurrency in new[] { 1, 4, 16, 32 })
{
    await RunAsync(
        OperationCount,
        concurrency,
        ServiceMs,
        cancellation.Token
    );
}

```

Run:

```bash
dotnet run -c Release
```

### **Implementation analysis**

| Component                | Responsibility                              |
| ------------------------ | ------------------------------------------- |
| `Parallel.ForEachAsync`  | Bounded asynchronous iteration              |
| `MaxDegreeOfParallelism` | Maximum active iterations                   |
| `Interlocked.Increment`  | Atomic counter updates                      |
| `CompareExchange`        | Race-safe peak concurrency tracking         |
| `Volatile.Read`          | Appropriate visibility for peak observation |
| `Stopwatch`              | Monotonic elapsed-time measurement          |
| `CancellationToken`      | Cooperative cancellation                    |
| `finally`                | Ensures active counter is decremented       |

The laboratory checks two invariants:

\\[ Completed=OperationCount \\]

\\[ PeakConcurrency\leq ConfiguredLimit \\]

`Task.Delay` simulates asynchronous waiting. It does not perform real database or network I/O.

## **15.2. C# — CPU-bound parallel processing**

This laboratory compares sequential computation with parallel computation.

```csharp

using System.Diagnostics;

static long Compute(int iterations)
{
    long result = 0;

    for (long i = 0; i < iterations; i++)
    {
        result += i * i % 97;
    }

    return result;
}

const int Jobs = 32;
const int Iterations = 2_000_000;

var inputs = Enumerable
    .Repeat(Iterations, Jobs)
    .ToArray();

// Warm-up JIT compilation.
_ = Compute(Iterations);

var sw = Stopwatch.StartNew();

long[] sequential = inputs
    .Select(Compute)
    .ToArray();

sw.Stop();

double baseline =
    sw.Elapsed.TotalSeconds;

Console.WriteLine(
    $"Sequential: {baseline:F4}s"
);

foreach (int workers in new[] { 1, 2, 4, 8 })
{
    var parallel = new long[Jobs];

    sw.Restart();

    Parallel.For(
        0,
        Jobs,
        new ParallelOptions
        {
            MaxDegreeOfParallelism = workers
        },
        index =>
        {
            parallel[index] =
                Compute(inputs[index]);
        }
    );

    sw.Stop();

    if (!parallel.SequenceEqual(sequential))
        throw new InvalidOperationException(
            "Computation result mismatch."
        );

    double elapsed =
        sw.Elapsed.TotalSeconds;

    double speedup =
        baseline / elapsed;

    Console.WriteLine(
        $"Workers={workers} " +
        $"Elapsed={elapsed:F4}s " +
        $"Speedup={speedup:F2}x " +
        $"Efficiency={speedup / workers:P1}"
    );
}

```

This implementation uses independent output positions, avoiding a shared accumulator in the parallel loop.

The actual speedup will depend on effective CPU capacity, JIT behavior, memory hierarchy and scheduling.

## **15.3. C# — Bounded producer-consumer pipeline**

`Channel<T>` supports asynchronous producer-consumer communication.

The following standalone example creates a bounded queue with four consumers.

```csharp

using System.Threading.Channels;

var channel = Channel.CreateBounded<int>(
    new BoundedChannelOptions(32)
    {
        FullMode = BoundedChannelFullMode.Wait,
        SingleWriter = true,
        SingleReader = false
    }
);

using var cancellation =
    new CancellationTokenSource(
        TimeSpan.FromSeconds(10)
    );

CancellationToken ct = cancellation.Token;

int processed = 0;

async Task ProduceAsync()
{
    Exception? failure = null;

    try
    {
        for (int i = 0; i < 100; i++)
        {
            await channel.Writer.WriteAsync(i, ct);
        }
    }
    catch (Exception ex)
    {
        failure = ex;
        throw;
    }
    finally
    {
        channel.Writer.TryComplete(failure);
    }
}

async Task ConsumeAsync(int workerId)
{
    await foreach (
        int item in channel.Reader.ReadAllAsync(ct))
    {
        await Task.Delay(10, ct);

        Interlocked.Increment(ref processed);

        Console.WriteLine(
            $"Worker {workerId}: {item}"
        );
    }
}

async Task SuperviseAsync(Func<Task> operation)
{
    try
    {
        await operation();
    }
    catch
    {
        cancellation.Cancel();
        throw;
    }
}

Task[] consumers = Enumerable
    .Range(0, 4)
    .Select(id =>
        SuperviseAsync(() => ConsumeAsync(id))
    )
    .ToArray();

Task producer = SuperviseAsync(ProduceAsync);

await Task.WhenAll(
    consumers.Append(producer)
);

if (processed != 100)
    throw new InvalidOperationException(
        "Incomplete processing."
    );

Console.WriteLine(
    $"Processed: {processed}"
);

```

### **Backpressure mechanism**

When the channel contains 32 waiting items, `WriteAsync` waits until a consumer frees capacity.

With four consumers:

\\[ L\_{queued}\leq32 \\]

\\[ L\_{processing}\leq4 \\]

Therefore:

\\[ L\_{accepted,unfinished}\leq36 \\]

This excludes producer-side work that has not yet entered the channel.

The channel is in memory. It does not provide durable message storage or financial exactly-once processing.

## **15.4. C# — Fail-fast cancellation for independent dependencies**

The following pattern propagates failure from one dependency to its siblings.

```csharp
public static async Task<T[]> RunDependenciesAsync<T>(
    IEnumerable<Func<CancellationToken, Task<T>>> operations,
    CancellationToken cancellationToken)
{
    using var scope =
        CancellationTokenSource
            .CreateLinkedTokenSource(
                cancellationToken
            );

    async Task<T> RunOneAsync(
        Func<CancellationToken, Task<T>> operation)
    {
        try
        {
            return await operation(scope.Token);
        }
        catch
        {
            scope.Cancel();
            throw;
        }
    }

    // Materialize input before starting child operations.
    var functions = operations.ToArray();

    Task<T>[] children = functions
        .Select(RunOneAsync)
        .ToArray();

    return await Task.WhenAll(children);
}
```

Important properties:

- Child tasks receive a shared linked cancellation token.
- Failure requests cancellation of siblings.
- The method waits for all started children to terminate.
- Cancellation remains cooperative.
- The method is intended for a small, bounded dependency set.

This is not a universal replacement for structured-concurrency frameworks.

## **15.5. C# — Safe local account locking**

The following example illustrates atomicity for two in-memory accounts.

```csharp
public sealed class Account
{
    public long Id { get; }

    internal object Gate { get; } = new();

    internal long BalanceCents;

    public Account(long id, long initialBalance)
    {
        if (initialBalance < 0)
            throw new ArgumentOutOfRangeException();

        Id = id;
        BalanceCents = initialBalance;
    }

    public long GetBalance()
    {
        lock (Gate)
            return BalanceCents;
    }
}

public static class TransferEngine
{
    public static bool Transfer(
        Account source,
        Account destination,
        long amountCents)
    {
        if (amountCents <= 0)
            throw new ArgumentOutOfRangeException();

        if (source.Id == destination.Id)
            throw new ArgumentException(
                "Accounts must be distinct."
            );

        Account first =
            source.Id < destination.Id
                ? source
                : destination;

        Account second =
            source.Id < destination.Id
                ? destination
                : source;

        lock (first.Gate)
        {
            lock (second.Gate)
            {
                if (source.BalanceCents < amountCents)
                    return false;

                long newSource = checked(
                    source.BalanceCents - amountCents
                );

                long newDestination = checked(
                    destination.BalanceCents + amountCents
                );

                source.BalanceCents = newSource;
                destination.BalanceCents = newDestination;

                return true;
            }
        }
    }
}
```

The implementation calculates both new balances before modifying either account, preventing partial mutation if checked arithmetic detects overflow.

It assumes a unique in-memory account object per account identifier and that all accesses follow the same locking protocol.

It is not a production ledger: there is no durable journal, database transaction, idempotency mechanism or cross-process synchronization.

## **15.6. Python — Bounded asynchronous processing with structured concurrency**

```python

import asyncio
import time


async def main():
    queue = asyncio.Queue(maxsize=32)

    worker_count = 4
    operation_count = 100

    completed = 0
    active = 0
    peak = 0

    async def producer():
        for item in range(operation_count):
            await queue.put(item)

        # One termination marker per worker.
        for _ in range(worker_count):
            await queue.put(None)

    async def consumer():
        nonlocal completed, active, peak

        while True:
            item = await queue.get()

            try:
                if item is None:
                    return

                active += 1
                peak = max(peak, active)

                try:
                    await asyncio.sleep(0.01)
                    completed += 1
                finally:
                    active -= 1

            finally:
                queue.task_done()

    started = time.perf_counter()

    async with asyncio.TaskGroup() as group:
        group.create_task(producer())

        for _ in range(worker_count):
            group.create_task(consumer())

    elapsed = time.perf_counter() - started

    assert completed == operation_count
    assert peak <= worker_count

    print("Completed:", completed)
    print("Peak concurrency:", peak)
    print("Throughput:", completed / elapsed)


asyncio.run(main())

```

This example requires Python 3.11 or later.

The bounded queue limits waiting work, while the fixed consumer population limits active processing.

Counter updates between suspension points are safe for this single-event-loop implementation. They are not a general thread-safe counter mechanism.

# **16. Enterprise Banking Engineering Scenario — Complete Concurrency and Capacity Case Study**

We will reuse the illustrative banking workload from Lesson 013 and extend it with concurrency, resource occupancy, dependency limits and overload protection.

## **16.1. Baseline workload**

| Operation           | Peak throughput    | Mean API response time |
| ------------------- | ------------------ | ---------------------- |
| Balance inquiry     | 1,800 RPS          | 50 ms                  |
| Transaction history | 514 RPS            | 150 ms                 |
| Financial transfer  | 232 TPS            | 160 ms                 |
| Total               | 2,546 operations/s | Workload-weighted mean |

Additional infrastructure assumptions:

| Resource                       | Configuration             |
| ------------------------------ | ------------------------- |
| Application instances          | 3                         |
| CPU per application instance   | 4 equivalent cores        |
| Total application CPU          | 12 cores                  |
| Database CPU                   | 8 cores                   |
| Connection budget              | 90                        |
| Connection budget per instance | 30                        |
| Replication                    | Primary plus two replicas |
| Financial journal entries      | 2 per transfer            |
| Business events                | 3 per transfer            |
| Event subscriptions            | 4                         |

These are educational design assumptions, not measured production infrastructure.

## **16.2. Active users and request generation**

Assume 100,000 active interactive clients, each issuing one request at a time.

The average response time is:

\\[ R\_{mix}= \frac{ 1800(0.05)+514(0.15)+232(0.16) }{2546} \\]

\\[ R\_{mix}= \frac{204.22}{2546} \\]

\\[ R\_{mix}\approx0.080212s \\]

Using the interactive response-time law:

\\[ N=X(R+Z) \\]

Solving for mean think time:

\\[ Z=\frac{N}{X}-R \\]

\\[ Z=\frac{100000}{2546}-0.080212 \\]

\\[ Z\approx39.197s \\]

Thus 100,000 interactive clients could generate approximately 2,546 RPS if they issue a request about every 39.28 seconds on average.

This model does not describe clients that independently launch multiple concurrent requests.

## **16.3. API in-flight concurrency**

Apply Little's Law to each workload class.

Balance inquiries:

\\[ L\_{balance}=1800(0.05)=90 \\]

Transaction history:

\\[ L\_{history}=514(0.15)=77.1 \\]

Transfers:

\\[ L\_{transfer}=232(0.16)=37.12 \\]

Total:

\\[ \boxed{ L\_{API}=90+77.1+37.12=204.22 } \\]

Balance inquiries

Financial transfers

Transaction history

History requests account for approximately 20% of traffic but 37.8% of outstanding requests because they have higher mean response times.

This demonstrates why RPS distribution and concurrency distribution differ.

## **16.4. Application CPU occupancy**

Reuse the service-demand assumptions from Lesson 013.

| Operation | Rate    | CPU demand | Core-equivalents |
| --------- | ------- | ---------- | ---------------- |
| Balance   | 1,800/s | 1 ms       | 1.800            |
| History   | 514/s   | 3 ms       | 1.542            |
| Transfer  | 232/s   | 5 ms       | 1.160            |
| Total     | 2,546/s | —          | 4.502            |

Application CPU utilization:

\\[ U\_{app}=\frac{4.502}{12} \\]

\\[ U\_{app}=37.52\\% \\]

Mean in-flight API requests:

\\[ L\_{API}=204.22 \\]

Mean application CPU occupancy:

\\[ L\_{CPU}=4.502 \\]

Ratio:

\\[ \frac{204.22}{4.502}\approx45.36 \\]

There are approximately 45 outstanding API requests for every occupied application CPU core-equivalent.

This does not mean 45 requests execute simultaneously on each core. Most request time is spent outside application CPU execution.

## **16.5. Blocking worker versus asynchronous server model**

Suppose a traditional blocking implementation retains one worker for the entire request duration.

Mean occupied workers:

\\[ L\_{workers}\approx204.22 \\]

If each of the three instances supports only 50 blocking request workers:

\\[ P\_{workers}=150 \\]

The desired average occupancy exceeds available worker capacity.

Using the baseline mean request duration as an idealized worker hold time:

\\[ X\_{worker}\leq\frac{150}{0.080212} \\]

\\[ X\_{worker}\lesssim1870/s \\]

This is below the target 2,546 RPS.

An asynchronous server can support the same logical request population using fewer simultaneously executing worker threads, provided the dependencies and providers support appropriate asynchronous execution.

The actual ThreadPool size must be measured; it cannot be inferred directly from the 4.502 average CPU core-equivalents.

## **16.6. Database connection occupancy**

| Operation | Rate    | Connection hold time | Mean occupied connections |
| --------- | ------- | -------------------- | ------------------------- |
| Balance   | 1,800/s | 4 ms                 | 7.20                      |
| History   | 514/s   | 15 ms                | 7.71                      |
| Transfer  | 232/s   | 35 ms                | 8.12                      |
| Total     |         |                      | 23.03                     |

\\[ L\_{connections}=23.03 \\]

With a 90-connection budget:

\\[ U\_{pool}=\frac{23.03}{90}=25.59\\% \\]

Under balanced traffic:

\\[ L\_{pool,instance}=\frac{23.03}{3} \\]

\\[ L\_{pool,instance}\approx7.68 \\]

If one application instance fails:

\\[ L\_{pool,remaining-instance}= \frac{23.03}{2} \\]

\\[ L\_{pool,remaining-instance}=11.515 \\]

The remaining instances each have a configured maximum of 30 connections, giving substantial modeled average occupancy headroom.

However, pool wait percentiles and connection imbalance must be measured.

## **16.7. Database transaction concurrency**

Assume a transfer occupies its database connection for 35 ms but spends only 25 ms inside the actual transaction boundary.

Then:

\\[ L\_{transfer,txn}=232(0.025) \\]

\\[ \boxed{L\_{transfer,txn}=5.8} \\]

The three relevant populations are:

| Transfer boundary             | Mean concurrency |
| ----------------------------- | ---------------- |
| Complete API transfer request | 37.12            |
| Occupied database connection  | 8.12             |
| Active financial transaction  | 5.80             |

A system may have dozens of financial requests outstanding while only a handful are actively executing database transactions.

## **16.8. Account-level contention and hot accounts**

Assume 30% of transfers contend on one settlement account.

\\[ \lambda\_{hot}=232(0.3)=69.6/s \\]

If each transfer holds the exclusive account resource for 4 ms:

\\[ U\_{hot}=69.6(0.004) \\]

\\[ U\_{hot}=27.84\\% \\]

If the critical section grows to 15 ms:

\\[ U\_{required}=69.6(0.015) \\]

\\[ U\_{required}=104.4\\% \\]

The serialized account resource can no longer sustain the offered hot-account workload.

Maximum hot-account throughput:

\\[ X\_{hot,max}=\frac{1}{0.015} \\]

\\[ X\_{hot,max}=66.67/s \\]

With 30% of all transfers requiring that account:

\\[ X\_{transfer,max}\leq\frac{66.67}{0.3} \\]

\\[ X\_{transfer,max}\leq222.22/s \\]

This is below the target of 232 TPS, even though the database may have spare CPU and connections.

**A business-level serialization bottleneck can dominate infrastructure capacity.**

## **16.9. Interactive hot-account contention model**

Financial transfer rate

**232 TPS**

Transfers contending on hot account

**30%**

Mean exclusive lock occupancy

**4 ms**

Required hot-account utilization

# **27.84%**

Total transfer capacity bound

# **833.3 TPS**

Under an additional M/M/1 approximation, mean hot-account response time would be 5.54 ms.Single serialized account resource with fixed average occupancy. The optional queueing estimate assumes exponential service and Poisson arrivals.

## **16.10. Asynchronous dependency calls**

Assume every financial transfer requires two independent prechecks:

| Dependency               | Mean duration | Call rate |
| ------------------------ | ------------- | --------- |
| Fraud risk evaluation    | 40 ms         | 232/s     |
| Beneficiary verification | 25 ms         | 232/s     |

Fraud-service occupancy:

\\[ L\_{fraud}=232(0.04)=9.28 \\]

Beneficiary-service occupancy:

\\[ L\_{beneficiary}=232(0.025)=5.8 \\]

Combined:

\\[ L\_{dependencies}=15.08 \\]

If executed sequentially, the illustrative precheck critical path is:

\\[ 40+25=65ms \\]

If executed concurrently:

\\[ \max(40,25)=40ms \\]

Potential deterministic latency saving:

\\[ 25ms \\]

At unchanged throughput, the corresponding reduction in mean transfer-request occupancy is approximately:

\\[ \Delta L=232(0.025)=5.8 \\]

For variable dependency durations, the expected maximum must be measured or modeled from their joint distribution.

## **16.11. Correct transfer execution architecture**

Required replicaFinancial databaseBeneficiary serviceFraud serviceBanking APIClientRequired replicaFinancial databaseBeneficiary serviceFraud serviceBanking APIClientpar[Independent precheck][Independent precheck]Transfer with idempotency keyAdmission and authenticationEvaluate riskRisk resultVerify beneficiaryVerification resultAcquire connection and begin transactionValidate idempotency and account invariantsApply debit, credit, journal and outboxRequired log replicationRequired acknowledgmentDurable commit resultTransfer receipt

The independent prechecks may run concurrently.

The authoritative financial updates must preserve the transaction's required atomicity and isolation.

Prechecks that can become stale must be revalidated where required by the business contract.

## **16.12. Message consumer concurrency**

From Lesson 013:

\\[ X\_{events}=232(3)=696/s \\]

With four subscriptions:

\\[ X\_{deliveries}=696(4)=2784/s \\]

Assume each subscription receives all 696 events/s and has mean processing duration of 20 ms.

Per-subscription active service demand:

\\[ L\_{consumer}=696(0.02) \\]

\\[ L\_{consumer}=13.92 \\]

For a 70% target service-slot utilization:

\\[ c\geq\frac{13.92}{0.7} \\]

\\[ c\geq19.89 \\]

Choose an initial planning value of 20 concurrent handlers per subscription.

Across four subscriptions:

\\[ c\_{total}=80 \\]

The idealized service capacity per subscription is:

\\[ \mu=\frac{20}{0.02}=1000/s \\]

This assumes independent messages and sufficient CPU, database and broker capacity.

Message ordering requirements, session locks, partition assignments and downstream contention can reduce effective concurrency.

## **16.13. Bounded queue sizing**

Suppose one subscription temporarily receives 1,200 messages/s while its consumers process 1,000/s.

Backlog growth:

\\[ GrowthRate=200/s \\]

For a burst lasting five seconds:

\\[ Q\_{required}=200(5)=1000 \\]

An available queue capacity of 1,000 messages could absorb this deterministic burst.

When traffic returns to 696/s:

\\[ DrainRate=1000-696=304/s \\]

\\[ T\_{drain}=\frac{1000}{304} \\]

\\[ T\_{drain}\approx3.29s \\]

For a durable broker, backlog may reside outside application memory.

However, local prefetch buffers and active handlers still require explicit limits.

## **16.14. Proposed API concurrency budgets**

The following are starting configurations for validation, not proven production settings.

| Workload            | Mean in-flight population | Proposed cluster limit |
| ------------------- | ------------------------- | ---------------------- |
| Balance inquiries   | 90                        | 180                    |
| Transaction history | 77.1                      | 150                    |
| Transfers           | 37.12                     | 90                     |
| Total               | 204.22                    | 420                    |

With three application instances, an initial per-instance allocation could be:

| Workload  | Per-instance limit |
| --------- | ------------------ |
| Balance   | 60                 |
| History   | 50                 |
| Transfers | 30                 |
| Total     | 140                |

After losing one instance, aggregate request admission capacity falls to 280.

The modeled average demand of 204.22 remains below that limit, assuming unchanged service durations and balanced routing.

However, mean occupancy alone does not establish the probability of rejection. Load variability and tail latency must be included in validation.

## **16.15. Proposed downstream concurrency limits**

| Dependency                 | Mean occupied slots | Initial cluster limit |
| -------------------------- | ------------------- | --------------------- |
| Fraud service              | 9.28                | 30                    |
| Beneficiary service        | 5.80                | 18                    |
| Database connections       | 23.03               | 90                    |
| Financial transaction gate | 5.80                | 24                    |
| Each message subscription  | 13.92               | 20                    |

The financial transaction gate limits admitted transaction attempts; it does not replace database isolation or locking.

Cluster limits must either be distributed correctly across instances or enforced at an appropriate shared resource boundary.

## **16.16. Normal versus overloaded operation**

Assume offered traffic increases by 50%, with the same workload mix.

\\[ X\_{offered}=2546(1.5)=3819\ RPS \\]

Application CPU demand:

\\[ D\_{app}=4.502(1.5)=6.753 \\]

Database CPU demand:

\\[ D\_{DB}=4.812(1.5)=7.218 \\]

Database CPU utilization:

\\[ U\_{DB}=\frac{7.218}{8}=90.225\\% \\]

The database is now much closer to saturation.

If mean API response time increases to 250 ms and all offered requests continue completing:

\\[ L=3819(0.25)=954.75 \\]

This is more than twice the proposed cluster admission limit of 420.

The architecture must therefore reject, defer or reduce some work rather than allow every request to remain outstanding indefinitely.

| Metric                                    | Baseline    | Illustrative overload |
| ----------------------------------------- | ----------- | --------------------- |
| Offered API traffic                       | 2,546 RPS   | 3,819 RPS             |
| Application CPU demand                    | 4.502 cores | 6.753 cores           |
| Database CPU demand                       | 4.812 cores | 7.218 cores           |
| Database CPU utilization                  | 60.15%      | 90.23%                |
| Assumed mean API latency                  | 80.21 ms    | 250 ms                |
| Required mean concurrency if all complete | 204.22      | 954.75                |
| Proposed admission ceiling                | 420         | 420                   |

The overloaded latency is an illustrative assumption, not a prediction derived from database CPU utilization alone.

## **16.17. Interactive banking concurrency simulator**

Traffic multiplier

**1×**

API latency multiplier

**1×**

Available application instances

**3**

Database CPU cores

**8**

API admission slots per instance

**140**

Database connection occupancy multiplier

**1×**

Offered API traffic

# **2,546 RPS**

Offered financial transfers

# **232.0 TPS**

API admission slots

204.2 / 420

Application CPU cores

4.5 / 12

Database CPU cores

4.8 / 8

Database connections

23.0 / 90

All modeled average demands fit within configured limits. This does not establish tail-latency or rejection-rate compliance.Fixed workload mixture and per-operation CPU demand. Latency and connection occupancy multipliers are independently adjustable assumptions.

## **16.18. Complete overload protection architecture**

Banking clientsGateway rate limitingPer-class admission controlBalance bulkheadHistory bulkheadTransfer bulkheadBounded dependencyfan-outTransaction concurrencygateConnection poolsFinancial databaseDurable transaction logTransactional outboxDurable message brokerBounded consumer workersResource pressureConsumer pressure

The design contains multiple concurrency boundaries because each protects a different resource.

A single global request semaphore would be insufficient to manage every downstream bottleneck.

# **17. Practical Laboratories and Controlled Experiments**

Two controlled Python experiments were actually executed for this lesson:

- An I/O-wait simulation comparing sequential and bounded asynchronous execution.
- A CPU-bound computation comparing sequential execution, thread pools and process pools.

The experiments use standalone workloads and do not require a deployed banking application.

## **Laboratory 1 — I/O-bound concurrency experiment**

### **17.1. Experimental objective**

Measure how increasing logical concurrency affects the completion time of independent operations that spend most of their lifetime waiting.

### **Experimental configuration**

| Parameter                  | Actual configuration  |
| -------------------------- | --------------------- |
| Runtime                    | CPython 3.13.5        |
| Operations per run         | 96                    |
| Simulated I/O duration     | 10 ms                 |
| Concurrency configurations | 1, 4, 16, 32          |
| Repetitions                | 3 per configuration   |
| Timing source              | `time.perf_counter()` |
| Reported statistic         | Median elapsed time   |
| Workload                   | Finite burst          |

### **Mathematical prediction**

For 96 operations:

\\[ T\_{ideal}(c)= \left\lceil\frac{96}{c}\right\rceil(0.01) \\]

The theoretical predictions are:

| Concurrency | Execution waves | Ideal elapsed time | Ideal throughput |
| ----------- | --------------- | ------------------ | ---------------- |
| 1           | 96              | 960 ms             | 100/s            |
| 4           | 24              | 240 ms             | 400/s            |
| 16          | 6               | 60 ms              | 1,600/s          |
| 32          | 3               | 30 ms              | 3,200/s          |

### **Python implementation used for execution**

```python

import asyncio
import time
import statistics


async def io_trial(n, concurrency):
    semaphore = asyncio.Semaphore(concurrency)

    async def job():
        async with semaphore:
            await asyncio.sleep(0.01)

    started = time.perf_counter()

    await asyncio.gather(
        *(job() for _ in range(n))
    )

    return time.perf_counter() - started


async def main():
    for concurrency in (1, 4, 16, 32):
        durations = [
            await io_trial(96, concurrency)
            for _ in range(3)
        ]

        median = statistics.median(durations)

        print(
            concurrency,
            round(median, 5),
            round(96 / median, 2)
        )


asyncio.run(main())

```

### **Actual execution results**

Sequential median elapsed time

# **1,085.66 ms**

32-way asynchronous elapsed time

# **32.39 ms**

Sequential throughput

# **88.43/s**

32-way asynchronous throughput

# **2,963.88/s**

| Concurrency | Ideal duration | Measured median duration | Measured throughput |
| ----------- | -------------- | ------------------------ | ------------------- |
| 1           | 960 ms         | 1,085.66 ms              | 88.43/s             |
| 4           | 240 ms         | 254.44 ms                | 377.30/s            |
| 16          | 60 ms          | 65.02 ms                 | 1,476.47/s          |
| 32          | 30 ms          | 32.39 ms                 | 2,963.88/s          |

Ideal throughput

Measured throughput

0/s850/s1.7K/s2.6K/s3.4K/s141632

### **Measured versus theoretical capacity**

| Concurrency | Measured / ideal throughput |
| ----------- | --------------------------- |
| 1           | 88.43%                      |
| 4           | 94.32%                      |
| 16          | 92.28%                      |
| 32          | 92.62%                      |

Measured relative speedup:

\\[ Speedup\_{32}= \frac{1.08566}{0.03239} \\]

\\[ \boxed{Speedup\_{32}\approx33.52} \\]

This measured relative speedup slightly exceeds 32 because the sequential baseline experienced proportionally more timing and scheduling overhead.

It does not violate Amdahl's Law or demonstrate 33.52-way CPU parallelism. The assumptions of a constant-cost CPU-parallel speedup model do not apply to this asynchronous timer experiment.

### **Engineering interpretation**

The experiment demonstrates that overlapping independent waits can dramatically reduce total completion time.

It also demonstrates the importance of distinguishing:

\\[ \text{Logical concurrency} \\]

from:

\\[ \text{Simultaneous CPU execution} \\]

The event loop can manage many outstanding timers without requiring a dedicated thread per timer.

### **Experimental limitations**

The workload used simulated waiting through `asyncio.sleep`, not real network or storage I/O. It created 96 tasks before limiting active execution with a semaphore.

Only three repetitions were performed. Confidence intervals, CPU consumption, memory allocation and per-operation tail latency were not measured.

## **Laboratory 2 — CPU-bound concurrency and parallelism**

### **17.2. Experimental objective**

Compare the performance of independent pure-Python computations under three execution models:

1. Sequential execution.
2. Thread-pool concurrency.
3. Process-pool parallelism.

### **Actual environment**

| Resource                      | Observed configuration                  |
| ----------------------------- | --------------------------------------- |
| Python runtime                | CPython 3.13.5                          |
| CPU affinity                  | 5 logical processors                    |
| Container CPU quota           | 400,000 µs per 100,000 µs               |
| Effective aggregate CPU quota | 4 CPU-equivalents                       |
| Independent jobs per run      | 8                                       |
| Loop iterations per job       | 400,000                                 |
| Repetitions                   | 3                                       |
| Timing                        | Includes executor creation and shutdown |

The container's CPU quota is equivalent to four CPU-seconds per second. It does not guarantee four dedicated physical cores.

### **CPU workload**

Each job calculates:

\\[ F(n)=\sum\_{i=0}^{n-1}(i^2\bmod97) \\]

For:

\\[ n=400000 \\]

The workload consists primarily of Python integer arithmetic and iteration.

### **Executed Python implementation**

Save as `cpu_concurrency_lab.py`.

```python

import time
import statistics
from concurrent.futures import (
    ThreadPoolExecutor,
    ProcessPoolExecutor,
)


def cpu_work(n):
    return sum(
        i * i % 97
        for i in range(n)
    )


def main():
    jobs = 8
    iterations = 400_000

    expected = [
        cpu_work(iterations)
        for _ in range(jobs)
    ]

    for kind in ("serial", "thread", "process"):

        worker_counts = (
            [1] if kind == "serial"
            else [2, 4]
        )

        for workers in worker_counts:

            durations = []

            for _ in range(3):

                started = time.perf_counter()

                if kind == "serial":

                    result = [
                        cpu_work(iterations)
                        for _ in range(jobs)
                    ]

                else:

                    executor_class = (
                        ThreadPoolExecutor
                        if kind == "thread"
                        else ProcessPoolExecutor
                    )

                    with executor_class(
                        max_workers=workers
                    ) as executor:

                        result = list(
                            executor.map(
                                cpu_work,
                                [iterations] * jobs
                            )
                        )

                elapsed = (
                    time.perf_counter() - started
                )

                durations.append(elapsed)

                assert result == expected

            median = statistics.median(
                durations
            )

            print(
                kind,
                workers,
                round(median, 5)
            )


if __name__ == "__main__":
    main()

```

The `__main__` guard is important for portable process-pool execution.

### **Actual execution results**

| Execution model | Workers | Median elapsed time | Relative speedup |
| --------------- | ------- | ------------------- | ---------------- |
| Sequential      | 1       | 415.76 ms           | 1.000×           |
| Thread pool     | 2       | 397.69 ms           | 1.045×           |
| Thread pool     | 4       | 332.42 ms           | 1.251×           |
| Process pool    | 2       | 275.23 ms           | 1.511×           |
| Process pool    | 4       | 470.31 ms           | 0.884×           |

0 ms150 ms300 ms450 ms600 msSequential2 threads4 threads2 processes4 processes

Lower elapsed time is better. These are actual synthetic measurements from the current execution environment.

### **Speedup comparison**

0×0.4×0.8×1.2×1.6×Sequential2 threads4 threads2 processes4 processes

The best measured configuration in this experiment was two worker processes.

\\[ Speedup\_{process,2}= \frac{415.76}{275.23} \\]

\\[ Speedup\_{process,2}\approx1.511 \\]

Parallel efficiency:

\\[ E_2=\frac{1.511}{2} \\]

\\[ E_2\approx75.53\\% \\]

Four worker processes performed worse than sequential execution:

\\[ Speedup\_{process,4}=0.884 \\]

This is an important result: increasing the number of parallel workers did not improve performance monotonically.

### **Why might four processes perform worse?**

Possible explanations include process creation overhead, scheduling interference, shared execution-environment variability, CPU quota behavior and insufficient workload granularity.

The experiment did not independently measure these factors, so it cannot establish which one caused the observed slowdown.

Similarly, the modest measured thread-pool speedup does not establish parallel execution of pure-Python bytecode. Interpreter build characteristics, CPU frequency variation and experimental noise would require further investigation.

### **Mathematical process-pool overhead model**

For \\(p\\) workers:

\\[ T_p= T\_{startup}+ T\_{serialization}+ T\_{communication}+ T\_{computation}+ T\_{shutdown} \\]

An idealized approximation:

\\[ T_p\approx O_p+\frac{T_1}{p} \\]

Parallel execution is beneficial when:

\\[ O_p+\frac{T_1}{p}\<T_1 \\]

Rearranging:

\\[ \boxed{ O_p\<T_1\left(1-\frac{1}{p}\right) } \\]

For small jobs, executor overhead can dominate the computation.

A more complete experiment should separately measure cold executor startup and warm executor reuse.

### **Actual verification**

All 15 measured CPU experiment runs completed successfully.

Each run performed eight independent computations, giving:

\\[ 15(8)=120\ jobs \\]

Measured loop iterations:

\\[ 120(400000)=48,000,000 \\]

All result-equality assertions passed.

An additional eight baseline computations were executed to establish expected results.

## **Laboratory 3 — Controlled lock contention in C#**

### **17.3. Objective**

Compare shared-lock accumulation with partitioned local accumulation.

```csharp

using System.Diagnostics;

const int Workers = 8;
const int Iterations = 1_000_000;

long shared = 0;
object gate = new();

var stopwatch = Stopwatch.StartNew();

Parallel.For(
    0,
    Workers,
    new ParallelOptions
    {
        MaxDegreeOfParallelism = Workers
    },
    _ =>
    {
        for (int i = 0; i < Iterations; i++)
        {
            lock (gate)
            {
                shared++;
            }
        }
    }
);

stopwatch.Stop();

double sharedSeconds =
    stopwatch.Elapsed.TotalSeconds;

var partial = new long[Workers];

stopwatch.Restart();

Parallel.For(
    0,
    Workers,
    new ParallelOptions
    {
        MaxDegreeOfParallelism = Workers
    },
    worker =>
    {
        long local = 0;

        for (int i = 0; i < Iterations; i++)
        {
            local++;
        }

        partial[worker] = local;
    }
);

long total = partial.Sum();

stopwatch.Stop();

long expected =
    (long)Workers * Iterations;

if (shared != expected || total != expected)
    throw new InvalidOperationException(
        "Incorrect accumulation."
    );

Console.WriteLine(
    $"Shared lock: {sharedSeconds:F4}s"
);

Console.WriteLine(
    $"Local accumulation: " +
    $"{stopwatch.Elapsed.TotalSeconds:F4}s"
);

```

### **Expected behavior**

The shared-lock implementation performs eight million critical-section acquisitions.

The partitioned implementation accumulates independently and merges eight partial results.

This can reduce synchronization overhead dramatically.

The local loop may also be optimized by the JIT compiler, so this simple example should not be used to quantify pure lock cost without inspecting generated code and using a more controlled benchmark.

This C# laboratory was not executed.

## **Laboratory 4 — ASP.NET Core concurrency limiting**

### **17.4. Objective**

Implement bounded request admission for an expensive synthetic banking endpoint.

Create an ASP.NET Core application:

```bash
dotnet new web -n BankingConcurrencyLab
cd BankingConcurrencyLab
```

Replace `Program.cs`:

```csharp

using Microsoft.AspNetCore.RateLimiting;
using System.Threading.RateLimiting;

var builder =
    WebApplication.CreateBuilder(args);

builder.Services.AddRateLimiter(options =>
{
    options.RejectionStatusCode =
        StatusCodes.Status503ServiceUnavailable;

    options.AddConcurrencyLimiter(
        "banking-read",
        limiter =>
        {
            limiter.PermitLimit = 32;

            limiter.QueueLimit = 64;

            limiter.QueueProcessingOrder =
                QueueProcessingOrder.OldestFirst;
        }
    );
});

var app = builder.Build();

app.UseRateLimiter();

app.MapGet(
    "/accounts/{id:long}",
    async (
        long id,
        CancellationToken cancellationToken
    ) =>
    {
        // Synthetic asynchronous dependency.
        await Task.Delay(
            50,
            cancellationToken
        );

        return Results.Ok(new
        {
            AccountId = id,
            BalanceCents = 100_000,
            Synthetic = true
        });
    }
)
.RequireRateLimiting("banking-read");

app.Run();

```

Run:

```bash
dotnet run --urls http://localhost:5000
```

### **Modeled capacity**

For 32 active permits and 50 ms simulated service duration:

\\[ X\_{ideal}=\frac{32}{0.05} \\]

\\[ X\_{ideal}=640\ RPS \\]

Maximum queued work inside the limiter:

\\[ L\_{queue}\leq64 \\]

Maximum active plus queued operations within that boundary:

\\[ L\leq32+64=96 \\]

Other parts of the HTTP stack may retain additional connections or requests.

### **k6 concurrency sweep**

```javascript
import http from "k6/http";

export const options = {
    vus: Number(__ENV.VUS || 32),
    duration: "30s",
};

export default function () {
    http.get(
        "http://localhost:5000/accounts/123",
        { timeout: "2s" }
    );
}
```

Run:

```bash
k6 run -e VUS=8 concurrency-test.js
k6 run -e VUS=32 concurrency-test.js
k6 run -e VUS=64 concurrency-test.js
k6 run -e VUS=128 concurrency-test.js
k6 run -e VUS=256 concurrency-test.js
```

Investigate the relationship between virtual users, successful RPS, HTTP 503 responses, request latency, active requests and runtime worker activity.

This is a closed-loop workload. An open-loop arrival-rate test should additionally be used to evaluate overload behavior.

The ASP.NET Core and k6 laboratories were not executed.

## **Laboratory 5 — Database transaction concurrency**

### **17.5. Objective**

Investigate the difference between independent-account processing and hot-account contention.

Use a disposable PostgreSQL database.

```sql
CREATE TABLE lab_accounts (
    account_id BIGINT PRIMARY KEY,
    balance_cents BIGINT NOT NULL
        CHECK (balance_cents >= 0)
);

INSERT INTO lab_accounts
SELECT
    id,
    1000000
FROM generate_series(1, 10000) AS id;
```

Create `hot-account.sql`:

```sql
BEGIN;

UPDATE lab_accounts
SET balance_cents = balance_cents + 1
WHERE account_id = 1;

COMMIT;
```

Create `distributed-accounts.sql`:

```sql
\set account_id random(1, 10000)

BEGIN;

UPDATE lab_accounts
SET balance_cents = balance_cents + 1
WHERE account_id = :account_id;

COMMIT;
```

Run separate tests:

```bash
pgbench -n -c 1 -j 1 -T 30 \
  -f hot-account.sql labdb

pgbench -n -c 16 -j 4 -T 30 \
  -f hot-account.sql labdb

pgbench -n -c 16 -j 4 -T 30 \
  -f distributed-accounts.sql labdb

pgbench -n -c 64 -j 8 -T 30 \
  -f distributed-accounts.sql labdb
```

### **Investigation matrix**

| Experiment                       | Concurrency | Main resource behavior                    |
| -------------------------------- | ----------- | ----------------------------------------- |
| Single account, one client       | 1           | Baseline                                  |
| Single account, 16 clients       | 16          | Row-level serialization                   |
| Distributed accounts, 16 clients | 16          | Reduced row contention                    |
| Distributed accounts, 64 clients | 64          | Database CPU, log and scheduling pressure |

Collect committed TPS, lock waits, transaction duration, CPU utilization and log generation.

The updates are synthetic contention operations, not valid double-entry financial transfers.

This laboratory was not executed because a dedicated PostgreSQL test instance was not available.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Concurrency correctness testing**

Concurrent software requires tests that investigate possible interleavings.

| Test category                | Purpose                                     |
| ---------------------------- | ------------------------------------------- |
| Race-condition tests         | Detect lost updates and unsafe shared state |
| Atomicity tests              | Verify indivisible state transitions        |
| Deadlock tests               | Detect circular resource waits              |
| Cancellation tests           | Verify cleanup and permit release           |
| Queue-capacity tests         | Ensure bounded waiting populations          |
| Concurrency-limit tests      | Verify active work never exceeds limits     |
| Fault-injection tests        | Verify sibling cancellation and recovery    |
| Conservation tests           | Verify no lost or duplicated work           |
| Stress tests                 | Expose rare interleavings                   |
| Performance regression tests | Detect changes in throughput and latency    |

## **18.2. Deterministic lost-update reproduction**

Randomly launching concurrent tasks may not reproduce a race reliably.

A controlled barrier can force the relevant interleaving.

```python
from concurrent.futures import ThreadPoolExecutor
from threading import Barrier

balance = 100
barrier = Barrier(2)


def unsafe_withdraw():
    global balance

    observed = balance

    # Both workers must read before either writes.
    barrier.wait()

    if observed >= 80:
        balance = observed - 80
        return True

    return False


with ThreadPoolExecutor(max_workers=2) as pool:
    results = list(
        pool.map(
            lambda _: unsafe_withdraw(),
            range(2)
        )
    )

print("Successful withdrawals:", sum(results))
print("Final balance:", balance)
```

Expected result under the forced interleaving:

```plaintext
Successful withdrawals: 2
Final balance: 20
```

This violates the business invariant even though the final stored balance is nonnegative.

The correct test must validate both state and externally reported outcomes.

This particular race-condition example is provided for local execution; it was not part of the executed experiments.

## **18.3. C# financial conservation regression test**

Using the in-memory `Account` and `TransferEngine` implementations from Section 15:

```csharp
using Xunit;

public sealed class TransferConcurrencyTests
{
    [Fact]
    public void ConcurrentTransfers_PreserveConservation()
    {
        var a = new Account(1, 1_000_000);
        var b = new Account(2, 1_000_000);

        Parallel.For(
            0,
            100_000,
            index =>
            {
                if (index % 2 == 0)
                {
                    TransferEngine.Transfer(a, b, 1);
                }
                else
                {
                    TransferEngine.Transfer(b, a, 1);
                }
            }
        );

        Assert.Equal(
            2_000_000,
            a.GetBalance() + b.GetBalance()
        );

        Assert.True(a.GetBalance() >= 0);
        Assert.True(b.GetBalance() >= 0);
    }

    [Fact]
    public void ConcurrentWithdrawals_CannotOverspend()
    {
        var source = new Account(1, 100);
        var first = new Account(2, 0);
        var second = new Account(3, 0);

        bool firstResult = false;
        bool secondResult = false;

        Parallel.Invoke(
            () =>
            {
                firstResult =
                    TransferEngine.Transfer(
                        source, first, 80
                    );
            },
            () =>
            {
                secondResult =
                    TransferEngine.Transfer(
                        source, second, 80
                    );
            }
        );

        Assert.True(firstResult ^ secondResult);

        Assert.Equal(20, source.GetBalance());

        Assert.Equal(
            100,
            source.GetBalance()
                + first.GetBalance()
                + second.GetBalance()
        );
    }
}
```

These tests verify local in-memory concurrency properties.

They do not establish distributed transaction correctness or production database isolation.

## **18.4. Measuring time-weighted concurrency**

A concurrency gauge sampled once every second may miss short-lived bursts.

A more precise local measurement can integrate the active count across every state transition.

Suppose:

| Time  | Event               | Active count after event |
| ----- | ------------------- | ------------------------ |
| 0 ms  | Request A starts    | 1                        |
| 10 ms | Request B starts    | 2                        |
| 20 ms | Request C starts    | 3                        |
| 40 ms | Request A completes | 2                        |
| 60 ms | Request B completes | 1                        |
| 80 ms | Request C completes | 0                        |

Area under the concurrency curve:

\\[ A=1(10)+2(10)+3(20)+2(20)+1(20) \\]

\\[ A=150\ request\cdot ms \\]

Average concurrency:

\\[ L=\frac{150}{80}=1.875 \\]

Individual response times:

\\[ R_A=40ms \\]

\\[ R_B=60-10=50ms \\]

\\[ R_C=80-20=60ms \\]

Mean response time:

\\[ R=\frac{40+50+60}{3}=50ms \\]

Completion throughput:

\\[ X=\frac{3}{0.08}=37.5/s \\]

Little's Law:

\\[ XR=37.5(0.05)=1.875 \\]

The time-integrated concurrency and throughput-latency calculations agree exactly.

## **18.5. Python concurrency integration implementation**

```python
def mean_concurrency(events, end_time):
    active = 0
    peak = 0
    area = 0.0
    previous = 0.0

    # Grouped timestamps should use a consistent
    # start/completion boundary convention.
    for timestamp, change in sorted(events):
        if timestamp < previous:
            raise ValueError("Invalid timestamp")

        if timestamp > end_time:
            raise ValueError("Event outside window")

        area += active * (timestamp - previous)

        active += change

        if active < 0:
            raise ValueError("Negative population")

        peak = max(peak, active)
        previous = timestamp

    area += active * (end_time - previous)

    if end_time <= 0:
        raise ValueError("Invalid observation window")

    return area / end_time, peak


events = [
    (0, +1),
    (10, +1),
    (20, +1),
    (40, -1),
    (60, -1),
    (80, -1),
]

mean, peak = mean_concurrency(events, 80)

assert mean == 1.875
assert peak == 3

print(mean, peak)
```

For simultaneous starts and completions, production implementations should group changes by timestamp or explicitly apply the chosen half-open interval convention.

## **18.6. Observability metrics**

| Metric                         | Type      | Meaning                       |
| ------------------------------ | --------- | ----------------------------- |
| `requests_started_total`       | Counter   | Admitted request starts       |
| `requests_completed_total`     | Counter   | Terminal request completions  |
| `requests_inflight`            | Gauge     | Current outstanding requests  |
| `queue_depth`                  | Gauge     | Waiting operations            |
| `active_workers`               | Gauge     | Workers currently processing  |
| `available_permits`            | Gauge     | Remaining concurrency permits |
| `connection_pool_active`       | Gauge     | Occupied connections          |
| `concurrency_rejections_total` | Counter   | Rejected admission attempts   |
| `queue_wait_duration`          | Histogram | Queueing latency              |
| `lock_wait_duration`           | Histogram | Lock acquisition delay        |
| `request_duration`             | Histogram | End-to-end latency            |

Illustrative Prometheus queries:

```promql
sum(banking_requests_inflight)
```

Average sampled concurrency:

```promql
sum(
  avg_over_time(
    banking_requests_inflight[5m]
  )
)
```

Completion throughput:

```promql
sum(
  rate(banking_requests_completed_total[5m])
)
```

Admission rejection rate:

```promql
sum(
  rate(banking_concurrency_rejections_total[5m])
)
```

The metric names are application-defined examples.

Sample averages approximate time-weighted concurrency when sampling is sufficiently representative.

## **18.7. Concurrency regression acceptance criteria**

| Property                    | Illustrative acceptance requirement |
| --------------------------- | ----------------------------------- |
| Active concurrency          | Never exceeds configured boundary   |
| Waiting queue               | Never exceeds configured capacity   |
| Permit leaks                | Zero                                |
| Duplicate financial effects | Zero                                |
| Balance conservation        | Preserved                           |
| Negative balances           | Prohibited where required           |
| Deadlock recovery           | Bounded and observable              |
| Cancellation                | Resources eventually released       |
| Sustainable goodput         | Meets business target               |
| p99 latency                 | Meets workload SLO                  |
| Failover behavior           | Preserves critical service capacity |
| ThreadPool queue            | No persistent unexplained growth    |
| Memory retention            | Bounded under overload              |

## **18.8. Actual execution evidence**

| Experiment                              | Verification status       |
| --------------------------------------- | ------------------------- |
| Python asynchronous I/O-wait simulation | Executed                  |
| I/O concurrency configurations          | 1, 4, 16, 32              |
| I/O experiment repetitions              | 3 per configuration       |
| Total simulated I/O operations          | 1,152                     |
| Python CPU-bound experiment             | Executed                  |
| CPU execution configurations            | 5                         |
| CPU experiment repetitions              | 3 per configuration       |
| Measured CPU jobs                       | 120                       |
| Measured arithmetic loop iterations     | 48,000,000                |
| CPU result-equality assertions          | Passed in all 15 runs     |
| C# bounded concurrency implementation   | Provided, not compiled    |
| C# CPU parallelism implementation       | Provided, not compiled    |
| C# financial locking implementation     | Provided, not compiled    |
| C# regression tests                     | Not executed              |
| ASP.NET Core and k6 laboratory          | Not executed              |
| PostgreSQL contention laboratory        | Not executed              |
| Banking concurrency model               | Illustrative calculations |

The execution environment did not have a .NET SDK available. Consequently, the C# examples remain reference implementations rather than verified compiled artifacts.

The two executed Python experiments establish specific synthetic performance behavior, not the capacity of a production banking platform.

# **19. Best Practices, Anti-patterns and Engineering Methodology**

## **19.1. Complete concurrency engineering methodology**

Define business workloadIdentify operation boundariesMeasure arrival andcompletion ratesMeasure latency andresource occupancyCalculate mean in-flightpopulationsIdentify CPU and I/OdemandsModel serialized resourcesSelect initial concurrencylimitsImplement bounded queuesand bulkheadsRun controlled concurrencysweepsMeasure goodput, latencyand contentionValidate correctness andcancellationValidate overload and failoverRefine concurrency limitsEstablish sustainableoperating point

Concurrency limits should be treated as measurable architectural parameters rather than arbitrary configuration values.

## **19.2. Common concurrency engineering anti-patterns**

| Anti-pattern                                   | Consequence                                     |
| ---------------------------------------------- | ----------------------------------------------- |
| One thread per active customer                 | Excessive thread and memory consumption         |
| Assuming every task requires a thread          | Incorrect runtime capacity model                |
| Assuming async means parallel                  | Incorrect CPU performance expectations          |
| Using `Task.Run` for every I/O operation       | Unnecessary worker scheduling                   |
| Blocking on `.Result` or `.Wait()`             | ThreadPool starvation                           |
| Unbounded `Task.WhenAll`                       | Memory and downstream overload                  |
| Unbounded message prefetch                     | Excessive retained work                         |
| Semaphore without guaranteed release           | Permit leaks                                    |
| Semaphore with unlimited waiters               | Unbounded memory and waiting population         |
| Increasing database connections blindly        | Database saturation                             |
| Holding connections during unrelated I/O       | Reduced connection throughput                   |
| Holding locks during remote calls              | Long critical sections and contention           |
| Inconsistent lock acquisition order            | Deadlocks                                       |
| Using a global lock for independent accounts   | Unnecessary serialization                       |
| Nested unrestricted parallel loops             | CPU oversubscription                            |
| Shared counters in tight parallel loops        | Coherence and synchronization overhead          |
| Ignoring false sharing                         | Unexpected scalability degradation              |
| Using average latency as a hard deadline       | Incorrect timeout behavior                      |
| Assuming cancellation rolls back a commit      | Incorrect financial outcome handling            |
| Maximizing concurrency without SLO constraints | High latency and possible throughput collapse   |
| Using local locks across distributed instances | False assumptions about shared-state protection |
| Treating a queue as additional capacity        | Growing backlog                                 |
| Measuring only successful requests             | Hidden overload and rejection behavior          |

## **19.3. Concurrency architecture review checklist**

**Concurrency architecture review**

0/22

Active users, sessions and in-flight requests are measured separately.

Every concurrency metric has an explicit resource boundary.

CPU demand is distinguished from elapsed response time.

Little's Law uses compatible throughput and latency measurements.

CPU-bound and I/O-bound workload classes are identified.

Asynchronous operations do not unnecessarily retain worker threads.

Worker pools and connection pools have explicit capacity budgets.

All expensive dependency calls have bounded concurrency.

Waiting queues and message prefetch buffers are bounded.

Concurrency limits account for all application instances.

Fan-out amplification is included in downstream capacity planning.

Serialized resources and hot-account contention are modeled.

Lock acquisition ordering and transaction boundaries are documented.

Financial invariants survive concurrent execution.

Cancellation releases permits and other acquired resources.

Unknown commit outcomes are resolved through idempotency.

ThreadPool starvation and scheduler pressure are monitored.

CPU quotas and effective hardware capacity are considered.

Concurrency sweeps measure goodput, latency and errors together.

Overload protection and admission policies are verified.

Reduced-capacity failover behavior is tested.

Measured evidence is distinguished from theoretical capacity models.

&#x20;Copy architecture checklist

This is an operational architecture review checklist, not a knowledge assessment.

## **19.4. Senior engineering diagnostic framework**

When a banking application experiences high concurrency and poor performance, investigate the following relationships before increasing infrastructure capacity.

| Observation                                | Possible interpretation                       | Evidence to investigate               |
| ------------------------------------------ | --------------------------------------------- | ------------------------------------- |
| High concurrency, low CPU                  | I/O waiting or contention                     | Dependency latency, locks, pool waits |
| High concurrency, high CPU                 | CPU saturation or inefficient computation     | CPU profiles, demand per operation    |
| Low concurrency, low throughput            | Admission limit or insufficient parallel work | Worker and semaphore occupancy        |
| High ThreadPool queue, low CPU             | Blocking and starvation                       | Thread stacks, blocked workers        |
| High context-switch rate                   | Runnable thread pressure                      | Scheduler and per-thread metrics      |
| High connection occupancy, low QPS         | Long connection hold times                    | Transaction duration and waits        |
| High transaction concurrency, low TPS      | Lock contention or slow commits               | Lock waits, log flush latency         |
| Increasing message backlog                 | Insufficient consumer capacity                | Arrival rate, completion rate         |
| Flat throughput, increasing latency        | Saturation                                    | Concurrency sweep                     |
| Falling throughput at higher concurrency   | Contention or coordination overhead           | CPU demand, locks, cache behavior     |
| High successful RPS, low financial goodput | Duplicate or nonfinancial work                | Idempotency and business metrics      |

## **19.5. Concurrency optimization priority**

A practical optimization sequence is to first eliminate unnecessary work, then shorten resource occupancy, remove unnecessary serialization, overlap independent I/O, introduce bounded parallel execution, isolate critical workloads and only then add capacity where measurements justify it.

Adding threads should rarely be the first response to a concurrency problem.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Master mathematical formula reference**

### **Concurrency and operational performance laws**

| Concept                            | Formula                                    |
| ---------------------------------- | ------------------------------------------ |
| Instantaneous concurrency          | \\(L(t)=\sum_i I_i(t)\\)                   |
| Time-weighted concurrency          | \\(\bar L=\frac{1}{T}\int_0^T L(t)\\,dt\\) |
| Little's Law                       | \\(L=XR\\)                                 |
| Queue population                   | \\(L_q=XW\\)                               |
| Service population                 | \\(L_s=XS\\)                               |
| Response-time decomposition        | \\(R=W+S\\)                                |
| Interactive response-time law      | \\(N=X(R+Z)\\)                             |
| Resource occupancy                 | \\(L_k=XD_k\\)                             |
| Multi-unit utilization             | \\(U_k=XD_k/m_k\\)                         |
| Multi-class occupancy              | \\(L_k=\sum_c X_cD\_{kc}\\)                |
| Approximate blocking worker sizing | \\(N\approx mU(1+W/C)\\)                   |

### **Parallelism and scalability**

| Concept                         | Formula                              |
| ------------------------------- | ------------------------------------ |
| Speedup                         | \\(T_1/T_p\\)                        |
| Parallel efficiency             | \\(Speedup(p)/p\\)                   |
| Amdahl's Law                    | \\(1/[s+(1-s)/p]\\)                  |
| Amdahl asymptotic ceiling       | \\(1/s\\)                            |
| Gustafson's Law                 | \\(p-s(p-1)\\)                       |
| Universal Scalability Law       | \\(N/[1+\alpha(N-1)+\beta N(N-1)]\\) |
| USL continuous stationary point | \\(\sqrt{(1-\alpha)/\beta}\\)        |
| Ideal bounded batch duration    | \\(\lceil n/c\rceil S\\)             |
| Independent fan-in latency      | \\(\max(T_1,\ldots,T_n)\\)           |
| Independent fan-in distribution | \\(F(t)^n\\)                         |

### **Capacity and overload**

| Concept                     | Formula                           |
| --------------------------- | --------------------------------- |
| Worker capacity bound       | \\(Workers/MeanOccupancy\\)       |
| Connection pool bound       | \\(Connections/MeanHoldTime\\)    |
| Serialized lock capacity    | \\(1/MeanLockOccupancy\\)         |
| Hot-resource total capacity | \\(1/(f\_{hot}H)\\)               |
| Retained request memory     | \\(L\times m_r\\)                 |
| Queue growth                | \\(\lambda-\mu\\)                 |
| Queue fill time             | \\(Q/(\lambda-\mu)\\)             |
| Queue drain time            | \\(Q/(\mu-\lambda)\\)             |
| Bounded admitted population | \\(L\leq Workers+QueueCapacity\\) |
| M/M/1 mean population       | \\(\rho/(1-\rho)\\)               |
| M/M/1 mean queue population | \\(\rho^2/(1-\rho)\\)             |
| M/M/1 mean response time    | \\(1/(\mu-\lambda)\\)             |

All formulas require compatible units, clearly defined boundaries and appropriate assumptions.

## **20.2. Fundamental engineering distinctions**

| Concept A              | Concept B                 |
| ---------------------- | ------------------------- |
| Concurrency            | Parallelism               |
| Logical task           | Operating-system thread   |
| Thread                 | Process                   |
| Coroutine              | Dedicated worker          |
| Asynchronous execution | CPU parallel execution    |
| Blocking I/O           | Asynchronous I/O          |
| Active user            | In-flight request         |
| In-flight request      | Runnable thread           |
| Runnable thread        | Executing thread          |
| Database connection    | Database transaction      |
| Concurrency limiter    | Rate limiter              |
| Worker pool            | Connection pool           |
| Active work            | Queued work               |
| Thread safety          | Transactional correctness |
| Atomic field update    | Atomic business operation |
| Contention             | Deadlock                  |
| True sharing           | False sharing             |
| Cancellation           | Transaction rollback      |
| Peak concurrency       | Sustainable concurrency   |
| Theoretical speedup    | Measured speedup          |

## **20.3. Banking case study — final concurrency summary**

| Capacity dimension                 | Modeled baseline       |
| ---------------------------------- | ---------------------- |
| Active interactive clients         | 100,000                |
| Peak API throughput                | 2,546 RPS              |
| Financial transfer throughput      | 232 TPS                |
| Weighted mean API response time    | 80.21 ms               |
| Average interactive think time     | 39.197 s               |
| Average in-flight API requests     | 204.22                 |
| Balance request concurrency        | 90                     |
| History request concurrency        | 77.10                  |
| Transfer request concurrency       | 37.12                  |
| Application CPU occupancy          | 4.502 core-equivalents |
| Database CPU occupancy             | 4.812 core-equivalents |
| Average occupied DB connections    | 23.03                  |
| Transfer-specific DB connections   | 8.12                   |
| Active financial transactions      | 5.80                   |
| Fraud dependency concurrency       | 9.28                   |
| Beneficiary dependency concurrency | 5.80                   |
| Hot-account arrival rate           | 69.60 TPS              |
| Hot-account utilization at 4 ms    | 27.84%                 |
| Active consumers per subscription  | 13.92                  |
| Proposed handlers per subscription | 20                     |
| Proposed total API admission limit | 420                    |
| Proposed per-instance API limit    | 140                    |

The proposed concurrency limits are initial architecture configurations. They require representative load testing, latency-distribution analysis, failure testing and correctness verification before production adoption.

## **20.4. Actual experimental conclusions**

Asynchronous I/O simulation speedup

# **33.52×**

32-way concurrency versus sequential median

Best measured CPU speedup

# **1.51×**

Two worker processes

Simulated I/O operations executed

# **1,152**

Measured CPU loop iterations

# **48 million**

The asynchronous experiment showed that independent waiting operations can overlap efficiently.

The CPU experiment showed that additional workers do not necessarily improve execution time. Two processes performed best in the measured environment, while four processes were slower than sequential execution.

These results should not be generalized into universal Python or .NET performance conclusions.

## **20.5. Recommended books**

| Book                                                | Author                                           | Relevant topics                                  |
| --------------------------------------------------- | ------------------------------------------------ | ------------------------------------------------ |
| Operating Systems: Three Easy Pieces                | Remzi and Andrea Arpaci-Dusseau                  | Processes, threads, scheduling, concurrency      |
| Computer Systems: A Programmer's Perspective        | Randal Bryant and David O'Hallaron               | Hardware, memory and concurrent programming      |
| Systems Performance                                 | Brendan Gregg                                    | Scheduling, CPU analysis and resource saturation |
| Performance Modeling and Design of Computer Systems | Mor Harchol-Balter                               | Queueing and resource-capacity models            |
| The Art of Multiprocessor Programming               | Maurice Herlihy and collaborators                | Synchronization and concurrent algorithms        |
| Concurrency in C# Cookbook                          | Stephen Cleary                                   | Async, tasks and concurrency patterns            |
| C# in Depth                                         | Jon Skeet                                        | C# language and asynchronous execution           |
| Python Concurrency with asyncio                     | Matthew Fowler                                   | Coroutines and asynchronous architecture         |
| Designing Data-Intensive Applications               | Martin Kleppmann and later-edition collaborators | Transactions and distributed concurrency         |
| Guerrilla Capacity Planning                         | Neil J. Gunther                                  | Scalability and capacity modeling                |

## **20.6. Research papers and official technical references**

| Reference                                                                                                                                              | Relevant topic                           |
| ------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------- |
| John D. C. Little — *A Proof for the Queuing Formula: L = λW*                                                                                          | Population, throughput and response time |
| Gene Amdahl — *Validity of the Single Processor Approach to Achieving Large Scale Computing Capabilities*                                              | Fixed-workload parallel speedup          |
| John Gustafson — *Reevaluating Amdahl's Law*                                                                                                           | Scaled-workload parallelism              |
| Denning and Buzen — *The Operational Analysis of Queueing Network Models*                                                                              | Operational performance laws             |
| Michael and Scott — *Simple, Fast, and Practical Non-Blocking and Blocking Concurrent Queue Algorithms*                                                | Concurrent queue algorithms              |
| [The Tail at Scale](https://research.google/pubs/the-tail-at-scale/?utm_source=chatgpt.com)                                                            | Fan-out and latency amplification        |
| [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/?utm_source=chatgpt.com)                                                 | Operating-system concurrency             |
| [.NET asynchronous programming](https://learn.microsoft.com/en-us/dotnet/csharp/asynchronous-programming/?utm_source=chatgpt.com)                      | Async/await and task-based execution     |
| [.NET ThreadPool starvation diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation?utm_source=chatgpt.com) | Runtime starvation investigation         |
| [.NET Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels?utm_source=chatgpt.com)                                              | Producer-consumer concurrency            |
| [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?utm_source=chatgpt.com)                              | Admission and concurrency control        |
| [Python asyncio documentation](https://docs.python.org/3/library/asyncio.html?utm_source=chatgpt.com)                                                  | Coroutines, tasks and event loops        |
| [Python concurrent.futures](https://docs.python.org/3/library/concurrent.futures.html?utm_source=chatgpt.com)                                          | Thread and process pools                 |
| [PostgreSQL explicit locking](https://www.postgresql.org/docs/current/explicit-locking.html?utm_source=chatgpt.com)                                    | Lock contention and deadlocks            |
| [Google SRE books](https://sre.google/books/?utm_source=chatgpt.com)                                                                                   | Overload protection and reliability      |

These are further-reading references; their latest revisions were not independently checked during this lesson.

## **20.7. Principal engineering conclusions**

The central conclusions of Lesson 014 are:

- Concurrency describes overlapping work, while parallelism describes simultaneous execution.
- Logical tasks and in-flight requests do not require dedicated threads.
- Little's Law connects concurrency, throughput and mean response time.
- Asynchronous I/O reduces unnecessary thread occupancy but does not eliminate downstream resource demand.
- Increasing concurrency beyond resource capacity primarily increases waiting, memory consumption and contention.
- Amdahl's Law, Gustafson's Law and the Universal Scalability Law describe different scalability mechanisms.
- Bounded concurrency, bounded queues, backpressure and admission control are complementary architectural controls.
- Financial correctness must survive every permitted concurrent execution.
- Optimal concurrency is determined by sustainable business goodput under correctness, latency, reliability and resource constraints.

**Implementation and verification limitations:** the two Python performance experiments were executed successfully. The C# implementations, database contention experiments and ASP.NET Core load tests were not executed. The banking traffic mixture, dependency durations, queue capacities and proposed concurrency limits are educational design assumptions rather than measured production settings.

## **20.8. Master roadmap progress**

Phase 02 — Performance, Mathematics and Measurement Fundamentals

# **4 / 10 lessons**

**40%**

011 — Time, Units, Data Sizes and Engineering Calculations

012 — Latency, Response Time, Service Time and Waiting Time

013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS

014 — Concurrency, Parallelism and In-Flight Requests

015 — Utilization, Saturation, Capacity and Bottlenecks

016 — Mean, Median, Variance, Standard Deviation and Probability

017 — Percentiles, Quantiles, Histograms and Distributions

018 — Tail Latency, Fan-Out, Jitter and Latency Amplification

019 — Queueing Theory Fundamentals and Little's Law

020 — Benchmarking, Sampling, Measurement Bias and Coordinated Omission

Overall master roadmap progress

**14 / 330 lessons**

4.24% completed by lesson delivery.

## **20.9. Next lesson**

# **Lesson 015 — Utilization, Saturation, Capacity and Bottlenecks**

We have now established latency, throughput and concurrency. The next lesson connects these measurements to physical resource limitations and system saturation.

Lesson 015 will investigate why high utilization does not always imply saturation, how to identify the true limiting resource, how bottlenecks migrate after optimization, and how to calculate sustainable system capacity under normal and failure conditions.

## **20.10. Prompt for Lesson 015**

Start Lesson 015 — Utilization, Saturation, Capacity and Bottlenecks.\
\
Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including resource utilization, busy time, idle time, resource occupancy, saturation, resource pressure, capacity, service capacity, theoretical maximum capacity, effective capacity, sustainable capacity, provisioned capacity, capacity headroom, overprovisioning, underprovisioning, bottleneck identification, bottleneck migration, utilization law, forced-flow law, service-demand law, bottleneck law, multi-class workload capacity models, capacity regions, operational analysis, introductory queueing models, nonlinear latency growth, CPU utilization, user time, system time, iowait, steal time, CPU quotas, throttling, run queues, load average, memory utilization, working sets, memory pressure, paging, swapping, garbage collection pressure, memory bandwidth, storage utilization, IOPS saturation, storage bandwidth saturation, I/O queue depth, network utilization, packet-rate limits, database CPU saturation, lock contention, latch contention, connection pool saturation, thread-pool saturation, transaction-log bottlenecks, replication pressure, hot partitions, workload skew, noisy neighbors, resource isolation, the USE Method, RED Method, bottleneck analysis methodology, capacity planning, failure-domain capacity, N+1 provisioning, autoscaling fundamentals, overload protection and performance optimization methodology.\
\
Include detailed mathematical derivations, internal architecture diagrams, interactive utilization, saturation and bottleneck calculators, standalone C#/.NET and Python implementations, controlled resource-saturation experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete banking resource-capacity and bottleneck case study consolidating Lessons 011–014, covering API throughput, latency, concurrency, CPU demand, memory requirements, database connections, database CPU, storage IOPS, transaction-log throughput, replication, messaging, hot-account contention, bottleneck migration, normal versus overloaded operation, capacity headroom and single-instance failure. Distinguish actual execution results from theoretical models and illustrative assumptions.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 015&#x20;
