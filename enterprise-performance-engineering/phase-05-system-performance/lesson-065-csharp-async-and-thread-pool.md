# **Lesson 65 — C# Async/Await & Thread Pool Internals**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

In Lesson 63, we investigated CLR execution, JIT compilation and managed object representation. In Lesson 64, we examined allocation, object lifetime and garbage collection.

We now connect these mechanisms to concurrent execution, asynchronous I/O, thread scheduling, compiler-generated state machines and application scalability.

The central engineering principle of this lesson is:

**Asynchronous programming improves resource utilization by allowing execution resources to perform other work while operations are waiting. It does not inherently make CPU-intensive work faster, eliminate memory consumption or increase downstream service capacity.**

## **1. Fundamental theory of asynchronous execution**

### **1.1 Concurrency versus parallelism**

Concurrency describes multiple operations whose lifetimes overlap.

Parallelism describes multiple operations executing simultaneously.

A single CPU can support concurrent operations through scheduling and interleaving. Multiple CPUs enable actual parallel execution.

| Concept      | Meaning                                                          |
| ------------ | ---------------------------------------------------------------- |
| Sequential   | Complete one operation before starting another                   |
| Concurrent   | Multiple operations remain in progress                           |
| Parallel     | Multiple operations execute simultaneously                       |
| Synchronous  | Caller proceeds after the operation returns                      |
| Asynchronous | Completion can be observed later                                 |
| Blocking     | Execution thread waits without performing other application work |
| Nonblocking  | Operation returns without waiting for the requested condition    |

These concepts are related but not interchangeable.

### **1.2 Synchronous blocking execution**

```csharp
public Payment GetPayment(long id)
{
    return repository.GetPayment(id);
}
```

If the repository performs synchronous database I/O, the calling thread may remain blocked while waiting for the database.

DatabaseApplication threadDatabaseApplication thread#chatgpt-mermaid-\_r_2eo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2eo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2eo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2eo\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2eo\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2eo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2eo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2eo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2eo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2eo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2eo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2eo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2eo\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2eo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2eo\_ p{margin:0;}#chatgpt-mermaid-\_r_2eo\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2eo\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eo\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2eo\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2eo\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eo\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eo\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eo\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2eo\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eo\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eo\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eo\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2eo\_ .labelText,#chatgpt-mermaid-\_r_2eo\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eo\_ .loopText,#chatgpt-mermaid-\_r_2eo\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eo\_ .sectionTitle,#chatgpt-mermaid-\_r_2eo\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eo\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2eo\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2eo\_ .noteText,#chatgpt-mermaid-\_r_2eo\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2eo\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2eo\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2eo\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2eo\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2eo\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2eo\_ .actor-man circle,#chatgpt-mermaid-\_r_2eo\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2eo\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2eo\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2eo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2eo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2eo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2eo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2eo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Thread blockedContinue executionExecute queryQuery result

The operating system can schedule another runnable thread during this period. However, the blocked thread still exists and consumes associated resources.

### **1.3 Asynchronous execution**

```csharp
public async Task<Payment> GetPaymentAsync(
    long id,
    CancellationToken cancellationToken)
{
    return await repository.GetPaymentAsync(
        id,
        cancellationToken);
}
```

If the underlying provider implements asynchronous I/O and the operation does not complete immediately, the method can suspend without requiring the calling thread to remain blocked.

DatabaseRuntimeApplication workerDatabaseRuntimeApplication worker#chatgpt-mermaid-\_r_2eu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2eu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2eu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2eu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2eu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2eu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2eu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2eu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2eu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2eu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2eu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2eu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2eu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2eu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2eu\_ p{margin:0;}#chatgpt-mermaid-\_r_2eu\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2eu\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eu\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2eu\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2eu\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eu\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eu\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eu\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2eu\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eu\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2eu\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eu\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2eu\_ .labelText,#chatgpt-mermaid-\_r_2eu\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eu\_ .loopText,#chatgpt-mermaid-\_r_2eu\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eu\_ .sectionTitle,#chatgpt-mermaid-\_r_2eu\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2eu\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2eu\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2eu\_ .noteText,#chatgpt-mermaid-\_r_2eu\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2eu\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2eu\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2eu\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2eu\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2eu\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2eu\_ .actor-man circle,#chatgpt-mermaid-\_r_2eu\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2eu\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2eu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2eu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2eu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Execute other workProcess query resultBegin asynchronous queryRegister continuationI/O completionSchedule continuation

The continuation may execute on a different worker thread.

### **1.4 Blocking versus asynchronous waiting**

Asynchronous execution does not eliminate the waiting time experienced by the original request. It reduces the need to dedicate an execution thread to that waiting period.

### **1.5 Managed threads versus tasks**

| Dimension       | Thread                                    | Task                                           |
| --------------- | ----------------------------------------- | ---------------------------------------------- |
| Abstraction     | Execution resource                        | Representation of operation completion         |
| OS relationship | Usually backed by an OS thread in CoreCLR | No required one-to-one OS thread               |
| Stack           | Thread stack                              | State may reside in objects and state machines |
| Scheduling      | OS and runtime                            | Scheduler or completion mechanism              |
| Result          | Not inherent                              | `Task<T>` exposes a result                     |
| Exception       | Thread execution semantics                | Stored and propagated through task completion  |
| Cancellation    | Cooperative application mechanism         | Cooperative task cancellation semantics        |

A task is not a thread.

An incomplete task may represent a timer, socket operation, database request or manually controlled completion source without owning a dedicated waiting thread.

### **1.6 CPU-bound versus I/O-bound workloads**

| Workload                   | Dominant resource              | Typical engineering approach                 |
| -------------------------- | ------------------------------ | -------------------------------------------- |
| Cryptographic computation  | CPU                            | Bounded parallelism                          |
| Financial aggregation      | CPU and memory                 | Efficient algorithms and parallel processing |
| Database query             | Database and network           | Asynchronous I/O and concurrency limits      |
| HTTP service call          | Network and downstream service | Async I/O, deadlines and backpressure        |
| Settlement file processing | Storage, CPU and memory        | Bounded pipelines                            |
| Message consumption        | Broker, database and CPU       | Controlled asynchronous concurrency          |

Wrapping a blocking database call in `Task.Run` does not transform it into true asynchronous database I/O.

It generally transfers the blocking work to another thread.

## **2. Mathematical foundations of asynchronous performance**

### **2.1 Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Where:

- \\(L\\) is the average number of outstanding operations.
- \\(\lambda\\) is the completed operation rate.
- \\(W\\) is the average time spent in the system.

Suppose a payment service processes 10,000 requests per second, each requiring an average of 50 ms for a downstream operation.

\\[ L=10000\times0.05=500 \\]

The service needs to support approximately 500 concurrent outstanding operations.

This does not necessarily require 500 threads.

### **2.2 CPU service demand**

Let:

\\[ R=D\_{CPU}+W\_{IO}+W\_{queue} \\]

Assume each payment requires:

| Component              | Time  |
| ---------------------- | ----- |
| CPU processing         | 2 ms  |
| Database waiting       | 30 ms |
| HTTP service waiting   | 18 ms |
| Total without queueing | 50 ms |

The ideal CPU capacity of eight fully available cores is:

\\[ X\_{CPU}=\frac{8}{0.002}=4000/s \\]

At a target CPU utilization of 70%:

\\[ X\_{target}=\frac{8\times0.7}{0.002}=2800/s \\]

At that throughput:

\\[ L=2800\times0.05=140 \\]

Asynchronous execution can support these outstanding requests without requiring one dedicated thread per request.

It cannot remove the 2 ms CPU service demand.

### **2.3 Blocking worker capacity**

For a simplified fixed worker pool:

\\[ X\_{workers}\leq\frac{N\_{workers}}{R\_{blocking}} \\]

With 32 workers and 50 ms blocking operations:

\\[ X\_{workers}\leq640/s \\]

For an idealized asynchronous design, workers are needed primarily during runnable execution rather than throughout I/O waiting.

The actual capacity is constrained by:

\\[ X\leq\min( X\_{CPU}, X\_{database}, X\_{network}, X\_{connectionpool}, X\_{downstream} ) \\]

### **2.4 Outstanding I/O requirements**

| Operation rate | Mean I/O latency | Average outstanding I/O |
| -------------- | ---------------- | ----------------------- |
| 1,000/s        | 10 ms            | 10                      |
| 5,000/s        | 20 ms            | 100                     |
| 10,000/s       | 50 ms            | 500                     |
| 20,000/s       | 100 ms           | 2,000                   |
| 50,000/s       | 200 ms           | 10,000                  |

High outstanding concurrency also consumes memory through task state, request objects, socket buffers, cancellation registrations and other resources.

### **2.5 Interactive concurrency capacity model**

### **Blocking versus asynchronous capacity model**

Available CPU cores

**8**

CPU demand per request

**2 ms**

I/O waiting per request

**48 ms**

Fixed blocking workers

**32**

Retained state per outstanding request

**16 KiB**

CPU capacity at 70% utilization

# **2,800/s**

Blocking worker capacity

# **640/s**

Required outstanding concurrency

# **140**

Modeled retained request state

# **2.19 MiB**

Analytical model assuming stable demand, no downstream bottleneck and negligible scheduling overhead. Not measured .NET throughput.

### **2.6 Queueing and saturation**

For an idealized M/M/1 queue:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

For a service capacity of 1,000 operations/s:

0 ms30 ms60 ms90 ms120 ms10%30%50%70%80%90%95%99%

The M/M/1 assumptions do not accurately describe every .NET thread pool or banking workload. The model illustrates the nonlinear increase in queueing delay near saturation.

### **2.7 Thread injection and starvation**

A simplified worker-count model is:

\\[ N(t+\Delta t)=N(t)+I(t)-E(t) \\]

Where \\(I(t)\\) represents injected workers and \\(E(t)\\) represents workers leaving active service.

If 100 workers become blocked and the runtime can only increase effective worker capacity gradually, pending operations can accumulate before recovery.

\\[ \frac{dQ}{dt}\approx\lambda-X(t) \\]

The actual .NET thread pool uses adaptive algorithms. It does not follow a universal fixed thread-injection rate.

### **2.8 Fan-out amplification**

Suppose each payment request performs four downstream calls.

\\[ \lambda\_{downstream}=4\lambda\_{payment} \\]

At 5,000 payments/s:

\\[ \lambda\_{downstream}=20000/s \\]

If each downstream operation independently has a 1% probability of exceeding a latency threshold:

\\[ P(\text{at least one slow call})=1-0.99^4 \\]

\\[ =3.94\\% \\]

| Parallel calls per request | Probability at least one is slow |
| -------------------------- | -------------------------------- |
| 1                          | 1.00%                            |
| 4                          | 3.94%                            |
| 10                         | 9.56%                            |
| 50                         | 39.50%                           |
| 100                        | 63.40%                           |

Independence is an illustrative assumption. Shared databases, networks and infrastructure can produce correlated latency.

### **2.9 Asynchronous allocation**

Let \\(a_s\\) be average allocation for synchronously completed operations and \\(a_a\\) for asynchronously suspended operations.

If \\(p\\) is the synchronous-completion probability:

\\[ E[A]=pa_s+(1-p)a_a \\]

For illustrative values of 16 bytes, 160 bytes and 90% synchronous completion:

\\[ E[A]=0.9(16)+0.1(160)=30.4B \\]

At 100,000 operations/s:

\\[ A\_{rate}=3.04MB/s \\]

Actual allocation depends on task caching, state-machine representation, continuation registration, context flow and runtime optimization.

### **2.10 Cancellation overhead**

Cancellation is not free.

A useful cost model is:

\\[ C\_{cancel}\approx C\_{registration} +C\_{notification} +C\_{callbacks} +C\_{cleanup} \\]

Linked tokens, timeout timers and registered callbacks can add allocation, synchronization and retained state.

The cost should be measured under both successful and canceled workloads.

## **3. Task, ValueTask and asynchronous abstractions**

### **3.1 Task lifecycle**

\#chatgpt-mermaid-\_r_2gu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2gu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2gu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2gu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2gu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2gu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2gu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2gu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2gu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2gu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2gu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2gu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2gu\_ p{margin:0;}#chatgpt-mermaid-\_r_2gu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2gu\_ .label text,#chatgpt-mermaid-\_r_2gu\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ .node rect,#chatgpt-mermaid-\_r_2gu\_ .node circle,#chatgpt-mermaid-\_r_2gu\_ .node ellipse,#chatgpt-mermaid-\_r_2gu\_ .node polygon,#chatgpt-mermaid-\_r_2gu\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .rough-node .label text,#chatgpt-mermaid-\_r_2gu\_ .node .label text,#chatgpt-mermaid-\_r_2gu\_ .image-shape .label,#chatgpt-mermaid-\_r_2gu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2gu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .rough-node .label,#chatgpt-mermaid-\_r_2gu\_ .node .label,#chatgpt-mermaid-\_r_2gu\_ .image-shape .label,#chatgpt-mermaid-\_r_2gu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2gu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2gu\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2gu\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2gu\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2gu\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2gu\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2gu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2gu\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2gu\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2gu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2gu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2gu\_ .icon-shape,#chatgpt-mermaid-\_r_2gu\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2gu\_ .icon-shape p,#chatgpt-mermaid-\_r_2gu\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2gu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2gu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2gu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2gu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2gu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2gu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2gu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2gu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2gu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2gu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2gu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2gu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2gu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2gu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2gu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2gu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .node rect,#chatgpt-mermaid-\_r_2gu\_ .node circle,#chatgpt-mermaid-\_r_2gu\_ .node ellipse,#chatgpt-mermaid-\_r_2gu\_ .node polygon,#chatgpt-mermaid-\_r_2gu\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2gu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2gu\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2gu\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2gu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2gu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operation initiatedCompleted immediately?Completed taskIncomplete taskCompletion outcomeRanToCompletionFaultedCanceledAwait resultAwait propagates exceptionAwait propagatescancellationYesNo

A task can be completed before the caller receives it.

The existence of a task does not establish that a new thread was created or that work was queued.

### **3.2 Task and Task of T**

```csharp
public async Task WriteAuditAsync(
    CancellationToken ct)
{
    await auditStore.WriteAsync(ct);
}

public async Task<decimal> GetBalanceAsync(
    long accountId,
    CancellationToken ct)
{
    return await repository.GetBalanceAsync(
        accountId, ct);
}
```

`Task` represents completion without a result value. `Task<T>` represents completion with a typed result.

### **3.3 Synchronous task completion**

```csharp
public Task<int> GetCachedValueAsync()
{
    return Task.FromResult(42);
}
```

Awaiting an already completed task normally does not suspend the caller.

The runtime may cache certain completed tasks. Do not assume that every `Task.FromResult` invocation necessarily allocates a distinct task.

### **3.4 ValueTask**

```csharp
public ValueTask<decimal> GetBalanceAsync(
    long accountId,
    CancellationToken ct)
{
    if (cache.TryGetValue(accountId, out var balance))
    {
        return new ValueTask<decimal>(balance);
    }

    return new ValueTask<decimal>(
        repository.GetBalanceAsync(accountId, ct));
}
```

`ValueTask<T>` can represent a direct result, a task or an `IValueTaskSource<T>`-backed operation.

It is useful when synchronous completion is common and allocation reduction is important.

| Dimension             | Task                        | ValueTask                                      |
| --------------------- | --------------------------- | ---------------------------------------------- |
| Representation        | Reference type              | Value type                                     |
| Synchronous result    | Completed task              | Can store result directly                      |
| Multiple awaits       | Generally supported         | Not generally safe without specific guarantees |
| Composition           | Direct task combinators     | May require conversion                         |
| Copying               | Reference copy              | Larger value representation                    |
| Pool-backed operation | Not its primary abstraction | Supported through value-task sources           |

