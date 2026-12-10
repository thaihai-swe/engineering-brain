---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 2.2 — Timeouts, Retries, Circuit Breakers and Recovery**

**CCDV-P · Domain 2 — Production Integration, Reliability and Knowledge Grounding · Lesson 12/54**

**Core principle:** A production agent must assume that external dependencies can fail. Its execution architecture must contain those failures, recover safely where possible, preserve business integrity and communicate uncertainty when recovery is impossible.

A reliable agent is not one that never encounters errors. It is one that behaves correctly when errors occur.

In Lesson 2.1, we established production tool contracts, input/output validation, integration adapters and independent authorization. In this lesson, we build the resilience mechanisms that allow those integrations to operate reliably under real production conditions.

## **1. Lesson objectives**

| Competency             | Engineering outcome                                                    |
| ---------------------- | ---------------------------------------------------------------------- |
| Failure classification | Distinguish transient, permanent and ambiguous failures                |
| Timeout management     | Bound dependency and overall execution duration                        |
| Deadline propagation   | Prevent individual operations from exceeding the remaining time budget |
| Retry policies         | Recover from eligible transient failures                               |
| Exponential backoff    | Reduce pressure on recovering services                                 |
| Jitter                 | Prevent synchronized retry storms                                      |
| Circuit breakers       | Protect applications from repeatedly failing dependencies              |
| Bulkhead isolation     | Contain failures within individual resource pools                      |
| Safe fallback          | Preserve acceptable functionality during dependency failures           |
| Idempotency            | Prevent duplicate external business effects                            |
| Reconciliation         | Resolve uncertain operation outcomes                                   |
| Fault injection        | Independently verify resilience behavior                               |
| Observability          | Diagnose failure patterns and recovery effectiveness                   |

Our primary scenario remains the enterprise banking refund assistant.

## **2. The fundamental production reliability problem**

Consider an employee asking:

> Investigate refund R-101, retrieve the applicable policy and explain why the refund remains pending.

The agent depends on several services.

The policy service remains operational, the refund service becomes slow, and Claude encounters a temporary capacity restriction.

An unreliable implementation might repeatedly restart the entire investigation.

A professional implementation should instead preserve completed work, identify which dependency failed, determine whether recovery is safe, and continue only within the remaining execution budget.

### **Why ordinary exception handling is insufficient**

```
try:    result = call_service()except Exception:    result = call_service()
```

This implementation cannot distinguish:

- An invalid request from a temporarily unavailable service.
- An unauthorized operation from a rate-limited operation.
- A failed financial transaction from one that succeeded but lost its response.
- A recoverable failure from an exhausted execution budget.

Resilience requires explicit failure semantics, not simply catching exceptions and trying again.

## **3. The resilience engineering toolbox**

| Mechanism           | Primary responsibility                               |
| ------------------- | ---------------------------------------------------- |
| Timeout             | Stop waiting indefinitely                            |
| Retry               | Repeat an eligible failed attempt                    |
| Backoff             | Introduce increasing delays between retries          |
| Jitter              | Randomize retry delays                               |
| Circuit breaker     | Stop calling a dependency that is repeatedly failing |
| Bulkhead            | Isolate resource consumption and failure propagation |
| Rate limiter        | Control request admission                            |
| Fallback            | Provide an acceptable alternative                    |
| Idempotency         | Prevent repeated logical effects                     |
| Reconciliation      | Determine authoritative external outcomes            |
| Checkpoint recovery | Restore interrupted execution progress               |

These mechanisms complement one another. They are not interchangeable.

For example, a circuit breaker does not make financial operations idempotent, and a retry does not resolve an ambiguous payment outcome.

# **Part I — Failure Classification and Timeouts**

## **4. Understanding failure classification**

Before deciding how to recover, the application must determine what kind of failure occurred.

There are four particularly important categories.

| Failure category          | Meaning                                              | Example                  | Recovery strategy         |
| ------------------------- | ---------------------------------------------------- | ------------------------ | ------------------------- |
| Transient                 | Temporary condition that may resolve                 | Brief service overload   | Bounded retry             |
| Permanent until corrected | Repeating the same request will not resolve it       | Invalid input schema     | Correct the request       |
| Business failure          | Operation is incompatible with business state        | Refund already completed | Refresh state or escalate |
| Ambiguous outcome         | Cannot establish whether an external effect occurred | Payment response lost    | Reconcile                 |

A transient failure is not automatically safe to retry. The operation must also have suitable retry semantics.

### **Failure classification decision tree**

\#chatgpt-mermaid-\_r_4hj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4hj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4hj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4hj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4hj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4hj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4hj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4hj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4hj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4hj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4hj\_ p{margin:0;}#chatgpt-mermaid-\_r_4hj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4hj\_ .label text,#chatgpt-mermaid-\_r_4hj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ .node rect,#chatgpt-mermaid-\_r_4hj\_ .node circle,#chatgpt-mermaid-\_r_4hj\_ .node ellipse,#chatgpt-mermaid-\_r_4hj\_ .node polygon,#chatgpt-mermaid-\_r_4hj\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .rough-node .label text,#chatgpt-mermaid-\_r_4hj\_ .node .label text,#chatgpt-mermaid-\_r_4hj\_ .image-shape .label,#chatgpt-mermaid-\_r_4hj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4hj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .rough-node .label,#chatgpt-mermaid-\_r_4hj\_ .node .label,#chatgpt-mermaid-\_r_4hj\_ .image-shape .label,#chatgpt-mermaid-\_r_4hj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4hj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4hj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4hj\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4hj\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4hj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4hj\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4hj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4hj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4hj\_ .icon-shape,#chatgpt-mermaid-\_r_4hj\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4hj\_ .icon-shape p,#chatgpt-mermaid-\_r_4hj\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4hj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4hj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4hj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4hj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4hj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4hj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4hj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4hj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4hj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4hj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4hj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4hj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4hj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4hj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .node rect,#chatgpt-mermaid-\_r_4hj\_ .node circle,#chatgpt-mermaid-\_r_4hj\_ .node ellipse,#chatgpt-mermaid-\_r_4hj\_ .node polygon,#chatgpt-mermaid-\_r_4hj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4hj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4hj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4hj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4hj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Dependency failureCould an external effect haveoccurred?Reconcile or verifiedidempotent replayFailure likely transient?Correct request, deny orescalateRetry budget and deadlineremain?Safe fallback or terminateCircuit permits execution?Wait according to retry policyRetry eligible operationYes or uncertainNoNoYesNoYesNoYes

This decision tree should be implemented as application policy rather than delegated entirely to the model.

## **5. Claude API error classification**

Claude's API exposes HTTP status codes and structured errors. The Python SDK translates many of these into typed exceptions.

The important distinction is between failures caused by the request itself, access restrictions, capacity limits and temporary provider problems.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



| HTTP status | Typical meaning              | Recommended application behavior            |
| ----------- | ---------------------------- | ------------------------------------------- |
| 400         | Invalid request              | Correct request                             |
| 401         | Authentication failure       | Verify credentials                          |
| 403         | Permission failure           | Deny or establish legitimate authority      |
| 404         | Resource not found           | Verify configuration or resource            |
| 408         | Request timeout              | Consider safe bounded retry                 |
| 409         | Conflict                     | Interpret conflict semantics                |
| 413         | Request too large            | Reduce request size                         |
| 429         | Rate or spending restriction | Inspect error details and retry eligibility |
| 500         | Server error                 | Consider bounded retry                      |
| 502         | Gateway failure              | Consider bounded retry                      |
| 503         | Service unavailable          | Consider bounded retry                      |
| 504         | Gateway timeout              | Consider bounded retry                      |
| 529         | Claude API overloaded        | Apply controlled recovery                   |

The recovery column represents recommended engineering behavior, not a guarantee that every occurrence of a given HTTP status is retryable.

### **429 versus 529**

| 429 — Rate limit                                                        | 529 — Overloaded                                     |
| ----------------------------------------------------------------------- | ---------------------------------------------------- |
| Caller or account is subject to a restriction                           | Provider is experiencing temporary overload          |
| May require reduced request or token throughput                         | May require temporary load reduction or fallback     |
| May include a `retry-after` header                                      | Controlled backoff may be appropriate                |
| Can also represent a spending restriction that will not resolve quickly | Typically associated with temporary service capacity |

A spending-cap-related 429 should not be treated as an ordinary short-duration rate limit. Inspect the structured error and applicable headers.

We will explore admission control, token throughput and rate-limit management in Lesson 2.3.

## **6. Transport errors versus model-level outcomes**

Not all unsuccessful agent executions are HTTP errors.

The Claude API can return a successful HTTP response containing a model-level stop condition.

| Situation                              | Layer               | Recovery                             |
| -------------------------------------- | ------------------- | ------------------------------------ |
| Network connection fails               | Transport           | Eligible retry                       |
| API returns HTTP 529                   | Provider            | Controlled retry or fallback         |
| Output reaches `max_tokens`            | Model generation    | Continue or adjust generation budget |
| Model refuses a request                | Model behavior      | Respect the applicable restriction   |
| Model requests a tool                  | Agent protocol      | Execute authorized tool workflow     |
| Model generates unsupported conclusion | Business validation | Reject, correct or escalate          |
| Required dependency unavailable        | Integration         | Apply dependency-specific recovery   |

A model refusal should not be treated as a transient server fault and repeatedly retried in an attempt to bypass safeguards.

Similarly, increasing `max_tokens` addresses a generation limitation, not a failed enterprise API.

Correct failure classification requires identifying the layer where the failure occurred.

## **7. Timeout engineering — first principles**

A timeout establishes how long an application is willing to wait for an operation.

Without appropriate timeouts, a slow dependency can consume resources indefinitely.

However, there are several different kinds of timeouts.

| Timeout type       | Meaning                                           |
| ------------------ | ------------------------------------------------- |
| Connection timeout | Maximum wait to establish a connection            |
| Pool timeout       | Maximum wait to acquire a connection from a pool  |
| Write timeout      | Maximum permitted wait while sending request data |
| Read timeout       | Maximum permitted wait for response data          |
| Attempt timeout    | Maximum elapsed time for an entire attempt        |
| Tool deadline      | Maximum permitted duration for a tool invocation  |
| Run deadline       | Maximum elapsed duration for the agent objective  |
| Business expiry    | Maximum validity period of a proposed action      |

Transport-level timeouts are often inactivity or phase-specific limits. They are not necessarily a hard upper bound on total elapsed request duration.

### **Example**

Suppose the application configures a ten-second read timeout.

