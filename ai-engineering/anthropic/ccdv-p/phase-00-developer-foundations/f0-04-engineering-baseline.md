---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **F0.4 — Engineering Baseline**

CCDV-P

Phase 0 — Developer Foundations

Lesson 4/54

**Core principle:** Production AI engineering is software engineering with additional uncertainty introduced by model behavior, dynamic tool selection, external context and agent execution.

A professional Claude developer must understand not only prompting and model APIs, but also concurrency, integration contracts, failure handling, testing, dependency management, version control and secure software delivery.

This is our final foundations lesson before entering the eight professional CCDV-P domains.

## **1. Lesson objectives**

| Competency                 | Engineering outcome                                   |
| -------------------------- | ----------------------------------------------------- |
| Python type system         | Define explicit application and integration contracts |
| Asynchronous programming   | Implement non-blocking model and tool interactions    |
| Concurrency                | Execute independent operations within resource limits |
| Cancellation and deadlines | Control long-running execution                        |
| HTTP integration           | Classify network and service failures                 |
| Dependency management      | Establish reproducible development environments       |
| Git                        | Isolate changes and preserve engineering history      |
| Automated testing          | Verify positive, negative and failure-path behavior   |
| CI/CD                      | Establish independent verification and release gates  |
| Secure configuration       | Protect credentials and control runtime behavior      |

We will continue using the banking customer-service assistant as our enterprise scenario.

## **2. The engineering foundation of an AI application**

An AI application is not simply a model surrounded by prompts.

It is a complete software system.

If the engineering foundation is weak, a more capable Claude model cannot compensate for problems such as:

- Unbounded concurrency and exhausted service capacity.
- Duplicate financial operations after retries.
- Credentials accidentally exposed in logs.
- Inconsistent dependency versions.
- Unverified AI-generated code entering production.
- Missing cancellation or failure-recovery mechanisms.
- Race conditions in shared execution state.

These are conventional software engineering problems that become more consequential when an agent dynamically decides which operations to request.

## **3. Reference enterprise scenario**

An employee asks the banking assistant:

> Investigate refund R-101, retrieve the applicable policy, and summarize the current situation.

The application needs to retrieve several pieces of information.

| Operation                           | Illustrative latency | Dependency           |
| ----------------------------------- | -------------------- | -------------------- |
| Authenticate and authorize employee | 100 ms               | Identity service     |
| Retrieve refund status              | 400 ms               | Refund API           |
| Retrieve applicable policy          | 600 ms               | Knowledge service    |
| Retrieve case history               | 800 ms               | Case-management API  |
| Generate recommendation             | 1,500 ms             | Claude API           |
| Validate and release output         | 100 ms               | Application controls |

These latency values are teaching assumptions, not measured API performance.

The refund status, applicable policy and case history can potentially be retrieved concurrently after establishing authorization. Claude's recommendation depends on their results.

The developer must decide how to implement these interactions, enforce deadlines, handle failures and verify the resulting behavior.

## **4. Python engineering — Explicit contracts and type safety**

AI applications frequently exchange structured information between models, tools, integration services and business workflows.

Without explicit contracts, invalid data can propagate through multiple components before causing a visible failure.

### **4.1 Dynamic dictionaries versus typed contracts**

Consider this implementation:

```
def get_refund(refund_id):    return {        "id": refund_id,        "status": "PENDING",        "amount": 12500    }
```

Several questions remain unanswered.

Is the amount represented in dollars or cents? What values are valid for `status`? Can the refund identifier be missing? Is the currency always SGD?

An explicit contract makes these assumptions visible.

```
from dataclasses import dataclassfrom typing import LiteralRefundStatus = Literal[    "PENDING",    "COMPLETED",    "REJECTED"]@dataclass(frozen=True)class Refund:    refund_id: str    status: RefundStatus    amount_minor_units: int    currency: str
```

Usage:

```
refund = Refund(    refund_id="R-101",    status="PENDING",    amount_minor_units=12500,    currency="SGD")
```

This improves readability, maintainability and static type checking.

However, Python type annotations and ordinary dataclasses do not automatically enforce every declared type at runtime.

### **4.2 Static typing versus runtime validation**

| Mechanism           | Responsibility                                        |
| ------------------- | ----------------------------------------------------- |
| Type annotations    | Document expected types                               |
| mypy or Pyright     | Detect selected type inconsistencies before execution |
| Dataclasses         | Represent structured application data                 |
| Pydantic            | Parse and validate runtime data                       |
| Business validation | Enforce domain-specific invariants                    |
| Authorization       | Establish permission to access or execute             |

For data received from Claude or an external API, runtime validation is especially important.

```
from typing import Literalfrom pydantic import BaseModel, ConfigDict, Fieldclass RefundResponse(BaseModel):    model_config = ConfigDict(        extra="forbid",        strict=True,        frozen=True    )    refund_id: str = Field(min_length=1, max_length=64)    status: Literal[        "PENDING",        "COMPLETED",        "REJECTED"    ]    amount_minor_units: int = Field(ge=0)    currency: Literal["SGD"]
```

Validate the external response:

```
refund = RefundResponse.model_validate({    "refund_id": "R-101",    "status": "PENDING",    "amount_minor_units": 12500,    "currency": "SGD"})
```

The schema rejects invalid status values, unexpected fields and negative amounts.

It still does not establish whether the refund belongs to the authenticated employee's permitted customer portfolio.

**Type safety, schema validation, business correctness and authorization are separate responsibilities.**

## **5. Python interfaces and dependency injection**

One of the most useful engineering patterns for production AI systems is dependency inversion.

The business workflow should depend on a stable integration contract rather than a particular HTTP client, model provider or database implementation.

### **Define an interface**

```
from typing import Protocolclass RefundGateway(Protocol):    async def get_refund(        self,        refund_id: str    ) -> RefundResponse:        ...
```

### **Implement the application service**

```
class RefundService:    def __init__(self, gateway: RefundGateway):        self.gateway = gateway    async def inspect_refund(        self,        refund_id: str    ) -> RefundResponse:        return await self.gateway.get_refund(refund_id)
```

The service no longer needs to know whether the gateway uses an HTTP API, a local fixture or another approved integration.

### **Benefits for AI engineering**

| Benefit            | Explanation                                          |
| ------------------ | ---------------------------------------------------- |
| Testability        | Replace real services with deterministic fixtures    |
| Portability        | Change integrations without rewriting business logic |
| Fault injection    | Simulate timeouts and malformed responses            |
| Model independence | Substitute model-provider adapters                   |
| Incident replay    | Reproduce failures using controlled recorded data    |
| Maintainability    | Localize implementation-specific changes             |

Dependency injection does not require a heavyweight dependency-injection framework. Passing a client or gateway through a constructor is often sufficient.

## **6. Synchronous versus asynchronous programming**

Claude applications are frequently I/O-bound.

They spend time waiting for model inference, HTTP responses, database queries, MCP calls and storage operations.

### **Synchronous execution**

```
def investigate():    refund = get_refund()    policy = get_policy()    history = get_history()    return refund, policy, history
```

Each operation must complete before the next begins.

### **Asynchronous execution**

```
import asyncioasync def investigate():    refund, policy, history = await asyncio.gather(        get_refund(),        get_policy(),        get_history()    )    return refund, policy, history
```

Independent I/O operations can make progress concurrently.

**Sequential retrieval**

**Total: 1,800 ms**

**Concurrent retrieval**

**Total: 800 ms**

Illustrative ideal retrieval latency, using the same assumed dependency timings and excluding overhead.

The retrieval stage saves 1,000 ms. The full request still needs authentication, model inference and output validation.

Async execution does not make an individual Claude inference faster. It allows appropriate independent operations to overlap while waiting for I/O.

## **7. Coroutines, tasks and the event loop**

These three Python concepts form the foundation of asynchronous agent engineering.

| Concept         | Meaning                                                        |
| --------------- | -------------------------------------------------------------- |
| Coroutine       | An asynchronous computation that can suspend and resume        |
| Task            | A scheduled coroutine managed by the event loop                |
| Event loop      | Coordinates asynchronous execution and I/O readiness           |
| `await`         | Suspends the current coroutine until an awaitable can continue |
| `asyncio.run()` | Runs a top-level asynchronous entry point                      |

### **Example**

```
import asyncioasync def fetch_policy():    print("Fetching policy")    await asyncio.sleep(0.2)    return {"policy_version": "v7"}async def main():    policy = await fetch_policy()    print(policy)asyncio.run(main())
```

`asyncio.sleep()` suspends the coroutine without blocking the event loop.

By contrast:

```
import timeasync def bad_fetch_policy():    time.sleep(2)    return {"policy_version": "v7"}
```

Although this function is declared `async`, `time.sleep()` blocks the executing thread and therefore blocks other tasks on that event loop.

### **Handling different workload types**