Prefer `Task` for general-purpose asynchronous APIs unless measurement justifies `ValueTask`.

### **3.5 IValueTaskSource**

`IValueTaskSource<T>` enables reusable completion-source implementations.

Its conceptual interface is:

```csharp
public interface IValueTaskSource<TResult>
{
    TResult GetResult(short token);

    ValueTaskSourceStatus GetStatus(short token);

    void OnCompleted(
        Action<object?> continuation,
        object? state,
        short token,
        ValueTaskSourceOnCompletedFlags flags);
}
```

The token helps identify the operation version associated with a particular value task.

A reusable source must not be reset while consumers still own the previous operation.

`ManualResetValueTaskSourceCore<T>` provides infrastructure for implementing such sources, but correct ownership and synchronization remain the responsibility of the implementation.

### **3.6 TaskCompletionSource**

A completion source bridges an externally completed operation into the task model.

```csharp
var completion =
    new TaskCompletionSource<int>(
        TaskCreationOptions.RunContinuationsAsynchronously);

// External completion callback:
completion.TrySetResult(42);

int result = await completion.Task;
```

Use `TrySetResult`, `TrySetException` and `TrySetCanceled` when multiple competing completion paths are possible.

Only one terminal outcome can win.

### **3.7 Awaitable pattern**

C# supports awaiting types that satisfy the appropriate awaitable pattern.

Conceptually:

```csharp
var awaiter = operation.GetAwaiter();

if (!awaiter.IsCompleted)
{
    // Register continuation and suspend.
}

var result = awaiter.GetResult();
```

The awaiter exposes completion status, continuation registration and result retrieval.

This pattern allows asynchronous abstractions beyond ordinary tasks.

## **4. Compiler-generated async state machines**

### **4.1 Source-level asynchronous method**

Consider the following payment-processing method:

```csharp
public async Task<decimal> ProcessAsync(
    long accountId,
    CancellationToken ct)
{
    decimal balance =
        await GetBalanceAsync(accountId, ct);

    decimal fee =
        await CalculateFeeAsync(balance, ct);

    return balance - fee;
}
```

The compiler transforms this method into a state machine capable of suspending and resuming execution.

### **4.2 Conceptual state-machine representation**

```csharp
struct ProcessStateMachine : IAsyncStateMachine
{
    public int State;

    public AsyncTaskMethodBuilder<decimal> Builder;

    public long AccountId;

    public CancellationToken CancellationToken;

    private decimal _balance;

    private TaskAwaiter<decimal> _awaiter;

    public void MoveNext()
    {
        // State-dependent execution.
    }

    public void SetStateMachine(
        IAsyncStateMachine stateMachine)
    {
        Builder.SetStateMachine(stateMachine);
    }
}
```

This is a simplified educational representation, not actual compiler output.

The compiler determines which parameters and local variables must survive suspension and stores them in the generated state machine.

### **4.3 State transitions**

State values shown here are representative of common compiler-generated implementations, not a language-level guarantee.

### **4.4 Simplified MoveNext transformation**

```csharp
public void MoveNext()
{
    decimal result;

    try
    {
        TaskAwaiter<decimal> awaiter;

        if (State == 0)
        {
            awaiter = _awaiter;
            _awaiter = default;
            State = -1;
        }
        else
        {
            awaiter = GetBalanceAsync(
                AccountId,
                CancellationToken
            ).GetAwaiter();

            if (!awaiter.IsCompleted)
            {
                State = 0;
                _awaiter = awaiter;

                Builder.AwaitUnsafeOnCompleted(
                    ref awaiter,
                    ref this);

                return;
            }
        }

        result = awaiter.GetResult();
    }
    catch (Exception ex)
    {
        State = -2;
        Builder.SetException(ex);
        return;
    }

    State = -2;
    Builder.SetResult(result);
}
```

This one-await example illustrates the essential transformation.

A method containing multiple awaits requires additional resume states.

### **4.5 AsyncTaskMethodBuilder**

The builder coordinates the relationship between the state machine and its returned task.

| Operation                | Purpose                                            |
| ------------------------ | -------------------------------------------------- |
| `Create`                 | Initialize builder                                 |
| `Start`                  | Begin state-machine execution                      |
| `AwaitOnCompleted`       | Register continuation                              |
| `AwaitUnsafeOnCompleted` | Register through the critical-notification path    |
| `SetResult`              | Complete successfully                              |
| `SetException`           | Complete with an exception or cancellation outcome |
| `Task`                   | Expose completion to caller                        |

The word `Unsafe` in the builder method name does not mean ordinary C# async code is inherently memory-unsafe. It relates to continuation registration and context-handling responsibilities.

### **4.6 Synchronous completion fast path**

\#chatgpt-mermaid-\_r_2iv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2iv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2iv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2iv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2iv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2iv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2iv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2iv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2iv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2iv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2iv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2iv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2iv\_ p{margin:0;}#chatgpt-mermaid-\_r_2iv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2iv\_ .label text,#chatgpt-mermaid-\_r_2iv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ .node rect,#chatgpt-mermaid-\_r_2iv\_ .node circle,#chatgpt-mermaid-\_r_2iv\_ .node ellipse,#chatgpt-mermaid-\_r_2iv\_ .node polygon,#chatgpt-mermaid-\_r_2iv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .rough-node .label text,#chatgpt-mermaid-\_r_2iv\_ .node .label text,#chatgpt-mermaid-\_r_2iv\_ .image-shape .label,#chatgpt-mermaid-\_r_2iv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2iv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .rough-node .label,#chatgpt-mermaid-\_r_2iv\_ .node .label,#chatgpt-mermaid-\_r_2iv\_ .image-shape .label,#chatgpt-mermaid-\_r_2iv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2iv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2iv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2iv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2iv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2iv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2iv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2iv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2iv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2iv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2iv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2iv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2iv\_ .icon-shape,#chatgpt-mermaid-\_r_2iv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2iv\_ .icon-shape p,#chatgpt-mermaid-\_r_2iv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2iv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2iv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2iv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2iv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2iv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2iv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2iv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2iv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2iv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2iv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2iv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2iv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .node rect,#chatgpt-mermaid-\_r_2iv\_ .node circle,#chatgpt-mermaid-\_r_2iv\_ .node ellipse,#chatgpt-mermaid-\_r_2iv\_ .node polygon,#chatgpt-mermaid-\_r_2iv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2iv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2iv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2iv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2iv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2iv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Enter async methodObtain awaiterIsCompleted?GetResult immediatelySave state and localsRegister continuationReturn incomplete taskOperation completesResume MoveNextContinue or completemethodYesNo

If the awaited operation is already complete, the method can continue synchronously.

Modern runtimes optimize many synchronous-completion cases to avoid unnecessary allocations.

### **4.7 Asynchronous suspension and allocation**

When suspension occurs, the state machine must survive the original method invocation.

Depending on the compiler, runtime and builder, this can involve heap-backed state-machine storage and continuation-related objects.

Additional retained state can include:

| State              | Example                   |
| ------------------ | ------------------------- |
| Parameters         | Account identifier        |
| Local variables    | Payment payload           |
| Awaiter            | Pending database task     |
| Execution context  | Trace and request context |
| Cancellation state | Token registrations       |
| Exception state    | Faulted completion        |

This connects directly to Lesson 64: asynchronous operations can extend object lifetime and increase managed retention.

### **4.8 Representative IL**

A compiler-generated async method can contain instructions conceptually resembling:

```plaintext
call AsyncTaskMethodBuilder<T>::Create
stfld stateMachine::builder

ldloca.s stateMachine
call AsyncTaskMethodBuilder<T>::Start

ldflda stateMachine::builder
call AsyncTaskMethodBuilder<T>::get_Task
ret
```

Inside `MoveNext`, expect state dispatch, awaiter calls, completion checks and builder operations.

This is representative IL, not disassembly captured from BankPerf.

Actual IL investigation requires compiling the managed project and inspecting the generated assembly.

### **4.9 Exception propagation**

```csharp
async Task<int> ExecuteAsync()
{
    await Task.Delay(10);

    throw new InvalidOperationException(
        "Operation failed");
}
```

The exception is stored in the faulted task and propagated when awaited.

```csharp
try
{
    await ExecuteAsync();
}
catch (InvalidOperationException ex)
{
    Log(ex);
}
```

By contrast, `async void` methods do not return a task through which callers can observe completion and failure.

Use `async void` primarily for event handlers that require that signature.

## **5. Continuations and execution contexts**

### **5.1 SynchronizationContext**

A synchronization context can provide an environment-specific mechanism for scheduling continuations.

For example, a desktop UI application may require continuations to execute on its UI thread.

SynchronizationContextI/O operationUI threadSynchronizationContextI/O operationUI thread#chatgpt-mermaid-\_r_2je\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2je\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2je\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2je\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2je\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2je\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2je\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2je\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2je\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2je\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2je\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2je\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2je\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2je\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2je\_ p{margin:0;}#chatgpt-mermaid-\_r_2je\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2je\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2je\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2je\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2je\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2je\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2je\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2je\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2je\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2je\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2je\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2je\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2je\_ .labelText,#chatgpt-mermaid-\_r_2je\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2je\_ .loopText,#chatgpt-mermaid-\_r_2je\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2je\_ .sectionTitle,#chatgpt-mermaid-\_r_2je\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2je\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2je\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2je\_ .noteText,#chatgpt-mermaid-\_r_2je\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2je\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2je\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2je\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2je\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2je\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2je\_ .actor-man circle,#chatgpt-mermaid-\_r_2je\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2je\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2je\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2je\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2je\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2je\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2je\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2je\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2je\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Process UI eventsUpdate UIStart async operationCompletionPost continuation

ASP.NET Core normally does not install the classic ASP.NET request synchronization context.

That does not mean ASP.NET Core has no ambient execution context.

### **5.2 TaskScheduler**

`TaskScheduler` determines how scheduled tasks are executed.

The default task scheduler generally uses the .NET thread pool.

A custom scheduler can impose different execution policies, including constrained concurrency or dedicated execution resources.

`TaskScheduler.Current` and `TaskScheduler.Default` are not necessarily identical.

### **5.3 ExecutionContext**

`ExecutionContext` carries ambient execution information across supported asynchronous boundaries.

This includes values associated with `AsyncLocal<T>`.

```csharp
static readonly AsyncLocal<string?> CorrelationId =
    new();

async Task ProcessAsync()
{
    CorrelationId.Value = "PAYMENT-123";

    await Task.Delay(10);

    Console.WriteLine(CorrelationId.Value);
}
```

The correlation identifier can flow across asynchronous continuations even when execution resumes on a different thread.

### **5.4 Distinguishing the contexts**

| Mechanism              | Primary responsibility                     |
| ---------------------- | ------------------------------------------ |
| SynchronizationContext | Where certain continuations are dispatched |
| TaskScheduler          | Where scheduled tasks execute              |
| ExecutionContext       | Ambient execution information              |
| AsyncLocal             | Logical asynchronous-flow-local state      |
| ThreadLocal            | State associated with a particular thread  |

A thread-local value should not be used as the sole storage mechanism for an asynchronous request's identity.

The request may resume on a different thread.

### **5.5 ConfigureAwait**

```csharp
var result =
    await repository.ReadAsync(ct)
        .ConfigureAwait(false);
```

`ConfigureAwait(false)` instructs the await machinery not to require resumption through the captured synchronization context or nondefault task scheduler in the usual task-awaiting scenario.

It does not guarantee:

- Execution on a different thread.
- Execution on a thread-pool thread.
- Suppression of `ExecutionContext`.
- Asynchronous completion.
- Elimination of deadlocks caused by arbitrary application locks.

### **5.6 ExecutionContext suppression**

```csharp
Task background;

using (ExecutionContext.SuppressFlow())
{
    background = Task.Run(IndependentWork);
}

await background;
```

This can be appropriate for carefully isolated work that must not inherit ambient state.

Do not indiscriminately suppress context flow in banking applications. Authorization information, trace context and other operational metadata may depend on correct propagation.

Also avoid spanning an `await` with the suppression scope itself.

### **5.7 Inline continuations and reentrancy**

A task completion can sometimes cause a continuation to execute inline.

\#chatgpt-mermaid-\_r_2ka\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ka\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ka\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ka\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ka\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ka\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ka\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ka\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ka\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ka\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ka\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ka\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ka\_ p{margin:0;}#chatgpt-mermaid-\_r_2ka\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ka\_ .label text,#chatgpt-mermaid-\_r_2ka\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ .node rect,#chatgpt-mermaid-\_r_2ka\_ .node circle,#chatgpt-mermaid-\_r_2ka\_ .node ellipse,#chatgpt-mermaid-\_r_2ka\_ .node polygon,#chatgpt-mermaid-\_r_2ka\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ka\_ .node .label text,#chatgpt-mermaid-\_r_2ka\_ .image-shape .label,#chatgpt-mermaid-\_r_2ka\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ka\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .rough-node .label,#chatgpt-mermaid-\_r_2ka\_ .node .label,#chatgpt-mermaid-\_r_2ka\_ .image-shape .label,#chatgpt-mermaid-\_r_2ka\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ka\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ka\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ka\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ka\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ka\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ka\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ka\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ka\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ka\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ka\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ka\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ka\_ .icon-shape,#chatgpt-mermaid-\_r_2ka\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ka\_ .icon-shape p,#chatgpt-mermaid-\_r_2ka\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ka\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ka\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ka\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ka\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ka\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ka\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ka\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ka\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ka\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ka\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ka\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ka\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .node rect,#chatgpt-mermaid-\_r_2ka\_ .node circle,#chatgpt-mermaid-\_r_2ka\_ .node ellipse,#chatgpt-mermaid-\_r_2ka\_ .node polygon,#chatgpt-mermaid-\_r_2ka\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ka\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ka\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ka\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ka\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ka\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Producer completes taskInline continuationpermitted?Consumer continuationexecutes on producer threadContinuation scheduledseparatelyProducer resumes aftercontinuationProducer can continueindependentlyYesNo

Inline execution can reduce scheduling overhead, but it can also introduce unexpected reentrancy or cause producer-side latency.

### **5.8 RunContinuationsAsynchronously**

```csharp
private readonly TaskCompletionSource<bool> _ready =
    new(TaskCreationOptions.RunContinuationsAsynchronously);
```

This option is particularly useful when completing tasks from internal coordination code.

It helps prevent registered continuations from being executed inline as part of the completion call.

It does not force a caller awaiting an already completed task to suspend.

### **5.9 Sync-over-async deadlock**

Problematic example:

```csharp
public string Load()
{
    return LoadAsync().Result;
}

public async Task<string> LoadAsync()
{
    await Task.Delay(100);

    return "Completed";
}
```

In a single-threaded synchronization context:

The correct general solution is to propagate asynchronous execution:

```csharp
public async Task<string> LoadAsync()
{
    await Task.Delay(100);

    return "Completed";
}
```

In ASP.NET Core, sync-over-async is more commonly associated with thread-pool starvation than this particular synchronization-context deadlock.

## **6. .NET thread-pool architecture**

### **6.1 Runtime execution architecture**

Modern .NET uses adaptive worker management, work queues and platform-specific completion infrastructure.

The precise implementation depends on runtime version, operating system and runtime configuration.

### **6.2 Global and local work queues**

Work can be submitted through APIs such as:

```csharp
ThreadPool.QueueUserWorkItem(_ =>
{
    ExecuteWork();
});
```

Or:

```csharp
Task task = Task.Run(ExecuteWork);
```

The runtime can place work into global or worker-local queues depending on the scheduling path.