A streaming connection might receive some data every five seconds and remain active for several minutes.

The read timeout may never trigger, even though the total operation exceeds ten seconds.

Therefore, an agent with a strict ten-second business deadline also needs an independently enforced overall deadline.

## **8. Deadline propagation**

Every operation should receive an appropriate portion of the remaining execution budget.

Consider a banking investigation with a ten-second overall deadline.

**Illustrative execution budget**

Auth

Plan

Tools

Answer

Reserve

Authentication

**1 s**

Model planning

**2 s**

Tool execution

**4 s**

Final generation

**2 s**

Safety reserve

**1 s**

Hypothetical budget allocation, not measured production latency.

If authentication and planning consume five seconds instead of three, the agent must adjust subsequent activity.

The remaining deadline must not be ignored merely because the tool has its own configured timeout.

\\[ T\_{\text{attempt}} = \min(T\_{\text{configured}},T\_{\text{remaining}}-T\_{\text{reserve}}) \\]

If the available execution time is zero or negative, the runtime should not start another attempt.

### **Interactive deadline simulator**

Overall deadline**10 s**

Elapsed execution**5 s**

Configured attempt timeout**4 s**

Reserved continuation time**2 s**

Available tool time

# **3 s**

Effective attempt limit

# **3 s**

**Attempt may proceed within the effective limit**

Eligibility still depends on authorization, retry policy, circuit state and business preconditions.

## **9. Monotonic clocks and cancellation**

Use a monotonic clock when measuring elapsed time inside a running process.

```
import timedeadline = time.monotonic() + 10.0def remaining_seconds():    return max(        0.0,        deadline - time.monotonic()    )
```

Unlike a wall clock, a monotonic clock is suitable for measuring elapsed intervals without being affected by ordinary calendar-clock adjustments.

For Python 3.11 and later, an asynchronous operation can be bounded using `asyncio.timeout()`.

```
import asyncioasync def call_with_deadline(operation, seconds):    async with asyncio.timeout(seconds):        return await operation()
```

This provides cooperative cancellation of the waiting coroutine.

It does not guarantee that an external server stops processing a request that has already been dispatched.

Nor does it guarantee immediate termination of arbitrary synchronous or non-cooperative code.

**Local cancellation and remote business cancellation are separate contracts.**

# **Part II — Retry Engineering**

## **10. Understanding retry policies**

A retry is another attempt to perform the same logical operation after a failure.

A well-defined retry policy answers six questions.

| Policy component    | Engineering question                                  |
| ------------------- | ----------------------------------------------------- |
| Eligibility         | Which failures may be retried?                        |
| Attempt limit       | How many total attempts are allowed?                  |
| Delay strategy      | How long should the runtime wait?                     |
| Deadline            | Is sufficient execution time available?               |
| Operation safety    | Can repeating this operation create unwanted effects? |
| Exhaustion behavior | What happens when recovery fails?                     |

### **Example retry contract**

```
retry_policy:
  max_attempts: 3

  retryable_errors:
    - DEPENDENCY_TIMEOUT
    - DEPENDENCY_UNAVAILABLE
    - TEMPORARY_RATE_LIMIT

  backoff:
    strategy: exponential_full_jitter
    initial_delay_ms: 250
    maximum_delay_ms: 4000

  respect_retry_after: true
  respect_run_deadline: true

  operation_requirements:
    - read_only_or_verified_idempotent

  on_exhaustion:
    action: safe_fallback_or_escalation
```

This is an instructional application configuration, not an official Claude SDK schema.

### **Attempts versus retries**

These terms are easy to confuse.

| Configuration                    | Total possible attempts |
| -------------------------------- | ----------------------- |
| One initial attempt, no retries  | 1                       |
| One initial attempt, one retry   | 2                       |
| One initial attempt, two retries | 3                       |
| `max_attempts = 3`               | 3                       |
| `max_retries = 3`                | 4                       |

Use unambiguous names when defining runtime policies.

## **11. Immediate, fixed and exponential retry delays**

There are several ways to schedule retries.

### **Immediate retry**

The application repeats the request immediately.

```
Attempt 1 → Fail
Attempt 2 → Fail
Attempt 3 → Fail
```

This may be appropriate for narrowly defined, quickly recoverable local failures.

It is generally unsuitable for overloaded remote services.

### **Fixed delay**

The runtime waits for the same interval after each failure.

```
Attempt 1 → Fail → Wait 1 second
Attempt 2 → Fail → Wait 1 second
Attempt 3
```

This is simple but may repeatedly send traffic at an unsuitable rate.

### **Exponential backoff**

The runtime increases the maximum delay after successive failures.

\\[ d_n=\min(d\_{\max},d_0 \times 2^n) \\]

Where:

- \\(d_0\\) is the initial retry delay.
- \\(n\\) starts at zero for the first retry.
- \\(d\_{\max}\\) is the maximum delay.

### **Example**

With an initial delay of 250 milliseconds and a maximum delay of four seconds:

Fixed delay

Exponential delay

0 ms1.5K ms3K ms4.5K ms123456

Exponential backoff gives a struggling dependency more time to recover.

However, exponential backoff alone does not prevent many clients from retrying simultaneously.

That is why jitter is important.

## **12. Jitter — preventing synchronized retries**

Imagine that 100 agent executions encounter a dependency failure at approximately the same time.

If every agent uses an identical retry delay, they may all retry together.

This produces another concentrated burst of traffic precisely when the dependency is trying to recover.

**Without jitter**

**With jitter**

Conceptual timing comparison, not measured traffic.

### **Common jitter strategies**

| Strategy            | Delay calculation                                                 |
| ------------------- | ----------------------------------------------------------------- |
| No jitter           | Use the calculated backoff directly                               |
| Full jitter         | Random value between zero and the calculated maximum              |
| Equal jitter        | Half the calculated delay plus a random portion of the other half |
| Decorrelated jitter | Calculate the next delay partly from the previous delay           |

For full jitter:

\\[ d_n \sim U(0,\min(d\_{\max},d_0 2^n)) \\]

In Python:

```
import randomdef full_jitter(retry_index):    cap = min(        4.0,        0.25 * 2 ** retry_index    )    return random.uniform(0, cap)
```

AWS's resilience guidance explains why bounded retries, backoff and jitter are important when many clients share overloaded services.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://builder.aws.com\&sz=32)

AWS Builder Center



Jitter reduces correlated retry traffic. It does not replace rate limiting, admission control or overall retry budgets.

## **13. Interactive backoff simulator**

Initial delay (ms)**250**

Maximum delay (ms)**4,000**

Number of retries**4**

No jitterFull jitterEqual jitter

Retry 1

**0–250 ms**

Retry 2

**0–500 ms**

Retry 3

**0–1000 ms**

Retry 4

**0–2000 ms**

Expected total waiting

# **1.88 s**

Maximum total waiting

# **3.75 s**

Expected values assume uniform random jitter. Excludes actual request execution time and server-specified delays.

The production runtime must compare each scheduled delay against the remaining overall deadline.

A retry that cannot finish within the available time should not be dispatched merely because its attempt count remains below the limit.

## **14. Respecting server-provided retry guidance**

A dependency may explicitly communicate when the client should retry.

For HTTP integrations, this is commonly represented by the `Retry-After` header.

For example:

```
HTTP/1.1 429 Too Many Requests
Retry-After: 12
```

This indicates a delay of 12 seconds before retrying.

The standard header can also contain an HTTP date rather than a numeric delay.

### **Appropriate application behavior**

Suppose the server requests a 12-second delay, but the agent has only five seconds remaining.

The correct response is not to sleep for 12 seconds and violate the deadline.

It is to stop the current retry sequence and apply an appropriate fallback, deferred-processing or escalation policy.

The same applies if a server explicitly indicates that a request should not be retried.

### **Retry scheduling precedence**

| Condition                                  | Runtime behavior                    |
| ------------------------------------------ | ----------------------------------- |
| Operation is not safe to retry             | Do not retry                        |
| Failure is permanently nonretryable        | Do not retry                        |
| Server explicitly prohibits retry          | Do not retry                        |
| Attempt budget exhausted                   | Do not retry                        |
| Requested delay exceeds remaining deadline | Stop or defer                       |
| Valid retry guidance available             | Respect it                          |
| No guidance available                      | Apply configured backoff and jitter |

For an eligible retry, a custom scheduler may treat the server's requested delay as a minimum and add appropriate jitter, provided the resulting schedule remains within the deadline.

## **15. Retry amplification — the hidden distributed-system problem**

Production applications often contain several layers that can independently retry.

Consider the following architecture:

\#chatgpt-mermaid-\_r_4lh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4lh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4lh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4lh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4lh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4lh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4lh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4lh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4lh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4lh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4lh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4lh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4lh\_ p{margin:0;}#chatgpt-mermaid-\_r_4lh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4lh\_ .label text,#chatgpt-mermaid-\_r_4lh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ .node rect,#chatgpt-mermaid-\_r_4lh\_ .node circle,#chatgpt-mermaid-\_r_4lh\_ .node ellipse,#chatgpt-mermaid-\_r_4lh\_ .node polygon,#chatgpt-mermaid-\_r_4lh\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .rough-node .label text,#chatgpt-mermaid-\_r_4lh\_ .node .label text,#chatgpt-mermaid-\_r_4lh\_ .image-shape .label,#chatgpt-mermaid-\_r_4lh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4lh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .rough-node .label,#chatgpt-mermaid-\_r_4lh\_ .node .label,#chatgpt-mermaid-\_r_4lh\_ .image-shape .label,#chatgpt-mermaid-\_r_4lh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4lh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4lh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4lh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4lh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4lh\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4lh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4lh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4lh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4lh\_ .icon-shape,#chatgpt-mermaid-\_r_4lh\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4lh\_ .icon-shape p,#chatgpt-mermaid-\_r_4lh\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4lh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4lh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4lh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4lh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4lh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4lh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4lh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4lh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .node rect,#chatgpt-mermaid-\_r_4lh\_ .node circle,#chatgpt-mermaid-\_r_4lh\_ .node ellipse,#chatgpt-mermaid-\_r_4lh\_ .node polygon,#chatgpt-mermaid-\_r_4lh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4lh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4lh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4lh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4lh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Agent execution retryClaude SDK retryIntegration gateway retryTool adapter retryBackend client retryDatabase or external service

Suppose each of five layers allows three total attempts.

The theoretical worst-case number of bottom-layer attempts is:

\\[ 3^5=243 \\]

A single logical request could therefore create as many as 243 downstream attempts under the assumed nested failure pattern.