| Workload                          | Recommended foundation                            |
| --------------------------------- | ------------------------------------------------- |
| Claude API requests               | Async HTTP or SDK client                          |
| MCP network operations            | Async protocol client                             |
| Database I/O                      | Compatible async database client                  |
| Small synchronous legacy call     | Consider `asyncio.to_thread()`                    |
| Heavy CPU computation             | Worker process or appropriate compute service     |
| Financial updates to shared state | Transactional or explicitly coordinated execution |

Async programming is primarily a concurrency mechanism. It is not automatically CPU parallelism.

## **8. Structured concurrency —&#x20;**`gather()`**&#x20;versus&#x20;**`TaskGroup`

Python provides several mechanisms for coordinating asynchronous operations.

### **Option A —&#x20;**`asyncio.gather()`

```
async def retrieve_context():    return await asyncio.gather(        get_refund(),        get_policy(),        get_history()    )
```

This is concise and appropriate when collecting results from independent operations.

However, when an operation raises an exception, the default `gather()` behavior does not automatically cancel every remaining sibling operation.

### **Option B —&#x20;**`asyncio.TaskGroup`

Available from Python 3.11 onward:

```
import asyncioasync def retrieve_context():    async with asyncio.TaskGroup() as group:        refund = group.create_task(get_refund())        policy = group.create_task(get_policy())        history = group.create_task(get_history())    return {        "refund": refund.result(),        "policy": policy.result(),        "history": history.result()    }
```

`TaskGroup` provides structured concurrency: when a child fails with an ordinary exception, unfinished sibling tasks are cancelled and the group waits for their termination. Relevant failures can be reported together in an `ExceptionGroup`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.python.org\&sz=32)

Python 3.11.18 documentation



| Dimension                        | `gather()`                            | `TaskGroup`                                 |
| -------------------------------- | ------------------------------------- | ------------------------------------------- |
| Syntax                           | Concise result collection             | Explicit task scope                         |
| Result ordering                  | Corresponds to input order            | Access individual task results              |
| Default sibling failure behavior | Other tasks can continue              | Cancels unfinished siblings                 |
| Exception handling               | Propagates first exception by default | Can aggregate exceptions                    |
| Typical application              | Independent result collection         | Coordinated execution with shared lifecycle |

### **Failure propagation**

### **When partial success is acceptable**

Not every dependency failure should terminate the entire workflow.

Suppose the refund record and applicable policy are mandatory, but historical case information is optional for a particular task.

The application can explicitly handle the optional dependency:

```
class HistoryUnavailable(Exception):    passasync def optional_history():    try:        return {            "available": True,            "data": await get_history()        }    except HistoryUnavailable:        return {            "available": False,            "data": None        }
```

The failure becomes an explicit business-relevant result rather than an unhandled exception.

The application must still ensure that the missing history is disclosed where material and that recommendations requiring that history are not released.

**Required versus optional dependencies should be determined by the task contract, not improvised after a failure.**

## **9. Concurrency limits and resource protection**

Asynchronous programming makes it easy to initiate many operations simultaneously.

That does not mean doing so is safe.

Consider an agent processing 1,000 employee requests concurrently, where each request may invoke five tools.

The application could generate thousands of external operations, overwhelming model capacity, connection pools, databases and enterprise APIs.

### **Using an asynchronous semaphore**

```
import asynciorefund_slots = asyncio.Semaphore(10)async def bounded_refund_lookup(refund_id):    async with refund_slots:        return await get_refund(refund_id)
```

A semaphore limits the number of concurrent operations within its applicable execution context.

The example permits at most ten simultaneous operations through this shared semaphore.

### **Interactive concurrency model**

Pending tool requests

**100**

Concurrency limit

**10**

Duration per operation

**400 ms**

Execution batches

# **10**

Ideal completion time

# **4.00 s**

Peak concurrent operations

# **10**

Steady-state theoretical throughput

# **25.0/s**

Assumes equal task durations, no dependency contention, sufficient resources and negligible scheduling overhead. Real throughput must be measured.

Increasing concurrency may initially improve throughput. Beyond the backend's capacity, it can increase queueing, timeouts, retry amplification and failure rates.

### **Different capacity-control mechanisms**

| Mechanism         | Controls                                  |
| ----------------- | ----------------------------------------- |
| Semaphore         | Concurrent in-flight operations           |
| Bounded queue     | Pending work waiting for execution        |
| Rate limiter      | Operations or tokens per time interval    |
| Connection pool   | Available network connections             |
| Tenant quota      | Resource consumption by a tenant          |
| Admission control | Whether new work is accepted              |
| Backpressure      | Whether upstream producers must slow down |

These controls are complementary, not interchangeable.

A semaphore allowing ten concurrent requests does not enforce a maximum of ten requests per second. It also does not limit how many tasks are waiting to acquire it.

In distributed deployments, a local semaphore is not a global fleet-wide quota.

## **10. Deadlines, timeouts and cancellation**

These three concepts are fundamental to reliable agent execution.

| Concept      | Meaning                                                   |
| ------------ | --------------------------------------------------------- |
| Timeout      | Maximum permitted waiting period for an operation         |
| Deadline     | Latest permitted completion time for an overall task      |
| Cancellation | Request to stop ongoing execution                         |
| Cleanup      | Release resources and preserve consistent execution state |

Consider a banking assistant with a five-second response objective.

If each individual dependency receives its own five-second timeout, the complete workflow could take considerably longer than five seconds.

The application should propagate an overall execution deadline.

### **End-to-end deadline**

```
import asyncioasync def investigate_with_deadline():    try:        async with asyncio.timeout(5.0):            context = await retrieve_context()            answer = await generate_answer(context)            return {                "status": "generated_unvalidated",                "answer": answer            }    except TimeoutError:        return {            "status": "deadline_exceeded",            "requires_review": True        }
```

`asyncio.timeout()` is available from Python 3.11. It uses cancellation internally, so swallowing cancellation exceptions can interfere with timeout and task-group behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.python.org\&sz=32)

Python 3.12.16 documentation



The five-second boundary here applies to the enclosed coroutine operations. Authentication and final validation would also need to be enclosed if it represented the complete request deadline.

### **Propagating remaining execution time**

Suppose the request has a five-second total budget.

**Illustrative execution deadline**

Authentication

0.38 s

Retrieval

1.03 s

Model inference

1.97 s

Validation

0.30 s

Remaining budget

1.32 s

Separate illustrative timing scenario, not actual API measurements.

A production implementation can calculate the remaining deadline using a monotonic clock.

```
loop = asyncio.get_running_loop()deadline = loop.time() + 5.0remaining = deadline - loop.time()
```

A monotonic clock is appropriate for elapsed-time measurement because it is not affected by ordinary wall-clock adjustments.

### **Cancellation does not imply rollback**

This distinction is particularly important for financial operations.

If an HTTP request has already reached a payment backend, cancelling the local coroutine does not necessarily cancel the remote financial transaction.

The remote service might already have committed the operation.

LedgerPayment serviceApplicationLedgerPayment serviceApplication#chatgpt-mermaid-\_r_1hh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1hh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1hh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1hh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1hh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1hh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1hh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1hh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1hh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1hh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1hh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1hh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1hh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1hh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1hh\_ p{margin:0;}#chatgpt-mermaid-\_r_1hh\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_1hh\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_1hh\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1hh\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_1hh\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_1hh\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_1hh\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_1hh\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1hh\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_1hh\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_1hh\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_1hh\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_1hh\_ .labelText,#chatgpt-mermaid-\_r_1hh\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_1hh\_ .loopText,#chatgpt-mermaid-\_r_1hh\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_1hh\_ .sectionTitle,#chatgpt-mermaid-\_r_1hh\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_1hh\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_1hh\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1hh\_ .noteText,#chatgpt-mermaid-\_r_1hh\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_1hh\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_1hh\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_1hh\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_1hh\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_1hh\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_1hh\_ .actor-man circle,#chatgpt-mermaid-\_r_1hh\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_1hh\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1hh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1hh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1hh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1hh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1hh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1hh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1hh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Local timeout and cancellationApplication has no confirmed outcomeAuthorized operation K1Commit transactionCommittedReconcile operation K1Authoritative outcome

Never assume that cancelling an awaitable reverses an external side effect.

## **11. Resource cleanup and exception handling**

Reliable asynchronous code must release resources even when an operation fails or is cancelled.

### **The&#x20;**`try/finally`**&#x20;pattern**

```
async def process_request(connection):    try:        return await connection.execute()    finally:        await connection.close()
```

A `finally` block runs when execution leaves the corresponding `try` block, including many exception and cancellation paths.

For asynchronous resources, an async context manager is often more appropriate.

```
async with acquire_connection() as connection:    result = await connection.execute()
```