Local queues improve locality and reduce contention on shared scheduling structures.

### **6.3 Work stealing**

A typical work-stealing design lets the owner consume from one end and other workers steal from the opposite end.

Benefits include:

- Reduced shared-queue contention.
- Improved cache locality.
- Dynamic workload balancing.
- Efficient nested task execution.

The trade-off is that scheduling order is not necessarily globally FIFO or strictly fair.

### **6.4 Hill-climbing**

The thread pool attempts to adjust worker capacity in response to observed workload behavior.

06501.3K2K2.6K2481216243264

The runtime's hill-climbing algorithm evaluates throughput responses to worker-count changes.

It is not simply a static rule that increases threads until CPU utilization reaches 100%.

The actual implementation includes sampling, statistical signal processing and control logic.

### **6.5 Starvation detection**

Thread-pool starvation occurs when queued work cannot obtain execution resources promptly.

Typical symptoms include:

| Metric                   | Possible observation              |
| ------------------------ | --------------------------------- |
| Pending work items       | Increasing                        |
| Thread-pool thread count | Increasing during compensation    |
| Request latency          | Increasing                        |
| CPU utilization          | May remain relatively low         |
| Completed work rate      | Reduced                           |
| Thread stacks            | Blocking waits or synchronous I/O |

Low CPU utilization combined with high latency and a growing work queue can be a strong starvation signal.

It is not definitive proof without supporting stack and scheduling evidence.

### **6.6 Blocking compensation**

Modern .NET versions can compensate more aggressively for certain recognized blocking patterns, particularly some task-related blocking waits.

However, arbitrary synchronous I/O and `Thread.Sleep` are not guaranteed to receive identical compensation.

The correct approach is to remove unnecessary blocking rather than relying on worker injection to hide it.

### **6.7 Starvation feedback loop**

\#chatgpt-mermaid-\_r_2lh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2lh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2lh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2lh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2lh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2lh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2lh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2lh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2lh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2lh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2lh\_ p{margin:0;}#chatgpt-mermaid-\_r_2lh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2lh\_ .label text,#chatgpt-mermaid-\_r_2lh\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ .node rect,#chatgpt-mermaid-\_r_2lh\_ .node circle,#chatgpt-mermaid-\_r_2lh\_ .node ellipse,#chatgpt-mermaid-\_r_2lh\_ .node polygon,#chatgpt-mermaid-\_r_2lh\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .rough-node .label text,#chatgpt-mermaid-\_r_2lh\_ .node .label text,#chatgpt-mermaid-\_r_2lh\_ .image-shape .label,#chatgpt-mermaid-\_r_2lh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2lh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .rough-node .label,#chatgpt-mermaid-\_r_2lh\_ .node .label,#chatgpt-mermaid-\_r_2lh\_ .image-shape .label,#chatgpt-mermaid-\_r_2lh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2lh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2lh\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lh\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lh\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2lh\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2lh\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2lh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2lh\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2lh\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2lh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2lh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2lh\_ .icon-shape,#chatgpt-mermaid-\_r_2lh\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2lh\_ .icon-shape p,#chatgpt-mermaid-\_r_2lh\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2lh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2lh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2lh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2lh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2lh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2lh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2lh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2lh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2lh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2lh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2lh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .node rect,#chatgpt-mermaid-\_r_2lh\_ .node circle,#chatgpt-mermaid-\_r_2lh\_ .node ellipse,#chatgpt-mermaid-\_r_2lh\_ .node polygon,#chatgpt-mermaid-\_r_2lh\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2lh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2lh\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2lh\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2lh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2lh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Workers block on incompletetasksFewer workers availableContinuations accumulateAwaited tasks complete moreslowlyMore workers remain blockedRuntime may inject workersPartial recovery oroversubscription

A thread-pool starvation incident may recover after additional threads are injected, but latency can remain unacceptable during the recovery interval.

### **6.8 Minimum and maximum worker settings**

```csharp
ThreadPool.GetMinThreads(
    out int minWorkers,
    out int minIO);

ThreadPool.GetMaxThreads(
    out int maxWorkers,
    out int maxIO);

ThreadPool.GetAvailableThreads(
    out int availableWorkers,
    out int availableIO);
```

Changing the minimum:

```csharp
bool changed = ThreadPool.SetMinThreads(
    64,
    minIO);
```

This is a process-wide setting.

The minimum worker setting influences worker provisioning policy; it does not guarantee that exactly that many threads are permanently active.

Likewise, available-thread counters do not directly report the number of currently idle physical threads.

### **6.9 Oversubscription**

Suppose a container has four effective CPU cores and 200 runnable CPU-intensive threads.

Only a limited number can execute simultaneously.

Potential consequences include:

| Mechanism            | Performance effect                               |
| -------------------- | ------------------------------------------------ |
| Context switching    | Additional CPU overhead                          |
| Cache displacement   | Reduced cache locality                           |
| Run-queue contention | Increased scheduling latency                     |
| Memory consumption   | More stacks and runtime structures               |
| GC coordination      | More thread-related scanning and suspension work |
| Lock contention      | Increased waiting                                |

Increasing the thread-pool minimum is not a general solution to CPU saturation.

### **6.10 CPU-bound parallelism**

For CPU-intensive work:

```csharp
Parallel.ForEach(
    transactions,
    new ParallelOptions
    {
        MaxDegreeOfParallelism =
            Environment.ProcessorCount
    },
    transaction =>
    {
        ValidateSignature(transaction);
    });
```

The optimal degree of parallelism can be lower than the reported processor count because of CPU quotas, memory bandwidth, GC activity and competing workloads.

## **7. Operating-system asynchronous I/O internals**

### **7.1 Asynchronous I/O architecture**

The asynchronous programming model spans several layers.

\#chatgpt-mermaid-\_r_2mm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2mm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2mm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2mm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2mm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2mm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2mm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2mm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2mm\_ p{margin:0;}#chatgpt-mermaid-\_r_2mm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2mm\_ .label text,#chatgpt-mermaid-\_r_2mm\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ .node rect,#chatgpt-mermaid-\_r_2mm\_ .node circle,#chatgpt-mermaid-\_r_2mm\_ .node ellipse,#chatgpt-mermaid-\_r_2mm\_ .node polygon,#chatgpt-mermaid-\_r_2mm\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .rough-node .label text,#chatgpt-mermaid-\_r_2mm\_ .node .label text,#chatgpt-mermaid-\_r_2mm\_ .image-shape .label,#chatgpt-mermaid-\_r_2mm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2mm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .rough-node .label,#chatgpt-mermaid-\_r_2mm\_ .node .label,#chatgpt-mermaid-\_r_2mm\_ .image-shape .label,#chatgpt-mermaid-\_r_2mm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2mm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2mm\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mm\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mm\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2mm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2mm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2mm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2mm\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2mm\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2mm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2mm\_ .icon-shape,#chatgpt-mermaid-\_r_2mm\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2mm\_ .icon-shape p,#chatgpt-mermaid-\_r_2mm\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2mm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2mm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2mm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2mm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2mm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2mm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2mm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2mm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2mm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2mm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2mm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2mm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2mm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2mm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .node rect,#chatgpt-mermaid-\_r_2mm\_ .node circle,#chatgpt-mermaid-\_r_2mm\_ .node ellipse,#chatgpt-mermaid-\_r_2mm\_ .node polygon,#chatgpt-mermaid-\_r_2mm\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2mm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2mm\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2mm\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2mm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}C# applicationTask / ValueTask.NET networking or I/OlibraryPlatform-specific I/OintegrationOperating-system kernelNetwork adapter or storagedeviceReadiness or completionnotificationRuntime completionprocessingTask completionApplication continuation

The managed task is an abstraction over the operation's completion.

The underlying operating system may implement readiness notification, completion notification or worker-based execution.

### **7.2 Windows IOCP**

Windows I/O Completion Ports provide a completion-oriented mechanism for asynchronous I/O.

A simplified lifecycle:

```plaintext
Application initiates overlapped I/O
               |
               v
Kernel manages outstanding operation
               |
               v
Device or network operation completes
               |
               v
Completion packet becomes available
               |
               v
Runtime processes completion
               |
               v
Managed task completes
```

Representative native interfaces include:

```plaintext
CreateIoCompletionPort
GetQueuedCompletionStatus
GetQueuedCompletionStatusEx
ReadFile
WriteFile
WSARecv
WSASend
```

Not every Windows I/O API or device supports identical asynchronous semantics.

### **7.3 Linux epoll**

Linux `epoll` is primarily a readiness-notification mechanism.

Linux kernelRuntime socket engineApplicationLinux kernelRuntime socket engineApplication#chatgpt-mermaid-\_r_2mv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2mv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2mv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2mv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2mv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2mv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2mv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2mv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2mv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2mv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2mv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2mv\_ p{margin:0;}#chatgpt-mermaid-\_r_2mv\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2mv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2mv\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2mv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2mv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2mv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2mv\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2mv\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2mv\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2mv\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2mv\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2mv\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2mv\_ .labelText,#chatgpt-mermaid-\_r_2mv\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2mv\_ .loopText,#chatgpt-mermaid-\_r_2mv\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2mv\_ .sectionTitle,#chatgpt-mermaid-\_r_2mv\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2mv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2mv\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2mv\_ .noteText,#chatgpt-mermaid-\_r_2mv\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2mv\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2mv\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2mv\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2mv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2mv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2mv\_ .actor-man circle,#chatgpt-mermaid-\_r_2mv\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2mv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2mv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2mv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2mv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2mv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2mv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2mv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2mv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Calling method can suspendReceiveAsyncAttempt nonblocking receiveEAGAINRegister or maintain readiness interestSocket readableRetry receiveBytes receivedComplete operation

A readiness notification means an operation may be able to make progress.

It does not necessarily mean that the entire application-level message has arrived.

TCP remains a byte-stream protocol.

### **7.4 Linux io_uring**

`io_uring` provides submission and completion queues for supported asynchronous operations.

Do not assume that a particular .NET asynchronous API uses `io_uring` merely because the host kernel supports it.

The actual implementation must be established from the runtime version, library source and execution evidence.

### **7.5 macOS kqueue**

macOS provides `kqueue` and `kevent` for event notification.

Representative event filters include:

| Filter         | Purpose                  |
| -------------- | ------------------------ |
| `EVFILT_READ`  | Read readiness           |
| `EVFILT_WRITE` | Write readiness          |
| `EVFILT_TIMER` | Timer events             |
| `EVFILT_PROC`  | Process events           |
| `EVFILT_VNODE` | Filesystem object events |

The .NET networking implementation integrates with platform-specific event facilities through its native abstraction layers.

### **7.6 Cross-platform comparison**

| Dimension               | Windows IOCP         | Linux epoll         | macOS kqueue          |
| ----------------------- | -------------------- | ------------------- | --------------------- |
| Primary model           | Completion           | Readiness           | Event notification    |
| Socket integration      | Overlapped I/O       | Nonblocking sockets | Nonblocking sockets   |
| Notification meaning    | Operation completion | Potential progress  | Filter-specific event |
| Application abstraction | Task / ValueTask     | Task / ValueTask    | Task / ValueTask      |
| Runtime integration     | Platform-specific    | Platform-specific   | Platform-specific     |

The same C# source can expose equivalent application-level semantics while using different native mechanisms.

### **7.7 True asynchronous I/O versus worker delegation**

```csharp
// Synchronous blocking.
int bytes = stream.Read(buffer);

// Blocking work delegated to a worker.
int bytes = await Task.Run(
    () => stream.Read(buffer));

// Asynchronous API.
int bytes = await stream.ReadAsync(
    buffer.AsMemory(),
    cancellationToken);
```

The third form offers the opportunity for nonblocking asynchronous execution.

However, its implementation depends on the stream type and provider.

Some asynchronous file or library operations may internally delegate blocking work to workers.

### **7.8 Timers**

```csharp
await Task.Delay(
    TimeSpan.FromMilliseconds(100),
    cancellationToken);
```

`Task.Delay` models asynchronous waiting using runtime timer infrastructure.

It is useful for investigating continuation scheduling and outstanding concurrency.

It does not reproduce:

- TCP congestion.
- Socket buffer pressure.
- TLS processing.
- Database execution.
- Storage latency.
- Remote service saturation.

This distinction is preserved in BankPerf v0.7.

### **7.9 Database asynchronous execution**

```csharp
await using var connection =
    new SqlConnection(connectionString);

await connection.OpenAsync(ct);

await using var command =
    connection.CreateCommand();

command.CommandText = """
    SELECT AccountId, Balance
    FROM Accounts
    WHERE AccountId = @id
    """;

command.Parameters.Add(
    "@id", SqlDbType.BigInt).Value = accountId;

await using var reader =
    await command.ExecuteReaderAsync(ct);

while (await reader.ReadAsync(ct))
{
    Process(reader);
}
```

Asynchronous database operations can reduce application worker blocking.

They do not eliminate database-side execution costs.

| Database engine | Resources still consumed                                 |
| --------------- | -------------------------------------------------------- |
| SQL Server      | SQLOS workers, memory grants, locks, I/O                 |
| PostgreSQL      | Backend processes, locks, memory contexts                |
| MySQL           | Connection execution resources, InnoDB locks and buffers |

Increasing asynchronous client concurrency can overwhelm these downstream resources.

## **8. Asynchronous composition, bounded concurrency and backpressure**

### **8.1 Task.WhenAll**

```csharp
Task<Balance> balanceTask =
    GetBalanceAsync(accountId, ct);

Task<RiskProfile> riskTask =
    GetRiskProfileAsync(accountId, ct);

await Task.WhenAll(balanceTask, riskTask);

Balance balance = await balanceTask;
RiskProfile risk = await riskTask;
```

`Task.WhenAll` represents completion of all supplied tasks.

It does not automatically create threads, limit concurrency or cancel sibling operations when one fails.

The combined task can retain multiple exceptions, although awaiting it normally propagates one exception.

### **8.2 Task.WhenAny**

```csharp
Task<Response> first = QueryPrimaryAsync(ct);
Task<Response> second = QuerySecondaryAsync(ct);

Task<Response> winner =
    await Task.WhenAny(first, second);

Response response = await winner;
```

`WhenAny` does not automatically cancel the losing task.

The winning task may itself be faulted or canceled.

In production, losing operations must remain under explicit ownership until they complete or are safely canceled.

For financial operations, racing duplicate write requests is dangerous unless the business protocol provides appropriate idempotency and consistency guarantees.

### **8.3 Unbounded fan-out anti-pattern**

```csharp
await Task.WhenAll(
    transactions.Select(
        transaction =>
            ProcessAsync(transaction, ct)));
```

For one million transactions, this can create an enormous number of outstanding operations.

Potential consequences include memory pressure, connection-pool exhaustion, timeout amplification and downstream overload.

### **8.4 SemaphoreSlim**

```csharp
using var gate = new SemaphoreSlim(16);

async Task ProcessBoundedAsync(
    Payment payment,
    CancellationToken ct)
{
    await gate.WaitAsync(ct);

    try
    {
        await ProcessAsync(payment, ct);
    }
    finally
    {
        gate.Release();
    }
}
```

This limits active operations to 16.

However, creating one million tasks waiting on the semaphore still creates an unbounded pending-work population.

**Concurrency limiting and queue-capacity limiting are different controls.**

### **8.5 Parallel.ForEachAsync**

```csharp
await Parallel.ForEachAsync(
    transactions,
    new ParallelOptions
    {
        MaxDegreeOfParallelism = 16,
        CancellationToken = ct
    },
    async (transaction, token) =>
    {
        await ProcessAsync(
            transaction,
            token);
    });
```