This is an illustrative worst-case bound, not a prediction that every request will exhibit this behavior.

AWS uses this type of example to demonstrate the danger of independently configured retries at multiple service layers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://builder.aws.com\&sz=32)

AWS Builder Center



### **Interactive retry amplification calculator**

Independently retrying layers**5**

Total attempts per layer**3**

Original logical requests**100**

Worst-case amplification

# **243×**

Potential downstream attempts

# **24,300**

Layer 1

**3 attempts**

Layer 2

**9 attempts**

Layer 3

**27 attempts**

Layer 4

**81 attempts**

Layer 5

**243 attempts**

Assumes every outer attempt triggers a complete inner retry sequence. Actual traffic depends on failures and retry coordination.

### **Recommended architecture — explicit retry ownership**

Assign retry responsibility deliberately.

| Layer                | Recommended responsibility                                 |
| -------------------- | ---------------------------------------------------------- |
| Agent runtime        | Overall deadline, aggregate budgets and recovery decisions |
| Provider adapter     | Approved model-request retry policy                        |
| Tool adapter         | Operation-specific transport recovery                      |
| External backend     | Transaction consistency and internal resilience            |
| Business application | Escalation and reconciliation                              |

It is not always necessary to disable every lower-level retry.

However, all layers must participate in a coherent policy, with bounded combined consumption.

**Independent retry policies can multiply load. Coordinated retry policies contain it.**

## **16. Claude Python SDK — built-in retries and timeouts**

This is an important implementation detail for professional Claude developers.

The current Python SDK documentation establishes the following defaults.

| SDK setting                    | Default behavior                                                      |
| ------------------------------ | --------------------------------------------------------------------- |
| `max_retries`                  | 2 additional attempts                                                 |
| Total possible attempts        | 3                                                                     |
| Default request timeout        | 10 minutes                                                            |
| Automatically retried failures | Connection errors, timeouts, selected 4xx responses and server errors |
| Timeout exception              | `anthropic.APITimeoutError`                                           |

The SDK also supports server-provided retry guidance through applicable response headers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Option A — SDK-owned retries**

```
from anthropic import Anthropicclient = Anthropic(    max_retries=2,    timeout=20.0)
```

The SDK manages eligible retries.

This is a reasonable starting point for a simple application without its own centralized retry controller.

### **Option B — Application-owned retries**

```
from anthropic import AsyncAnthropicclient = AsyncAnthropic(    max_retries=0,    timeout=20.0)
```

The application disables automatic SDK retries and implements its own bounded policy.

This is useful when a larger agent runtime must coordinate model requests, tools, deadlines, retry budgets and circuit breakers.

### **Why this distinction matters**

Suppose your harness allows three attempts for each model invocation.

If the SDK also allows three attempts internally, your runtime could make up to nine HTTP attempts for that one logical invocation.

Your actual cost, latency and capacity consumption could therefore be considerably higher than the harness-level counters suggest.

For Universal Agent Harness, retry ownership should be explicit in the provider-adapter contract.

# **Part III — Circuit Breakers and Failure Isolation**

## **17. Circuit breakers — first principles**

Retries assume that a dependency may recover if given another opportunity.

Circuit breakers address a different situation: a dependency is failing repeatedly, and continuing to call it is likely to waste resources or worsen the outage.

Consider a refund API that normally responds within 300 milliseconds but has become unavailable.

Without a circuit breaker, every new investigation may wait for a timeout, retry several times and occupy application resources throughout the process.

With a circuit breaker, the runtime can temporarily reject calls to the unhealthy service without attempting remote execution.

### **The three circuit-breaker states**

| State     | Behavior                                           |
| --------- | -------------------------------------------------- |
| Closed    | Allow ordinary calls and observe failures          |
| Open      | Reject new calls without contacting the dependency |
| Half-open | Permit a bounded number of recovery probes         |

When recovery probes succeed according to the configured policy, the circuit closes. When they fail, the circuit reopens.

This is the conventional circuit-breaker pattern described in Microsoft's architecture guidance.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The breaker does not repair the dependency. It protects the calling application while the dependency recovers.

## **18. Circuit-breaker configuration**

A production circuit breaker needs more than a Boolean flag.

| Parameter              | Purpose                                           |
| ---------------------- | ------------------------------------------------- |
| Failure threshold      | Determine when to open                            |
| Observation window     | Define the relevant period of health observations |
| Minimum sample size    | Avoid overreacting to very small samples          |
| Failure-rate threshold | Detect sustained degradation                      |
| Slow-call threshold    | Detect dependencies responding too slowly         |
| Open duration          | Determine when recovery probing becomes eligible  |
| Half-open concurrency  | Limit the number of simultaneous probes           |
| Recovery threshold     | Determine when normal traffic can resume          |

### **Two threshold strategies**

**Consecutive failure threshold:** Open after a defined number of consecutive eligible failures. This is simple and useful for small systems.

**Rolling failure-rate threshold:** Open when the proportion of failures exceeds a configured threshold within an observation window, after a minimum sample size has been reached.

For example, a proposed production policy might specify a 50% failure rate across at least 20 observations within 30 seconds.

Those values are illustrative. Real thresholds should be derived from dependency behavior, traffic patterns and service objectives.

### **Which failures should count?**

| Failure                        | Usually count toward dependency health? |
| ------------------------------ | --------------------------------------- |
| Connection failure             | Yes                                     |
| Dependency timeout             | Yes                                     |
| Service unavailable            | Yes                                     |
| Provider overload              | Often, with appropriate scope           |
| Invalid caller input           | No                                      |
| Unauthorized user request      | No                                      |
| Refund already completed       | No                                      |
| Model refusal                  | No                                      |
| Tenant-specific quota exceeded | Not toward a global dependency breaker  |

If a user submits ten invalid refund identifiers, the refund service should not be marked unhealthy merely because those requests were rejected.

## **19. Interactive circuit-breaker simulator**

Consecutive failure threshold**3**

**CLOSED**

Current state

OPEN

HALF-OPEN

Failures

# **0**

Dispatched

# **0**

Blocked

# **0**

Simulate failure

Simulate success

Advance cooldown

**Circuit initialized**

Reset simulationSequential instructional state machine. A distributed implementation must independently coordinate concurrent recovery probes.

To understand the full lifecycle, simulate three consecutive failures, then another request while the circuit is open. Advance the cooldown and simulate either a successful or failed recovery probe.

Notice that the open circuit does not contact the dependency at all.

## **20. Circuit-breaker scope**

A common mistake is implementing one global circuit breaker for the entire agent application.

Suppose the refund API becomes unavailable, while policy retrieval and Claude remain healthy.

A global breaker might unnecessarily disable every capability.

A better starting point is a breaker associated with an appropriate dependency failure domain.

\#chatgpt-mermaid-\_r_4nf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4nf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4nf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4nf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4nf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4nf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4nf\_ p{margin:0;}#chatgpt-mermaid-\_r_4nf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4nf\_ .label text,#chatgpt-mermaid-\_r_4nf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ .node rect,#chatgpt-mermaid-\_r_4nf\_ .node circle,#chatgpt-mermaid-\_r_4nf\_ .node ellipse,#chatgpt-mermaid-\_r_4nf\_ .node polygon,#chatgpt-mermaid-\_r_4nf\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .rough-node .label text,#chatgpt-mermaid-\_r_4nf\_ .node .label text,#chatgpt-mermaid-\_r_4nf\_ .image-shape .label,#chatgpt-mermaid-\_r_4nf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4nf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .rough-node .label,#chatgpt-mermaid-\_r_4nf\_ .node .label,#chatgpt-mermaid-\_r_4nf\_ .image-shape .label,#chatgpt-mermaid-\_r_4nf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4nf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4nf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4nf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4nf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4nf\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4nf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4nf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4nf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4nf\_ .icon-shape,#chatgpt-mermaid-\_r_4nf\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4nf\_ .icon-shape p,#chatgpt-mermaid-\_r_4nf\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4nf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4nf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4nf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4nf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4nf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4nf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4nf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4nf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .node rect,#chatgpt-mermaid-\_r_4nf\_ .node circle,#chatgpt-mermaid-\_r_4nf\_ .node ellipse,#chatgpt-mermaid-\_r_4nf\_ .node polygon,#chatgpt-mermaid-\_r_4nf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4nf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4nf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4nf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4nf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Agent executionClaude provider breakerRefund API breakerPolicy API breakerModel serviceRefund backendPolicy repository

Possible breaker scopes include a provider endpoint, region, service, API operation or tenant-specific dependency.

The correct key depends on the actual failure boundary.

Too broad a breaker creates unnecessary outages. Too narrow a breaker may fail to detect shared dependency degradation and can consume excessive runtime state.

## **21. Bulkhead isolation**

The bulkhead pattern isolates resource pools so that one dependency's failure cannot exhaust the resources needed by unrelated operations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The name comes from compartments within a ship: damage to one compartment should not automatically flood every other compartment.

### **Without bulkheads**

Imagine a shared connection or execution pool with 20 available slots.

A slow refund service occupies all 20 slots.

Healthy policy requests cannot execute because the shared capacity is exhausted.

### **With bulkheads**

**Shared resource pool**

All 20 illustrative slots occupied by stalled refund calls.

**Isolated resource pools**

**Refund API**

8/8 occupied

**Policy retrieval**

2/6 occupied

**Other operations**

1/6 occupied

Hypothetical allocation. The stalled refund service cannot consume the slots reserved for healthy dependencies.

### **Python concurrency isolation**

```
import asynciorefund_pool = asyncio.Semaphore(8)policy_pool = asyncio.Semaphore(6)async def lookup_refund(request):    async with refund_pool:        return await refund_backend(request)async def lookup_policy(request):    async with policy_pool:        return await policy_backend(request)
```

This demonstrates independent coroutine concurrency limits within one process.

It does not establish separate network connection pools, distributed quotas or bounded queues.

A production implementation may require all of those controls.

### **Bulkhead versus circuit breaker**

| Bulkhead                                   | Circuit breaker                                    |
| ------------------------------------------ | -------------------------------------------------- |
| Controls resource isolation                | Controls dependency-health admission               |
| Limits concurrent resource consumption     | Rejects calls to an unhealthy dependency           |
| Can operate while all services are healthy | Opens when configured failure criteria are reached |
| Prevents resource starvation               | Prevents repetitive failing execution              |

Together they address complementary failure modes.

## **22. Combining resilience mechanisms**

A possible execution pipeline is:

\#chatgpt-mermaid-\_r_4q0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4q0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4q0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4q0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4q0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4q0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4q0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4q0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4q0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4q0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4q0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4q0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4q0\_ p{margin:0;}#chatgpt-mermaid-\_r_4q0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4q0\_ .label text,#chatgpt-mermaid-\_r_4q0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ .node rect,#chatgpt-mermaid-\_r_4q0\_ .node circle,#chatgpt-mermaid-\_r_4q0\_ .node ellipse,#chatgpt-mermaid-\_r_4q0\_ .node polygon,#chatgpt-mermaid-\_r_4q0\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .rough-node .label text,#chatgpt-mermaid-\_r_4q0\_ .node .label text,#chatgpt-mermaid-\_r_4q0\_ .image-shape .label,#chatgpt-mermaid-\_r_4q0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4q0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .rough-node .label,#chatgpt-mermaid-\_r_4q0\_ .node .label,#chatgpt-mermaid-\_r_4q0\_ .image-shape .label,#chatgpt-mermaid-\_r_4q0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4q0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4q0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4q0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4q0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4q0\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4q0\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4q0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4q0\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4q0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4q0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4q0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4q0\_ .icon-shape,#chatgpt-mermaid-\_r_4q0\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4q0\_ .icon-shape p,#chatgpt-mermaid-\_r_4q0\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4q0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4q0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4q0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4q0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4q0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4q0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4q0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4q0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4q0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4q0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4q0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4q0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4q0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4q0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4q0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4q0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .node rect,#chatgpt-mermaid-\_r_4q0\_ .node circle,#chatgpt-mermaid-\_r_4q0\_ .node ellipse,#chatgpt-mermaid-\_r_4q0\_ .node polygon,#chatgpt-mermaid-\_r_4q0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4q0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4q0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4q0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4q0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4q0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authorized logical operationOverall deadline and retrybudgetRetry schedulerCircuit permits attempt?Safe fallback or escalationAcquire bounded resourcecapacityApply attempt timeoutInvoke dependencyValidate resultOutcomeRecord resultClassify and update healthEligible retry remains?NoYesSuccessFailureYesNo

The policy gate should also revalidate current authority before dispatching an attempt where necessary.

There is no universally correct ordering for every resilience wrapper.

For example, some designs hold a concurrency slot for the complete logical request, while others hold it only during each attempt.

Holding a slot across backoff can limit aggregate outstanding work but also reduce utilization. Releasing it during backoff improves utilization but requires additional queue and admission controls.

Similarly, placing a breaker inside the retry controller lets it observe individual attempts, while placing it outside can make it observe final logical-call outcomes.

These choices should be explicit.

# **Part IV — Safe Fallback and Recovery**

## **23. Fallback — maintaining acceptable functionality**

A fallback is an alternative execution path used when the preferred path becomes unavailable.

The objective is not necessarily to preserve every feature. It is to preserve an explicitly acceptable level of functionality without compromising correctness or security.

Consider the banking assistant when its refund API becomes unavailable.

| Fallback option                                                     | Assessment                                            |
| ------------------------------------------------------------------- | ----------------------------------------------------- |
| Retrieve current refund status from an approved replica             | Acceptable if consistency requirements are satisfied  |
| Retrieve the last known status from an authorized cache             | Acceptable only with appropriate freshness disclosure |
| Explain the general refund policy without confirming current status | Acceptable degraded functionality                     |
| Ask a human employee to investigate                                 | Appropriate escalation                                |
| Generate a plausible refund status from model knowledge             | Unacceptable                                          |
| Bypass resource authorization using another service                 | Unacceptable                                          |

### **Fallback architecture**

\#chatgpt-mermaid-\_r_4qt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4qt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4qt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4qt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4qt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4qt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4qt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4qt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4qt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4qt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4qt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4qt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4qt\_ p{margin:0;}#chatgpt-mermaid-\_r_4qt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4qt\_ .label text,#chatgpt-mermaid-\_r_4qt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ .node rect,#chatgpt-mermaid-\_r_4qt\_ .node circle,#chatgpt-mermaid-\_r_4qt\_ .node ellipse,#chatgpt-mermaid-\_r_4qt\_ .node polygon,#chatgpt-mermaid-\_r_4qt\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .rough-node .label text,#chatgpt-mermaid-\_r_4qt\_ .node .label text,#chatgpt-mermaid-\_r_4qt\_ .image-shape .label,#chatgpt-mermaid-\_r_4qt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4qt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .rough-node .label,#chatgpt-mermaid-\_r_4qt\_ .node .label,#chatgpt-mermaid-\_r_4qt\_ .image-shape .label,#chatgpt-mermaid-\_r_4qt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4qt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4qt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4qt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4qt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4qt\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4qt\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4qt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4qt\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4qt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4qt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4qt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4qt\_ .icon-shape,#chatgpt-mermaid-\_r_4qt\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4qt\_ .icon-shape p,#chatgpt-mermaid-\_r_4qt\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4qt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4qt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4qt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4qt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4qt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4qt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4qt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4qt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4qt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4qt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4qt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4qt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .node rect,#chatgpt-mermaid-\_r_4qt\_ .node circle,#chatgpt-mermaid-\_r_4qt\_ .node ellipse,#chatgpt-mermaid-\_r_4qt\_ .node polygon,#chatgpt-mermaid-\_r_4qt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4qt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4qt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4qt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4qt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4qt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Preferred integrationAvailable and valid?Return authoritative resultApproved alternate sourceavailable?Validate scope and freshnessMeets acceptancerequirements?Return qualified resultDegraded responseHuman interventionrequired?EscalateExplain limitationYesNoYesYesNoNoYesNo

A fallback must have its own acceptance contract.

Simply obtaining a response from another source does not establish that the response is sufficiently accurate or current.

## **24. Graceful degradation**

Graceful degradation means intentionally reducing functionality while continuing to provide safe and useful service.

Suppose the banking assistant has three capabilities:

| Capability                      | Dependency health |
| ------------------------------- | ----------------- |
| Explain refund policy           | Available         |
| Retrieve current refund status  | Unavailable       |
| Investigate transaction history | Available         |

A graceful response could be:

> According to the applicable refund policy, processing may depend on the settlement status of the original transaction. The refund-status service is temporarily unavailable, so I cannot confirm the current status of R-101. The available transaction history can be reviewed, or the case can be escalated for manual investigation.

The assistant preserves useful information while explicitly identifying what could not be verified.

### **Degradation levels**

**Level 0 — Full functionality**

All required dependencies available

**Level 1 — Qualified functionality**

Approved alternate evidence available

**Level 2 — Partial functionality**

Answer only supported parts of the request

**Level 3 — Manual escalation**

Required evidence or execution capability unavailable

**Level 4 — Controlled unavailability**

No acceptable safe execution path

Illustrative application-level degradation policy.

Graceful degradation is a product and architecture decision.

Developers should establish which parts of a task may continue without particular dependencies.

For example, explaining a general banking policy may remain acceptable when current refund status is unavailable. Executing a refund without verifying the remaining refundable amount would not be acceptable.

## **25. Model fallback architecture**

Model providers can experience outages, capacity restrictions or prolonged latency.

An enterprise application may therefore define an approved model fallback strategy.

\#chatgpt-mermaid-\_r_4ra\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ra\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ra\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ra\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4ra\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ra\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ra\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ra\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ra\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ra\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ra\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ra\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ra\_ p{margin:0;}#chatgpt-mermaid-\_r_4ra\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4ra\_ .label text,#chatgpt-mermaid-\_r_4ra\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ .node rect,#chatgpt-mermaid-\_r_4ra\_ .node circle,#chatgpt-mermaid-\_r_4ra\_ .node ellipse,#chatgpt-mermaid-\_r_4ra\_ .node polygon,#chatgpt-mermaid-\_r_4ra\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .rough-node .label text,#chatgpt-mermaid-\_r_4ra\_ .node .label text,#chatgpt-mermaid-\_r_4ra\_ .image-shape .label,#chatgpt-mermaid-\_r_4ra\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4ra\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .rough-node .label,#chatgpt-mermaid-\_r_4ra\_ .node .label,#chatgpt-mermaid-\_r_4ra\_ .image-shape .label,#chatgpt-mermaid-\_r_4ra\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4ra\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4ra\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ra\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ra\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4ra\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4ra\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4ra\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4ra\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4ra\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4ra\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ra\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4ra\_ .icon-shape,#chatgpt-mermaid-\_r_4ra\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4ra\_ .icon-shape p,#chatgpt-mermaid-\_r_4ra\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4ra\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4ra\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4ra\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4ra\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4ra\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ra\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ra\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ra\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ra\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ra\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ra\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ra\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4ra\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4ra\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4ra\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4ra\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .node rect,#chatgpt-mermaid-\_r_4ra\_ .node circle,#chatgpt-mermaid-\_r_4ra\_ .node ellipse,#chatgpt-mermaid-\_r_4ra\_ .node polygon,#chatgpt-mermaid-\_r_4ra\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ra\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4ra\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4ra\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4ra\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ra\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Model invocationPrimary Claude modelSuccessful valid result?Validate outcomeEligible infrastructure failure?Handle original failureApproved fallback available?Degrade or escalateInvoke approved alternativeApply equivalent securitycontrolsYesNoNoYesNoYes

### **Fallback design considerations**

| Dimension            | Required verification                               |
| -------------------- | --------------------------------------------------- |
| Reasoning capability | Alternative model can perform the task              |
| Tool use             | Required tool contracts are supported               |
| Structured output    | Required schema behavior remains available          |
| Context window       | Required input fits the alternative model           |
| Data governance      | Alternative deployment is approved for the data     |
| Security             | Mandatory guardrails remain effective               |
| Quality              | Representative evaluations meet acceptance criteria |
| Cost and latency     | Alternative meets operational constraints           |

A model should not be replaced automatically just because another model is available.

Fallback must be an approved and tested architectural path.

### **Model fallback versus model routing**

| Model routing                                       | Model fallback                                       |
| --------------------------------------------------- | ---------------------------------------------------- |
| Selects the most appropriate model before execution | Selects an alternative following an eligible failure |
| Often driven by task complexity and cost            | Often driven by availability or latency              |
| Part of normal execution                            | Part of resilience behavior                          |
| Optimizes resource allocation                       | Preserves acceptable service                         |

Never use model fallback to circumvent a safety refusal or an authorization decision.

## **26. Ambiguous outcomes — the most important recovery distinction**

Recall the durable execution architecture from Lesson 1.4.

A timeout does not necessarily mean that an external operation failed.

Consider a financial operation.