Cleanup must itself be designed for the relevant cancellation and failure conditions. A `finally` block is not a guarantee that remote cleanup will always succeed.

### **Preserve cancellation semantics**

```
import asyncioasync def execute_operation():    try:        return await call_backend()    except asyncio.CancelledError:        # Record an appropriate cancellation event.        # Preserve cancellation propagation.        raise
```

Do not catch cancellation and then silently return a successful result.

### **Domain-specific exceptions**

A clean integration boundary should distinguish failures that require different recovery behavior.

```
class IntegrationError(Exception):    passclass AccessDenied(IntegrationError):    passclass ResourceNotFound(IntegrationError):    passclass DependencyUnavailable(IntegrationError):    passclass InvalidBackendResponse(IntegrationError):    passclass AmbiguousOperationOutcome(IntegrationError):    pass
```

The application can then make meaningful recovery decisions without depending directly on every underlying SDK exception.

For example, an authorization denial should not trigger the same retry policy as a temporary network failure.

## **12. HTTP integration fundamentals**

Most enterprise AI applications communicate with external services through HTTP.

These services may include Claude APIs, MCP servers, identity providers, retrieval services and internal banking systems.

### **HTTP request anatomy**

```
GET /v1/refunds/R-101 HTTP/1.1
Host: refunds.example.test
Authorization: Bearer <access-token>
Accept: application/json
X-Correlation-ID: run-001
```

The example uses a fictional domain and placeholder credentials.

| Component       | Purpose                                                |
| --------------- | ------------------------------------------------------ |
| HTTP method     | Express operation semantics                            |
| URL and path    | Identify the endpoint and resource                     |
| Headers         | Carry authentication, content negotiation and metadata |
| Request body    | Supply applicable operation parameters                 |
| Response status | Describe HTTP-level outcome                            |
| Response body   | Return data or error information                       |

### **HTTP methods and retry safety**

| Method | Standard semantics                  | Retry consideration                           |
| ------ | ----------------------------------- | --------------------------------------------- |
| GET    | Retrieve information                | Usually repeatable when correctly implemented |
| HEAD   | Retrieve response metadata          | Usually repeatable                            |
| POST   | Submit or create                    | Not generally idempotent                      |
| PUT    | Replace or establish resource state | Intended to be idempotent                     |
| PATCH  | Partially modify resource           | Not inherently idempotent                     |
| DELETE | Remove a resource                   | Intended to be idempotent                     |

These are protocol-level semantics. A particular application can implement them incorrectly.

Idempotent does not mean harmless: an idempotent DELETE can still perform a consequential operation that requires authorization.

A POST can also be made safe for replay through an appropriate application-level idempotency contract.

## **13. HTTP failure classification**

Do not treat every unsuccessful HTTP response as a temporary error.

| Status          | Meaning                                              | Engineering response                      |
| --------------- | ---------------------------------------------------- | ----------------------------------------- |
| 200             | Successful HTTP request                              | Validate response contract                |
| 201             | Resource created                                     | Record authoritative result               |
| 202             | Request accepted for processing                      | Track completion separately               |
| 400             | Invalid request                                      | Correct request                           |
| 401             | Authentication missing or invalid                    | Investigate credentials                   |
| 403             | Operation forbidden                                  | Investigate authorization                 |
| 404             | Resource unavailable at requested address            | Verify resource and contract              |
| 409             | Conflict                                             | Resolve state or idempotency conflict     |
| 422             | Request cannot be processed semantically             | Correct input                             |
| 429             | Rate limit exceeded                                  | Apply rate-aware recovery                 |
| 500             | Internal server error                                | Investigate and consider bounded recovery |
| 502 / 503 / 504 | Gateway or service failure                           | Apply dependency recovery policy          |
| 529             | Provider overload in applicable Claude API responses | Use bounded overload handling             |

### **HTTP success versus business success**

Consider:

```
{
  "refund_id": "R-101",
  "status": "REJECTED"
}
```

The HTTP request may return 200 because the lookup succeeded.

The refund itself was rejected.

Similarly, HTTP 202 may indicate that a payment request was accepted for processing without confirming that the payment has committed.

The application must preserve the distinction between transport outcomes, operation outcomes and business outcomes.

## **14. Implementing an asynchronous HTTP client**

HTTPX provides synchronous and asynchronous HTTP clients, configurable timeout categories and connection-pool limits.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.python-httpx.org\&sz=32)

HTTPX+2



Install it in your project environment:

```
python -m pip install httpx
```

### **Reference HTTP integration**

```
import httpxclass HttpRefundGateway:    def __init__(self, client: httpx.AsyncClient):        self.client = client    async def get_refund(        self,        refund_id: str    ) -> RefundResponse:        response = await self.client.get(            "/v1/refunds",            params={"refund_id": refund_id}        )        if response.status_code == 403:            raise AccessDenied("Refund access denied")        if response.status_code == 404:            raise ResourceNotFound("Refund unavailable")        if response.status_code in {502, 503, 504}:            raise DependencyUnavailable(                "Refund service unavailable"            )        response.raise_for_status()        from pydantic import ValidationError        try:            refund = RefundResponse.model_validate(
```

This adapter separates HTTP concerns from the calling business service.

A production adapter would additionally classify network exceptions, implement approved recovery behavior, enforce response-size limits and propagate the appropriate authenticated identity.

### **Client lifecycle and connection pooling**

```
import httpxasync def main():    timeout = httpx.Timeout(        5.0,        connect=2.0,        pool=1.0    )    limits = httpx.Limits(        max_connections=20,        max_keepalive_connections=10    )    async with httpx.AsyncClient(        base_url="https://refunds.example.test",        timeout=timeout,        limits=limits,        follow_redirects=False    ) as client:        gateway = HttpRefundGateway(client)        # An authorized application would supply        # approved authentication configuration.
```

Do not create a new HTTP client inside every iteration of an agent loop unnecessarily. Reusing appropriately scoped clients enables connection pooling.

### **HTTP timeout categories**

| Timeout           | Responsibility                           |
| ----------------- | ---------------------------------------- |
| Connect           | Establish network connection             |
| Read              | Wait for incoming response data          |
| Write             | Send outgoing request data               |
| Pool              | Acquire a connection from the pool       |
| Workflow deadline | Limit the complete application operation |

The transport-level timeout categories do not automatically establish a total workflow deadline.

This is why the application should combine suitable HTTP configuration with higher-level execution controls.

## **15. Retries, exponential backoff and idempotency**

Retries are essential for handling selected transient failures. However, incorrect retry behavior can turn a small dependency failure into a system-wide incident.

### **Retry amplification**

Consider an agent with retries at three layers.

| Layer                      | Maximum attempts |
| -------------------------- | ---------------- |
| Agent runtime              | 3                |
| Integration adapter        | 3                |
| HTTP or SDK client         | 3                |
| Potential backend attempts | **27**           |

One logical request could produce 27 backend requests if every layer independently exhausts its attempts.

This is particularly dangerous during provider overload.

### **Exponential backoff with jitter**

A retry policy typically increases the waiting period between attempts and introduces randomness to avoid synchronized retry traffic.

\\[ d_n = \min(d\_{\max}, d_0 \times 2^n) \\]

With full jitter, choose a random delay between zero and the calculated upper bound.

**Exponential backoff simulator**

Initial delay

**500 ms**

Maximum delay

**8 s**

Number of retries

**4**

Retry 1

**0–0.50 s**

Retry 2

**0–1.00 s**

Retry 3

**0–2.00 s**

Retry 4

**0–4.00 s**

Maximum total waiting

# **7.50 s**

Expected total full-jitter waiting

# **3.75 s**

Teaching model assuming independently uniform jitter. Excludes request execution time and provider-specific retry guidance. Actual retries must remain within the overall deadline.

### **Retry decision architecture**

\#chatgpt-mermaid-\_r_1ka\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1ka\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1ka\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1ka\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1ka\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1ka\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1ka\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1ka\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1ka\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1ka\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ka\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ka\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1ka\_ p{margin:0;}#chatgpt-mermaid-\_r_1ka\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1ka\_ .label text,#chatgpt-mermaid-\_r_1ka\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ .node rect,#chatgpt-mermaid-\_r_1ka\_ .node circle,#chatgpt-mermaid-\_r_1ka\_ .node ellipse,#chatgpt-mermaid-\_r_1ka\_ .node polygon,#chatgpt-mermaid-\_r_1ka\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .rough-node .label text,#chatgpt-mermaid-\_r_1ka\_ .node .label text,#chatgpt-mermaid-\_r_1ka\_ .image-shape .label,#chatgpt-mermaid-\_r_1ka\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1ka\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .rough-node .label,#chatgpt-mermaid-\_r_1ka\_ .node .label,#chatgpt-mermaid-\_r_1ka\_ .image-shape .label,#chatgpt-mermaid-\_r_1ka\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1ka\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1ka\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ka\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ka\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1ka\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1ka\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1ka\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1ka\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1ka\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1ka\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ka\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1ka\_ .icon-shape,#chatgpt-mermaid-\_r_1ka\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1ka\_ .icon-shape p,#chatgpt-mermaid-\_r_1ka\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1ka\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1ka\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1ka\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1ka\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1ka\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1ka\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ka\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ka\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1ka\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1ka\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1ka\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1ka\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .node rect,#chatgpt-mermaid-\_r_1ka\_ .node circle,#chatgpt-mermaid-\_r_1ka\_ .node ellipse,#chatgpt-mermaid-\_r_1ka\_ .node polygon,#chatgpt-mermaid-\_r_1ka\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1ka\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1ka\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1ka\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1ka\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ka\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operation failedTransient failure?Return failure or escalateSafe to repeat?Reconcile original operationDeadline and retry budgetremain?Respect retry guidance andbackoffRetry same logical operationNoYesUnknownYesNoYes