This is often a simpler bounded-concurrency mechanism for processing a sequence.

The degree of parallelism should be selected based on downstream capacity, memory and CPU constraints.

### **8.6 Bounded channels**

A bounded channel limits the number of buffered items and can suspend producers when capacity is exhausted.

```csharp
using System.Threading.Channels;

var channel =
    Channel.CreateBounded<Payment>(
        new BoundedChannelOptions(256)
        {
            FullMode = BoundedChannelFullMode.Wait,
            SingleWriter = true,
            SingleReader = false
        });
```

Producer:

```csharp
async Task ProduceAsync(
    IEnumerable<Payment> payments,
    CancellationToken ct)
{
    Exception? failure = null;

    try
    {
        foreach (Payment payment in payments)
        {
            await channel.Writer.WriteAsync(
                payment, ct);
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
```

Consumer:

```csharp
async Task ConsumeAsync(CancellationToken ct)
{
    await foreach (
        Payment payment in
        channel.Reader.ReadAllAsync(ct))
    {
        await ProcessAsync(payment, ct);
    }
}
```

A production supervisor must also propagate consumer failures to producers, cancel sibling workers when appropriate and observe all outstanding tasks.

### **8.7 Channel full-mode policies**

| Policy     | Behavior                                     |
| ---------- | -------------------------------------------- |
| Wait       | Wait for available capacity                  |
| DropNewest | Remove newest buffered item to admit another |
| DropOldest | Remove oldest buffered item                  |
| DropWrite  | Drop the incoming item                       |

Dropping an accepted financial transaction without a durable recovery or rejection protocol is generally unacceptable.

Lossy policies may be suitable for certain noncritical telemetry streams.

### **8.8 Concurrency limit versus rate limit**

| Control             | Restricts                                |
| ------------------- | ---------------------------------------- |
| Concurrency limiter | Simultaneous active operations           |
| Rate limiter        | Operations admitted per time interval    |
| Queue limit         | Buffered pending operations              |
| Timeout             | Maximum waiting policy                   |
| Circuit breaker     | Calls to an unhealthy dependency         |
| Bulkhead            | Resource sharing across workload classes |

A robust banking service often requires several of these controls simultaneously.

### **8.9 Token-bucket model**

A token bucket with refill rate \\(r\\) and capacity \\(B\\) permits a bounded burst while limiting long-term admission rate.

\\[ Tokens(t+\Delta t)= \min(B,Tokens(t)+r\Delta t) \\]

A request consumes a token when admitted.

Representative .NET rate-limiting configuration:

```csharp
using System.Threading.RateLimiting;

using var limiter = new TokenBucketRateLimiter(
    new TokenBucketRateLimiterOptions
    {
        TokenLimit = 100,
        TokensPerPeriod = 50,
        ReplenishmentPeriod =
            TimeSpan.FromSeconds(1),
        AutoReplenishment = true,
        QueueLimit = 200,
        QueueProcessingOrder =
            QueueProcessingOrder.OldestFirst
    });

using RateLimitLease lease =
    await limiter.AcquireAsync(1, ct);

if (!lease.IsAcquired)
{
    throw new InvalidOperationException(
        "Admission limit exceeded");
}

await ProcessAsync(payment, ct);
```

The admission failure must be translated into the correct application-level outcome.

### **8.10 Bounded pipeline capacity**

For a pipeline with three stages:

| Stage                  | Maximum capacity |
| ---------------------- | ---------------- |
| Validation             | 12,000/s         |
| Database commit        | 4,000/s          |
| Response serialization | 20,000/s         |

The pipeline capacity cannot exceed the database stage's sustainable capacity.

\\[ X\_{pipeline}\leq4000/s \\]

If admission remains at 6,000/s:

\\[ BacklogGrowth=2000/s \\]

A 10,000-item buffer fills in approximately five seconds.

Increasing upstream asynchronous concurrency cannot solve this capacity mismatch.

## **9. Cancellation, deadlines and asynchronous resource ownership**

### **9.1 Cooperative cancellation**

```csharp
using var cts =
    new CancellationTokenSource();

Task operation =
    ProcessPaymentAsync(cts.Token);

cts.Cancel();

try
{
    await operation;
}
catch (OperationCanceledException)
{
    // Observe cancellation.
}
```

Cancellation is a request for cooperation.

It does not forcibly terminate arbitrary managed code or guarantee that a remote operation has stopped.

### **9.2 Cancellation propagation**

\#chatgpt-mermaid-\_r_2pd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2pd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2pd\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2pd\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2pd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2pd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2pd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2pd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2pd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pd\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2pd\_ p{margin:0;}#chatgpt-mermaid-\_r_2pd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2pd\_ .label text,#chatgpt-mermaid-\_r_2pd\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ .node rect,#chatgpt-mermaid-\_r_2pd\_ .node circle,#chatgpt-mermaid-\_r_2pd\_ .node ellipse,#chatgpt-mermaid-\_r_2pd\_ .node polygon,#chatgpt-mermaid-\_r_2pd\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .rough-node .label text,#chatgpt-mermaid-\_r_2pd\_ .node .label text,#chatgpt-mermaid-\_r_2pd\_ .image-shape .label,#chatgpt-mermaid-\_r_2pd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2pd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .rough-node .label,#chatgpt-mermaid-\_r_2pd\_ .node .label,#chatgpt-mermaid-\_r_2pd\_ .image-shape .label,#chatgpt-mermaid-\_r_2pd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2pd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2pd\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pd\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pd\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2pd\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pd\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pd\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2pd\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2pd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2pd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2pd\_ .icon-shape,#chatgpt-mermaid-\_r_2pd\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2pd\_ .icon-shape p,#chatgpt-mermaid-\_r_2pd\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2pd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2pd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2pd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2pd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2pd\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2pd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2pd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2pd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2pd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2pd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2pd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2pd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2pd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2pd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .node rect,#chatgpt-mermaid-\_r_2pd\_ .node circle,#chatgpt-mermaid-\_r_2pd\_ .node ellipse,#chatgpt-mermaid-\_r_2pd\_ .node polygon,#chatgpt-mermaid-\_r_2pd\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2pd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2pd\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2pd\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2pd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2pd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP request cancellationPayment orchestrationDatabase commandRisk service callQueue admissionResponse processing

Each layer should propagate cancellation where it is semantically appropriate.

Once an irreversible financial operation has begun, request cancellation may need to be separated from authoritative completion and reconciliation.

### **9.3 Timeout versus cancellation**

```csharp
await operation.WaitAsync(
    TimeSpan.FromSeconds(2));
```

`WaitAsync` can stop the caller from waiting after a timeout.

It does not necessarily cancel the original operation.

To request cancellation of the underlying operation:

```csharp
using var cts =
    CancellationTokenSource
        .CreateLinkedTokenSource(requestToken);

cts.CancelAfter(TimeSpan.FromSeconds(2));

await ExecuteAsync(cts.Token);
```

The underlying operation must observe the token for cancellation to take effect.

### **9.4 Absolute deadline propagation**

Independent relative timeouts at every layer can exceed the original request budget.

```plaintext
Original deadline: 500 ms

Validation consumes: 80 ms
Risk service consumes: 150 ms
Remaining budget: 270 ms
```

A monotonic local deadline can be represented using `Stopwatch`.

```csharp
public readonly record struct Deadline(
    long EndTimestamp)
{
    public static Deadline After(TimeSpan budget)
    {
        if (budget < TimeSpan.Zero)
            throw new ArgumentOutOfRangeException(
                nameof(budget));

        long ticks = checked(
            (long)(budget.TotalSeconds
                * Stopwatch.Frequency));

        return new Deadline(
            checked(Stopwatch.GetTimestamp() + ticks));
    }

    public TimeSpan Remaining()
    {
        long ticks = Math.Max(
            0,
            EndTimestamp - Stopwatch.GetTimestamp());

        return TimeSpan.FromSeconds(
            ticks / (double)Stopwatch.Frequency);
    }
}
```

Usage:

```csharp
TimeSpan remaining = deadline.Remaining();

if (remaining == TimeSpan.Zero)
{
    throw new TimeoutException();
}

using var linked =
    CancellationTokenSource
        .CreateLinkedTokenSource(ct);

linked.CancelAfter(remaining);

await CallDependencyAsync(linked.Token);
```

Monotonic timestamps are local to their clock domain. Do not transmit a raw `Stopwatch` timestamp between machines as a universally comparable deadline.

### **9.5 Cancellation registrations**

```csharp
using CancellationTokenRegistration registration =
    ct.Register(() =>
    {
        SignalCancellation();
    });
```

Cancellation callbacks may execute synchronously as part of cancellation processing.

Avoid slow blocking callbacks and problematic lock acquisition.

Dispose registrations when their ownership ends.

### **9.6 Asynchronous buffer ownership**

Incorrect:

```csharp
byte[] buffer =
    ArrayPool<byte>.Shared.Rent(4096);

Task send = socket.SendAsync(
    buffer.AsMemory(0, 4096),
    SocketFlags.None).AsTask();

ArrayPool<byte>.Shared.Return(buffer);

await send;
```

The buffer may be reused before the asynchronous send has finished.

Correct ownership:

```csharp
byte[] buffer =
    ArrayPool<byte>.Shared.Rent(4096);

try
{
    Memory<byte> payload =
        buffer.AsMemory(0, 4096);

    EncodePayment(payload.Span);

    int offset = 0;

    while (offset < payload.Length)
    {
        int sent = await socket.SendAsync(
            payload[offset..],
            SocketFlags.None,
            ct);

        if (sent == 0)
            throw new IOException(
                "Socket made no progress");

        offset += sent;
    }
}
finally
{
    ArrayPool<byte>.Shared.Return(
        buffer,
        clearArray: true);
}
```

This connects Lesson 62 networking with Lesson 64 pooling, pinning and managed object lifetime.

### **9.7 Graceful shutdown**

\#chatgpt-mermaid-\_r_2qr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2qr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qr\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2qr\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2qr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2qr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2qr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2qr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2qr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qr\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2qr\_ p{margin:0;}#chatgpt-mermaid-\_r_2qr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2qr\_ .label text,#chatgpt-mermaid-\_r_2qr\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ .node rect,#chatgpt-mermaid-\_r_2qr\_ .node circle,#chatgpt-mermaid-\_r_2qr\_ .node ellipse,#chatgpt-mermaid-\_r_2qr\_ .node polygon,#chatgpt-mermaid-\_r_2qr\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .rough-node .label text,#chatgpt-mermaid-\_r_2qr\_ .node .label text,#chatgpt-mermaid-\_r_2qr\_ .image-shape .label,#chatgpt-mermaid-\_r_2qr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2qr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .rough-node .label,#chatgpt-mermaid-\_r_2qr\_ .node .label,#chatgpt-mermaid-\_r_2qr\_ .image-shape .label,#chatgpt-mermaid-\_r_2qr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2qr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2qr\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qr\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qr\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2qr\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2qr\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qr\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2qr\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2qr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2qr\_ .icon-shape,#chatgpt-mermaid-\_r_2qr\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2qr\_ .icon-shape p,#chatgpt-mermaid-\_r_2qr\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2qr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2qr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2qr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2qr\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2qr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2qr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2qr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2qr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2qr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .node rect,#chatgpt-mermaid-\_r_2qr\_ .node circle,#chatgpt-mermaid-\_r_2qr\_ .node ellipse,#chatgpt-mermaid-\_r_2qr\_ .node polygon,#chatgpt-mermaid-\_r_2qr\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2qr\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2qr\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2qr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Shutdown requestedStop admitting new workComplete producer channelsDrain accepted operationsShutdown deadline reached?Finish and checkpointCancel eligible workPersist unresolved operationstateDispose resourcesNoYes

Financial systems must distinguish operations that were never accepted, operations that failed before commit and operations whose authoritative outcome is unknown.

### **9.8 Unknown transaction outcomes**

Consider this sequence:

```plaintext
1. Application submits payment.
2. Database commits transaction.
3. Network connection fails.
4. Client observes timeout.
```

The client cannot infer rollback from the timeout.

The appropriate state is potentially **unknown outcome**, pending authoritative verification.

Use durable operation identifiers, idempotency records and reconciliation rather than blindly repeating the financial write.

## **10. Cross-runtime comparison and source-code investigation**

### **10.1 .NET versus Java virtual threads**

Java virtual threads provide lightweight thread-like execution abstractions scheduled over carrier threads.

.NET generally exposes task-based asynchronous execution through compiler-generated state machines.

| Dimension                | .NET async/await                             | Java virtual threads                            |
| ------------------------ | -------------------------------------------- | ----------------------------------------------- |
| Programming style        | Explicit asynchronous methods                | Often synchronous-looking methods               |
| Suspended state          | Async state-machine representation           | Virtual-thread continuation state               |
| Execution resources      | Runtime workers and OS threads               | Carrier threads and scheduler                   |
| Blocking integration     | API-dependent                                | JVM-supported blocking integration              |
| Main scalability concern | Tasks, queues, workers and downstream limits | Virtual threads, carriers and downstream limits |

Virtual threads do not eliminate database connection limits or CPU capacity constraints.

### **10.2 Go goroutines**

Go uses lightweight goroutines scheduled over operating-system threads.

Its scheduler is commonly described through G, M and P abstractions:

| Abstraction | Meaning                      |
| ----------- | ---------------------------- |
| G           | Goroutine                    |
| M           | OS thread                    |
| P           | Scheduler execution resource |

The runtime supports network polling, stack growth and work distribution.

Like .NET tasks, goroutines can accumulate excessively when applications lack admission control.

### **10.3 Python asyncio**

```python
import asyncio

async def process(i):
    await asyncio.sleep(0.01)
    return i

async def main():
    results = await asyncio.gather(
        *(process(i) for i in range(100))
    )
    print(sum(results))

asyncio.run(main())
```

Python `asyncio` typically executes coroutines through an event loop.

Blocking synchronous code inside an event-loop coroutine can delay unrelated asynchronous work.

CPU-bound parallelism depends on the Python implementation, build configuration and execution model.

### **10.4 JavaScript event loops**

JavaScript environments use event-loop and promise-based execution mechanisms.

```javascript
async function getBalance(id) {
    const response = await fetch(
        `/accounts/${id}/balance`
    );

    return await response.json();
}
```

The execution model differs from .NET's general multithreaded thread-pool model.

Node.js can use native asynchronous I/O and worker pools for particular operations.

### **10.5 Cross-runtime decision matrix**

| Runtime              | Primary abstraction                       | Common performance risk                       |
| -------------------- | ----------------------------------------- | --------------------------------------------- |
| .NET                 | Task and async state machine              | Worker starvation                             |
| Java virtual threads | Lightweight threads                       | Carrier constraints and excessive concurrency |
| Go                   | Goroutines                                | Unbounded goroutine accumulation              |
| Python asyncio       | Coroutines and event loop                 | Blocking the event loop                       |
| JavaScript           | Promises and event loop                   | Long-running event-loop callbacks             |
| Native C/C++         | Threads, callbacks, coroutines and OS I/O | Ownership and synchronization complexity      |

All these systems remain subject to queueing theory, CPU capacity, memory limits and downstream bottlenecks.

### **10.6 Representative .NET source-code map**

The primary repository is [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com).