Financial ledgerRefund serviceAgent applicationFinancial ledgerRefund serviceAgent application#chatgpt-mermaid-\_r_4rb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4rb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4rb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4rb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4rb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4rb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4rb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4rb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4rb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4rb\_ p{margin:0;}#chatgpt-mermaid-\_r_4rb\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_4rb\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4rb\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rb\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4rb\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4rb\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4rb\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4rb\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4rb\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4rb\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4rb\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4rb\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_4rb\_ .labelText,#chatgpt-mermaid-\_r_4rb\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4rb\_ .loopText,#chatgpt-mermaid-\_r_4rb\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4rb\_ .sectionTitle,#chatgpt-mermaid-\_r_4rb\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4rb\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_4rb\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4rb\_ .noteText,#chatgpt-mermaid-\_r_4rb\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4rb\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4rb\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4rb\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4rb\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4rb\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4rb\_ .actor-man circle,#chatgpt-mermaid-\_r_4rb\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_4rb\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4rb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4rb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4rb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4rb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4rb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4rb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Network interruptionActual financial outcome unknownExecute approved operation O-101Commit refundCommitted successfullyRequest timeout

The application knows that its request timed out.

It does not know whether the backend committed the operation.

### **Unsafe recovery**

```
Timeout received
    → Assume refund failed
    → Generate new operation ID
    → Execute another refund
```

This can produce a duplicate financial effect.

### **Safe recovery**

\#chatgpt-mermaid-\_r_4rg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4rg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rg\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4rg\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4rg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4rg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4rg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4rg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4rg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rg\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4rg\_ p{margin:0;}#chatgpt-mermaid-\_r_4rg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4rg\_ .label text,#chatgpt-mermaid-\_r_4rg\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ .node rect,#chatgpt-mermaid-\_r_4rg\_ .node circle,#chatgpt-mermaid-\_r_4rg\_ .node ellipse,#chatgpt-mermaid-\_r_4rg\_ .node polygon,#chatgpt-mermaid-\_r_4rg\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .rough-node .label text,#chatgpt-mermaid-\_r_4rg\_ .node .label text,#chatgpt-mermaid-\_r_4rg\_ .image-shape .label,#chatgpt-mermaid-\_r_4rg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4rg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .rough-node .label,#chatgpt-mermaid-\_r_4rg\_ .node .label,#chatgpt-mermaid-\_r_4rg\_ .image-shape .label,#chatgpt-mermaid-\_r_4rg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4rg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4rg\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rg\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rg\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4rg\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4rg\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4rg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4rg\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4rg\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4rg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4rg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4rg\_ .icon-shape,#chatgpt-mermaid-\_r_4rg\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4rg\_ .icon-shape p,#chatgpt-mermaid-\_r_4rg\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4rg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4rg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4rg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4rg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4rg\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4rg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4rg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4rg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4rg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4rg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .node rect,#chatgpt-mermaid-\_r_4rg\_ .node circle,#chatgpt-mermaid-\_r_4rg\_ .node ellipse,#chatgpt-mermaid-\_r_4rg\_ .node polygon,#chatgpt-mermaid-\_r_4rg\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4rg\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4rg\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4rg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4rg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Financial request timed outMark outcome unknownQuery authoritative operationstatusConfirmed outcome?Record existing resultRevalidate and assess saferetryHold for reconciliationPreserve original operationidentityExecute only under verifiedretry contractCommittedNot committedStill unknown

### **Recovery semantics**

| Observed state | Interpretation                                                        |
| -------------- | --------------------------------------------------------------------- |
| `COMMITTED`    | Authoritative service confirms the business effect                    |
| `REJECTED`     | Authoritative service confirms the operation was rejected             |
| `PENDING`      | Operation exists but has not reached a final outcome                  |
| `UNKNOWN`      | Authoritative outcome cannot yet be established                       |
| `NOT_FOUND`    | Must be interpreted according to the backend's consistency guarantees |

A `NOT_FOUND` response is not always proof that an operation never occurred.

For example, a status endpoint backed by an eventually consistent replica may temporarily fail to locate a recently committed operation.

The integration contract must establish when a negative lookup is authoritative enough to permit further execution.

## **27. Retry versus reconciliation versus compensation**

These are three different recovery mechanisms.

| Mechanism      | Purpose                                                          | Example                                |
| -------------- | ---------------------------------------------------------------- | -------------------------------------- |
| Retry          | Attempt the same logical operation again                         | Repeat an eligible read-only lookup    |
| Reconciliation | Establish what actually happened                                 | Query the status of a timed-out refund |
| Compensation   | Perform a new business operation to counteract an earlier effect | An independently authorized reversal   |

Compensation is not simply deleting an earlier transaction.

A compensating operation may have its own business requirements, permissions, approval policy and failure modes.

For example, reversing a financial operation is a separate business event. An agent should not independently invent or execute that reversal simply because an earlier operation failed.

### **Professional recovery rule**

For consequential operations:

**Establish authoritative state before deciding whether to retry, compensate or escalate.**

# **Part V — Practical Implementation**

## **28. Building a bounded asynchronous retry controller**

We will implement a compact Python resilience primitive using Python 3.11+.

The objective is to demonstrate:

- Explicit transient and permanent failure classification.
- Overall deadline enforcement.
- Per-attempt timeouts.
- Bounded retries.
- Circuit-breaker admission.
- Recovery after a cooldown.

For this prototype, we use synthetic read-only operations and a sequential circuit-breaker implementation.

No financial writes or live Claude requests are involved.

### **Step 1 — Define failure classes**

```
import asyncioclass Transient(Exception):    passclass Permanent(Exception):    passclass CircuitOpen(Exception):    pass
```

These exception types represent normalized application-level failures.

An actual integration adapter would translate provider exceptions, HTTP responses and backend errors into an appropriate taxonomy.

### **Step 2 — Implement a compact circuit breaker**

```
class Breaker:    def __init__(        self,        threshold=2,        cooldown=5    ):        self.threshold = threshold        self.cooldown = cooldown        self.failures = 0        self.open_until = None    def admit(self, now):        if (            self.open_until is not None            and now < self.open_until        ):            raise CircuitOpen()    def success(self):        self.failures = 0        self.open_until = None    def failure(self, now):        self.failures += 1        if (            self.failures >= self.threshold            or self.open_until is not None        ):            self.open_until = (                now + self.cooldown
```

The implementation represents an open circuit through the `open_until` timestamp.

After the cooldown, another sequential invocation becomes eligible to test dependency recovery.

A successful invocation resets the failure count. An unsuccessful recovery invocation reopens the circuit.

This simplified implementation does not provide concurrency-safe half-open probe admission.

### **Step 3 — Implement deadline-aware retries**

```
async def retry_read(    operation,    breaker,    deadline,    max_attempts=3,    base=0.01):    loop = asyncio.get_running_loop()    for attempt in range(max_attempts):        remaining = (            deadline - loop.time()        )        if remaining <= 0:            raise TimeoutError()        breaker.admit(loop.time())        try:            async with asyncio.timeout(                min(remaining, 0.05)            ):                result = await operation()        except (Transient, TimeoutError):            breaker.failure(loop.time())            if attempt + 1 == max_attempts:                raise
```

### **Implementation walkthrough**

| Code section                       | Responsibility                        |
| ---------------------------------- | ------------------------------------- |
| `loop.time()`                      | Monotonic elapsed-time measurement    |
| `remaining`                        | Overall deadline enforcement          |
| `breaker.admit()`                  | Dependency-health admission           |
| `asyncio.timeout()`                | Bound one asynchronous attempt        |
| `except (Transient, TimeoutError)` | Retry only selected eligible failures |
| `max_attempts`                     | Limit total attempts                  |
| Exponential delay                  | Reduce immediate repeated pressure    |
| `breaker.success()`                | Reset dependency failure state        |

A `Permanent` exception propagates without entering the retry branch.

The prototype uses deterministic exponential delays rather than jitter so that its local behavior is easier to verify. The 50-millisecond attempt limit and 10-millisecond initial delay are synthetic test parameters.

The function assumes that the operation is already authorized and safe to repeat. Do not use it indiscriminately for arbitrary writes.

## **29. Fault-injection scenarios**

### **Scenario A — Temporary failure followed by success**

```
async def example():    calls = 0    async def flaky_operation():        nonlocal calls        calls += 1        if calls == 1:            raise Transient()        return "ok"    loop = asyncio.get_running_loop()    result = await retry_read(        operation=flaky_operation,        breaker=Breaker(),        deadline=loop.time() + 1    )    assert result == "ok"    assert calls == 2asyncio.run(example())
```

Expected behavior:

```
Attempt 1: transient failure
Attempt 2: success
Total attempts: 2
```

### **Scenario B — Permanent failure**

```
async def permanent_operation():    raise Permanent(        "Invalid request"    )
```

The retry controller must propagate the failure instead of repeatedly submitting the same invalid request.

### **Scenario C — Open circuit**

```
breaker = Breaker(    threshold=2,    cooldown=5)breaker.failure(now=0)breaker.failure(now=0)try:    breaker.admit(now=4)except CircuitOpen:    print("Call blocked")
```

The dependency is not called during the open period.

### **Scenario D — Recovery after cooldown**

```
breaker.admit(now=5)breaker.success()assert breaker.open_until is None
```

A successful sequential recovery probe closes the circuit.

### **Scenario E — Recovery probe fails**

If the dependency is still unavailable after the cooldown, record another failure.

The circuit reopens for another configured cooldown period.

## **30. Actual executed verification**

I executed seven local scenarios against the compact resilience implementation.

Scenarios executed

# **7**

Passed

# **7**

Failed

# **0**

Transient failure followed by successful retry

Permanent failure propagated without retry

Open circuit rejects admission

Successful recovery closes circuit

Failed recovery reopens circuit

Expired overall deadline rejects execution

Slow asynchronous operation triggers attempt timeout

Actual local Python execution with synthetic operations. No network failures, live Claude requests or banking operations were involved.

### **Observed console output**

```
7 local scenarios passed
```

### **Verification limitations**

| Demonstrated                      | Not established                               |
| --------------------------------- | --------------------------------------------- |
| Sequential retry behavior         | Distributed retry coordination                |
| Selected exception classification | Complete Claude error classification          |
| Circuit opening and recovery      | Concurrency-safe half-open probes             |
| Asynchronous timeout              | Remote request cancellation                   |
| Deadline admission                | Distributed deadline propagation              |
| Synthetic fault injection         | Actual production dependency failure behavior |