The professional developer needs to answer three questions before retrying:

1. Is the failure potentially recoverable?
2. Is repeating this operation safe?
3. Is sufficient execution budget available?

Detailed circuit breakers, retry policies and distributed recovery will be implemented in Phase 2.

## **16. Shared state and race conditions**

Concurrency introduces the possibility that several execution paths modify the same state simultaneously.

Consider an agent maintaining a tool-call counter.

```
async def consume_budget(state):    if state["remaining"] > 0:        await perform_async_operation()        state["remaining"] -= 1
```

Suppose the remaining budget is one.

Two tasks may both observe an available budget before either decrements it. Both proceed, violating the intended limit.

### **Protecting a local invariant**

```
import asyncioclass ToolBudget:    def __init__(self, limit: int):        self.remaining = limit        self.lock = asyncio.Lock()    async def reserve(self):        async with self.lock:            if self.remaining <= 0:                raise RuntimeError(                    "Tool budget exhausted"                )            self.remaining -= 1
```

The runtime reserves capacity before dispatching an operation.

The lock protects the local check-and-decrement sequence.

### **Selecting the appropriate consistency mechanism**

| Scenario                       | Appropriate starting mechanism                                  |
| ------------------------------ | --------------------------------------------------------------- |
| Shared asynchronous counter    | `asyncio.Lock`                                                  |
| Shared state across threads    | Thread-safe synchronization                                     |
| Concurrent database updates    | Transactions and constraints                                    |
| Multiple worker processes      | Shared authoritative coordination                               |
| Duplicate financial operations | Persistent business-operation identity and atomic deduplication |
| Fleet-wide quotas              | Distributed or centralized quota enforcement                    |

An `asyncio.Lock` cannot coordinate two independent application servers.

For Universal Agent Harness, this distinction matters when implementing local execution budgets versus optional durable or distributed execution.

## **17. Reproducible Python project structure**

A production AI application needs more than a collection of Python scripts.

A suitable starting repository structure is:

```
banking-assistant/
├── pyproject.toml
├── README.md
├── .gitignore
├── .env.example
├── src/
│   └── banking_assistant/
│       ├── __init__.py
│       ├── contracts.py
│       ├── config.py
│       ├── application/
│       │   └── investigation.py
│       ├── integrations/
│       │   ├── claude.py
│       │   └── refunds.py
│       └── security/
│           └── authorization.py
├── tests/
│   ├── unit/
│   ├── integration/
│   └── fixtures/
├── evals/
│   ├── datasets/
│   └── scorers/
├── docs/
└── .github/
    └── workflows/
        └── ci.yml
```

This is an illustrative layout. A smaller application may not need every subdirectory.

### **Responsibility boundaries**

| Directory            | Responsibility                        |
| -------------------- | ------------------------------------- |
| `application/`       | Business workflow coordination        |
| `integrations/`      | External API and model adapters       |
| `security/`          | Independent policy and authorization  |
| `tests/`             | Deterministic software verification   |
| `evals/`             | Model and task-quality evaluation     |
| `docs/`              | Engineering and operational knowledge |
| `.github/workflows/` | Automated delivery controls           |

An important engineering decision is to keep business rules independent of the underlying model API.

This allows testing the banking workflow without making a live Claude request for every test.

## **18. Dependency and environment management**

Reproducibility means that developers and CI can build and verify the application using known dependency versions.

### **Establish a virtual environment**

```
python -m venv .venv
source .venv/bin/activate
```

Windows PowerShell:

```
.venv\Scripts\Activate.ps1
```

### **Define project metadata and dependencies**

Example `pyproject.toml`:

```
[build-system]
requires = ["setuptools"]
build-backend = "setuptools.build_meta"

[project]
name = "banking-assistant"
version = "0.1.0"
requires-python = ">=3.11"

dependencies = [
    "anthropic",
    "httpx",
    "pydantic>=2,<3"
]

[project.optional-dependencies]
dev = [
    "pytest",
    "pytest-asyncio",
    "pytest-cov",
    "ruff",
    "mypy"
]

[tool.setuptools.packages.find]
where = ["src"]

[tool.pytest.ini_options]
testpaths = ["tests"]

[tool.ruff]
line-length = 88
```

Install the project in editable mode with development dependencies:

```
python -m pip install -e ".[dev]"
```

The dependency declarations above are an initial compatibility specification, not a fully reproducible dependency lock.

### **Dependency specification versus lock file**

| Artifact            | Responsibility                                                    |
| ------------------- | ----------------------------------------------------------------- |
| `pyproject.toml`    | Project metadata and declared requirements                        |
| Lock file           | Resolved dependency versions and supported resolution information |
| Virtual environment | Installed runtime and development dependencies                    |
| Package index       | Source of distributable packages                                  |
| SBOM                | Inventory of software components                                  |

For production, choose a consistent dependency-management tool, maintain a reviewed lock file, and verify dependency integrity and known vulnerabilities.

Tools such as pip, uv and Poetry offer different workflows. The architecture does not require adopting multiple package managers.

### **Python version compatibility**

| Feature                      | Minimum Python version |
| ---------------------------- | ---------------------- |
| `dataclasses`                | 3.7                    |
| `typing.Protocol`            | 3.8                    |
| `asyncio.to_thread()`        | 3.9                    |
| Native `X \\| Y` type unions | 3.10                   |
| `asyncio.TaskGroup`          | 3.11                   |
| `asyncio.timeout()`          | 3.11                   |

For this course's new implementation examples, Python 3.11 or later is a convenient baseline.

That does not mean your existing projects should automatically abandon Python 3.9 support. Where compatibility is a product requirement, use compatible alternatives such as `asyncio.wait_for()` and explicitly managed task groups, and test the supported version matrix.

## **19. Secure runtime configuration**

Configuration should be externalized from implementation code.

An unsafe implementation embeds credentials:

```
# Anti-pattern — do not put real secrets here.API_KEY = "hardcoded-secret"
```

A better approach retrieves configuration from an approved environment or secret-management system.

```
import osfrom dataclasses import dataclass, field@dataclass(frozen=True)class Settings:    model: str    api_key: str = field(repr=False)    max_model_turns: int = 5    deadline_seconds: float = 30.0def load_settings() -> Settings:    model = os.environ["CLAUDE_MODEL"]    key = os.environ["ANTHROPIC_API_KEY"]    if not model.strip() or not key.strip():        raise ValueError("Invalid runtime configuration")    return Settings(        model=model,        api_key=key    )
```

The `repr=False` option prevents the field from appearing in the ordinary dataclass representation. It is not a general secret-protection mechanism: serialization, exception handling and explicit logging still require care.

### **Configuration classification**

| Category                     | Example              | Handling                                    |
| ---------------------------- | -------------------- | ------------------------------------------- |
| Nonsecret configuration      | Model identifier     | Version and validate                        |
| Execution policy             | Maximum tool calls   | Pin and enforce                             |
| Secret                       | API credential       | Retrieve securely; never include in prompts |
| Environment-specific setting | Approved service URL | Validate against deployment configuration   |
| Business authorization       | User permissions     | Obtain from authoritative identity systems  |

### **Effective configuration per run**

For long-running agent executions, the runtime should establish which effective configuration governs the run.

```
{
  "run_id": "run-001",
  "configuration_version": "v7",
  "model": "approved-model-reference",
  "max_model_turns": 5,
  "max_tool_calls": 8,
  "deadline_seconds": 30,
  "policy_version": "policy-v4"
}
```

This is an illustrative execution configuration, not an actual production record.

Pinning configuration improves reproducibility and incident analysis. However, live authorization revocation and other mandatory safety requirements must still take effect when needed.

An immutable run configuration must not be interpreted as permission to continue using revoked access.

## **20. Git fundamentals for AI-assisted engineering**

Claude Code can generate and modify substantial amounts of software. Git provides the change history necessary to inspect, isolate and recover those modifications.