| Source area                                                              | Investigation target                    |
| ------------------------------------------------------------------------ | --------------------------------------- |
| `System.Private.CoreLib/.../Tasks/Task.cs`                               | Task completion and continuations       |
| `System.Private.CoreLib/.../Tasks/TaskScheduler.cs`                      | Task scheduling                         |
| `System.Private.CoreLib/.../Tasks/ValueTask.cs`                          | ValueTask representation                |
| `System.Private.CoreLib/.../CompilerServices/AsyncTaskMethodBuilderT.cs` | Generic async builder                   |
| `System.Private.CoreLib/.../CompilerServices/TaskAwaiter.cs`             | Awaiter integration                     |
| `System.Private.CoreLib/.../Threading/ThreadPoolWorkQueue.cs`            | Work queues and stealing                |
| `System.Private.CoreLib/.../Threading/PortableThreadPool.cs`             | Portable worker management              |
| `PortableThreadPool.HillClimbing.cs`                                     | Adaptive throughput control             |
| `PortableThreadPool.GateThread.cs`                                       | Monitoring and starvation-related logic |
| `System.Private.CoreLib/.../Threading/ExecutionContext.cs`               | Ambient context flow                    |
| `System.Net.Sockets`                                                     | Socket asynchronous operations          |
| `System.Threading.Channels`                                              | Bounded and unbounded channels          |

These are representative source-reading locations and filenames. Exact paths can change between releases.

No upstream runtime source checkout was inspected during this lesson.

### **10.7 Source investigation laboratory**

```bash
git clone --depth 1 \
  https://github.com/dotnet/runtime.git

cd runtime

git rev-parse HEAD
```

Locate the portable thread pool:

```bash
find src -name '*PortableThreadPool*'
```

Investigate work stealing:

```bash
rg -n 'WorkStealingQueue|TrySteal|LocalPop' \
  src/libraries/System.Private.CoreLib
```

Investigate async state-machine storage:

```bash
rg -n 'AsyncStateMachineBox|AwaitUnsafeOnCompleted' \
  src/libraries/System.Private.CoreLib
```

Investigate starvation and blocking compensation:

```bash
rg -n 'Starvation|BlockingAdjustment|HillClimbing' \
  src/libraries/System.Private.CoreLib
```

These commands are proposed laboratories, not executed source-inspection evidence.

## **11. Build from scratch — BankPerf v0.7**

### **11.1 Actual implementation results**

The actual BankPerf v0.6 archive was available. It was extracted, its inherited runtime and GC orchestration code inspected, and its complete regression suite executed before implementing the new asynchronous laboratory.

## **BankPerf v0.7**

Asynchronous execution and thread-pool laboratory

Download BankPerf v0.7 complete source code

Inherited regression

# **60/60**

2.538 seconds

Complete regression

# **73/73**

3.709 seconds

Inherited files preserved

# **43/43**

Byte-for-byte verified

Executed managed trials

# **0**

.NET unavailable

**The managed-execution limitation remains unresolved.** The current environment has no discoverable `dotnet` executable. RuntimeLab, GcLab and the new AsyncLab project therefore remain uncompiled and unexecuted here.

### **11.2 Implementation architecture**

\#chatgpt-mermaid-\_r_2sk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2sk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2sk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2sk\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2sk\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2sk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2sk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2sk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2sk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2sk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sk\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2sk\_ p{margin:0;}#chatgpt-mermaid-\_r_2sk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2sk\_ .label text,#chatgpt-mermaid-\_r_2sk\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ .node rect,#chatgpt-mermaid-\_r_2sk\_ .node circle,#chatgpt-mermaid-\_r_2sk\_ .node ellipse,#chatgpt-mermaid-\_r_2sk\_ .node polygon,#chatgpt-mermaid-\_r_2sk\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .rough-node .label text,#chatgpt-mermaid-\_r_2sk\_ .node .label text,#chatgpt-mermaid-\_r_2sk\_ .image-shape .label,#chatgpt-mermaid-\_r_2sk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2sk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .rough-node .label,#chatgpt-mermaid-\_r_2sk\_ .node .label,#chatgpt-mermaid-\_r_2sk\_ .image-shape .label,#chatgpt-mermaid-\_r_2sk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2sk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2sk\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sk\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sk\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2sk\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2sk\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2sk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2sk\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2sk\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2sk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2sk\_ .icon-shape,#chatgpt-mermaid-\_r_2sk\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2sk\_ .icon-shape p,#chatgpt-mermaid-\_r_2sk\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2sk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2sk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2sk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2sk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2sk\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2sk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2sk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2sk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2sk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2sk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2sk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2sk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2sk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2sk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .node rect,#chatgpt-mermaid-\_r_2sk\_ .node circle,#chatgpt-mermaid-\_r_2sk\_ .node ellipse,#chatgpt-mermaid-\_r_2sk\_ .node polygon,#chatgpt-mermaid-\_r_2sk\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2sk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2sk\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2sk\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2sk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Actual BankPerf v0.6BankPerf v0.7Inherited RuntimeLabInherited GcLabNew AsyncLabPython orchestrationCapability detectionManaged runtime available?Explicit unavailable reportAttempt inherited validationBuild AsyncLabBounded benchmarkprocessesStructured resultsIndependent PythonvalidationNoYes

### **11.3 New files**

| File                       | Responsibility                            |
| -------------------------- | ----------------------------------------- |
| `AsyncLab/AsyncLab.csproj` | .NET 8 console project                    |
| `AsyncLab/Program.cs`      | Managed asynchronous workloads            |
| `async_lab.py`             | Orchestration and result validation       |
| `test_async_lab.py`        | Thirteen new Python tests                 |
| `async-benchmarks.json`    | Actual capability report                  |
| `baseline-v07.txt`         | Inherited regression evidence             |
| `regression-v07.txt`       | Complete regression evidence              |
| `README-v07.md`            | Reproduction instructions and limitations |

The complete archive contains 51 files.

### **11.4 Implemented workload modes**

| Mode       | Execution mechanism                                   |
| ---------- | ----------------------------------------------------- |
| `blocking` | Sequential `Thread.Sleep`                             |
| `run`      | Bounded `Task.Run` around blocking waiting            |
| `async`    | Bounded `Task.Delay`                                  |
| `task`     | Synchronously completed `Task<T>`                     |
| `value`    | Synchronously completed `ValueTask<T>`                |
| `channel`  | Bounded asynchronous producer-consumer channel        |
| `cancel`   | Deterministic cancellation of even-index operations   |
| `deadline` | Relative cancellation timer for even-index operations |
| `pressure` | Bounded worker-blocking pressure                      |
| `tcp`      | Actual asynchronous loopback TCP echo source          |

The `pressure` implementation currently uses the same blocking worker mechanism as `run`. It is not yet an independent starvation-and-recovery experiment.

The `deadline` implementation exercises relative timeout cancellation, not the complete absolute-deadline propagation architecture discussed in Section 9.

### **11.5 Workload bounds**

| Parameter                   | Allowed range           |
| --------------------------- | ----------------------- |
| Operations                  | 1–512                   |
| Concurrent worker loops     | 1–16                    |
| Waiting duration            | 1–20 ms                 |
| Channel capacity            | Configured worker width |
| Managed cancellation budget | 20 seconds              |
| Parent trial timeout        | 30 seconds              |
| Build timeout               | 120 seconds             |
| Default repetitions         | 3                       |

These bounds were selected to keep the educational workload controlled.

They do not establish a hard upper bound on runtime memory or process-wide thread count.

### **11.6 Bounded worker-loop implementation**

The actual implementation uses fixed worker loops rather than creating one task per operation.

```csharp
await Task.WhenAll(
    Enumerable.Range(0, width)
        .Select(async w =>
        {
            for (int i = w; i < n; i += width)
            {
                await Work(i);
            }
        }));
```

For eight workers and 64 operations, each worker processes eight operation indices.

A logical worker loop is not necessarily a dedicated OS thread.

### **11.7 Actual bounded channel implementation**

```csharp
var channel =
    Channel.CreateBounded<int>(width);

var consumers =
    Enumerable.Range(0, width)
        .Select(async _ =>
        {
            await foreach (
                int i in channel.Reader
                    .ReadAllAsync(ct))
            {
                await Work(i);
            }
        })
        .ToArray();

try
{
    for (int i = 0; i < n; i++)
    {
        await channel.Writer.WriteAsync(i, ct);
    }
}
finally
{
    channel.Writer.TryComplete();

    await Task.WhenAll(consumers);
}
```

The channel buffers at most the configured width of items.

The consumer loops separately bound active processing.

This implementation relies on the global cancellation budget for some failure paths. It does not yet implement immediate sibling-failure propagation.

### **11.8 Actual blocking and asynchronous workloads**

```csharp
switch (mode)
{
    case "blocking":
        Thread.Sleep(delay);
        break;

    case "run":
    case "pressure":
        await Task.Run(
            () => Thread.Sleep(delay),
            ct);
        break;

    case "task":
        x = await Task.FromResult(x);
        break;

    case "value":
        x = await new ValueTask<int>(x);
        break;

    default:
        await Task.Delay(delay, ct);
        break;
}
```

This is an excerpt of the implemented workload dispatch.

The sequential blocking mode and bounded parallel blocking mode intentionally have different execution structures.

A future benchmark should additionally compare matched fixed-width synchronous worker execution.

### **11.9 Actual cancellation workload**

```csharp
if (i % 2 == 0)
{
    using var local =
        CancellationTokenSource
            .CreateLinkedTokenSource(ct);

    if (mode == "cancel")
        local.Cancel();
    else
        local.CancelAfter(1);

    try
    {
        await Task.Delay(
            Timeout.Infinite,
            local.Token);
    }
    catch (OperationCanceledException)
        when (
            local.IsCancellationRequested
            && !ct.IsCancellationRequested)
    {
        canceled[i] = true;
    }
}
else
{
    await Task.Delay(delay, ct);
}
```

Even-index operations are canceled. Odd-index operations complete normally.

Global cancellation is distinguished from the expected local cancellation outcome.

### **11.10 Actual loopback TCP workload**

The new source includes a real socket-based asynchronous experiment:

```csharp
async Task<int> Tcp(int x)
{
    using var listener =
        new TcpListener(
            IPAddress.Loopback, 0);

    listener.Start(1);

    using var client = new TcpClient();

    var accept =
        listener.AcceptTcpClientAsync(ct)
            .AsTask();

    await client.ConnectAsync(
        IPAddress.Loopback,
        ((IPEndPoint)listener.LocalEndpoint).Port,
        ct);

    using var peer = await accept;

    byte[] b = { (byte)x };
    byte[] recv = new byte[1];

    await client.GetStream()
        .WriteAsync(b, ct);

    await peer.GetStream()
        .ReadExactlyAsync(recv, ct);

    await peer.GetStream()
        .WriteAsync(recv, ct);

    await client.GetStream()
        .ReadExactlyAsync(recv, ct);

    return recv[0];
}
```

TCP peerLoopback kernel pathTCP clientTCP peerLoopback kernel pathTCP client#chatgpt-mermaid-\_r_2tk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2tk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2tk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2tk\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2tk\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2tk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2tk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2tk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2tk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2tk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2tk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2tk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tk\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2tk\_ p{margin:0;}#chatgpt-mermaid-\_r_2tk\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2tk\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2tk\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2tk\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2tk\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2tk\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2tk\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2tk\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2tk\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2tk\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_2tk\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2tk\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2tk\_ .labelText,#chatgpt-mermaid-\_r_2tk\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2tk\_ .loopText,#chatgpt-mermaid-\_r_2tk\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2tk\_ .sectionTitle,#chatgpt-mermaid-\_r_2tk\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2tk\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2tk\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2tk\_ .noteText,#chatgpt-mermaid-\_r_2tk\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2tk\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2tk\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2tk\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2tk\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2tk\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2tk\_ .actor-man circle,#chatgpt-mermaid-\_r_2tk\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2tk\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2tk\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2tk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2tk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Validate returned valueConnectAcceptSend deterministic byteEcho byte

This experiment includes connection establishment and creates one connection per operation.

It does not model persistent connections, remote-network latency or TLS.

The configured timer delay is not used by this TCP mode.

Pending accept cleanup on connection failure also requires stronger structured ownership in a future implementation.

### **11.11 Independent checksum**

Every successful operation produces:

\\[ x_i=(i\bmod251)+1 \\]

For \\(n=251q+r\\):

\\[ S(n)=31626q+\frac{r(r+1)}{2} \\]

For the default 64-operation workload:

\\[ S(64)=\frac{64\times65}{2}=2080 \\]

For cancellation modes, only odd indices contribute.

The successful values are:

\\[ 2,4,6,\ldots,64 \\]

\\[ S\_{cancel}=2(1+2+\cdots+32)=1056 \\]

| Workload | Attempted | Successful | Canceled | Checksum |
| -------- | --------- | ---------- | -------- | -------- |
| Normal   | 64        | 64         | 0        | 2,080    |
| Cancel   | 64        | 32         | 32       | 1,056    |
| Deadline | 64        | 32         | 32       | 1,056    |

These are exact expected workload results, not observed managed executions.

### **11.12 Latency accounting**

For operation \\(i\\):

\\[ Q_i=t\_{start,i}-t\_{origin} \\]

\\[ S_i=t\_{end,i}-t\_{start,i} \\]

\\[ R_i=Q_i+S_i \\]

The implementation uses a common batch origin.

Consequently, `queue_ns` includes time spent waiting for earlier work in the batch. It is not a direct measurement of the CLR's internal thread-pool queue.

Similarly, `service_ns` includes asynchronous waiting and continuation scheduling.

### **11.13 Percentile calculation**

The Python parser uses the nearest-rank method:

\\[ P_p=x\_{\lceil np/100\rceil} \\]

For sorted samples:

```plaintext
2, 3, 4, 5, 8, 12, 20, 50 ms
```

| Percentile | Value |
| ---------- | ----- |
| p50        | 5 ms  |
| p95        | 50 ms |
| p99        | 50 ms |
| Maximum    | 50 ms |

With only 64 operations, p99 is the maximum observation.

The benchmark therefore cannot provide a robust production tail-latency distribution.

### **11.14 Asynchronous allocation accounting**

Incorrect approach:

```csharp
long before =
    GC.GetAllocatedBytesForCurrentThread();

await ExecuteAsync();

long allocated =
    GC.GetAllocatedBytesForCurrentThread()
    - before;
```

The method may resume on another thread. Subtracting these counters may compare unrelated thread allocation totals.

The actual AsyncLab uses:

```csharp
long before =
    GC.GetTotalAllocatedBytes(true);

// Execute asynchronous workload.

long allocated =
    GC.GetTotalAllocatedBytes(true) - before;
```

This measures process-wide managed allocation over the interval.

It includes benchmark infrastructure and unrelated managed allocation occurring within the process.

It is not exact per-request attribution.

### **11.15 Thread-pool and process measurements**

| Field                    | Meaning                                           |
| ------------------------ | ------------------------------------------------- |
| `threads_before/after`   | ThreadPool.ThreadCount snapshots                  |
| `pending_before/after`   | PendingWorkItemCount snapshots                    |
| `completed_delta`        | CompletedWorkItemCount difference                 |
| `available_before/after` | Available worker capacity                         |
| `io_before/after`        | Available I/O completion capacity reported by API |
| `allocated_bytes`        | Process-wide managed allocation difference        |
| `collections`            | Generation-specific GC count differences          |
| `rss_before/after`       | Process working-set snapshots                     |
| `cpu_ms`                 | Process CPU-time difference                       |
| `peak`                   | Maximum observed active logical operations        |
| `elapsed_ns`             | Batch execution duration                          |

The counters are sampled separately and are not an atomic runtime snapshot.

Before-and-after counters cannot reveal every transient queue spike or peak thread count.

### **11.16 Actual Python validation**

```python
def validate(mode, n, width, delay):
    if mode not in MODES or any(
        type(x) is not int or not 1 <= x <= m
        for x, m in (
            (n, 512),
            (width, 16),
            (delay, 20)
        )
    ):
        raise ValueError("bounds")
```