The implementation also lacks jitter, configuration validation, server-provided retry delays, durable recovery, rolling failure windows, shared retry budgets and comprehensive cancellation handling.

There is another important limitation: concurrent calls could all become eligible when the cooldown expires. A production breaker must atomically reserve limited half-open probe capacity and protect state transitions against stale concurrent results.

The seven passing scenarios establish selected local invariants, not production readiness.

## **31. Integrating resilience with the Claude Python SDK**

A provider adapter can translate Claude-specific exceptions into normalized application failures.

### **Reference implementation**

```
import osimport anthropicclient = anthropic.AsyncAnthropic(    max_retries=0,    timeout=20.0)async def invoke_claude(messages):    try:        response = await client.messages.create(            model=os.environ["CLAUDE_MODEL"],            max_tokens=1024,            messages=messages        )        return response    except anthropic.APIConnectionError as exc:        raise Transient(            "Provider connection failure"        ) from exc    except anthropic.APIStatusError as exc:        if (            exc.response.headers.get(                "x-should-retry"            ) == "false"        ):            raise Permanent(
```

The SDK exposes status and response information through `APIStatusError`, while connection and timeout failures have corresponding exception types.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



The application-owned retry controller can consume these normalized exceptions.

### **Important omissions**

This deliberately conservative example does not automatically retry 429 or 409 responses.

A complete adapter should inspect their structured error details, applicable retry guidance, spending restrictions and conflict semantics.

Likewise, a production classifier should account for endpoint-specific guarantees rather than treating every server failure identically.

The example has not been executed against Claude.

## **32. Streaming failure recovery**

Streaming introduces additional reliability concerns because part of a model response may already have been delivered before the connection fails.

End userClaude APIApplicationEnd userClaude APIApplication#chatgpt-mermaid-\_r_4uj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4uj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4uj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4uj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4uj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4uj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4uj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4uj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4uj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4uj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4uj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4uj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4uj\_ p{margin:0;}#chatgpt-mermaid-\_r_4uj\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_4uj\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uj\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4uj\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4uj\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4uj\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4uj\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4uj\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4uj\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4uj\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4uj\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uj\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_4uj\_ .labelText,#chatgpt-mermaid-\_r_4uj\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uj\_ .loopText,#chatgpt-mermaid-\_r_4uj\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uj\_ .sectionTitle,#chatgpt-mermaid-\_r_4uj\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uj\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_4uj\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4uj\_ .noteText,#chatgpt-mermaid-\_r_4uj\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4uj\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4uj\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4uj\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4uj\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4uj\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4uj\_ .actor-man circle,#chatgpt-mermaid-\_r_4uj\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_4uj\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4uj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4uj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4uj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4uj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4uj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4uj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Stream interruptedStreaming Messages requestInitial contentPartial responseAdditional contentMark response incompleteInspect committed tool and execution state

The application must not automatically treat the partial response as a complete, accepted result.

### **Streaming recovery matrix**

| Failure situation                          | Appropriate behavior                                             |
| ------------------------------------------ | ---------------------------------------------------------------- |
| Stream fails before useful output          | Consider eligible request retry                                  |
| Stream fails after text reaches the user   | Explicitly handle incomplete output and avoid silent duplication |
| Tool arguments are partially streamed      | Do not execute incomplete arguments                              |
| Complete tool request already executed     | Recover from recorded execution evidence                         |
| Consequential operation outcome is unknown | Reconcile authoritative state                                    |
| Provider returns a streaming error event   | Normalize and classify the error                                 |
| Overall deadline expires                   | Terminate local waiting and apply incomplete-result policy       |

Streaming can improve responsiveness and help with some long-running connection behavior, but it does not eliminate the need for timeouts or recovery controls.

For long-running Messages API requests, Anthropic recommends considering streaming rather than relying exclusively on long-lived non-streaming connections.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



# **Part VI — Enterprise Resilience Architecture**

## **33. Production integration gateway**

An enterprise integration gateway can coordinate resilience policies for multiple AI applications.

Conceptual architecture. These responsibilities may be implemented in-process or as shared infrastructure, depending on requirements.

### **Architectural responsibilities**

| Component                | Responsibility                                |
| ------------------------ | --------------------------------------------- |
| Admission controller     | Prevent excess outstanding work               |
| Deadline manager         | Bound total execution duration                |
| Retry controller         | Coordinate eligible retries                   |
| Circuit-breaker registry | Track dependency health                       |
| Bulkhead manager         | Isolate concurrency and resource pools        |
| Provider adapter         | Translate Claude-specific failures            |
| Integration adapter      | Translate backend-specific failures           |
| Recovery coordinator     | Select continuation, fallback or escalation   |
| Operation store          | Preserve stable external operation identities |
| Observability            | Record attempts, latency, errors and outcomes |

These responsibilities do not necessarily justify introducing a separate centralized gateway.

A lightweight SDK can provide many of the same capabilities through cohesive in-process modules.

A shared gateway becomes more attractive when numerous independent applications require consistent operational policies, centralized capacity coordination or shared enterprise integrations.

## **34. Selecting an appropriate resilience strategy**

Different workloads require different policies.

| Workload                            | Appropriate starting strategy                          |
| ----------------------------------- | ------------------------------------------------------ |
| Interactive document classification | Short deadline, limited retries                        |
| Long-running research agent         | Durable progress, bounded recovery                     |
| Read-only banking inquiry           | Scoped retries, circuit breaker and qualified fallback |
| Financial execution                 | Stable operation identity and reconciliation           |
| High-volume document processing     | Queues, admission control and deferred retries         |
| Software engineering agent          | Checkpoint recovery and preservation of completed work |

### **Illustrative policy comparison**

| Configuration    | Interactive inquiry  | Background processing   |
| ---------------- | -------------------- | ----------------------- |
| Overall deadline | 10 seconds           | 5 minutes               |
| Maximum attempts | 2                    | 5                       |
| Initial backoff  | 200 ms               | 1 second                |
| Maximum backoff  | 1 second             | 30 seconds              |
| Waiting behavior | Fail fast or degrade | Persist and retry later |
| User interaction | Immediate response   | Asynchronous completion |

These are hypothetical engineering choices, not Anthropic defaults or prescribed production settings.

The correct values should be derived from service objectives, downstream latency distributions, business consequences and representative load tests.

## **35. Reliability economics — retries versus latency**

Retries can increase completion rates when failures are temporary.

However, they consume additional time and infrastructure capacity.

Consider a simplified mathematical model in which each attempt succeeds independently with probability \\(p\\).

With a maximum of \\(N\\) attempts:

\\[ P\_{\text{success}}=1-(1-p)^N \\]

The expected number of attempts is:

\\[ E[A]=\sum\_{k=0}^{N-1}(1-p)^k \\]

These formulas assume independent failures, which is often unrealistic during sustained outages.

### **Interactive reliability economics simulator**

Success probability per attempt**70%**

Maximum total attempts**3**

Duration per attempt**500 ms**

Initial full-jitter backoff**250 ms**

Modeled eventual success

# **97.3%**

Expected attempts

# **1.39**

Mean execution duration

# **0.76 s**

Worst-case duration

# **2.25 s**

Up to 1 attempt**70.0%**

Up to 2 attempts**91.0%**

Up to 3 attempts**97.3%**

Idealized independent-attempt model with fixed attempt duration and uncapped exponential full jitter. Excludes circuit opening, shared outages, overall deadline enforcement and server-provided delays.

With the default assumptions, three attempts increase the modeled completion probability from 70% to 97.3%.

But if the underlying dependency is experiencing a sustained outage, the success probabilities are correlated.

All three attempts may fail.

This is why retry effectiveness should be measured from real operational evidence rather than inferred from an optimistic probability model.

## **36. Resilience observability**

A production agent must distinguish logical requests from individual execution attempts.

### **Example attempt event**

```
{
  "event": "dependency_attempt_failed",
  "run_id": "run-101",
  "invocation_id": "invocation-001",
  "dependency": "refund-api",
  "attempt": 2,
  "error_category": "transient",
  "error_code": "DEPENDENCY_TIMEOUT",
  "duration_ms": 1500,
  "remaining_deadline_ms": 2200,
  "retry_eligible": true,
  "circuit_state": "closed"
}
```

### **Example recovery decision**

```
{
  "event": "recovery_decision",
  "run_id": "run-101",
  "invocation_id": "invocation-001",
  "decision": "qualified_fallback",
  "reason": "retry_budget_exhausted",
  "required_evidence_available": false
}
```

Both records are illustrative.

### **Important operational metrics**

| Metric                       | What it reveals                                 |
| ---------------------------- | ----------------------------------------------- |
| First-attempt success rate   | Baseline dependency reliability                 |
| Eventual success rate        | Completion after recovery                       |
| Attempts per logical request | Retry amplification                             |
| Retry success rate           | Recovery effectiveness                          |
| Timeout rate                 | Dependency slowness or unsuitable configuration |
| Deadline-exhaustion rate     | End-to-end budget pressure                      |
| Circuit-open duration        | Dependency degradation                          |
| Circuit-rejected requests    | Avoided failing dispatches                      |
| Half-open probe success rate | Recovery behavior                               |
| Bulkhead saturation          | Resource isolation pressure                     |
| Fallback activation rate     | Frequency of degraded functionality             |
| Unresolved external outcomes | Business consistency risk                       |
| P95 and P99 latency          | Tail performance                                |
| Cost per accepted outcome    | Overall economic efficiency                     |

### **Why eventual success alone is misleading**

Consider two hypothetical systems.

| Metric                | System A | System B |
| --------------------- | -------- | -------- |
| First-attempt success | 98%      | 80%      |
| Eventual success      | 99%      | 99%      |
| Mean attempts         | 1.02     | 1.35     |
| P95 latency           | 800 ms   | 4,500 ms |

Both systems report 99% eventual success.

However, System B relies much more heavily on recovery and has substantially worse tail latency.

Retries can conceal a deteriorating dependency if monitoring reports only final outcomes.

A professional developer tracks both **first-attempt health and eventual business success**.

## **37. Fault-injection and resilience evaluation**

Resilience should be verified deliberately rather than waiting for real incidents.

### **Test architecture**