### **Basic development workflow**

\#chatgpt-mermaid-\_r_1lv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1lv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1lv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1lv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1lv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1lv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1lv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1lv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1lv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1lv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1lv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1lv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1lv\_ p{margin:0;}#chatgpt-mermaid-\_r_1lv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1lv\_ .label text,#chatgpt-mermaid-\_r_1lv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ .node rect,#chatgpt-mermaid-\_r_1lv\_ .node circle,#chatgpt-mermaid-\_r_1lv\_ .node ellipse,#chatgpt-mermaid-\_r_1lv\_ .node polygon,#chatgpt-mermaid-\_r_1lv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .rough-node .label text,#chatgpt-mermaid-\_r_1lv\_ .node .label text,#chatgpt-mermaid-\_r_1lv\_ .image-shape .label,#chatgpt-mermaid-\_r_1lv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1lv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .rough-node .label,#chatgpt-mermaid-\_r_1lv\_ .node .label,#chatgpt-mermaid-\_r_1lv\_ .image-shape .label,#chatgpt-mermaid-\_r_1lv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1lv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1lv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1lv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1lv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1lv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1lv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1lv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1lv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1lv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1lv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1lv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1lv\_ .icon-shape,#chatgpt-mermaid-\_r_1lv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1lv\_ .icon-shape p,#chatgpt-mermaid-\_r_1lv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1lv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1lv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1lv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1lv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1lv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1lv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1lv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1lv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1lv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1lv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1lv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1lv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .node rect,#chatgpt-mermaid-\_r_1lv\_ .node circle,#chatgpt-mermaid-\_r_1lv\_ .node ellipse,#chatgpt-mermaid-\_r_1lv\_ .node polygon,#chatgpt-mermaid-\_r_1lv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1lv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1lv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1lv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1lv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1lv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Approved baselineFeature branchImplement bounded changeInspect diffRun verificationCommitPull requestIndependent review and CIControlled merge

### **Essential Git commands**

```
git status

git switch -c fix/refund-validation

git diff

git diff --stat

git add src/banking_assistant/contracts.py

git diff --cached

git commit -m "Validate refund response contract"

git log --oneline -5
```

The important point is not merely knowing the commands. It is understanding how each command supports a controlled engineering workflow.

| Command             | Engineering purpose                          |
| ------------------- | -------------------------------------------- |
| `git status`        | Inspect working-tree and staging state       |
| `git diff`          | Inspect unstaged modifications               |
| `git diff --cached` | Inspect staged modifications                 |
| `git log`           | Understand change history                    |
| `git show`          | Inspect a specific commit                    |
| `git switch`        | Move between branches                        |
| `git revert`        | Introduce a commit reversing earlier changes |

Before allowing a coding agent to modify a repository, establish whether unrelated changes are already present.

The agent should preserve those changes rather than overwrite or inadvertently include them in its own commit.

## **21. Git worktrees and parallel coding agents**

A Git worktree allows multiple working directories to share the same repository history while checking out different branches.

This is especially valuable for CCDV-P Domain 8 — Agent Fleet Operations.

Worktree isolation separates checked-out files and branches, but does not provide an operating-system security sandbox.

### **Example commands**

Starting from the repository:

```
git worktree add \
  ../banking-refund-fix \
  -b fix/refund-validation HEAD

git worktree add \
  ../banking-observability \
  -b feat/observability HEAD

git worktree list
```

Each agent can operate in its own working directory.

### **What worktree isolation does and does not provide**

| Property                              | Git worktree        |
| ------------------------------------- | ------------------- |
| Separate checked-out files            | Yes                 |
| Independent branch                    | Normally configured |
| Shared repository history             | Yes                 |
| Automatic conflict prevention         | No                  |
| Independent operating-system identity | No                  |
| Network isolation                     | No                  |
| Secret isolation                      | No                  |
| Automatic resource quotas             | No                  |

Parallel coding agents still require task ownership, controlled access, independent verification and coordinated merge strategies.

We will implement the fleet-level architecture in Phase 8.

## **22. Automated testing — the foundation of reliable AI development**

Traditional automated tests remain essential when Claude generates the implementation.

In fact, independent verification becomes more important because the coding agent can generate plausible but incorrect code at considerable speed.

### **Software tests versus AI evaluations**

| Dimension           | Software testing                     | AI evaluation                                      |
| ------------------- | ------------------------------------ | -------------------------------------------------- |
| Main objective      | Verify implementation behavior       | Assess model or agent task quality                 |
| Expected outcome    | Usually deterministic                | Often probabilistic or rubric-based                |
| Example             | Unauthorized refund lookup is denied | Refund recommendation is materially correct        |
| Verification method | Assertions and contracts             | Reference labels, metrics and calibrated judgments |
| Execution frequency | Frequent, usually every change       | According to risk, cost and change impact          |
| Security authority  | Can enforce deterministic invariants | Should not replace deterministic enforcement       |

For example, you do not need an LLM judge to determine whether an unauthorized payment was committed.

You can inspect the authoritative transaction record.

Conversely, evaluating whether a generated banking recommendation correctly interprets a complex policy may require qualified human reviewers or a suitably calibrated semantic evaluator.

### **Testing architecture**

**Complementary AI evaluation**

Groundedness · Semantic correctness · Tool selection · Agent trajectories · Safety · Cost and latency

Conceptual testing pyramid. The proportions do not prescribe an exact number of tests for each layer.

### **Testing layers**

| Layer         | Banking example                                |
| ------------- | ---------------------------------------------- |
| Unit          | Validate refund response fields                |
| Contract      | Verify HTTP response compatibility             |
| Integration   | Verify retrieval and authorization interaction |
| End-to-end    | Complete an authorized refund inquiry          |
| Regression    | Reproduce a previously discovered defect       |
| Adversarial   | Attempt prohibited resource access             |
| Performance   | Measure latency and concurrency behavior       |
| AI evaluation | Assess recommendation correctness              |

A professional developer selects tests according to failure risk rather than maximizing test counts.

## **23. pytest fundamentals**

pytest provides a concise testing framework with assertions, reusable fixtures, parametrization and automatic test discovery.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.pytest.org\&sz=32)

pytest documentation+1



Install pytest:

```
python -m pip install pytest
```

### **Example business function**

```
def validate_refund_amount(    amount_minor_units: int) -> int:    if type(amount_minor_units) is not int:        raise ValueError("Invalid amount type")    if amount_minor_units <= 0:        raise ValueError("Amount must be positive")    return amount_minor_units
```

The use of `type(value) is int` deliberately rejects booleans, because Python's `bool` is a subclass of `int`.

### **Positive test**

```
def test_valid_refund_amount():    assert validate_refund_amount(12500) == 12500
```

### **Negative test**

```
import pytestdef test_negative_amount_rejected():    with pytest.raises(ValueError):        validate_refund_amount(-100)
```

### **Parametrized tests**

```
@pytest.mark.parametrize(    "amount",    [        -100,        0,        "12500",        12.5,        True,        None    ])def test_invalid_amount(amount):    with pytest.raises(ValueError):        validate_refund_amount(amount)
```

One parametrized test function exercises six different invalid inputs.

The important point is to identify distinct behavioral requirements and boundary conditions, not merely increase the number of passing tests.

## **24. Test fixtures, mocks, stubs and fakes**

A test fixture establishes reusable test data or resources.

```
import pytest@pytest.fixturedef pending_refund():    return {        "refund_id": "R-101",        "status": "PENDING",        "amount_minor_units": 12500,        "currency": "SGD"    }def test_pending_refund_contract(pending_refund):    refund = RefundResponse.model_validate(        pending_refund    )    assert refund.status == "PENDING"
```

### **Test-double distinctions**

| Mechanism | Purpose                                     | Banking example                       |
| --------- | ------------------------------------------- | ------------------------------------- |
| Fixture   | Establish test data or environment          | Synthetic refund record               |
| Stub      | Return a predetermined result               | Always return PENDING                 |
| Mock      | Verify expected interactions                | Assert payment tool was never invoked |
| Fake      | Provide a simplified working implementation | In-memory refund repository           |
| Spy       | Record interactions for inspection          | Track tool invocation order           |

### **Fake integration gateway**

```
class FakeRefundGateway:    async def get_refund(self, refund_id):        return RefundResponse(            refund_id=refund_id,            status="PENDING",            amount_minor_units=12500,            currency="SGD"        )
```

The fake implements the interface required by `RefundService`.

The business workflow can therefore be tested without an actual banking backend.

### **Asynchronous tests**

With the optional `pytest-asyncio` plugin:

```
import pytest@pytest.mark.asyncioasync def test_refund_service():    gateway = FakeRefundGateway()    service = RefundService(gateway)    refund = await service.inspect_refund("R-101")    assert refund.status == "PENDING"
```