The parser independently checks operation counts, cancellation counts, checksum, concurrency bounds, latency decomposition and nonnegative resource counters.

```python
for q, s, r in zip(
    d["queue_ns"],
    d["service_ns"],
    d["response_ns"]
):
    if q + s != r:
        raise ValueError("latency")
```

The actual implementation additionally checks that each response duration does not exceed the reported batch duration beyond a small rounding tolerance.

## **12. Controlled experiments and actual execution evidence**

### **12.1 Environment capability detection**

The capability collector was executed.

| Capability           | Actual result     |
| -------------------- | ----------------- |
| OS                   | Linux             |
| Kernel               | 6.18.64           |
| Architecture         | x86-64            |
| Python               | 3.13.5            |
| .NET executable      | Not found         |
| SDK enumeration      | Unavailable       |
| Runtime enumeration  | Unavailable       |
| Targeting packs      | Unavailable       |
| dotnet-counters      | Not found on PATH |
| dotnet-trace         | Not found on PATH |
| dotnet-dump          | Not found on PATH |
| perf                 | Not found on PATH |
| Managed measurements | None              |

The actual structured report is available here:

async-benchmarks.json

```json
{
  "measurements": [],
  "status": "unavailable",
  "reason": "dotnet executable not found",
  "targeting_packs": "unavailable",
  "inherited_status": "unavailable"
}
```

### **12.2 Planned benchmark matrix**

The orchestrator defines:

\\[ 10\ modes\times3\ widths\times3\ repetitions =90\ trials \\]

| Parameter       | Default values          |
| --------------- | ----------------------- |
| Operations      | 64                      |
| Worker width    | 1, 8, 16                |
| Timer delay     | 5 ms                    |
| Repetitions     | 3                       |
| Managed process | Fresh process per trial |

All 90 managed trials remain unexecuted.

### **12.3 Experiment A — blocking versus asynchronous waiting**

Assume 64 operations, each waiting for 5 ms.

Ideal sequential waiting duration:

\\[ T\_{sequential}=64\times5=320ms \\]

For eight concurrent operations:

\\[ T\_{8}=\lceil64/8\rceil\times5=40ms \\]

For 16 concurrent operations:

\\[ T\_{16}=\lceil64/16\rceil\times5=20ms \\]

0 ms85 ms170 ms255 ms340 msSequential8 concurrent16 concurrent

These are analytical waiting-time models, not measured elapsed times.

Actual execution includes timer granularity, worker availability, task scheduling, JIT compilation and other overhead.

### **12.4 Experiment B — Task.Run versus asynchronous waiting**

The expected distinction is resource consumption rather than simply elapsed time.

| Dimension                  | Task.Run + Sleep     | Task.Delay                            |
| -------------------------- | -------------------- | ------------------------------------- |
| Outstanding operation      | Task                 | Task                                  |
| Waiting worker             | Normally occupied    | No dedicated waiting worker required  |
| Timer behavior             | Thread blocking      | Runtime timer completion              |
| Potential worker injection | Yes                  | Generally less waiting-related demand |
| Allocation                 | Requires measurement | Requires measurement                  |
| Tail latency               | Requires measurement | Requires measurement                  |

At low concurrency, elapsed times may be similar.

At higher concurrency, worker consumption can become a major differentiator.

### **12.5 Experiment C — Task versus ValueTask**

Both modes produce identical numeric results.

Investigate eventual:

\\[ AllocatedBytes/op= \frac{AllocatedBytes}{Operations} \\]

\\[ ns/op= \frac{ElapsedNanoseconds}{Operations} \\]

The benchmark includes orchestration and measurement overhead, so it is not a pure isolated measurement of task representation.

A dedicated BenchmarkDotNet experiment is appropriate for that purpose.

### **12.6 Experiment D — channel backpressure**

For a channel capacity of eight and eight consumers:

\\[ BufferedItems\leq8 \\]

\\[ ActiveConsumers\leq8 \\]

The pipeline can therefore contain up to eight buffered and eight actively processed items, plus producer-side state and other runtime overhead.

The benchmark does not directly record channel occupancy over time.

### **12.7 Experiment E — cancellation**

The independent parser requires exactly 32 canceled and 32 successful operations for the default cancellation workload.

A useful future extension is measuring:

- Cancellation-request-to-observation latency.
- Cleanup duration.
- Outstanding operations after cancellation.
- Cancellation registration allocation.
- Downstream cancellation effectiveness.

The current benchmark validates cancellation outcomes but does not isolate these costs.

### **12.8 Experiment F — thread-pool pressure**

The bounded `pressure` mode delegates short blocking waits to worker threads.

It is suitable as a preliminary worker-consumption experiment.

It does not yet force a known starvation condition, record a recovery timeline or compare adaptive thread-injection policies.

A rigorous starvation experiment requires time-series measurements and carefully bounded blocking periods.

### **12.9 Experiment G — actual TCP versus timer simulation**

| Dimension                        | Timer mode          | TCP mode                  |
| -------------------------------- | ------------------- | ------------------------- |
| Waiting mechanism                | Runtime timer       | Socket I/O                |
| Kernel networking                | No                  | Yes                       |
| Connection setup                 | No                  | Yes                       |
| Payload validation               | Deterministic value | Echoed deterministic byte |
| External network                 | No                  | No                        |
| Managed execution in this lesson | Unavailable         | Unavailable               |

The TCP source is implemented, but no actual managed socket experiment was executed.

### **12.10 Actual regression evidence**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 60 tests in 2.538s

OK
```

Complete regression:

```plaintext
----------------------------------------------------------------------
Ran 73 tests in 3.709s

OK
```

&#x20;Complete Python regression passed

**73/73**

60 inherited tests

13 new tests

Inherited baseline evidence · Complete regression evidence

### **12.11 New regression coverage**

| Test                 | Verified behavior                         | Result |
| -------------------- | ----------------------------------------- | ------ |
| `test_valid`         | Valid result and percentile calculation   | Pass   |
| `test_bounds`        | Workload configuration bounds             | Pass   |
| `test_checksum`      | Reject incorrect checksum                 | Pass   |
| `test_latency`       | Reject inconsistent latency decomposition | Pass   |
| `test_peak`          | Reject invalid concurrency                | Pass   |
| `test_cancel`        | Validate expected cancellation outcome    | Pass   |
| `test_counter`       | Reject negative resource counter          | Pass   |
| `test_cpu`           | Reject nonfinite CPU measurement          | Pass   |
| `test_missing`       | Explicit unavailable-runtime handling     | Pass   |
| `test_capability`    | Actual capability detection               | Pass   |
| `test_failure`       | Actual Python subprocess failure          | Pass   |
| `test_timeout`       | Actual Python subprocess timeout          | Pass   |
| `test_build_failure` | Mocked managed-build failure              | Pass   |

Parser tests use synthetic fixtures.

Subprocess failure and timeout tests execute real Python child processes.

None constitutes validation of CLR scheduling behavior.

## **13. Observability, profiling and practical laboratories**

### **13.1 Thread-pool observability architecture**

\#chatgpt-mermaid-\_r_2vm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2vm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2vm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2vm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2vm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2vm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2vm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2vm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2vm\_ p{margin:0;}#chatgpt-mermaid-\_r_2vm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2vm\_ .label text,#chatgpt-mermaid-\_r_2vm\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ .node rect,#chatgpt-mermaid-\_r_2vm\_ .node circle,#chatgpt-mermaid-\_r_2vm\_ .node ellipse,#chatgpt-mermaid-\_r_2vm\_ .node polygon,#chatgpt-mermaid-\_r_2vm\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .rough-node .label text,#chatgpt-mermaid-\_r_2vm\_ .node .label text,#chatgpt-mermaid-\_r_2vm\_ .image-shape .label,#chatgpt-mermaid-\_r_2vm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2vm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .rough-node .label,#chatgpt-mermaid-\_r_2vm\_ .node .label,#chatgpt-mermaid-\_r_2vm\_ .image-shape .label,#chatgpt-mermaid-\_r_2vm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2vm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2vm\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vm\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vm\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2vm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vm\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2vm\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2vm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2vm\_ .icon-shape,#chatgpt-mermaid-\_r_2vm\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vm\_ .icon-shape p,#chatgpt-mermaid-\_r_2vm\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2vm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2vm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2vm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2vm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2vm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2vm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2vm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2vm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2vm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2vm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2vm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .node rect,#chatgpt-mermaid-\_r_2vm\_ .node circle,#chatgpt-mermaid-\_r_2vm\_ .node ellipse,#chatgpt-mermaid-\_r_2vm\_ .node polygon,#chatgpt-mermaid-\_r_2vm\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2vm\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2vm\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2vm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment request telemetryCorrelated incident timelineThread-pool countersRuntime scheduling eventsGC and allocation eventsOS scheduling and CPUmetricsDatabase and networktelemetryIdentify dominant bottleneck

A thread-pool incident should be investigated across runtime, operating-system and downstream layers.

### **13.2 Important diagnostic metrics**

| Metric                   | Diagnostic question                           |
| ------------------------ | --------------------------------------------- |
| Request throughput       | Is useful work completing?                    |
| Request p99              | Are customers experiencing delays?            |
| Thread-pool queue length | Is runnable work accumulating?                |
| Thread-pool thread count | Is worker capacity increasing?                |
| Completed work-item rate | Is scheduling making progress?                |
| CPU utilization          | Is execution capacity saturated?              |
| Allocation rate          | Is asynchronous state increasing GC pressure? |
| GC suspension time       | Are runtime pauses delaying execution?        |
| Connection-pool waits    | Is the database admission boundary saturated? |
| Outstanding I/O          | Are downstream operations accumulating?       |

### **13.3 dotnet-counters**

```bash
dotnet tool install --global dotnet-counters
```

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

Investigate thread-pool thread count, queue length, completed work, CPU, allocation and GC indicators.

Exact counter names depend on the installed runtime and diagnostic-tool version.

### **13.4 dotnet-trace and EventPipe**

```bash
dotnet tool install --global dotnet-trace
```

Representative runtime trace:

```bash
dotnet-trace collect \
  --process-id <PID> \
  --providers Microsoft-Windows-DotNETRuntime \
  --duration 00:00:30
```

Configure the appropriate provider keywords and levels for the desired scheduling, contention and GC events.

Potential event families include:

| Event family                     | Investigation                 |
| -------------------------------- | ----------------------------- |
| ThreadPoolWorkerThreadStart      | Worker creation or activation |
| ThreadPoolWorkerThreadStop       | Worker lifecycle              |
| ThreadPoolWorkerThreadAdjustment | Adaptive worker adjustment    |
| ThreadPoolWorkerThreadWait       | Worker waiting                |
| TaskScheduled                    | Task scheduling               |
| TaskStarted                      | Task execution start          |
| TaskCompleted                    | Task completion               |
| ContentionStart/Stop             | Managed lock contention       |
| GC suspension events             | Runtime pause correlation     |

Task-related events may require enabling the relevant task event provider, such as `System.Threading.Tasks.TplEventSource`.

### **13.5 SOS and managed stack inspection**

```bash
dotnet-dump collect --process-id <PID>

dotnet-dump analyze <dump-file>
```

Representative commands:

```plaintext
threads
clrstack
threadpool
syncblk
dumpheap -stat
dumpasync
```

Command availability depends on the SOS version.

Look for stacks containing:

```plaintext
Task.Wait
Task<TResult>.get_Result
GetAwaiter().GetResult
Monitor.Enter
SemaphoreSlim.Wait
Thread.Sleep
Synchronous database APIs
```

A single stack snapshot is not sufficient to establish the duration or frequency of blocking.

### **13.6 PerfView**

On Windows, PerfView can correlate runtime events, CPU samples, thread activity and GC.

Investigate:

| View           | Purpose                              |
| -------------- | ------------------------------------ |
| CPU stacks     | CPU-intensive execution              |
| Thread time    | Blocking and scheduling              |
| GC statistics  | Collection and allocation behavior   |
| Runtime events | Thread-pool adjustment               |
| Task events    | Asynchronous execution relationships |

### **13.7 Linux diagnostics**

```bash
pidstat -t -p <PID> 1
```

```bash
top -H -p <PID>
```

```bash
ps -L -p <PID> \
  -o pid,tid,stat,psr,pcpu,comm
```

```bash
perf sched record -p <PID> -- sleep 10

perf sched latency
```

These tools help distinguish runnable CPU contention from sleeping or blocked threads.

Appropriate kernel support and permissions are required.

### **13.8 Windows and macOS diagnostics**

| Platform | Tools                                                            |
| -------- | ---------------------------------------------------------------- |
| Windows  | Performance Monitor, ETW, Windows Performance Analyzer, PerfView |
| Linux    | perf, pidstat, vmstat, eBPF, procfs                              |
| macOS    | Instruments, sample, Activity Monitor, spindump                  |

For your macOS development environment, Instruments' System Trace and Time Profiler are useful complementary tools to .NET diagnostics.

### **13.9 Lab A — reproduce BankPerf v0.7**

```bash
unzip bankperf_v07.zip -d bankperf_v07

cd bankperf_v07

python3 -m unittest -v
```

Execute capability detection and the benchmark orchestrator:

```bash
python3 async_lab.py > async-local.json
```

On a compatible managed environment, the orchestrator attempts inherited GC and runtime validation before building the new project.

### **13.10 Lab B — verify managed prerequisites**

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

All three managed projects target .NET 8.

Build the inherited projects:

```bash
dotnet build RuntimeLab -c Release

dotnet build GcLab -c Release
```

Then execute their orchestrators:

```bash
python3 runtime_lab.py > runtime-local.json

python3 gc_lab.py > gc-local.json
```

Successful build and execution evidence is required before declaring the inherited managed compatibility debt resolved.

### **13.11 Lab C — compile AsyncLab**

```bash
dotnet build AsyncLab -c Release
```

Run the asynchronous timer case:

```bash
dotnet AsyncLab/bin/Release/net8.0/AsyncLab.dll \
  async 64 8 5
```

Expected deterministic values:

```plaintext
operations: 64
canceled: 0
checksum: 2080
peak: between 1 and 8
```

Actual timing and resource values must come from the executed program.

### **13.12 Lab D — compare workload modes**

```bash
for mode in blocking run async task value \
    channel cancel deadline pressure tcp
do
    dotnet AsyncLab/bin/Release/net8.0/AsyncLab.dll \
      "$mode" 64 8 5
done
```

Investigate differences in elapsed time, process CPU, allocation and worker counters.

### **13.13 Lab E — calculate validated goodput**

```python
import json

with open("async-local.json") as f:
    report = json.load(f)

print("Status:", report["status"])

for row in report["measurements"]:
    if "managed" not in row:
        print("Failed or invalid:", row["mode"])
        continue

    m = row["managed"]

    seconds = m["elapsed_ns"] / 1e9
    success = m["operations"] - m["canceled"]

    print({
        "mode": row["mode"],
        "width": row["width"],
        "attempted_rate":
            m["operations"] / seconds,
        "successful_rate":
            success / seconds,
        "allocated_bytes_per_attempt":
            m["allocated_bytes"] / m["operations"],
        "p99_batch_response_ms":
            m["response_percentiles_ns"]["99"] / 1e6,
        "cpu_core_equivalents":
            m["cpu_ms"] / 1000 / seconds
    })
```

Successful numeric operations are not equivalent to committed financial transactions.

The response percentile also includes canceled operations and batch-relative waiting.

### **13.14 Lab F — BenchmarkDotNet Task versus ValueTask**

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

[MemoryDiagnoser]
public class CompletionBenchmarks
{
    [Params(42, 1000)]
    public int Value { get; set; }

    [Benchmark(Baseline = true)]
    public Task<int> CompletedTask()
    {
        return Task.FromResult(Value);
    }

    [Benchmark]
    public ValueTask<int> CompletedValueTask()
    {
        return new ValueTask<int>(Value);
    }

    [Benchmark]
    public async Task<int> SuspendedTask()
    {
        await Task.Yield();

        return Value;
    }
}
```