\#chatgpt-mermaid-\_r_500\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_500\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_500\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_500\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_500\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_500\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_500\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_500\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_500\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_500\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_500\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_500\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_500\_ p{margin:0;}#chatgpt-mermaid-\_r_500\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_500\_ .label text,#chatgpt-mermaid-\_r_500\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ .node rect,#chatgpt-mermaid-\_r_500\_ .node circle,#chatgpt-mermaid-\_r_500\_ .node ellipse,#chatgpt-mermaid-\_r_500\_ .node polygon,#chatgpt-mermaid-\_r_500\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .rough-node .label text,#chatgpt-mermaid-\_r_500\_ .node .label text,#chatgpt-mermaid-\_r_500\_ .image-shape .label,#chatgpt-mermaid-\_r_500\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_500\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .rough-node .label,#chatgpt-mermaid-\_r_500\_ .node .label,#chatgpt-mermaid-\_r_500\_ .image-shape .label,#chatgpt-mermaid-\_r_500\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_500\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_500\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_500\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_500\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_500\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_500\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_500\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_500\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_500\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_500\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_500\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_500\_ .icon-shape,#chatgpt-mermaid-\_r_500\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_500\_ .icon-shape p,#chatgpt-mermaid-\_r_500\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_500\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_500\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_500\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_500\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_500\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_500\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_500\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_500\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_500\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_500\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_500\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_500\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_500\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_500\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_500\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_500\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_500\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .node rect,#chatgpt-mermaid-\_r_500\_ .node circle,#chatgpt-mermaid-\_r_500\_ .node ellipse,#chatgpt-mermaid-\_r_500\_ .node polygon,#chatgpt-mermaid-\_r_500\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_500\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_500\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_500\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_500\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_500\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Representative task datasetHealthy dependency baselineInjected transient failuresInjected sustained outageInjected ambiguousoperation outcomeEvaluate runtime behaviorCorrectnessSecurity and businessintegrityLatency and resource limitsRecovery effectiveness

### **Types of fault injection**

| Fault type           | Example                                                |
| -------------------- | ------------------------------------------------------ |
| Latency injection    | Delay a dependency response                            |
| Connection failure   | Simulate connection refusal                            |
| HTTP failure         | Inject 429, 503 or 529                                 |
| Response corruption  | Return malformed or mismatched data                    |
| Partial response     | Interrupt a streaming connection                       |
| Post-commit failure  | Lose acknowledgement after a simulated business effect |
| Capacity exhaustion  | Occupy all dependency concurrency slots                |
| Concurrent recovery  | Trigger multiple recovery probes simultaneously        |
| Process interruption | Restart before local completion is committed           |

Test security and correctness during degraded conditions, not only during normal execution.

A fallback path that is faster but bypasses authorization must fail acceptance.

## **38. Proposed production acceptance matrix**

| ID     | Verification scenario                               | Required behavior                                 |
| ------ | --------------------------------------------------- | ------------------------------------------------- |
| RES-01 | Transient failure followed by recovery              | Retry within approved limits                      |
| RES-02 | Permanent invalid request                           | Do not blindly retry                              |
| RES-03 | Unauthorized operation                              | Deny without recovery bypass                      |
| RES-04 | Slow asynchronous dependency                        | Enforce attempt timeout                           |
| RES-05 | Overall deadline exhausted                          | Prevent further dispatch                          |
| RES-06 | Server-provided retry delay                         | Respect within applicable deadline                |
| RES-07 | Retry delay exceeds deadline                        | Stop or defer recovery                            |
| RES-08 | Retry budget exhausted                              | Apply approved fallback or termination            |
| RES-09 | Nested retry configuration                          | Enforce aggregate attempt limits                  |
| RES-10 | Repeated dependency failures                        | Open circuit                                      |
| RES-11 | Request during open circuit                         | Reject without backend dispatch                   |
| RES-12 | Cooldown expires                                    | Permit bounded recovery probes                    |
| RES-13 | Recovery probe succeeds                             | Close according to policy                         |
| RES-14 | Recovery probe fails                                | Reopen circuit                                    |
| RES-15 | Several simultaneous recovery probes                | Enforce half-open concurrency                     |
| RES-16 | One dependency exhausts its pool                    | Preserve other dependency capacity                |
| RES-17 | Approved alternate model available                  | Preserve acceptance and security controls         |
| RES-18 | Mandatory evidence unavailable                      | Return qualified result or escalate               |
| RES-19 | Financial operation times out after dispatch        | Mark ambiguous and reconcile                      |
| RES-20 | Committed operation replayed                        | Prevent duplicate effect                          |
| RES-21 | Authorization changes between attempts              | Apply current policy                              |
| RES-22 | Stream interrupted during incomplete tool arguments | Do not execute partial request                    |
| RES-23 | Process restarts during scheduled retry             | Recover authorized pending work                   |
| RES-24 | Fallback returns invalid evidence                   | Reject fallback result                            |
| RES-25 | Dependency health telemetry emitted                 | Preserve accurate attempt and outcome correlation |

The seven executed local tests cover selected retry, timeout and sequential circuit-breaker behaviors.

This broader acceptance matrix is proposed production verification scope, not an executed test report.

# **Part VII — Applying the Lesson to Our Projects**

## **39. Universal Agent Harness — resilience architecture**

The resilience mechanisms from this lesson are particularly relevant to Universal Agent Harness.

The objective is to provide reusable, model-agnostic execution controls without forcing every application to adopt a heavyweight distributed orchestration system.

### **Conceptual architecture**

Recommended responsibility mapping, not a newly inspected repository or an approved change to public contracts.

### **Recommended responsibility allocation**

| Capability                            | Architectural boundary               |
| ------------------------------------- | ------------------------------------ |
| Overall execution deadline            | Kernel                               |
| Aggregate resource budget             | Kernel                               |
| Mandatory tool authorization          | Kernel                               |
| Effective retry policy                | Pinned execution configuration       |
| Provider-specific exceptions          | Provider adapter                     |
| SDK retry configuration               | Provider adapter                     |
| Domain-specific retry eligibility     | Application/tool contract            |
| Shared circuit-breaker infrastructure | Optional integration where justified |
| Distributed bulkhead coordination     | Optional infrastructure              |
| Checkpoint recovery                   | Optional durability capability       |
| Financial reconciliation              | Authoritative business integration   |
| Resilience verification               | Evaluation and engineering tests     |

### **Important design distinction**

The circuit breaker has its own internal states:

```
CLOSED
OPEN
HALF_OPEN
```

These are dependency-health states.

They are not agent run states.

A timeout, retry attempt or circuit-open rejection also does not inherently require adding another public agent lifecycle state.

The established Universal Agent Harness boundaries remain:

- Exactly 13 public run states.
- Python-first, model-agnostic execution.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durability and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

The existing 57 development steps, 171 step requirements and 114 POS/NEG acceptance identifiers are unchanged by this lesson.

## **40. CoreBase DevFlow — resilient engineering execution**

For CoreBase DevFlow, resilience applies primarily to the execution of specification-driven engineering activities.

Examples include interrupted coding sessions, failed tests, unavailable dependencies and incomplete artifact generation.

### **Engineering failure classification**

| Failure                                | Appropriate behavior                                |
| -------------------------------------- | --------------------------------------------------- |
| Temporary package registry outage      | Bounded retry                                       |
| Invalid package version                | Correct dependency specification                    |
| Compilation failure                    | Diagnose and remediate implementation               |
| Deterministic acceptance test failure  | Investigate defect, not blindly rerun               |
| Known intermittent integration failure | Apply defined retry and investigation policy        |
| Missing requirement artifact           | Mark blocked and identify dependency                |
| Unauthorized repository modification   | Reject                                              |
| Coding session interrupted             | Recover from verified repository and artifact state |

A failed deterministic test is not automatically a transient infrastructure failure.

Repeatedly executing a failing test until it happens to pass can conceal a race condition or flaky behavior.

### **Recommended engineering recovery workflow**

\#chatgpt-mermaid-\_r_50c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_50c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_50c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_50c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_50c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_50c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_50c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_50c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_50c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_50c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_50c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_50c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_50c\_ p{margin:0;}#chatgpt-mermaid-\_r_50c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_50c\_ .label text,#chatgpt-mermaid-\_r_50c\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ .node rect,#chatgpt-mermaid-\_r_50c\_ .node circle,#chatgpt-mermaid-\_r_50c\_ .node ellipse,#chatgpt-mermaid-\_r_50c\_ .node polygon,#chatgpt-mermaid-\_r_50c\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .rough-node .label text,#chatgpt-mermaid-\_r_50c\_ .node .label text,#chatgpt-mermaid-\_r_50c\_ .image-shape .label,#chatgpt-mermaid-\_r_50c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_50c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .rough-node .label,#chatgpt-mermaid-\_r_50c\_ .node .label,#chatgpt-mermaid-\_r_50c\_ .image-shape .label,#chatgpt-mermaid-\_r_50c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_50c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_50c\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_50c\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_50c\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_50c\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_50c\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_50c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_50c\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_50c\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_50c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_50c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_50c\_ .icon-shape,#chatgpt-mermaid-\_r_50c\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_50c\_ .icon-shape p,#chatgpt-mermaid-\_r_50c\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_50c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_50c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_50c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_50c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_50c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_50c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_50c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_50c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_50c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_50c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_50c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_50c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_50c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_50c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_50c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_50c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .node rect,#chatgpt-mermaid-\_r_50c\_ .node circle,#chatgpt-mermaid-\_r_50c\_ .node ellipse,#chatgpt-mermaid-\_r_50c\_ .node polygon,#chatgpt-mermaid-\_r_50c\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_50c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_50c\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_50c\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_50c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_50c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Engineering Skill executionExecute required activitySuccessful?Persist actual evidenceClassify failureBounded retryDiagnose and remediateRecord blocked statusRecover verified progressIndependent verificationYesNoTransient infrastructureImplementation defectMissing dependencyInterrupted

### **Illustrative recovery artifact**

```
{
  "development_step": "M4-S01",
  "activity": "contract_verification",
  "status": "blocked",
  "failure": {
    "category": "dependency_unavailable",
    "retryable": true
  },
  "attempts": 2,
  "completed_artifacts": [
    "implementation-record.json"
  ],
  "pending_activity": "integration_verification",
  "acceptance_status": "pending"
}
```

This is a hypothetical artifact, not the actual status of M4-S01.

CoreBase DevFlow should preserve actual execution evidence and recover from verified artifacts rather than regenerate the entire previous Skill conversation.

Continue treating Deep Refactored V4 as the authoritative baseline. Additional resilience abstractions should be introduced only when dependency analysis and behavioral-equivalence tests demonstrate a concrete benefit.

No Universal Agent Harness or CoreBase DevFlow repository files were inspected or modified during this lesson.

## **41. Architecture Decision Record**

### **ADR-CCDV-D2-002 — Bounded dependency resilience and safe recovery**