A standard synchronous pytest test can also use `asyncio.run()` to execute a contained asynchronous scenario. We will use that approach in our executed demonstration below.

## **25. Testing HTTP integrations without live services**

An HTTP mock is useful when you want to exercise actual request construction and response parsing without sending network traffic.

HTTPX provides `MockTransport` for this purpose.

```
import asyncioimport httpxasync def test_gateway_scenario():    def handler(request):        assert request.method == "GET"        assert request.url.params["refund_id"] == "R-101"        return httpx.Response(            status_code=200,            json={                "refund_id": "R-101",                "status": "PENDING",                "amount_minor_units": 12500,                "currency": "SGD"            }        )    transport = httpx.MockTransport(handler)    async with httpx.AsyncClient(        transport=transport,        base_url="https://refunds.example.test"    ) as client:        gateway = HttpRefundGateway(client)        result = await gateway.get_refund("R-101")        assert result.status == "PENDING"
```

This reference test verifies the expected request parameters and the response-validation path.

It does not verify real TLS behavior, authentication, network latency or production backend compatibility.

### **Recommended integration test scenarios**

| Test                                  | Expected behavior                      |
| ------------------------------------- | -------------------------------------- |
| Valid HTTP 200 response               | Parse typed result                     |
| HTTP 200 with invalid JSON            | Reject response                        |
| HTTP 200 with wrong refund identifier | Reject response                        |
| HTTP 403                              | Preserve authorization denial          |
| HTTP 404                              | Report unavailable resource            |
| HTTP 429                              | Apply configured rate-limit handling   |
| HTTP 503                              | Apply configured dependency recovery   |
| Network timeout                       | Return or propagate classified failure |
| Cancellation                          | Release local resources appropriately  |

The test suite should verify each failure contract explicitly.

## **26. Practical implementation — bounded asynchronous execution**

We will now combine several concepts from this lesson into a reusable asynchronous collection primitive.

This component:

- Accepts an injected asynchronous retrieval function.
- Limits concurrent operations.
- Enforces a cooperative overall timeout.
- Cancels unfinished sibling tasks on ordinary failure.
- Returns successful results in input order.
- Rejects invalid concurrency and timeout budgets.

### **Complete implementation**

```
import asyncioasync def collect(    fetch,    ids,    limit=2,    seconds=1):    if limit < 1 or seconds <= 0:        raise ValueError("invalid budget")    gate = asyncio.Semaphore(limit)    async def read(i):        async with gate:            return await fetch(i)    async with asyncio.timeout(seconds):        async with asyncio.TaskGroup() as group:            tasks = [                group.create_task(read(i))                for i in ids            ]    return [        task.result()        for task in tasks    ]
```

### **Execution architecture**

\#chatgpt-mermaid-\_r_1pj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1pj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1pj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1pj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1pj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1pj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1pj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1pj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1pj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1pj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1pj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1pj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1pj\_ p{margin:0;}#chatgpt-mermaid-\_r_1pj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1pj\_ .label text,#chatgpt-mermaid-\_r_1pj\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ .node rect,#chatgpt-mermaid-\_r_1pj\_ .node circle,#chatgpt-mermaid-\_r_1pj\_ .node ellipse,#chatgpt-mermaid-\_r_1pj\_ .node polygon,#chatgpt-mermaid-\_r_1pj\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .rough-node .label text,#chatgpt-mermaid-\_r_1pj\_ .node .label text,#chatgpt-mermaid-\_r_1pj\_ .image-shape .label,#chatgpt-mermaid-\_r_1pj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1pj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .rough-node .label,#chatgpt-mermaid-\_r_1pj\_ .node .label,#chatgpt-mermaid-\_r_1pj\_ .image-shape .label,#chatgpt-mermaid-\_r_1pj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1pj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1pj\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1pj\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1pj\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1pj\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1pj\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1pj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1pj\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1pj\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1pj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1pj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1pj\_ .icon-shape,#chatgpt-mermaid-\_r_1pj\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1pj\_ .icon-shape p,#chatgpt-mermaid-\_r_1pj\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1pj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1pj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1pj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1pj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1pj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1pj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1pj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1pj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1pj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1pj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1pj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1pj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .node rect,#chatgpt-mermaid-\_r_1pj\_ .node circle,#chatgpt-mermaid-\_r_1pj\_ .node ellipse,#chatgpt-mermaid-\_r_1pj\_ .node polygon,#chatgpt-mermaid-\_r_1pj\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1pj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1pj\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1pj\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1pj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1pj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Input resource identifiersValidate execution budgetsStart overall timeoutCreate structured task groupAcquire concurrency slotExecute injected retrievalRelease concurrency slotAll operations successful?Return results in input orderCancel unfinished siblingsand propagate failureYesNo

An application could use this primitive to retrieve a small batch of independent, already-authorized resources.

The `fetch` implementation remains responsible for actual resource authorization.

### **Important limitation**

The function creates a task for every input identifier upfront. The semaphore limits in-flight operations, not total pending task memory.

For a very large or continuously arriving workload, use a bounded queue and worker pool instead.

This distinction will become important when implementing production throughput and backpressure in Phase 2.

## **27. Executed practical tests**

I executed eight pytest test cases against the `collect()` implementation using Python 3.13.5 and pytest 9.0.2.

Executed tests

# **8**

Passed

# **8**

Failed

# **0**

Eight inputs preserve result ordering and peak concurrency of two

Timeout cancels pending operation and runs cleanup

Child failure cancels unfinished sibling and runs cleanup

Zero concurrency limit rejected

Negative concurrency limit rejected

Zero timeout rejected

Negative timeout rejected

Empty input returns an empty result

Observed local pytest result: 8 passed in 0.11 seconds. This measures test-suite execution, not production service latency.

### **27.1 Test concurrency and ordering**

```
def test_order_and_limit():    async def scenario():        active = 0        peak = 0        async def fetch(i):            nonlocal active, peak            active += 1            peak = max(peak, active)            try:                await asyncio.sleep(0.001)                return i            finally:                active -= 1        result = await collect(            fetch,            list(range(8))        )        assert result == list(range(8))        assert peak == 2        assert active == 0    asyncio.run(scenario())
```

This test verifies three separate properties:

| Property                           | Observed result |
| ---------------------------------- | --------------- |
| Result order                       | Matches input   |
| Maximum in-flight operations       | Two             |
| Active operations after completion | Zero            |

### **27.2 Test cancellation and cleanup**

```
def test_timeout_cleanup():    async def scenario():        started = asyncio.Event()        cleaned = asyncio.Event()        async def fetch(i):            started.set()            try:                await asyncio.Event().wait()            finally:                cleaned.set()        with pytest.raises(TimeoutError):            await collect(                fetch,                [1],                seconds=0.05            )        assert started.is_set()        assert cleaned.is_set()    asyncio.run(scenario())
```

The simulated operation deliberately waits indefinitely until cancellation.

The test verifies that the timeout is propagated and that the operation's cleanup executes.

### **27.3 Test sibling cancellation**

```
def test_sibling_cancellation():    async def scenario():        started = asyncio.Event()        cleaned = asyncio.Event()        async def fetch(i):            if i == 0:                await started.wait()                raise ValueError("synthetic failure")            started.set()            try:                await asyncio.Event().wait()            finally:                cleaned.set()        with pytest.raises(ExceptionGroup) as error:            await collect(fetch, [0, 1])        assert isinstance(            error.value.exceptions[0],            ValueError        )        assert cleaned.is_set()    asyncio.run(scenario())
```

Using `asyncio.Event()` makes the failure ordering explicit.

The test does not simply assume that a particular operation has started after an arbitrary sleep.

### **Actual test output**

```
........                                                                 [100%]
8 passed in 0.11s
```

The tests were executed locally using synthetic asynchronous functions. They did not invoke Claude, an HTTP service, a real bank backend or a distributed worker fleet.

The other code examples in this lesson are reference implementations and were not all executed.

## **28. Continuous integration and continuous delivery**

CI/CD establishes an independent verification boundary between generated source code and production release.

### **Continuous integration versus delivery**

| Concept               | Responsibility                                                  |
| --------------------- | --------------------------------------------------------------- |
| CI                    | Automatically build and verify changes                          |
| Continuous delivery   | Maintain a verified, deployable candidate                       |
| Continuous deployment | Automatically release eligible changes under established policy |

Continuous delivery does not require automatically deploying every successful commit to production.

In high-consequence AI applications, deployment often requires additional risk, evaluation and governance gates.

### **Production AI delivery pipeline**