```csharp
BenchmarkRunner.Run<CompletionBenchmarks>();
```

The suspended-task benchmark intentionally performs additional scheduling work. It is not a representation-only comparison.

This example was not compiled or executed.

### **13.15 Lab G — controlled worker starvation observation**

A proposed bounded laboratory:

```csharp
using System.Diagnostics;

var sw = Stopwatch.StartNew();

Task[] blockers = Enumerable.Range(0, 16)
    .Select(_ => Task.Run(() =>
    {
        Thread.Sleep(250);
    }))
    .ToArray();

Task probe = Task.Run(() =>
{
    Console.WriteLine(
        $"Probe started at {sw.ElapsedMilliseconds} ms");
});

await Task.WhenAll(
    blockers.Append(probe));
```

Run in an isolated process and collect thread-pool counters during execution.

This can demonstrate scheduling pressure, but it does not guarantee starvation on every runtime or machine.

Do not reduce process-wide thread limits or introduce indefinite waits merely to manufacture a starvation result.

## **14. Enterprise banking asynchronous performance engineering**

### **14.1 Payment API architecture**

\#chatgpt-mermaid-\_r_33j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_33j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_33j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_33j\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_33j\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_33j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_33j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_33j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_33j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_33j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33j\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_33j\_ p{margin:0;}#chatgpt-mermaid-\_r_33j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_33j\_ .label text,#chatgpt-mermaid-\_r_33j\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ .node rect,#chatgpt-mermaid-\_r_33j\_ .node circle,#chatgpt-mermaid-\_r_33j\_ .node ellipse,#chatgpt-mermaid-\_r_33j\_ .node polygon,#chatgpt-mermaid-\_r_33j\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .rough-node .label text,#chatgpt-mermaid-\_r_33j\_ .node .label text,#chatgpt-mermaid-\_r_33j\_ .image-shape .label,#chatgpt-mermaid-\_r_33j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_33j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .rough-node .label,#chatgpt-mermaid-\_r_33j\_ .node .label,#chatgpt-mermaid-\_r_33j\_ .image-shape .label,#chatgpt-mermaid-\_r_33j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_33j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_33j\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33j\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33j\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_33j\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_33j\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_33j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_33j\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_33j\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_33j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_33j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_33j\_ .icon-shape,#chatgpt-mermaid-\_r_33j\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_33j\_ .icon-shape p,#chatgpt-mermaid-\_r_33j\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_33j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_33j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_33j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_33j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_33j\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_33j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_33j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_33j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_33j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_33j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_33j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_33j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_33j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_33j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_33j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .node rect,#chatgpt-mermaid-\_r_33j\_ .node circle,#chatgpt-mermaid-\_r_33j\_ .node ellipse,#chatgpt-mermaid-\_r_33j\_ .node polygon,#chatgpt-mermaid-\_r_33j\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_33j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_33j\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_33j\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_33j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_33j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming payment requestAdmission and rate limitAuthenticationConcurrent eligible validationBounded database accessAuthoritative transactioncommitDurable operation receiptResponseTransactional outboxBounded asynchronousconsumers

Asynchronous execution should improve resource utilization without weakening financial correctness.

### **14.2 Concurrent transaction validation**

Independent read-only validation can sometimes execute concurrently.

```csharp
Task<RiskDecision> risk =
    riskService.EvaluateAsync(payment, ct);

Task<CustomerStatus> customer =
    customerService.GetStatusAsync(
        payment.CustomerId, ct);

await Task.WhenAll(risk, customer);
```

However, business invariants involving current balances, account state or transaction limits may require authoritative validation within the transaction boundary.

Parallel prechecks do not eliminate time-of-check/time-of-use races.

### **14.3 Database connection-pool exhaustion**

Assume:

| Parameter                        | Value    |
| -------------------------------- | -------- |
| Application instances            | 10       |
| Maximum connections per instance | 100      |
| Total potential connections      | 1,000    |
| Mean connection occupancy        | 40 ms    |
| Incoming request rate            | 30,000/s |

Required average connection occupancy:

\\[ L=30000\times0.04=1200 \\]

The required concurrency exceeds the available 1,000 connections.

Even before accounting for database CPU, locks and other constraints, the connection boundary is saturated.

Asynchronous execution can prevent application threads from blocking during some waits, but it cannot create additional database capacity.

### **14.4 Connection occupancy model**

### **Database connection capacity model**

Application instances

**10**

Connections per instance

**100**

Mean connection occupancy

**40 ms**

Incoming requests per second

**30,000**

Connection capacity

# **1,000**

Required average occupancy

# **1,200**

Ideal connection-bound throughput

# **25,000/s**

Modeled utilization

# **120.0%**

Assumes one connection per operation, uniform traffic distribution and a stable mean holding time. Does not account for database-side limits.

### **14.5 Retry storms**

Suppose a downstream service supports 5,000 calls/s and receives 4,000 original calls/s.

If failures trigger an average of 0.5 additional calls per original request:

\\[ \lambda\_{effective}=4000(1+0.5)=6000/s \\]

The retry traffic pushes the dependency beyond capacity.

\#chatgpt-mermaid-\_r_346\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_346\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_346\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_346\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_346\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_346\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_346\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_346\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_346\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_346\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_346\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_346\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_346\_ p{margin:0;}#chatgpt-mermaid-\_r_346\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_346\_ .label text,#chatgpt-mermaid-\_r_346\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ .node rect,#chatgpt-mermaid-\_r_346\_ .node circle,#chatgpt-mermaid-\_r_346\_ .node ellipse,#chatgpt-mermaid-\_r_346\_ .node polygon,#chatgpt-mermaid-\_r_346\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .rough-node .label text,#chatgpt-mermaid-\_r_346\_ .node .label text,#chatgpt-mermaid-\_r_346\_ .image-shape .label,#chatgpt-mermaid-\_r_346\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_346\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .rough-node .label,#chatgpt-mermaid-\_r_346\_ .node .label,#chatgpt-mermaid-\_r_346\_ .image-shape .label,#chatgpt-mermaid-\_r_346\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_346\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_346\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_346\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_346\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_346\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_346\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_346\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_346\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_346\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_346\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_346\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_346\_ .icon-shape,#chatgpt-mermaid-\_r_346\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_346\_ .icon-shape p,#chatgpt-mermaid-\_r_346\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_346\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_346\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_346\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_346\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_346\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_346\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_346\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_346\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_346\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_346\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_346\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_346\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_346\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_346\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_346\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_346\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_346\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .node rect,#chatgpt-mermaid-\_r_346\_ .node circle,#chatgpt-mermaid-\_r_346\_ .node ellipse,#chatgpt-mermaid-\_r_346\_ .node polygon,#chatgpt-mermaid-\_r_346\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_346\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_346\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_346\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_346\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_346\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Downstream latencyincreasesTimeouts increaseRetries increaseOffered load increasesDownstream saturation

Engineering controls include retry budgets, jittered backoff, circuit breakers, deadlines and idempotency.

Do not retry financial writes merely because a task timed out.

### **14.6 Message consumers**

A bounded consumer architecture should coordinate:

| Resource           | Control                            |
| ------------------ | ---------------------------------- |
| Broker delivery    | Prefetch or equivalent admission   |
| Consumer execution | Bounded concurrency                |
| Database access    | Connection and transaction limits  |
| Memory             | Bounded in-flight payloads         |
| Failure            | Retry and dead-letter policy       |
| Correctness        | Idempotency and durable processing |
| Shutdown           | Drain and checkpoint               |

Acknowledgment must occur according to the message-processing durability contract.

Asynchronous completion of an application method does not independently establish that a broker acknowledgment or database commit is durable.

### **14.7 Settlement processing pipeline**

\#chatgpt-mermaid-\_r_347\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_347\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_347\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_347\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_347\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_347\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_347\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_347\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_347\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_347\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_347\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_347\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_347\_ p{margin:0;}#chatgpt-mermaid-\_r_347\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_347\_ .label text,#chatgpt-mermaid-\_r_347\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ .node rect,#chatgpt-mermaid-\_r_347\_ .node circle,#chatgpt-mermaid-\_r_347\_ .node ellipse,#chatgpt-mermaid-\_r_347\_ .node polygon,#chatgpt-mermaid-\_r_347\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .rough-node .label text,#chatgpt-mermaid-\_r_347\_ .node .label text,#chatgpt-mermaid-\_r_347\_ .image-shape .label,#chatgpt-mermaid-\_r_347\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_347\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .rough-node .label,#chatgpt-mermaid-\_r_347\_ .node .label,#chatgpt-mermaid-\_r_347\_ .image-shape .label,#chatgpt-mermaid-\_r_347\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_347\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_347\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_347\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_347\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_347\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_347\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_347\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_347\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_347\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_347\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_347\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_347\_ .icon-shape,#chatgpt-mermaid-\_r_347\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_347\_ .icon-shape p,#chatgpt-mermaid-\_r_347\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_347\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_347\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_347\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_347\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_347\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_347\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_347\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_347\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_347\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_347\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_347\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_347\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_347\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_347\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_347\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_347\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_347\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .node rect,#chatgpt-mermaid-\_r_347\_ .node circle,#chatgpt-mermaid-\_r_347\_ .node ellipse,#chatgpt-mermaid-\_r_347\_ .node polygon,#chatgpt-mermaid-\_r_347\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_347\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_347\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_347\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_347\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_347\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read bounded batchValidateAggregatePersist settlementCheckpoint

Different stages may need different concurrency limits.

CPU-intensive aggregation may benefit from bounded parallelism. Database writes may need much lower concurrency to control lock contention and transaction-log pressure.

### **14.8 AsyncLocal and financial context**

Ambient correlation information can be useful:

```csharp
static readonly AsyncLocal<string?> TraceId =
    new();
```

However, authoritative account identity, permissions and transaction details should not depend solely on mutable ambient state.

Pass critical financial context explicitly through validated interfaces.

### **14.9 Illustrative thread-pool starvation incident**

### **Payment API — incident dashboard**

Illustrative

CPU utilization

# **38%**

Request p99

# **4.8 s**

Thread-pool workers

# **180**

Pending work items

# **12,400**

0501001502000s10s20s30s40s50s

Hypothetical incident pattern. No actual BankPerf managed measurements are represented.

The combination of relatively low CPU utilization, high latency, growing pending work and increasing worker count suggests investigating blocking and starvation.

It does not rule out database connection waits or other dependencies.

## **15. Production runbooks, engineering decisions and technical debt**

### **15.1 Runbook — distinguish starvation from CPU saturation**

| Evidence        | Starvation candidate       | CPU saturation candidate         |
| --------------- | -------------------------- | -------------------------------- |
| CPU utilization | Often below capacity       | Near effective capacity          |
| Pending work    | Growing                    | Growing                          |
| Worker count    | May increase substantially | May stabilize or oversubscribe   |
| Thread stacks   | Blocking waits             | CPU-intensive execution          |
| OS run queue    | May be moderate            | Often elevated                   |
| GC CPU          | May be normal              | May contribute to saturation     |
| Remediation     | Remove blocking            | Reduce CPU demand or concurrency |

Neither diagnosis should be based on a single metric.

### **15.2 Runbook — high asynchronous latency**

### **15.3 Runbook — connection-pool exhaustion**

| Step | Action                                     |
| ---- | ------------------------------------------ |
| 1    | Confirm pool acquisition waits             |
| 2    | Measure connection holding time            |
| 3    | Inspect database transaction duration      |
| 4    | Investigate connection and reader disposal |
| 5    | Identify excessive asynchronous fan-out    |
| 6    | Apply bounded admission                    |
| 7    | Validate database-side capacity            |
| 8    | Compare goodput and tail latency           |

Increasing pool size without examining database capacity can make the incident worse.

### **15.4 Runbook — cancellation and unknown outcomes**

When a payment request times out:

```plaintext
Determine whether submission occurred
                |
                v
Check authoritative operation identifier
                |
                v
Determine committed / rejected / unknown
                |
                v
Reconcile before any unsafe retry
```

The application must not equate a canceled task with a rolled-back transaction.

### **15.5 Engineering decision matrix**

| Requirement                      | Preferred candidate               | Important trade-off                     |
| -------------------------------- | --------------------------------- | --------------------------------------- |
| Ordinary async API               | Task                              | General-purpose allocation cost         |
| Frequent synchronous completion  | Evaluate ValueTask                | More complex consumption contract       |
| CPU-intensive work               | Bounded parallel execution        | CPU and memory contention               |
| Network waiting                  | True asynchronous I/O             | Outstanding state and downstream limits |
| Legacy blocking library          | Isolated bounded worker execution | Worker consumption                      |
| Multiple independent operations  | Task.WhenAll                      | Fan-out amplification                   |
| Streaming work                   | Bounded Channel                   | Queue ownership and failure handling    |
| Simple bounded sequence          | Parallel.ForEachAsync             | Limited custom pipeline control         |
| Concurrency control              | SemaphoreSlim                     | Waiting tasks may remain unbounded      |
| Admission control                | Rate limiter                      | Rejections and queueing policy          |
| External callback completion     | TaskCompletionSource              | Continuation and ownership semantics    |
| Low-allocation completion source | IValueTaskSource                  | Strict lifetime and token handling      |
| Request deadline                 | Propagated remaining budget       | Distributed clock considerations        |
| Resource cleanup                 | Awaited disposal                  | Cleanup duration and failure handling   |
| Worker starvation                | Remove blocking                   | Potential architectural changes         |

### **15.6 Architecture decision records**

Continuing from Lesson 64:

| ADR          | Decision                                           |
| ------------ | -------------------------------------------------- |
| ADR-PERF-091 | Extend the actual BankPerf v0.6 archive            |
| ADR-PERF-092 | Preserve all 43 inherited files                    |
| ADR-PERF-093 | Execute the inherited regression baseline          |
| ADR-PERF-094 | Retain the .NET 8 target                           |
| ADR-PERF-095 | Use a separate AsyncLab project                    |
| ADR-PERF-096 | Bound operation count and worker width             |
| ADR-PERF-097 | Use fixed logical worker loops                     |
| ADR-PERF-098 | Include bounded channel execution                  |
| ADR-PERF-099 | Validate deterministic cancellation outcomes       |
| ADR-PERF-100 | Use independent numeric checksums                  |
| ADR-PERF-101 | Measure batch-relative latency                     |
| ADR-PERF-102 | Use process-wide allocation counters across awaits |
| ADR-PERF-103 | Record thread-pool counter snapshots               |
| ADR-PERF-104 | Distinguish timer and socket workloads             |
| ADR-PERF-105 | Use cooperative and parent-process timeouts        |
| ADR-PERF-106 | Preserve explicit unavailable measurement status   |

### **15.7 Risk register**

| Risk                             | Severity | Engineering control                         |
| -------------------------------- | -------- | ------------------------------------------- |
| Duplicate financial transaction  | Critical | Durable idempotency and reconciliation      |
| Premature pooled-buffer return   | Critical | Await all consumers before release          |
| Unknown commit outcome           | Critical | Authoritative outcome verification          |
| Unbounded task accumulation      | High     | Bounded admission and worker loops          |
| Thread-pool starvation           | High     | Remove unnecessary blocking                 |
| Database pool exhaustion         | High     | Connection occupancy and concurrency limits |
| Retry storm                      | High     | Retry budgets and backoff                   |
| Lost background-task exceptions  | High     | Structured task ownership                   |
| Cancellation ignored             | High     | Propagate and observe tokens                |
| Excessive context retention      | Medium   | Review ambient state and closures           |
| Misleading latency accounting    | High     | Define measurement boundaries               |
| Unverified managed compatibility | High     | Compile and execute on supported runtime    |