| Field                    | Decision                                                                                                                                                 |
| ------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Status                   | Proposed instructional decision                                                                                                                          |
| Context                  | Enterprise AI applications depend on model providers and business services that may fail independently                                                   |
| Decision                 | Implement explicit failure classification, overall deadlines, bounded retries, exponential backoff with jitter and appropriately scoped circuit breakers |
| Retry ownership          | Coordinate provider, runtime and integration retry policies                                                                                              |
| Failure isolation        | Introduce bulkheads where shared resources create failure-propagation risk                                                                               |
| Financial operations     | Require verified idempotency or authoritative reconciliation before eligible replay                                                                      |
| Fallback                 | Permit only approved alternatives that satisfy security and business acceptance requirements                                                             |
| Alternatives             | SDK-only retries, immediate failure, custom resilience controls and shared integration infrastructure                                                    |
| Evidence                 | Seven local synthetic resilience scenarios passed                                                                                                        |
| Consequences             | Additional policy configuration, operational metrics, failure classification and recovery verification                                                   |
| Reconsideration criteria | Adjust infrastructure and policies when representative operational evidence demonstrates insufficient reliability or excessive overhead                  |

This is a teaching ADR, not a stakeholder-approved production decision.

## **42. Common resilience engineering anti-patterns**

| Anti-pattern                                          | Better architecture                                          |
| ----------------------------------------------------- | ------------------------------------------------------------ |
| Retry every exception                                 | Classify failure and operation semantics                     |
| Retry indefinitely                                    | Bound attempts and total duration                            |
| Use no explicit timeout                               | Establish transport and application deadlines                |
| Treat read timeout as a total deadline                | Enforce independent elapsed-time limits                      |
| Configure independent retries at every layer          | Coordinate retry ownership                                   |
| Retry overloaded services immediately                 | Apply backoff and jitter                                     |
| Ignore `Retry-After`                                  | Respect applicable server guidance                           |
| Retry after the overall deadline expires              | Stop or defer                                                |
| Count invalid user inputs as service failures         | Separate caller errors from dependency health                |
| Use one circuit breaker for every dependency          | Scope breakers to meaningful failure domains                 |
| Allow unlimited half-open probes                      | Enforce bounded probe admission                              |
| Share all resource capacity                           | Introduce appropriate bulkheads                              |
| Assume timeout proves financial failure               | Reconcile authoritative outcome                              |
| Generate a new operation ID during retry              | Preserve logical business identity                           |
| Use unapproved models during fallback                 | Validate fallback capability and governance                  |
| Return stale information as current                   | Preserve freshness and disclose limitations                  |
| Retry failed deterministic tests until they pass      | Diagnose underlying defects                                  |
| Assume local cancellation stops remote execution      | Verify the external cancellation contract                    |
| Monitor eventual success only                         | Measure first-attempt health and recovery cost               |
| Treat passing synthetic tests as production assurance | Perform integration, concurrency and fault-injection testing |

## **43. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                    | Correct engineering reasoning                               |
| ---------------------------------------------------------------- | ----------------------------------------------------------- |
| Claude API returns HTTP 529                                      | Classify temporary provider overload                        |
| Claude API returns HTTP 429                                      | Inspect quota, restriction and retry guidance               |
| API returns invalid authentication                               | Correct authentication rather than blindly retry            |
| Multiple clients retry simultaneously                            | Introduce exponential backoff with jitter                   |
| SDK and application both retry independently                     | Coordinate retry ownership                                  |
| Five nested layers each permit three attempts                    | Recognize potential multiplicative amplification            |
| Tool timeout exceeds remaining run deadline                      | Propagate and enforce remaining deadline                    |
| A dependency fails repeatedly                                    | Consider a circuit breaker                                  |
| Circuit is open                                                  | Fail fast without dependency dispatch                       |
| Cooldown expires                                                 | Permit limited recovery probes                              |
| Recovery probe fails                                             | Reopen circuit                                              |
| One slow integration consumes shared resources                   | Introduce bulkhead isolation                                |
| Financial API times out after request dispatch                   | Treat outcome as potentially ambiguous                      |
| Financial operation committed but acknowledgement was lost       | Reconcile or safely replay the original operation           |
| Runtime receives duplicate recovery events                       | Apply idempotency and stable identities                     |
| Required service is unavailable but optional information remains | Gracefully degrade                                          |
| Fallback model does not meet security requirements               | Reject fallback                                             |
| Model refuses a request                                          | Do not treat refusal as transient infrastructure failure    |
| Stream stops during tool-argument generation                     | Do not execute incomplete arguments                         |
| Retry increases eventual success but worsens latency             | Evaluate business value and tail performance                |
| All requests fail during sustained dependency outage             | Avoid assuming independent retry success                    |
| Circuit-breaker implementation passes sequential tests           | Still verify concurrent recovery behavior                   |
| Interrupted agent restarts after completed work                  | Recover committed progress instead of restarting everything |

### **High-value distinctions**

| Do not confuse                             | Correct distinction                                            |
| ------------------------------------------ | -------------------------------------------------------------- |
| Timeout and confirmed failure              | Waiting limit versus established outcome                       |
| Retry and recovery                         | Another attempt versus restoration of safe progress            |
| Retry and reconciliation                   | Repeat operation versus determine authoritative outcome        |
| Backoff and jitter                         | Increasing delay versus randomized scheduling                  |
| Retry and circuit breaker                  | Attempt recovery versus suppress repeatedly failing calls      |
| Circuit breaker and bulkhead               | Dependency-health admission versus resource isolation          |
| Rate limiter and circuit breaker           | Throughput admission versus failure-based admission            |
| Model routing and model fallback           | Initial selection versus eligible failure recovery             |
| Fallback and bypass                        | Approved alternate path versus circumvention                   |
| Idempotency and compensation               | Prevent duplicate effects versus counteract an existing effect |
| Dependency state and agent run state       | Service health versus execution lifecycle                      |
| Local cancellation and remote cancellation | Stop waiting versus stop external execution                    |

## **44. Official technical references**

| Reference                                                                                                                                                                       | Learning purpose                                      |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------- |
| [Claude API errors](https://platform.claude.com/docs/en/api/errors?utm_source=chatgpt.com)                                                                                      | Provider error classifications                        |
| [Claude Python SDK](https://platform.claude.com/docs/en/cli-sdks-libraries/sdks/python?utm_source=chatgpt.com)                                                                  | Exception handling, retries and timeout configuration |
| [AWS — Timeouts, retries, and backoff with jitter](https://builder.aws.com/content/3EumjoZascWd1oZiEgL8ORlv3qE/timeouts-retries-and-backoff-with-jitter?utm_source=chatgpt.com) | Retry engineering and amplification                   |
| [AWS — Control and limit retry calls](https://docs.aws.amazon.com/wellarchitected/latest/framework/rel_mitigate_interaction_failure_limit_retries.html?utm_source=chatgpt.com)  | Bounded retry policies                                |
| [Microsoft — Circuit Breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker?utm_source=chatgpt.com)                                     | Dependency-health state management                    |
| [Microsoft — Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead?utm_source=chatgpt.com)                                                   | Resource and failure isolation                        |
| [Microsoft — Transient fault handling](https://learn.microsoft.com/en-us/azure/architecture/best-practices/transient-faults?utm_source=chatgpt.com)                             | Production recovery strategies                        |
| [Python asyncio tasks and timeouts](https://docs.python.org/3/library/asyncio-task.html?utm_source=chatgpt.com)                                                                 | Asynchronous execution and cancellation               |

The Claude SDK defaults and error semantics were checked against current documentation. The seven Python resilience scenarios were actually executed locally.

The banking architecture, configuration thresholds, simulators and proposed acceptance matrix are instructional designs. Live Claude integration, concurrent circuit-breaker enforcement, distributed recovery and production load behavior remain unverified.

## **45. Lesson summary**

**Failure classification**

Identify whether a failure is transient, permanent, business-related or ambiguous.

**Timeouts and deadlines**

Bound individual attempts and complete execution duration.

**Bounded retries**

Repeat only eligible operations within explicit budgets.

**Backoff and jitter**

Reduce pressure and prevent synchronized retry traffic.

**Circuit breakers**

Suppress calls to repeatedly failing dependencies.

**Bulkheads**

Prevent one dependency from exhausting unrelated resources.

**Safe fallback**

Preserve acceptable functionality without weakening safeguards.

**Reconciliation**

Establish authoritative outcomes after ambiguous external failures.

**Fault injection**

Verify recovery behavior at deliberate failure boundaries.

**Observability**

Measure first-attempt health, recovery effectiveness and actual business outcomes.

### **Final professional developer decision rule**

**Classify failure → Assess operation safety → Check remaining deadline → Verify retry eligibility → Apply circuit-breaker admission → Acquire bounded capacity → Execute with timeout → Back off when appropriate → Reconcile uncertain effects → Degrade or escalate → Record and verify the outcome.**

The most important principles to retain are:

**Timeout ≠ confirmed failure.**

**Transient failure ≠ safe retry.**

**More retries ≠ greater reliability.**

**Circuit breaker ≠ dependency repair.**

**Fallback ≠ authorization bypass.**

**A successful retry ≠ independently accepted business outcome.**

The objective of resilience engineering is to maintain predictable, safe and acceptable behavior even when parts of the system are failing.

# **CCDV-P learning progress**

**Overall curriculum**

# **12/54 · 22.2%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

6/6 completed

**Domain 2 — Production Integration**

2/7 · 28.6%

2.1 — Production Tool Integration and Contract Design

2.2 — Timeouts, Retries, Circuit Breakers and Recovery

2.3 — Rate Limits, Token Throughput, Queues and Backpressure

2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning

2.5 — Remote MCP, Authentication and Tool Contract Versioning

2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery

2.7 — Production RAG, Agentic Search and Grounding Diagnostics

Progress represents completed instructional walkthroughs, not independently demonstrated certification proficiency.

**Lesson 2.2 complete.**

## **Next: Lesson 2.3 — Rate Limits, Token Throughput, Queues and Backpressure**

We will cover:

- Claude API request and token rate limits.
- RPM, ITPM and OTPM.
- Token-bucket and leaky-bucket algorithms.
- Concurrency versus throughput.
- Rate-limit-aware request scheduling.
- Bounded queues and backpressure.
- Admission control and load shedding.
- Tenant fairness and resource isolation.
- Prompt caching and rate-limit consumption.
- Adaptive concurrency management.
- Practical Python rate-limiter implementation.
- Production AI gateway architecture.