\#chatgpt-mermaid-\_r_1qn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1qn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1qn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1qn\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1qn\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1qn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1qn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1qn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1qn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1qn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1qn\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1qn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1qn\_ p{margin:0;}#chatgpt-mermaid-\_r_1qn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1qn\_ .label text,#chatgpt-mermaid-\_r_1qn\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ .node rect,#chatgpt-mermaid-\_r_1qn\_ .node circle,#chatgpt-mermaid-\_r_1qn\_ .node ellipse,#chatgpt-mermaid-\_r_1qn\_ .node polygon,#chatgpt-mermaid-\_r_1qn\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .rough-node .label text,#chatgpt-mermaid-\_r_1qn\_ .node .label text,#chatgpt-mermaid-\_r_1qn\_ .image-shape .label,#chatgpt-mermaid-\_r_1qn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1qn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .rough-node .label,#chatgpt-mermaid-\_r_1qn\_ .node .label,#chatgpt-mermaid-\_r_1qn\_ .image-shape .label,#chatgpt-mermaid-\_r_1qn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1qn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1qn\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1qn\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1qn\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1qn\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1qn\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1qn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1qn\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1qn\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1qn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1qn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1qn\_ .icon-shape,#chatgpt-mermaid-\_r_1qn\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1qn\_ .icon-shape p,#chatgpt-mermaid-\_r_1qn\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1qn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1qn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1qn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1qn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1qn\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1qn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1qn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1qn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1qn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1qn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1qn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1qn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1qn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1qn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1qn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1qn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .node rect,#chatgpt-mermaid-\_r_1qn\_ .node circle,#chatgpt-mermaid-\_r_1qn\_ .node ellipse,#chatgpt-mermaid-\_r_1qn\_ .node polygon,#chatgpt-mermaid-\_r_1qn\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1qn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1qn\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1qn\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1qn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1qn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Developer or coding agentchangeLint and static type checksUnit and contract testsIntegration and negativesecurity testsSecret and dependencyscanningAI regression evaluationMandatory gates satisfied?Block promotionIndependent reviewBuild versioned releaseAuthorized deploymentOperational monitoringIncident and quality feedbackNoYes

### **Example GitHub Actions workflow**

`.github/workflows/ci.yml`

```
name: Engineering CI

on:
  pull_request:
  push:
    branches:
      - main

permissions:
  contents: read

jobs:
  verify:
    runs-on: ubuntu-latest

    strategy:
      matrix:
        python-version:
          - "3.11"
          - "3.12"
          - "3.13"

    steps:
      - uses: actions/checkout@v4

      - uses: actions/setup-python@v5
        with:
          python-version: ${{ matrix.python-version }}

      - name: Install project
        run: python -m pip install -e ".[dev]"

      - name: Lint
        run: ruff check src tests

      - name: Type checking
        run: mypy src

      - name: Run tests
        run: python -m pytest -q
```

This example establishes a basic CI verification workflow. The action version tags are illustrative compatible interfaces, not a claim that they are the latest versions.

For a hardened production workflow, pin actions to reviewed commit SHAs and install dependencies from the approved lock file.

The example does not implement model evaluation, dependency scanning, deployment, branch protection or production approval.

Those are additional controls, not capabilities automatically provided by the YAML.

## **29. Claude Code in the CI/CD lifecycle**

Claude Code can assist with investigating CI failures, preparing changes, generating regression tests and reviewing pull requests.

However, it should not have unrestricted authority to approve and merge its own implementation.

Anthropic provides Claude Code security-review and GitHub integration capabilities. These can supplement existing engineering review, rather than replace independent security controls.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://support.claude.com\&sz=32)

Claude Help Center+1



### **Appropriate responsibilities**

| Coding agent can assist with  | Independent controls should govern               |
| ----------------------------- | ------------------------------------------------ |
| Generate implementation       | Acceptance criteria                              |
| Propose tests                 | Required test coverage and protected test suites |
| Diagnose CI failures          | Verification configuration                       |
| Suggest security improvements | Security and release gates                       |
| Prepare pull requests         | Merge authorization                              |
| Recommend deployment changes  | Production credentials and deployment authority  |

### **Threat scenario — the agent modifies its own test gate**

Suppose Claude implements a financial authorization change, but an existing negative test fails.

An unsafe agent workflow allows it to remove the failing assertion and then merge the pull request because CI now passes.

A governed engineering workflow protects mandatory acceptance tests, examines changes to verification configuration, and requires independent review of material test modifications.

**Passing CI is meaningful only when the verification process itself remains trustworthy.**

## **30. Engineering observability fundamentals**

Even before introducing a dedicated observability platform, the application should produce useful structured events.

### **Example event**

```
{
  "run_id": "run-001",
  "operation": "refund_lookup",
  "dependency": "refund-api",
  "status": "completed",
  "duration_ms": 420,
  "attempt": 1,
  "release_version": "illustrative-v0.1"
}
```

The values are illustrative.

### **Logs, metrics and traces**

| Signal              | Responsibility                              | Example                        |
| ------------------- | ------------------------------------------- | ------------------------------ |
| Logs                | Describe discrete events                    | Authorization denied           |
| Metrics             | Measure aggregated behavior                 | P95 tool latency               |
| Traces              | Connect execution across components         | Agent run and dependency calls |
| Evaluation evidence | Assess semantic and task quality            | Incorrect refund advice        |
| Audit records       | Establish accountable consequential actions | Approved transaction execution |

A trace can explain which dependency consumed the majority of the request's latency.

A metric can indicate that many requests are affected.

An audit record can establish whether a particular business action was authorized.

These signals have different purposes and may have different retention and confidentiality requirements.

Avoid logging raw customer records, credentials or complete tool payloads by default.

In Phase 3, we will build a more comprehensive instrumentation and production-monitoring architecture.

## **31. Applying the engineering baseline to Universal Agent Harness**

The principles from this lesson map directly to the established architecture of your Universal Agent Harness.

Mapping to established product boundaries, not a new inspection or modification of the repository.

### **Engineering requirements that should be preserved**

| Concern           | Harness responsibility                               |
| ----------------- | ---------------------------------------------------- |
| Public interfaces | Explicit, stable and typed contracts                 |
| Concurrency       | Bounded execution and defined coordination semantics |
| Deadlines         | Predictable execution-budget behavior                |
| Cancellation      | Defined termination and cleanup semantics            |
| Tool execution    | Mandatory independent policy enforcement             |
| Model integration | Provider-neutral response normalization              |
| Configuration     | Immutable effective configuration per run            |
| Durable execution | Optional recovery infrastructure                     |
| Verification      | Traceable positive and negative acceptance tests     |

These engineering techniques do not require expanding the established 13 public run states.

They also do not require introducing built-in subagents or a managed Agent Profile Registry.

The existing development baseline of 57 development steps, 171 step requirements and 114 POS/NEG test identifiers provides a useful traceability structure for establishing engineering acceptance.

The goal is to improve the implementation behind those contracts without introducing unnecessary public complexity.

## **32. Applying the engineering baseline to CoreBase DevFlow**

CoreBase DevFlow addresses the engineering process itself.

The foundations from this lesson can strengthen how an AI coding agent performs specification-driven software delivery.

\#chatgpt-mermaid-\_r_1rt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1rt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1rt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1rt\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1rt\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1rt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1rt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1rt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1rt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1rt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1rt\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1rt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1rt\_ p{margin:0;}#chatgpt-mermaid-\_r_1rt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1rt\_ .label text,#chatgpt-mermaid-\_r_1rt\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ .node rect,#chatgpt-mermaid-\_r_1rt\_ .node circle,#chatgpt-mermaid-\_r_1rt\_ .node ellipse,#chatgpt-mermaid-\_r_1rt\_ .node polygon,#chatgpt-mermaid-\_r_1rt\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .rough-node .label text,#chatgpt-mermaid-\_r_1rt\_ .node .label text,#chatgpt-mermaid-\_r_1rt\_ .image-shape .label,#chatgpt-mermaid-\_r_1rt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1rt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .rough-node .label,#chatgpt-mermaid-\_r_1rt\_ .node .label,#chatgpt-mermaid-\_r_1rt\_ .image-shape .label,#chatgpt-mermaid-\_r_1rt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1rt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1rt\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1rt\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1rt\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1rt\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1rt\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1rt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1rt\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1rt\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1rt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1rt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1rt\_ .icon-shape,#chatgpt-mermaid-\_r_1rt\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1rt\_ .icon-shape p,#chatgpt-mermaid-\_r_1rt\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1rt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1rt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1rt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1rt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1rt\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1rt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1rt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1rt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1rt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1rt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1rt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1rt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1rt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .node rect,#chatgpt-mermaid-\_r_1rt\_ .node circle,#chatgpt-mermaid-\_r_1rt\_ .node ellipse,#chatgpt-mermaid-\_r_1rt\_ .node polygon,#chatgpt-mermaid-\_r_1rt\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1rt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1rt\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1rt\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1rt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1rt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Product and engineeringrequirementsTechnical design andcontractsDevelopment step planningBounded coding taskImplementation and localverificationIndependent acceptancetestsRequirements satisfied?Report findings andremediateReview and authorizedacceptanceNoYes