### **15.8 Technical debt**

Continuing from PERF-TD165:

| ID         | Outstanding capability                            |
| ---------- | ------------------------------------------------- |
| PERF-TD166 | Actual AsyncLab compilation and execution         |
| PERF-TD167 | Inherited RuntimeLab managed validation           |
| PERF-TD168 | Inherited GcLab managed validation                |
| PERF-TD169 | Independent targeting-pack enumeration            |
| PERF-TD170 | Matched-width blocking worker comparison          |
| PERF-TD171 | Explicit benchmark warm-up                        |
| PERF-TD172 | Sustained steady-state experiments                |
| PERF-TD173 | Open-loop asynchronous arrival generator          |
| PERF-TD174 | Actual per-operation enqueue timestamps           |
| PERF-TD175 | Internal thread-pool scheduling-delay attribution |
| PERF-TD176 | Success-only latency percentiles                  |
| PERF-TD177 | Separate canceled-operation latency               |
| PERF-TD178 | Controlled starvation and recovery experiment     |
| PERF-TD179 | Worker-injection time series                      |
| PERF-TD180 | Peak pending-work measurement                     |
| PERF-TD181 | Peak process memory measurement                   |
| PERF-TD182 | EventPipe scheduling-event collection             |
| PERF-TD183 | Task continuation tracing                         |
| PERF-TD184 | ExecutionContext propagation benchmarks           |
| PERF-TD185 | AsyncLocal allocation investigation               |
| PERF-TD186 | Reusable IValueTaskSource implementation          |
| PERF-TD187 | TaskCompletionSource continuation benchmarks      |
| PERF-TD188 | Absolute deadline integration                     |
| PERF-TD189 | Cancellation cleanup timing                       |
| PERF-TD190 | Immediate sibling-failure propagation             |
| PERF-TD191 | Stronger TCP accept-task ownership                |
| PERF-TD192 | Persistent TCP connection benchmark               |
| PERF-TD193 | TLS asynchronous I/O benchmark                    |
| PERF-TD194 | Real database asynchronous provider experiments   |
| PERF-TD195 | Connection-pool saturation laboratory             |
| PERF-TD196 | Rate-limited asynchronous pipeline                |
| PERF-TD197 | Channel occupancy time series                     |
| PERF-TD198 | Graceful shutdown under load                      |
| PERF-TD199 | Managed process-tree termination controls         |
| PERF-TD200 | Statistical confidence intervals                  |
| PERF-TD201 | Automated managed performance regression gates    |

### **15.9 Explicit implementation limitations**

BankPerf v0.7 is a tested Python orchestration foundation with an uncompiled managed asynchronous laboratory.

The following limitations remain:

- No discoverable .NET executable was available. All three managed projects remain uncompiled and unexecuted in this environment.
- All 73 passing regression tests are Python tests.
- The actual benchmark report contains zero managed measurements.
- The `pressure` mode duplicates the blocking worker mechanism of `run`; controlled starvation and recovery have not been implemented as a distinct experiment.
- The `deadline` mode uses relative cancellation rather than full absolute-deadline propagation.
- The sequential blocking case is not a matched-width comparison against the concurrent cases.
- The TCP experiment creates a connection per operation and does not fully supervise pending accept tasks on every failure path.
- Latency measurements are batch-relative rather than actual internal thread-pool queue timings.
- Resource counters are process-wide snapshots, not per-request attribution or peak measurements.
- The workloads do not include explicit warm-up, sustained arrivals, automated EventPipe collection or statistical confidence intervals.
- The inherited subprocess output and process-tree timeout limitations remain.
- No upstream CoreCLR source checkout, native diagnostic session, actual database workload or managed TCP benchmark was executed.

The .NET target, workload bounds, concurrency widths, delay values, cancellation pattern and repetition counts were engineering choices made for this lesson.

No managed execution or performance result has been fabricated.

## **16. References, engineering summary and next milestone**

### **16.1 Foundational references**

| Reference                             | Focus                                        |
| ------------------------------------- | -------------------------------------------- |
| Concurrency in C# Cookbook            | Async programming and concurrent composition |
| CLR via C#                            | Managed execution and threading              |
| Pro .NET Memory Management            | Allocation and runtime memory                |
| Systems Performance                   | Scheduling and resource diagnostics          |
| The Art of Multiprocessor Programming | Concurrent algorithms and synchronization    |
| Designing Data-Intensive Applications | Distributed processing and system trade-offs |

### **16.2 Official technical references**

| Topic                     | Documentation                                                                                                                                                                     |
| ------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Async programming         | [Microsoft asynchronous programming](https://learn.microsoft.com/en-us/dotnet/csharp/asynchronous-programming/?utm_source=chatgpt.com)                                            |
| Task asynchronous pattern | [Task-based asynchronous pattern](https://learn.microsoft.com/en-us/dotnet/standard/asynchronous-programming-patterns/task-based-asynchronous-pattern-tap?utm_source=chatgpt.com) |
| Thread pool               | [Managed thread pool](https://learn.microsoft.com/en-us/dotnet/standard/threading/the-managed-thread-pool?utm_source=chatgpt.com)                                                 |
| Starvation                | [Debug ThreadPool starvation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation?utm_source=chatgpt.com)                                       |
| Channels                  | [System.Threading.Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels?utm_source=chatgpt.com)                                                             |
| Cancellation              | [Cancellation in managed threads](https://learn.microsoft.com/en-us/dotnet/standard/threading/cancellation-in-managed-threads?utm_source=chatgpt.com)                             |
| Runtime source            | [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                                                        |
| C# compiler source        | [dotnet/roslyn](https://github.com/dotnet/roslyn?utm_source=chatgpt.com)                                                                                                          |
| EventPipe                 | [EventPipe documentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/eventpipe?utm_source=chatgpt.com)                                                             |
| IOCP                      | [Windows I/O completion ports](https://learn.microsoft.com/en-us/windows/win32/fileio/i-o-completion-ports?utm_source=chatgpt.com)                                                |
| epoll                     | [Linux epoll manual](https://man7.org/linux/man-pages/man7/epoll.7.html?utm_source=chatgpt.com)                                                                                   |
| io_uring                  | [Linux io_uring manual](https://man7.org/linux/man-pages/man7/io_uring.7.html?utm_source=chatgpt.com)                                                                             |
| Java virtual threads      | [JEP 444](https://openjdk.org/jeps/444?utm_source=chatgpt.com)                                                                                                                    |
| Python asyncio            | [Python asyncio documentation](https://docs.python.org/3/library/asyncio.html?utm_source=chatgpt.com)                                                                             |
| Microbenchmarking         | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                                            |

These are further-study references and were not live-verified during this lesson.

### **16.3 Essential engineering principles**

| Principle                                                       | Engineering implication                                |
| --------------------------------------------------------------- | ------------------------------------------------------ |
| A task is not a thread                                          | Understand completion separately from execution        |
| Async does not accelerate CPU work automatically                | Use appropriate parallelism                            |
| Await may complete synchronously                                | Do not assume suspension                               |
| Async state machines retain state                               | Consider allocation and object lifetime                |
| ConfigureAwait does not suppress ExecutionContext               | Distinguish context mechanisms                         |
| Task.Run does not convert blocking I/O into true async I/O      | Investigate provider implementation                    |
| Work stealing improves locality                                 | Global FIFO fairness is not guaranteed                 |
| Worker injection is adaptive                                    | Do not rely on it to hide blocking                     |
| Async concurrency consumes memory                               | Bound outstanding work                                 |
| Concurrency limiting differs from rate limiting                 | Apply both where necessary                             |
| Bounded queues provide backpressure                             | Protect downstream resources                           |
| Cancellation is cooperative                                     | Observe actual completion                              |
| Timeout does not establish rollback                             | Reconcile unknown financial outcomes                   |
| Buffer ownership spans asynchronous execution                   | Return memory only after completion                    |
| Current-thread allocation counters cannot span arbitrary awaits | Use appropriate process-wide or event-based accounting |
| Thread-pool snapshots miss transient behavior                   | Collect time-series and event evidence                 |
| Goodput matters more than attempted throughput                  | Validate business outcomes                             |

### **16.4 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance Engineering

11 tests

**BankPerf v0.2**

Lesson 60 — Operating System Performance

19 tests

**BankPerf v0.3**

Lesson 61 — CPU & Memory Performance

25 tests

**BankPerf v0.4**

Lesson 62 — Network Performance Engineering

35 tests

**BankPerf v0.5**

Lesson 63 — .NET Runtime & CLR Internals

46 tests

**BankPerf v0.6**

Lesson 64 — .NET Garbage Collection

60 tests

**BankPerf v0.7**

Lesson 65 — C# Async/Await & Thread Pool Internals

73 tests

v0.5–v0.7 regression counts represent Python test coverage. Managed execution remains pending.

**BankPerf v0.8 — Next**

ASP.NET Core Performance

### **16.5 Phase 05 roadmap**

| Lesson | Topic                                  | BankPerf | Status                     |
| ------ | -------------------------------------- | -------- | -------------------------- |
| 59     | End-to-End Performance Engineering     | v0.1     | Completed                  |
| 60     | Operating System Performance           | v0.2     | Completed                  |
| 61     | CPU & Memory Performance               | v0.3     | Completed                  |
| 62     | Network Performance Engineering        | v0.4     | Completed                  |
| 63     | .NET Runtime & CLR Internals           | v0.5     | Managed validation pending |
| 64     | .NET Garbage Collection                | v0.6     | Managed validation pending |
| 65     | C# Async/Await & Thread Pool Internals | v0.7     | Managed validation pending |
| 66     | ASP.NET Core Performance               | v0.8     | Next                       |
| 67     | EF Core Performance Engineering        | v0.9     | Pending                    |
| 68     | ADO.NET & Connection Pooling           | v0.10    | Pending                    |
| 69     | Redis Performance Engineering          | v0.11    | Pending                    |
| 70     | Messaging Performance Engineering      | v0.12    | Pending                    |
| 71     | API & Microservices Performance        | v0.13    | Pending                    |
| 72     | Container & Kubernetes Performance     | v0.14    | Pending                    |
| 73     | Distributed Tracing & Profiling        | v0.15    | Pending                    |
| 74     | End-to-End Performance Capstone        | v1.0     | Pending                    |

### **16.6 Master curriculum progress**

Overall curriculum coverage

# **62.50%**

65 of 104 lessons

Phase 05 coverage

# **43.75%**

7 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

7/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

39 lessons remaining. Progress represents curriculum coverage rather than independently assessed mastery.

# **Next lesson — Lesson 66: ASP.NET Core Performance**

Lesson 66 will integrate the operating-system, CPU, networking, CLR, GC and asynchronous execution concepts from Lessons 59–65 into a complete HTTP application architecture.

### **Proposed BankPerf v0.8 architecture**

### **Complete Lesson 66 prompt**

Start Lesson 66 — ASP.NET Core Performance.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include ASP.NET Core hosting architecture, Generic Host, WebApplication, dependency injection, service lifetimes, Kestrel internals, transport abstractions, socket transport, connection processing, System.IO.Pipelines, PipeReader, PipeWriter, MemoryPool, HTTP parsing, HTTP/1.1 keep-alive, HTTP/2 multiplexing, HTTP/3 and QUIC fundamentals, TLS, connection limits, flow control and request body processing.

Include middleware pipeline construction, RequestDelegate, middleware ordering, endpoint routing, Minimal APIs, MVC controllers, model binding, validation, filters, authentication, authorization, dependency injection overhead, scoped service ownership, request cancellation and asynchronous disposal.

Include System.Text.Json, reflection-based serialization, source-generated serialization, UTF-8 processing, response buffering, streaming responses, request and response compression, output caching, distributed caching, allocation-sensitive endpoint design and large payload handling.

Include asynchronous request execution, thread-pool scheduling, synchronization context behavior, ExecutionContext, AsyncLocal, GC pressure, pooled buffers, connection ownership, request timeouts, rate limiting, concurrency limiting, bounded queues, overload protection, graceful shutdown and health checks.

Include mathematical models for HTTP throughput, request concurrency, connection occupancy, CPU service demand, middleware overhead, serialization cost, bandwidth, queueing, memory retention, HTTP multiplexing, tail latency, saturation and overload recovery.

Correlate ASP.NET Core execution with Lessons 59–65, including operating-system scheduling, CPU caches, network I/O, CLR compilation, managed allocation, garbage collection, async state machines, thread-pool starvation and downstream database capacity.

Compare Kestrel with IIS hosting, reverse proxies, NGINX, Java Spring Boot, Go HTTP servers and Node.js where technically relevant. Distinguish documented architecture from runtime-version-specific implementation details.

Implement BankPerf v0.7 to v0.8 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–65. Detect actual .NET SDK, runtime, ASP.NET Core runtime, targeting-pack and diagnostic capabilities. Where compatible execution is available, compile and validate inherited RuntimeLab, GcLab and AsyncLab projects.

Implement a bounded ASP.NET Core payment API laboratory using Kestrel and deterministic synthetic financial inputs. Include minimal endpoints, middleware, JSON serialization, asynchronous waiting, controlled CPU work, bounded concurrency, request cancellation, rate limiting, overload rejection and validated numeric or financial invariants.

Implement an actual HTTP load generator where feasible, supporting bounded concurrency, controlled offered load, request deadlines, response validation, successful goodput, failure classification, latency percentiles and structured benchmark reports.

Where managed execution is supported, execute controlled comparisons of endpoint overhead, JSON serialization, blocking versus asynchronous waiting, concurrency limits, request payload sizes, connection reuse and overload behavior.

Measure actual request counts, validated responses, throughput, goodput, latency percentiles, HTTP status codes, process CPU, managed allocation, GC counts, thread-pool indicators and available memory metrics.

Do not confuse HTTP success with financial correctness. Clearly distinguish synthetic payment validation from actual authoritative database transactions.

If a suitable .NET SDK is unavailable, provide the complete reproducible ASP.NET Core source project and execute the Python orchestration, capability detection and regression tests. Where feasible, independently validate the HTTP load generator against a bounded local Python fixture server. Do not fabricate Kestrel, ASP.NET Core or CLR measurements.

Implement meaningful regression tests covering workload bounds, response validation, financial checksums, HTTP failure classification, latency accounting, cancellation, concurrency bounds, subprocess failure handling, timeout handling, unavailable runtime handling and inherited compatibility.

Execute the complete inherited and new regression suite.

Include representative ASP.NET Core and Kestrel source-code investigation, internal request execution diagrams, middleware execution traces, HTTP protocol diagrams, C# implementations, BenchmarkDotNet examples, dotnet-counters, dotnet-trace, EventPipe, OpenTelemetry, PerfView and operating-system networking diagnostics.

Include enterprise banking scenarios for payment APIs, authentication overhead, financial serialization, transaction validation, downstream database saturation, retry storms, overload protection, sensitive-data handling, idempotency, unknown transaction outcomes, failover and graceful shutdown.

Include practical laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit limitations.

Provide downloadable BankPerf v0.8 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 66 — ASP.NET Core Performance&#x20;

**Lesson 65 completed at the curriculum level.** BankPerf v0.7 extends the actual previous package, preserves all 43 inherited files, passes all 73 Python regression tests and has verified archive integrity.

Managed compilation, actual asynchronous execution measurements and thread-pool performance validation remain outstanding and will carry forward into Lesson 66.