### **Recommended integration**

| DevFlow responsibility | Engineering mechanism                             |
| ---------------------- | ------------------------------------------------- |
| Requirement definition | Explicit behavioral contracts                     |
| Technical design       | Interfaces and dependency boundaries              |
| Development planning   | Scoped changes and acceptance criteria            |
| Implementation         | Isolated Git branch or worktree where appropriate |
| Verification           | Deterministic positive and negative tests         |
| Review                 | Diff inspection and independent evidence          |
| Acceptance             | Traceable requirement-to-test results             |
| Context optimization   | Selectively loaded artifacts                      |

For CoreBase DevFlow, retain Deep Refactored V4 as the authoritative baseline. Additional internal simplification should be justified by dependency analysis and behavioral-equivalence evidence.

One practical principle is to distinguish the coding agent's implementation report from independently established verification results.

For example:

```
{
  "development_step": "M4-S01",
  "implementation_status": "reported_complete",
  "verification_status": "not_executed",
  "acceptance_status": "pending",
  "evidence": []
}
```

This is an illustrative record, not the actual status of M4-S01.

The three states describe different responsibilities. A coding agent's statement that a task is complete must not automatically establish acceptance.

No changes to either project are proposed or performed in this lesson.

## **33. Common production engineering anti-patterns**

| Anti-pattern                                             | Recommended design                              |
| -------------------------------------------------------- | ----------------------------------------------- |
| Use untyped dictionaries throughout the application      | Explicit contracts and runtime validation       |
| Block the event loop with synchronous I/O                | Async clients or appropriate isolated execution |
| Start unlimited concurrent operations                    | Bounded concurrency and admission control       |
| Create millions of waiting tasks behind a semaphore      | Bounded queue and worker pool                   |
| Give each dependency the full workflow timeout           | Propagate an overall deadline                   |
| Swallow cancellation exceptions                          | Preserve cancellation and cleanup semantics     |
| Assume cancellation reverses remote effects              | Reconcile authoritative outcomes                |
| Retry every exception                                    | Classify failure and retry safety               |
| Stack retries across several layers                      | Explicit retry ownership                        |
| Use a new business identifier after an uncertain timeout | Preserve operation identity                     |
| Create a new HTTP client per request unnecessarily       | Reuse appropriately scoped clients              |
| Commit credentials into source code                      | Approved secret management                      |
| Install arbitrary dependency versions in production      | Reviewed dependency locking                     |
| Let parallel agents edit the same working directory      | Isolated worktrees and task ownership           |
| Let the coding agent approve its own changes             | Independent verification and review             |
| Use model evaluation instead of deterministic tests      | Combine complementary verification mechanisms   |
| Claim production readiness from mock tests               | Clearly distinguish evidence levels             |
| Treat successful deployment as business success          | Verify operational and semantic quality         |

## **34. CCDV-P examination insights**

The following are instructional scenario mappings, not actual certification questions.

| Exam scenario                                                       | Correct engineering reasoning                          |
| ------------------------------------------------------------------- | ------------------------------------------------------ |
| Independent HTTP requests cause unnecessary sequential latency      | Use bounded asynchronous concurrency                   |
| An `async` function calls a blocking synchronous function           | Investigate event-loop blocking                        |
| One required dependency fails while sibling tasks are running       | Use appropriate structured cancellation                |
| An optional dependency becomes unavailable                          | Return explicit partial-context status if permitted    |
| Thousands of operations overwhelm a backend                         | Apply admission control, queues and concurrency limits |
| An application semaphore is expected to control requests per minute | Introduce a separate rate limiter                      |
| Several workers share a process-local counter                       | Establish the appropriate synchronization boundary     |
| A workflow exceeds its overall response objective                   | Propagate end-to-end deadlines                         |
| A payment request is cancelled after dispatch                       | Reconcile the authoritative transaction state          |
| HTTP 403 is repeatedly retried                                      | Investigate authorization rather than bypassing it     |
| HTTP 202 is interpreted as completed payment                        | Distinguish accepted processing from confirmed outcome |
| A model API failure causes 27 backend attempts                      | Eliminate unintended retry amplification               |
| Integration tests depend on live Claude for every assertion         | Inject deterministic test doubles                      |
| Test fixtures contain production customer data                      | Replace with approved synthetic or protected data      |
| An agent changes a test to make its implementation pass             | Apply independent review of verification changes       |
| Multiple agents overwrite each other's files                        | Isolate worktrees and coordinate merges                |
| Credentials appear in execution traces                              | Apply secret handling and telemetry minimization       |
| Local tests pass but production load is unverified                  | Perform representative operational verification        |
| Two environments have inconsistent dependency behavior              | Pin and verify dependencies                            |
| Model-generated output conforms to a type schema                    | Continue semantic and business validation              |

### **The professional engineering decision rule**

**Define the contract → isolate dependencies → constrain execution → validate every external boundary → classify failures → recover safely → independently verify → record evidence → release under governance.**

## **35. Technical references and verification boundaries**

| Official documentation                                                                                                 | Purpose                                           |
| ---------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------- |
| [Python asyncio — Coroutines and Tasks](https://docs.python.org/3.11/library/asyncio-task.html?utm_source=chatgpt.com) | Structured concurrency, timeouts and cancellation |
| [Python typing](https://docs.python.org/3/library/typing.html?utm_source=chatgpt.com)                                  | Type annotations and protocols                    |
| [HTTPX Async Support](https://www.python-httpx.org/async/?utm_source=chatgpt.com)                                      | Async HTTP integration                            |
| [HTTPX Timeouts](https://www.python-httpx.org/advanced/timeouts/?utm_source=chatgpt.com)                               | Transport timeout configuration                   |
| [HTTPX Resource Limits](https://www.python-httpx.org/advanced/resource-limits/?utm_source=chatgpt.com)                 | Connection-pool capacity                          |
| [pytest fixtures](https://docs.pytest.org/en/stable/how-to/fixtures.html?utm_source=chatgpt.com)                       | Reusable test environments                        |
| [pytest parametrization](https://docs.pytest.org/en/stable/how-to/parametrize.html?utm_source=chatgpt.com)             | Data-driven tests                                 |
| [Git worktree](https://git-scm.com/docs/git-worktree?utm_source=chatgpt.com)                                           | Multiple working directories                      |
| [Python packaging guide](https://packaging.python.org/en/latest/?utm_source=chatgpt.com)                               | Project and dependency management                 |
| [GitHub Actions documentation](https://docs.github.com/en/actions?utm_source=chatgpt.com)                              | Automated software delivery                       |
| [Claude Code documentation](https://code.claude.com/docs?utm_source=chatgpt.com)                                       | AI-assisted engineering integration               |

### **Verification status**

| Item                                           | Status           |
| ---------------------------------------------- | ---------------- |
| Bounded asynchronous collection implementation | Executed locally |
| Concurrency and ordering                       | Passed           |
| Timeout and cleanup                            | Passed           |
| Sibling cancellation                           | Passed           |
| Invalid budget validation                      | Passed           |
| Complete executed test suite                   | **8/8 passed**   |
| Live Claude API integration                    | Not executed     |
| Real HTTP integration                          | Not executed     |
| GitHub Actions workflow                        | Reference only   |
| Production load and distributed recovery       | Not verified     |

Python 3.11+ was selected as the baseline for the new teaching examples because it provides structured-concurrency primitives. The proposed repository structure, execution budgets, dependency choices and CI design are instructional decisions, not mandatory CCDV-P blueprint requirements.

# **Phase 0 — Developer Foundations Bridge completed**

We have now covered the four foundation lessons required by our learning roadmap.

**F0.1 — Python SDK and Messages API**

Model invocation, typed responses, streaming, usage and stop reasons.

**F0.2 — Tool Use and Agent Execution**

Tool contracts, authorization, execution loops and budgets.

**F0.3 — Claude Code and MCP Fundamentals**

Skills, hooks, permissions, configuration and external integrations.

**F0.4 — Engineering Baseline**

Async Python, HTTP, concurrency, Git, testing and CI/CD.

**Foundation bridge**

## **4/4 · 100%**

## **How the four foundation lessons connect**

## **CCDV-P overall learning progress**

**Overall curriculum**

## **4/54 · 7.4%**

Phase 0 — Developer Foundations

4/4

D1 — Advanced Agent Architecture

0/6

D2 — Production Integration

0/7

D3 — Observability

0/4

D4 — Advanced Debugging

0/3

D5 — Evaluation Engineering

0/5

D6 — Cost and Latency

0/4

D7 — Runtime Security

0/5

D8 — Agent Fleet Operations

0/6

Integrated Engineering Labs

0/8

Production Capstones

0/2

Progress represents completed lesson walkthroughs, not independently demonstrated proficiency or certification readiness.
