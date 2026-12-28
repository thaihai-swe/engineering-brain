# **Lesson 012 — Latency, Response Time, Service Time and Waiting Time**

## **Phase 02 — Performance, Mathematics and Measurement Fundamentals**

# **1. Lesson Context and Engineering Motivation**

In Lesson 011, we established the mathematical foundations of performance engineering: time units, CPU cycles, monotonic clocks, data sizes, bandwidth, resource estimation and numerical correctness.

We now move from measuring time to understanding **where time is spent inside a system**.

Consider a customer initiating a banking transfer. The customer presses the confirmation button and receives a successful response 350 milliseconds later.

What happened during those 350 milliseconds?

- Did the application consume 350 ms of CPU time?
- Did the database execute a query for 350 ms?
- Was the request waiting for a database connection?
- Was the transaction blocked by another transaction?
- Was the database waiting for durable transaction-log storage?
- Was the network responsible for most of the delay?

These are fundamentally different performance problems requiring different engineering solutions.

\#chatgpt-mermaid-\_r_c8l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c8l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c8l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c8l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c8l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c8l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c8l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c8l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c8l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c8l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c8l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c8l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c8l\_ p{margin:0;}#chatgpt-mermaid-\_r_c8l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c8l\_ .label text,#chatgpt-mermaid-\_r_c8l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ .node rect,#chatgpt-mermaid-\_r_c8l\_ .node circle,#chatgpt-mermaid-\_r_c8l\_ .node ellipse,#chatgpt-mermaid-\_r_c8l\_ .node polygon,#chatgpt-mermaid-\_r_c8l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .rough-node .label text,#chatgpt-mermaid-\_r_c8l\_ .node .label text,#chatgpt-mermaid-\_r_c8l\_ .image-shape .label,#chatgpt-mermaid-\_r_c8l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c8l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .rough-node .label,#chatgpt-mermaid-\_r_c8l\_ .node .label,#chatgpt-mermaid-\_r_c8l\_ .image-shape .label,#chatgpt-mermaid-\_r_c8l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c8l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c8l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c8l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c8l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c8l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c8l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c8l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c8l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c8l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c8l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c8l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c8l\_ .icon-shape,#chatgpt-mermaid-\_r_c8l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c8l\_ .icon-shape p,#chatgpt-mermaid-\_r_c8l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c8l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c8l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c8l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c8l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c8l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c8l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c8l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c8l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c8l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c8l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c8l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c8l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c8l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c8l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c8l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c8l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .node rect,#chatgpt-mermaid-\_r_c8l\_ .node circle,#chatgpt-mermaid-\_r_c8l\_ .node ellipse,#chatgpt-mermaid-\_r_c8l\_ .node polygon,#chatgpt-mermaid-\_r_c8l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c8l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c8l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c8l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c8l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c8l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomerNetworkAPI GatewayApplicationConnection PoolDatabaseTransaction LogStorageReplica

Every component can introduce processing time, waiting time or communication delay.

A senior performance engineer must understand not only how long a request takes, but also:

- Where the measurement begins and ends.
- Which resources are actively performing work.
- Which resources are saturated.
- Which operations are waiting.
- Which operations execute concurrently.
- Which operations determine the critical path.
- Whether an optimization improves customer-visible performance.

**The fundamental principle of this lesson is that response time is not equivalent to execution time, and execution time is not necessarily equivalent to CPU time.**

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisites**

| Previous lesson                   | Relevant foundation                             |
| --------------------------------- | ----------------------------------------------- |
| 004 — Non-Functional Requirements | Performance requirements and quality attributes |
| 005 — Client-Server Architecture  | Request lifecycle and communication             |
| 006 — State and Persistence       | Cache, sessions and durable storage             |
| 007 — Correctness and Invariants  | Transaction correctness                         |
| 009 — HLD and LLD                 | Component and interaction diagrams              |
| 010 — Engineering Trade-offs      | Architecture optimization                       |
| 011 — Engineering Calculations    | Time, clocks, units and bandwidth               |

## **2.2. Learning objectives**

After this lesson, you should be able to:

- Define latency, response time, service time and waiting time precisely.
- Decompose end-to-end latency across architectural boundaries.
- Calculate network propagation and transmission delays.
- Analyze serial and parallel request execution.
- Identify critical paths in dependency graphs.
- Construct latency budgets and propagate deadlines.
- Understand latency amplification and tail latency.
- Explain why resource saturation produces nonlinear waiting times.
- Interpret distributed traces without double-counting durations.
- Instrument C#/.NET applications using monotonic clocks and activities.
- Design controlled Python timing and concurrency experiments.
- Diagnose enterprise banking transaction latency systematically.

# **3. Terminology and Foundational Concepts**

## **3.1. Core performance terminology**

Performance terminology is not completely standardized across operating systems, networking, databases and queueing theory.

We will use the following explicit definitions throughout this lesson.

| Term               | Definition                                                                   |
| ------------------ | ---------------------------------------------------------------------------- |
| Latency            | Time between a defined initiating event and corresponding observed event     |
| Response time      | Time from request submission to the defined response-completion boundary     |
| Service time       | Time during which a modeled service facility is occupied servicing a request |
| Waiting time       | Time spent waiting for a required resource or service opportunity            |
| Queueing delay     | Time spent waiting in a queue before service                                 |
| Processing time    | Time spent performing a defined processing stage                             |
| Execution time     | Elapsed duration of a defined execution interval                             |
| CPU time           | Time attributed to execution on CPU resources                                |
| Turnaround time    | Time from job submission until job completion                                |
| Network latency    | Delay across a defined network communication boundary                        |
| End-to-end latency | Duration across the complete user-visible operation                          |
| Component latency  | Duration measured across one component's boundary                            |
| Jitter             | Variation in delay, under a specified measurement definition                 |

Service time is particularly dependent on the resource being modeled.

For example, a database connection can remain occupied while its associated query waits for storage I/O. From the connection pool's perspective, that interval is service time. From the CPU's perspective, much of it is waiting time.

## **3.2. Basic request timeline**

For a simple single-queue service facility:

\\[ R=W_q+S \\]

Where:

- \\(R\\): response time.
- \\(W_q\\): queueing time.
- \\(S\\): service time.

Example:

\\[ R=40+70=110\ ms \\]

This equation is foundational, but complex systems may contain multiple queues, nested services and overlapping execution intervals.

## **3.3. CPU time versus service time**

Suppose an application holds a database connection for 100 ms.

| Activity               | Duration |
| ---------------------- | -------- |
| Query preparation      | 5 ms     |
| Database CPU execution | 15 ms    |
| Lock waiting           | 30 ms    |
| Storage waiting        | 40 ms    |
| Result processing      | 10 ms    |
| Total                  | 100 ms   |

The connection is occupied for 100 ms, but the database CPU execution portion is only 15 ms.

Optimizing database CPU instructions cannot eliminate the 70 ms spent waiting for locks and storage.

## **3.4. Time to first byte versus time to last byte**

HTTP performance can be measured using different completion boundaries.

TTFB includes all activities between the selected starting boundary and receipt of the first response byte.

A streaming API may have excellent TTFB but take several seconds to complete the full response.

Similarly, an HTTP `202 Accepted` response may be fast even though the associated business operation remains incomplete.

# **4. Conceptual Mental Models**

## **4.1. Latency as a journey through resources**

A request is not continuously executing.

It moves through a network of resources, queues and service facilities.

\#chatgpt-mermaid-\_r_c92\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c92\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c92\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c92\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c92\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c92\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c92\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c92\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c92\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c92\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c92\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c92\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c92\_ p{margin:0;}#chatgpt-mermaid-\_r_c92\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c92\_ .label text,#chatgpt-mermaid-\_r_c92\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ .node rect,#chatgpt-mermaid-\_r_c92\_ .node circle,#chatgpt-mermaid-\_r_c92\_ .node ellipse,#chatgpt-mermaid-\_r_c92\_ .node polygon,#chatgpt-mermaid-\_r_c92\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .rough-node .label text,#chatgpt-mermaid-\_r_c92\_ .node .label text,#chatgpt-mermaid-\_r_c92\_ .image-shape .label,#chatgpt-mermaid-\_r_c92\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c92\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .rough-node .label,#chatgpt-mermaid-\_r_c92\_ .node .label,#chatgpt-mermaid-\_r_c92\_ .image-shape .label,#chatgpt-mermaid-\_r_c92\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c92\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c92\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c92\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c92\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c92\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c92\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c92\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c92\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c92\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c92\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c92\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c92\_ .icon-shape,#chatgpt-mermaid-\_r_c92\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c92\_ .icon-shape p,#chatgpt-mermaid-\_r_c92\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c92\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c92\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c92\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c92\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c92\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c92\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c92\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c92\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c92\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c92\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c92\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c92\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c92\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c92\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c92\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c92\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .node rect,#chatgpt-mermaid-\_r_c92\_ .node circle,#chatgpt-mermaid-\_r_c92\_ .node ellipse,#chatgpt-mermaid-\_r_c92\_ .node polygon,#chatgpt-mermaid-\_r_c92\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c92\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c92\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c92\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c92\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c92\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request arrivalCPU queueApplication CPUConnection queueDatabase connectionLock queueDatabase executionStorage queueDurable writeResponse

At different moments, the request may be:

- Running on a CPU.
- Ready to run but waiting for CPU scheduling.
- Waiting for a database connection.
- Waiting for a transaction lock.
- Waiting for network data.
- Waiting for storage completion.
- Suspended as an asynchronous continuation.
- Waiting for a downstream service.

## **4.2. Three fundamental sources of latency**

Most latency components can be categorized into three broad groups.

**Processing**

CPU execution, parsing, encryption, query operators and serialization.

**Waiting**

Queues, scheduling, locks, connection pools and resource contention.

**Communication**

Propagation, transmission, protocol exchanges and remote dependencies.

The categories must be defined without overlapping intervals when constructing an additive latency model.

## **4.3. Latency is boundary-dependent**

Consider the following measurements for one request.

| Measurement boundary | Observed duration |
| -------------------- | ----------------- |
| Database query       | 12 ms             |
| Repository method    | 35 ms             |
| Application handler  | 75 ms             |
| API gateway          | 110 ms            |
| Customer device      | 180 ms            |

All five measurements may be correct.

The mistake would be to add them:

\\[ 12+35+75+110+180=412\ ms \\]

These are nested measurements, not five independent sequential operations.

The actual customer-visible response time remains 180 ms.

## **4.4. Latency versus throughput**

Latency measures time per operation.

Throughput measures completed operations per unit of time.

A system may process requests concurrently.

Suppose 100 requests are completed together after 100 ms.

\\[ Throughput=\frac{100}{0.1}=1000\ RPS \\]

Each request still experiences approximately 100 ms of latency.

High throughput does not automatically imply low latency.

Lesson 013 will investigate this distinction in greater depth.

# **5. Mathematical Foundations and Formal Definitions**

## **5.1. Arrival, start and completion timestamps**

For request \\(i\\), define:

\\[ a_i=ArrivalTime \\]

\\[ b_i=ServiceStartTime \\]

\\[ c_i=CompletionTime \\]

Then:

\\[ W_i=b_i-a_i \\]

\\[ S_i=c_i-b_i \\]

\\[ R_i=c_i-a_i \\]

Substitution gives:

\\[ R_i=(b_i-a_i)+(c_i-b_i) \\]

Therefore:

\\[ \boxed{R_i=W_i+S_i} \\]

This identity assumes one contiguous service interval.

For a request that repeatedly releases and reacquires resources, a more detailed timeline is required.

## **5.2. Single-server FIFO queue recurrence**

For requests arriving in order, with service durations \\(S_i\\):

\\[ b_i=\max(a_i,c\_{i-1}) \\]

\\[ c_i=b_i+S_i \\]

Therefore:

\\[ W_i=\max(0,c\_{i-1}-a_i) \\]

Suppose four requests arrive at 0, 3, 7 and 15 ms, each requiring 5 ms of service.

| Request | Arrival | Service starts | Completion | Waiting | Response |
| ------- | ------- | -------------- | ---------- | ------- | -------- |
| A       | 0       | 0              | 5          | 0       | 5        |
| B       | 3       | 5              | 10         | 2       | 7        |
| C       | 7       | 10             | 15         | 3       | 8        |
| D       | 15      | 15             | 20         | 0       | 5        |

Waiting

Service

The service time remains constant at 5 ms. Response time changes because of queueing.

## **5.3. Serial latency composition**

For \\(n\\) strictly sequential operations:

\\[ T\_{serial}=\sum\_{i=1}^{n}T_i \\]

For three downstream operations:

\\[ T_A=20\ ms \\]

\\[ T_B=40\ ms \\]

\\[ T_C=30\ ms \\]

Then:

\\[ T\_{serial}=90\ ms \\]

## **5.4. Parallel latency composition**

For independent operations starting simultaneously, where all must complete:

\\[ T\_{parallel}=\max(T_1,T_2,\ldots,T_n) \\]

Therefore:

\\[ T\_{parallel}=\max(20,40,30)=40\ ms \\]

The theoretical reduction is:

\\[ 90-40=50\ ms \\]

The theoretical speedup is:

\\[ Speedup=\frac{90}{40}=2.25 \\]

This excludes scheduling overhead, shared-resource contention and fan-in processing.

## **5.5. Critical-path model**

Represent the execution plan as a directed acyclic graph:

\\[ G=(V,E) \\]

Each vertex \\(v\\) has duration \\(d(v)\\).

The earliest completion time is:

\\[ F(v)=d(v)+\max\_{u\in Pred(v)}F(u) \\]

For a source vertex:

\\[ F(v)=d(v) \\]

The total completion time is:

\\[ T\_{critical}=\max\_{v\in Sinks(G)}F(v) \\]

The critical path is the longest duration-dependent path through the graph.

\#chatgpt-mermaid-\_r_c9k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c9k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c9k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c9k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c9k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c9k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c9k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c9k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c9k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c9k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c9k\_ p{margin:0;}#chatgpt-mermaid-\_r_c9k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c9k\_ .label text,#chatgpt-mermaid-\_r_c9k\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ .node rect,#chatgpt-mermaid-\_r_c9k\_ .node circle,#chatgpt-mermaid-\_r_c9k\_ .node ellipse,#chatgpt-mermaid-\_r_c9k\_ .node polygon,#chatgpt-mermaid-\_r_c9k\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .rough-node .label text,#chatgpt-mermaid-\_r_c9k\_ .node .label text,#chatgpt-mermaid-\_r_c9k\_ .image-shape .label,#chatgpt-mermaid-\_r_c9k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c9k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .rough-node .label,#chatgpt-mermaid-\_r_c9k\_ .node .label,#chatgpt-mermaid-\_r_c9k\_ .image-shape .label,#chatgpt-mermaid-\_r_c9k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c9k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c9k\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9k\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9k\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c9k\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c9k\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9k\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c9k\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c9k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c9k\_ .icon-shape,#chatgpt-mermaid-\_r_c9k\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c9k\_ .icon-shape p,#chatgpt-mermaid-\_r_c9k\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c9k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c9k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c9k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c9k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c9k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c9k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c9k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c9k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c9k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c9k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c9k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c9k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c9k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .node rect,#chatgpt-mermaid-\_r_c9k\_ .node circle,#chatgpt-mermaid-\_r_c9k\_ .node ellipse,#chatgpt-mermaid-\_r_c9k\_ .node polygon,#chatgpt-mermaid-\_r_c9k\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c9k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c9k\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c9k\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c9k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Gateway: 5 msAuthentication: 15 msFraud check: 40 msCustomer lookup: 20 msTransaction: 30 msResponse: 5 ms

The two paths have durations:

\\[ P_1=5+15+40+30+5=95\ ms \\]

\\[ P_2=5+15+20+30+5=75\ ms \\]

The critical path is 95 ms.

Optimizing the customer lookup from 20 ms to 10 ms does not improve total latency under these assumptions.

## **5.6. Interactive critical-path demonstration**

Serial executionParallel execution

Authentication

**15 ms**

Fraud check

**40 ms**

Customer lookup

**20 ms**

Transaction

**30 ms**

End-to-end latency

# **95 ms**

Parallelization savings

# **20 ms**

Theoretical speedup

## **1.21×**

Parallel branch bottleneck

**Fraud check**

Deterministic dependency model. Assumes independent branches and sufficient execution resources.

# **6. Internal Architecture and Component Mechanisms**

## **6.1. Complete latency stack**

A modern banking request can cross multiple hardware and software layers.

\#chatgpt-mermaid-\_r_caa\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_caa\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_caa\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_caa\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_caa\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_caa\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_caa\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_caa\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_caa\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_caa\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_caa\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_caa\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_caa\_ p{margin:0;}#chatgpt-mermaid-\_r_caa\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_caa\_ .label text,#chatgpt-mermaid-\_r_caa\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ .node rect,#chatgpt-mermaid-\_r_caa\_ .node circle,#chatgpt-mermaid-\_r_caa\_ .node ellipse,#chatgpt-mermaid-\_r_caa\_ .node polygon,#chatgpt-mermaid-\_r_caa\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .rough-node .label text,#chatgpt-mermaid-\_r_caa\_ .node .label text,#chatgpt-mermaid-\_r_caa\_ .image-shape .label,#chatgpt-mermaid-\_r_caa\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_caa\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .rough-node .label,#chatgpt-mermaid-\_r_caa\_ .node .label,#chatgpt-mermaid-\_r_caa\_ .image-shape .label,#chatgpt-mermaid-\_r_caa\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_caa\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_caa\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_caa\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_caa\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_caa\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_caa\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_caa\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_caa\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_caa\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_caa\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_caa\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_caa\_ .icon-shape,#chatgpt-mermaid-\_r_caa\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_caa\_ .icon-shape p,#chatgpt-mermaid-\_r_caa\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_caa\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_caa\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_caa\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_caa\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_caa\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_caa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_caa\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_caa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_caa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_caa\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_caa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_caa\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_caa\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_caa\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_caa\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_caa\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .node rect,#chatgpt-mermaid-\_r_caa\_ .node circle,#chatgpt-mermaid-\_r_caa\_ .node ellipse,#chatgpt-mermaid-\_r_caa\_ .node polygon,#chatgpt-mermaid-\_r_caa\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_caa\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_caa\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_caa\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_caa\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_caa\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client applicationDNS resolutionTCP or QUIC connectionTLS securityNetwork transportLoad balancerAPI gatewayAuthentication middlewareApplication handlerThread schedulingDatabase connection poolDatabase query engineLock managerBuffer poolStorage subsystemTransaction log managerDurable storageSynchronous replica

Not every request executes every stage. Persistent connections, cached DNS, authentication caches and database buffer pools can eliminate or reduce particular costs.

## **6.2. Operating-system scheduling latency**

A thread may exist in several scheduling states.

\#chatgpt-mermaid-\_r_cab\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cab\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cab\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cab\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cab\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cab\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cab\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cab\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cab\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cab\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cab\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cab\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cab\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cab\_ p{margin:0;}#chatgpt-mermaid-\_r_cab\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cab\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_cab\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_cab\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cab\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_cab\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_cab\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_cab\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_cab\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cab\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_cab\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_cab\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_cab\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cab\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cab\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cab\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_cab\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cab\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cab\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_cab\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_cab\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cab\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cab\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cab\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cab\_ .cluster-label,#chatgpt-mermaid-\_r_cab\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_cab\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cab\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_cab\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_cab\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cab\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_cab\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_cab\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cab\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_cab\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_cab\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_cab\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_cab\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_cab\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_cab\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_cab\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cab\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cab\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cab\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cab\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cab\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cab\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cab\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cab\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ReadyRunningBlockedCompletedScheduler dispatchPreemptionI/O or synchronization waitResource becomesavailable

Important intervals:

| Interval              | Meaning                        |
| --------------------- | ------------------------------ |
| Ready → Running       | Scheduler waiting time         |
| Running               | CPU execution                  |
| Running → Blocked     | Waiting for external condition |
| Blocked → Ready       | Resource or I/O completion     |
| Ready → Running again | Rescheduling delay             |

An I/O operation completing does not guarantee immediate application execution. The continuation may still wait for an available worker.

## **6.3. Context-switch overhead**

A context switch may involve saving and restoring architectural state, scheduler bookkeeping, switching address-space context where necessary and disruption of cache or TLB locality.

A simplified model is:

\\[ T\_{switch,total}=N\_{switch}\times C\_{switch} \\]

Suppose a workload experiences 10,000 context switches per second, with an illustrative average direct cost of 2 µs.

\\[ 10000\times2\times10^{-6}=0.02 \\]

That corresponds to 0.02 CPU-seconds per second, or approximately 2% of one core.

Indirect cache and scheduling effects may increase the effective cost.

The 2 µs value is an assumption, not a universal context-switch benchmark.

## **6.4. Asynchronous I/O latency**

Asynchronous I/O changes resource occupancy, not the physical speed of the downstream operation.

If a database operation takes 100 ms, using `await` does not automatically reduce that operation to 10 ms.

The benefit is that a worker thread can service other requests while waiting, potentially reducing application-level queueing under load.

## **6.5. Database connection pool waiting**

\#chatgpt-mermaid-\_r_cai\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cai\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cai\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cai\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cai\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cai\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cai\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cai\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cai\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cai\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cai\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cai\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cai\_ p{margin:0;}#chatgpt-mermaid-\_r_cai\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cai\_ .label text,#chatgpt-mermaid-\_r_cai\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ .node rect,#chatgpt-mermaid-\_r_cai\_ .node circle,#chatgpt-mermaid-\_r_cai\_ .node ellipse,#chatgpt-mermaid-\_r_cai\_ .node polygon,#chatgpt-mermaid-\_r_cai\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .rough-node .label text,#chatgpt-mermaid-\_r_cai\_ .node .label text,#chatgpt-mermaid-\_r_cai\_ .image-shape .label,#chatgpt-mermaid-\_r_cai\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cai\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .rough-node .label,#chatgpt-mermaid-\_r_cai\_ .node .label,#chatgpt-mermaid-\_r_cai\_ .image-shape .label,#chatgpt-mermaid-\_r_cai\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cai\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cai\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cai\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cai\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cai\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cai\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cai\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cai\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cai\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cai\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cai\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cai\_ .icon-shape,#chatgpt-mermaid-\_r_cai\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cai\_ .icon-shape p,#chatgpt-mermaid-\_r_cai\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cai\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cai\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cai\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cai\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cai\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cai\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cai\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cai\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cai\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cai\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cai\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cai\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .node rect,#chatgpt-mermaid-\_r_cai\_ .node circle,#chatgpt-mermaid-\_r_cai\_ .node ellipse,#chatgpt-mermaid-\_r_cai\_ .node polygon,#chatgpt-mermaid-\_r_cai\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cai\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cai\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cai\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cai\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cai\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application requestsConnection available?Acquire connectionPool wait queueExecute transactionRelease connectionYesNo

Connection acquisition time can include:

- Waiting for an existing connection.
- Creating a new physical connection.
- Authentication and protocol initialization.
- Connection validation or reset.

A slow `OpenAsync()` call does not necessarily indicate a slow database query.

## **6.6. Database execution and storage latency**

A database query can encounter:

| Component      | Latency mechanism                 |
| -------------- | --------------------------------- |
| Parser         | SQL syntax processing             |
| Binder         | Object and column resolution      |
| Optimizer      | Plan selection                    |
| Executor       | Operator execution                |
| Lock manager   | Transaction lock waiting          |
| Buffer pool    | Page lookup and page availability |
| Storage engine | Physical page reads and writes    |
| Log manager    | WAL or transaction-log generation |
| Replication    | Remote durability acknowledgments |

A buffer-pool hit may avoid a physical storage read. A transaction commit may nevertheless require a durable log flush.

Read latency and commit latency therefore require different diagnostic approaches.

# **7. Detailed Algorithms and Execution Flows**

## **7.1. Network latency decomposition**

For a single network path, a simplified model is:

\\[ T\_{network}= T\_{processing}+ T\_{queueing}+ T\_{transmission}+ T\_{propagation} \\]

Across multiple network links:

\\[ T\_{path}= \sum\_{i=1}^{n} \left( T\_{proc,i}+T\_{queue,i}+T\_{trans,i}+T\_{prop,i} \right) \\]

This is a simplified store-and-forward model. Packet pipelining and cut-through forwarding can introduce overlap.

## **7.2. Propagation delay**

Propagation delay is the time required for a signal to travel through a physical medium.

\\[ T\_{prop}=\frac{Distance}{PropagationSpeed} \\]

Light travels through optical fiber at approximately:

\\[ v\approx2\times10^8\ m/s \\]

For a 1,000 km fiber path:

\\[ T\_{prop}= \frac{10^6}{2\times10^8} =0.005\ s \\]

\\[ T\_{prop}=5\ ms \\]

The propagation-only round-trip lower bound is approximately 10 ms.

Actual fiber routes are often longer than geographic straight-line distances.

## **7.3. Transmission delay**

Transmission delay is the time required to place the bits of a packet or message onto a link.

\\[ T\_{trans}=\frac{L}{B} \\]

Where \\(L\\) is measured in bits and \\(B\\) in bits per second.

For a 1,500-byte packet on a 100 Mbit/s link:

\\[ T\_{trans}= \frac{1500\times8}{100\times10^6} \\]

\\[ T\_{trans}=120\ \mu s \\]

Propagation delay depends primarily on distance. Transmission delay depends on data size and link rate.

## **7.4. Interactive network latency model**

Fiber path distance

**1,000 km**

Link bandwidth

**100 Mbit/s**

Payload size

**1,500 B**

Additional queueing and processing

**2 ms**

Modeled one-way latency

# **7.120 ms**

Propagation

**5.000 ms**

Transmission

**0.120 ms**

Queueing and processing

**2.000 ms**

Single-path educational model. Excludes packetization, retransmissions, handshake exchanges and congestion-control dynamics.

## **7.5. DNS resolution latency**

DNS resolution may involve browser caches, operating-system caches, recursive resolvers and authoritative name servers.

DNS hierarchyRecursive resolverClientDNS hierarchyRecursive resolverClient#chatgpt-mermaid-\_r_cbh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cbh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cbh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cbh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cbh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cbh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cbh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cbh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cbh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cbh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cbh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cbh\_ p{margin:0;}#chatgpt-mermaid-\_r_cbh\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cbh\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbh\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbh\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cbh\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbh\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbh\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbh\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cbh\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbh\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbh\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbh\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cbh\_ .labelText,#chatgpt-mermaid-\_r_cbh\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbh\_ .loopText,#chatgpt-mermaid-\_r_cbh\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbh\_ .sectionTitle,#chatgpt-mermaid-\_r_cbh\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbh\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cbh\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cbh\_ .noteText,#chatgpt-mermaid-\_r_cbh\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cbh\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cbh\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cbh\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cbh\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cbh\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cbh\_ .actor-man circle,#chatgpt-mermaid-\_r_cbh\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cbh\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cbh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cbh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cbh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cbh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cbh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cbh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}alt[Cached record available][Cache miss]Resolve banking API hostnameCached addressRequired DNS queriesDNS recordsResolved address

A cache hit can avoid remote resolution work. A cache miss may require multiple network exchanges.

DNS latency depends on caching, resolver location, transport, delegation and failures.

## **7.6. TCP and TLS handshake latency**

A conventional new TCP connection requires a three-way handshake.

ServerClientServerClient#chatgpt-mermaid-\_r_cbo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cbo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cbo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cbo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cbo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cbo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cbo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cbo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cbo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cbo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cbo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cbo\_ p{margin:0;}#chatgpt-mermaid-\_r_cbo\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cbo\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbo\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbo\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cbo\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbo\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbo\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbo\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cbo\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbo\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cbo\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbo\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cbo\_ .labelText,#chatgpt-mermaid-\_r_cbo\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbo\_ .loopText,#chatgpt-mermaid-\_r_cbo\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbo\_ .sectionTitle,#chatgpt-mermaid-\_r_cbo\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cbo\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cbo\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cbo\_ .noteText,#chatgpt-mermaid-\_r_cbo\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cbo\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cbo\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cbo\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cbo\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cbo\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cbo\_ .actor-man circle,#chatgpt-mermaid-\_r_cbo\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cbo\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cbo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cbo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cbo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cbo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cbo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cbo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}TCP connection establishedSYNSYN-ACKACKTLS ClientHelloTLS server handshake messagesTLS Finished and application dataApplication response

For a conventional full TLS 1.3 handshake over a newly established TCP connection, a useful simplified model is:

| Stage                           | Approximate network cost     |
| ------------------------------- | ---------------------------- |
| TCP establishment               | 1 RTT                        |
| TLS 1.3 establishment           | 1 RTT                        |
| HTTP request and first response | 1 RTT plus server processing |

For a 40 ms RTT and 20 ms server processing:

\\[ T\approx3(40)+20=140\ ms \\]

This excludes DNS, payload transmission, certificate processing and other overhead.

With an established reusable connection:

\\[ T\approx40+20=60\ ms \\]

TLS resumption, QUIC, TCP Fast Open and protocol-specific behavior can change the number of required round trips.

Financial transfers should not be made replayable merely to reduce handshake latency. TLS early data requires particular care because of replay risks.

## **7.7. Serialization and deserialization latency**

A request payload may pass through:

\#chatgpt-mermaid-\_r_cbv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cbv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cbv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cbv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cbv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cbv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cbv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cbv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cbv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cbv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cbv\_ p{margin:0;}#chatgpt-mermaid-\_r_cbv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cbv\_ .label text,#chatgpt-mermaid-\_r_cbv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ .node rect,#chatgpt-mermaid-\_r_cbv\_ .node circle,#chatgpt-mermaid-\_r_cbv\_ .node ellipse,#chatgpt-mermaid-\_r_cbv\_ .node polygon,#chatgpt-mermaid-\_r_cbv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .rough-node .label text,#chatgpt-mermaid-\_r_cbv\_ .node .label text,#chatgpt-mermaid-\_r_cbv\_ .image-shape .label,#chatgpt-mermaid-\_r_cbv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cbv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .rough-node .label,#chatgpt-mermaid-\_r_cbv\_ .node .label,#chatgpt-mermaid-\_r_cbv\_ .image-shape .label,#chatgpt-mermaid-\_r_cbv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cbv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cbv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cbv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cbv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cbv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cbv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cbv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cbv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cbv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cbv\_ .icon-shape,#chatgpt-mermaid-\_r_cbv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cbv\_ .icon-shape p,#chatgpt-mermaid-\_r_cbv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cbv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cbv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cbv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cbv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cbv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cbv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cbv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cbv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cbv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cbv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cbv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cbv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cbv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cbv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cbv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .node rect,#chatgpt-mermaid-\_r_cbv\_ .node circle,#chatgpt-mermaid-\_r_cbv\_ .node ellipse,#chatgpt-mermaid-\_r_cbv\_ .node polygon,#chatgpt-mermaid-\_r_cbv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cbv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cbv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cbv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cbv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cbv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application objectSerializerEncoded bytesNetworkDeserializerApplication object

A simple processing model is:

\\[ T\_{serialize}=T\_{fixed}+\frac{D}{V\_{serialize}} \\]

Where \\(V\_{serialize}\\) is effective serialization throughput.

For a 2 MB payload, serialization throughput of 200 MB/s and fixed overhead of 0.2 ms:

\\[ T\_{serialize}=0.2+10=10.2\ ms \\]

Serialization cost may also depend on object complexity, allocations, escaping, schema validation and runtime implementation.

## **7.8. Transaction commit latency**

For a banking transfer requiring local durable logging and synchronous replication:

Synchronous replicaLocal durable logPrimary databaseApplicationSynchronous replicaLocal durable logPrimary databaseApplication#chatgpt-mermaid-\_r_cc0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cc0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cc0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cc0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cc0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cc0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cc0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cc0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cc0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cc0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cc0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cc0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cc0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cc0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cc0\_ p{margin:0;}#chatgpt-mermaid-\_r_cc0\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cc0\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cc0\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cc0\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cc0\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cc0\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cc0\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cc0\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cc0\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cc0\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cc0\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cc0\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cc0\_ .labelText,#chatgpt-mermaid-\_r_cc0\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cc0\_ .loopText,#chatgpt-mermaid-\_r_cc0\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cc0\_ .sectionTitle,#chatgpt-mermaid-\_r_cc0\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cc0\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cc0\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cc0\_ .noteText,#chatgpt-mermaid-\_r_cc0\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cc0\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cc0\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cc0\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cc0\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cc0\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cc0\_ .actor-man circle,#chatgpt-mermaid-\_r_cc0\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cc0\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cc0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cc0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cc0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cc0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cc0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cc0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cc0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}par[Local durability][Remote durability]COMMITFlush required log recordsDurable acknowledgmentReplicate required log recordsRequired acknowledgmentCommit successful

If the two durability branches overlap:

\\[ T\_{commit}\approx T\_{coordination}+ \max(T\_{local},T\_{remote}) \\]

If the implementation requires sequential dependencies, the durations may instead add.

The actual acknowledgment contract depends on the database engine and replication configuration.

A remote acknowledgment may represent receipt, durable flush or application of changes. These are not equivalent durability or visibility guarantees.

# **8. Internal Architecture Diagrams and Request Timelines**

## **8.1. End-to-end request waterfall**

Consider a simplified banking request with the following non-overlapping stages.

Processing

Waiting

Network

Commit

Illustrative request waterfall: 195 ms total.

Latency composition:

| Category              | Duration | Contribution |
| --------------------- | -------- | ------------ |
| Processing stages     | 60 ms    | 30.77%       |
| Resource waiting      | 65 ms    | 33.33%       |
| Network communication | 50 ms    | 25.64%       |
| Transaction commit    | 20 ms    | 10.26%       |
| Total                 | 195 ms   | 100%         |

The processing category is not necessarily pure CPU time. Query execution, for example, may contain internal I/O waits.

## **8.2. Distributed tracing architecture**

Distributed tracing represents an operation as a collection of causally related spans.

\#chatgpt-mermaid-\_r_cd7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cd7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cd7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cd7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cd7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cd7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cd7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cd7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cd7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cd7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cd7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cd7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cd7\_ p{margin:0;}#chatgpt-mermaid-\_r_cd7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cd7\_ .label text,#chatgpt-mermaid-\_r_cd7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ .node rect,#chatgpt-mermaid-\_r_cd7\_ .node circle,#chatgpt-mermaid-\_r_cd7\_ .node ellipse,#chatgpt-mermaid-\_r_cd7\_ .node polygon,#chatgpt-mermaid-\_r_cd7\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .rough-node .label text,#chatgpt-mermaid-\_r_cd7\_ .node .label text,#chatgpt-mermaid-\_r_cd7\_ .image-shape .label,#chatgpt-mermaid-\_r_cd7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cd7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .rough-node .label,#chatgpt-mermaid-\_r_cd7\_ .node .label,#chatgpt-mermaid-\_r_cd7\_ .image-shape .label,#chatgpt-mermaid-\_r_cd7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cd7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cd7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cd7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cd7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cd7\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cd7\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cd7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cd7\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cd7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cd7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cd7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cd7\_ .icon-shape,#chatgpt-mermaid-\_r_cd7\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cd7\_ .icon-shape p,#chatgpt-mermaid-\_r_cd7\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cd7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cd7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cd7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cd7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cd7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cd7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cd7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cd7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cd7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cd7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cd7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cd7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cd7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cd7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cd7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cd7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .node rect,#chatgpt-mermaid-\_r_cd7\_ .node circle,#chatgpt-mermaid-\_r_cd7\_ .node ellipse,#chatgpt-mermaid-\_r_cd7\_ .node polygon,#chatgpt-mermaid-\_r_cd7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cd7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cd7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cd7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cd7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cd7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trace ID:banking-transfer-001Client spanGateway spanApplication spanAuthentication spanFraud detection spanDatabase transaction spanConnection acquisition spanSQL execution spanCommit span

A span commonly contains:

| Attribute       | Purpose                                        |
| --------------- | ---------------------------------------------- |
| Trace ID        | Identifies the distributed trace               |
| Span ID         | Identifies an individual operation             |
| Parent span ID  | Establishes parent-child relationships         |
| Start timestamp | Operation start                                |
| End timestamp   | Operation completion                           |
| Duration        | Elapsed operation time                         |
| Span kind       | Client, server, producer, consumer or internal |
| Status          | Operation outcome                              |
| Attributes      | Operation metadata                             |
| Events          | Significant occurrences within the span        |
| Links           | Additional causal relationships                |

The W3C Trace Context standard defines interoperable context propagation using headers such as `traceparent` and `tracestate`.

## **8.3. Inclusive versus exclusive duration**

Consider an application span lasting 100 ms with two overlapping child spans.

Child intervals:

\\[ A=[10,60] \\]

\\[ B=[40,90] \\]

The overlap is 20 ms.

The union of the child intervals is:

\\[ |A\cup B|=50+50-20=80\ ms \\]

Therefore, the parent's exclusive elapsed duration is:

\\[ T\_{exclusive}=100-80=20\ ms \\]

The incorrect calculation would be:

\\[ 100-50-50=0 \\]

The general equation is:

\\[ T\_{exclusive}(P)= |P|-\left|\bigcup_i(C_i\cap P)\right| \\]

Exclusive elapsed duration is not equivalent to exclusive CPU time. The parent may perform work concurrently with its children, or wait for an uninstrumented dependency.

## **8.4. Interval-union algorithm**

To calculate covered child-span duration:

1. Clip child intervals to the parent interval.
2. Discard empty intervals.
3. Sort intervals by starting timestamp.
4. Merge overlapping intervals.
5. Sum merged interval lengths.
6. Subtract the result from the parent duration.

Complexity:

\\[ Time=O(n\log n) \\]

\\[ Space=O(n) \\]

This is useful for building trace-analysis and execution-plan-analysis tooling.

# **9. Worked Calculations — Latency Distributions and Tail Latency**

## **9.1. Why averages are insufficient**

Consider two systems, each serving 100 requests.

| System   | Workload distribution                   |
| -------- | --------------------------------------- |
| System A | All 100 requests take 100 ms            |
| System B | 95 requests take 50 ms; 5 take 1,050 ms |

System A mean:

\\[ \bar{x}\_A=100\ ms \\]

System B mean:

\\[ \bar{x}\_B= \frac{95(50)+5(1050)}{100} \\]

\\[ \bar{x}\_B=100\ ms \\]

Both systems have identical average latency.

Their customer experience is substantially different.

**System A — consistent latency**

100 requests at 100 ms.

**System B — long-tail latency**

95 requests at 50 ms

5 requests at 1,050 ms

## **9.2. Percentiles**

The \\(p\\)-quantile of a latency distribution can be defined as:

\\[ Q(p)=\inf\\{x:F(x)\geq p\\} \\]

Where \\(F(x)\\) is the cumulative distribution function.

For empirical observations, one common method is the nearest-rank estimator.

Given sorted observations:

\\[ x\_{(1)}\leq x\_{(2)}\leq\cdots\leq x\_{(n)} \\]

Then:

\\[ Q(p)=x\_{(\lceil pn\rceil)} \\]

| Percentile | Interpretation                                   |
| ---------- | ------------------------------------------------ |
| p50        | Median latency                                   |
| p90        | 90% of observations are at or below this value   |
| p95        | 95% of observations are at or below this value   |
| p99        | 99% of observations are at or below this value   |
| p99.9      | 99.9% of observations are at or below this value |

Different statistical libraries use different quantile interpolation methods. Always identify the method when comparing results.

Using nearest rank for the preceding example:

| Metric  | System A | System B |
| ------- | -------- | -------- |
| Mean    | 100 ms   | 100 ms   |
| p50     | 100 ms   | 50 ms    |
| p95     | 100 ms   | 50 ms    |
| p99     | 100 ms   | 1,050 ms |
| Maximum | 100 ms   | 1,050 ms |

## **9.3. Interactive tail-latency demonstration**

Normal request latency

**50 ms**

Slow request latency

**1050 ms**

Slow requests

**5%**

Mean

# **100.0 ms**

p50

# **50.0 ms**

p95

# **50.0 ms**

p99

# **1050.0 ms**

Exactly 100 synthetic observations using nearest-rank percentiles.

## **9.4. Jitter**

Jitter describes variation in latency. Its exact definition depends on the application or protocol.

Possible measurements include:

- Standard deviation of request latency.
- Difference between consecutive packet delays.
- Interarrival variation.
- Difference between selected latency percentiles.

For observations \\(x_1,\ldots,x_n\\), population standard deviation is:

\\[ \sigma= \sqrt{\frac{1}{n}\sum\_{i=1}^{n}(x_i-\mu)^2} \\]

For latency samples:

\\[ [10,10,10,10,60]\ ms \\]

The mean is:

\\[ \mu=20\ ms \\]

The population variance is:

\\[ \sigma^2= \frac{4(10-20)^2+(60-20)^2}{5} =400\ ms^2 \\]

Therefore:

\\[ \sigma=20\ ms \\]

High jitter can affect real-time applications even when average latency is acceptable.

# **10. Architectural Alternatives and Trade-off Analysis**

## **10.1. Synchronous versus asynchronous business workflows**

It is important to distinguish asynchronous programming from asynchronous business processing.

| Architecture                     | Response completion means                                            |
| -------------------------------- | -------------------------------------------------------------------- |
| Blocking synchronous transfer    | Financial processing has reached the defined completion state        |
| Async/await synchronous transfer | Same business completion state, with nonblocking I/O where supported |
| Asynchronous queued transfer     | Transfer request has been accepted for later processing              |

The first two can have identical API semantics.

The third changes the business contract.

Financial databaseAPICustomerFinancial databaseAPICustomer#chatgpt-mermaid-\_r_cdv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cdv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cdv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cdv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cdv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cdv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cdv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cdv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cdv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cdv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cdv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cdv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cdv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cdv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cdv\_ p{margin:0;}#chatgpt-mermaid-\_r_cdv\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cdv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cdv\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cdv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cdv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cdv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cdv\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cdv\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cdv\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cdv\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cdv\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cdv\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cdv\_ .labelText,#chatgpt-mermaid-\_r_cdv\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cdv\_ .loopText,#chatgpt-mermaid-\_r_cdv\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cdv\_ .sectionTitle,#chatgpt-mermaid-\_r_cdv\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cdv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cdv\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cdv\_ .noteText,#chatgpt-mermaid-\_r_cdv\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cdv\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cdv\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cdv\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cdv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cdv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cdv\_ .actor-man circle,#chatgpt-mermaid-\_r_cdv\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cdv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cdv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cdv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cdv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cdv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cdv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cdv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cdv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit transferExecute and commit transferCommit acknowledgedTransfer completed

An asynchronous business workflow:

Financial databaseWorkerDurable acceptance storeAPICustomerFinancial databaseWorkerDurable acceptance storeAPICustomer#chatgpt-mermaid-\_r_ce0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ce0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ce0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ce0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ce0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ce0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ce0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ce0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ce0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ce0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ce0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ce0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ce0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ce0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ce0\_ p{margin:0;}#chatgpt-mermaid-\_r_ce0\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_ce0\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ce0\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ce0\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_ce0\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ce0\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ce0\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ce0\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ce0\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ce0\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ce0\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ce0\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_ce0\_ .labelText,#chatgpt-mermaid-\_r_ce0\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ce0\_ .loopText,#chatgpt-mermaid-\_r_ce0\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ce0\_ .sectionTitle,#chatgpt-mermaid-\_r_ce0\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ce0\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_ce0\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ce0\_ .noteText,#chatgpt-mermaid-\_r_ce0\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_ce0\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ce0\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ce0\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ce0\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_ce0\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_ce0\_ .actor-man circle,#chatgpt-mermaid-\_r_ce0\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_ce0\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ce0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ce0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ce0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ce0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ce0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ce0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ce0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit transferDurably accept requestAccepted202 Accepted + operation IDDeliver workExecute and commit transferCommit acknowledgedRetrieve operation statusCompleted

The second design reduces acceptance latency, but not necessarily financial completion latency.

## **10.2. Architectural comparison**

| Design choice             | Latency benefit                     | Engineering cost                          |
| ------------------------- | ----------------------------------- | ----------------------------------------- |
| Persistent connections    | Avoid repeated handshakes           | Connection lifecycle management           |
| Parallel dependency calls | Shorter critical path               | Higher concurrent resource demand         |
| Caching                   | Avoid expensive reads               | Staleness and invalidation                |
| Async I/O                 | Reduce blocked worker occupancy     | More complex asynchronous execution       |
| Asynchronous messaging    | Shorter acceptance latency          | Eventual completion and workflow state    |
| Batching                  | Amortize fixed costs                | Batch-fill delay                          |
| Synchronous replication   | Stronger configured durability      | Remote acknowledgment latency             |
| Asynchronous replication  | Remove remote wait from commit path | Potential data loss during failover       |
| Regional deployment       | Reduce network distance             | Data placement and operational complexity |
| Hedged requests           | Reduce some tail delays             | Duplicate work and overload risk          |

## **10.3. Cold versus warm execution**

A cold request may encounter additional initialization work.

| Component           | Cold execution            | Warm execution               |
| ------------------- | ------------------------- | ---------------------------- |
| DNS                 | Remote resolution         | Cached record                |
| TCP/TLS             | New connection            | Reused connection            |
| .NET runtime        | JIT compilation           | Previously compiled code     |
| Application         | Dependency initialization | Initialized services         |
| Database connection | Physical establishment    | Pool reuse                   |
| Query execution     | Plan compilation          | Cached plan where applicable |
| Database pages      | Physical storage access   | Buffer-pool hit              |
| Cache               | Cache miss                | Cache hit                    |

Cold-start performance must be measured separately rather than silently removed from production latency statistics.

## **10.4. Cache-hit versus cache-miss latency**

Let:

- \\(h\\): cache-hit probability.
- \\(T_h\\): total latency for a cache hit.
- \\(T_m\\): total latency for a cache miss.

Then:

\\[ E[T]=hT_h+(1-h)T_m \\]

Suppose:

\\[ h=0.95,\quad T_h=2\ ms,\quad T_m=80\ ms \\]

\\[ E[T]=0.95(2)+0.05(80)=5.9\ ms \\]

The average is low, but the p99 latency remains 80 ms under this simplified two-point distribution.

Caching can improve average latency substantially while leaving tail latency dominated by misses.

# **11. Performance, Scalability and Capacity Modeling**

## **11.1. Introductory queueing theory**

Queueing delay is one of the most important causes of nonlinear latency growth.

We will study queueing theory formally in Lessons 019 and 072. For now, consider an M/M/1 queue.

Assumptions:

- Poisson arrivals.
- Independent exponentially distributed service times.
- One server.
- FIFO service.
- Infinite waiting capacity.
- Stationary workload.
- Arrival rate below service capacity.

Define:

\\[ \lambda=ArrivalRate \\]

\\[ \mu=ServiceRate \\]

\\[ \rho=\frac{\lambda}{\mu} \\]

The mean service time is:

\\[ E[S]=\frac{1}{\mu} \\]

The stationary mean response time is:

\\[ E[R]=\frac{1}{\mu-\lambda} \\]

Substituting utilization:

\\[ \boxed{E[R]=\frac{E[S]}{1-\rho}} \\]

Mean queueing time:

\\[ E[W_q]=E[R]-E[S] \\]

\\[ \boxed{E[W_q]=\frac{\rho E[S]}{1-\rho}} \\]

## **11.2. Why latency grows near saturation**

Suppose average service time is 10 ms.

\\[ \mu=100\ requests/s \\]

| Utilization | Mean service time | Mean waiting time | Mean response time |
| ----------- | ----------------- | ----------------- | ------------------ |
| 10%         | 10 ms             | 1.11 ms           | 11.11 ms           |
| 50%         | 10 ms             | 10 ms             | 20 ms              |
| 70%         | 10 ms             | 23.33 ms          | 33.33 ms           |
| 80%         | 10 ms             | 40 ms             | 50 ms              |
| 90%         | 10 ms             | 90 ms             | 100 ms             |
| 95%         | 10 ms             | 190 ms            | 200 ms             |
| 99%         | 10 ms             | 990 ms            | 1,000 ms           |

Mean response timeMean service time

0 ms300 ms600 ms900 ms1.2K ms025507599

The service itself has not become slower in this model. Waiting time increases because requests arrive faster relative to the available service capacity.

## **11.3. Interactive queueing latency model**

Mean service time

**10 ms**

Resource utilization

**80%**

Modeled mean response time

# **50.00 ms**

Service: 10 ms

Waiting: 40.0 ms

Service capacity

## **100.00 RPS**

Arrival rate

## **80.00 RPS**

Response-time amplification

## **5.00×**

Modeled p99 response

## **230.26 ms**

M/M/1 theoretical steady-state model, not a universal prediction for real application servers.

At utilization greater than or equal to 100%, this infinite-buffer model has no finite stationary mean queue length or response time.

## **11.4. Service-time variability**

The M/G/1 Pollaczek–Khinchine mean waiting-time formula generalizes the service-time distribution:

\\[ E[W_q]= \frac{\lambda E[S^2]}{2(1-\rho)} \\]

Since:

\\[ E[S^2]=Var(S)+E[S]^2 \\]

Define the squared coefficient of variation:

\\[ C_s^2=\frac{Var(S)}{E[S]^2} \\]

Then:

\\[ E[W_q]= \frac{\rho}{1-\rho} \frac{1+C_s^2}{2}E[S] \\]

At 80% utilization and 10 ms mean service time:

| Service distribution | \\(C_s^2\\) | Mean waiting | Mean response |
| -------------------- | ----------- | ------------ | ------------- |
| Deterministic        | 0           | 20 ms        | 30 ms         |
| Exponential          | 1           | 40 ms        | 50 ms         |
| High variability     | 4           | 100 ms       | 110 ms        |

All three have identical mean service time and utilization.

The system with higher service-time variability experiences greater mean queueing delay under these assumptions.

This explains why unpredictable large database queries, long-running transactions and mixed workloads can harm short interactive requests.

## **11.5. Little's Law and latency**

For a stable system under appropriate long-run conditions:

\\[ L=\lambda W \\]

Where:

- \\(L\\): average number of requests in the system.
- \\(\lambda\\): average throughput.
- \\(W\\): average time in the system.

Suppose:

\\[ \lambda=2500\ RPS \\]

\\[ W=0.2\ seconds \\]

Then:

\\[ L=2500\times0.2=500 \\]

Approximately 500 requests are in flight on average.

If latency increases to 800 ms at the same throughput:

\\[ L=2500\times0.8=2000 \\]

The system must now accommodate four times as many in-flight requests.

This can increase memory occupancy, connection usage and timeout pressure.

## **11.6. Amdahl's Law**

Amdahl's Law describes the limit of optimizing only part of a workload.

Let:

- \\(f\\): fraction of original elapsed time improved.
- \\(k\\): speedup of that fraction.

Then:

\\[ Speedup= \frac{1}{(1-f)+f/k} \\]

Suppose database query execution accounts for 20% of a 200 ms request.

Even if query execution becomes ten times faster:

\\[ T\_{new}=200(0.8+0.2/10) \\]

\\[ T\_{new}=164\ ms \\]

Overall speedup:

\\[ \frac{200}{164}=1.22 \\]

The theoretical maximum speedup from eliminating that component entirely is:

\\[ Speedup\_{max}=\frac{1}{1-f}=1.25 \\]

## **11.7. Interactive Amdahl's Law demonstration**

Original request latency: 200 ms

Fraction of latency optimized

**20%**

Component speedup

**10×**

Original requestOptimized request

New response time

# **164.00 ms**

Overall speedup

# **1.22×**

Latency reduction

## **18.0%**

Maximum possible speedup

## **1.25×**

Amdahl's Law here assumes a serial additive model. Optimizing a shared bottleneck can also change queueing delays, so production improvements may differ substantially from this calculation.

## **11.8. Fan-out latency amplification**

Suppose a request calls \\(n\\) independent downstream services concurrently and requires every response.

If each dependency completes within deadline \\(t\\) with probability \\(F(t)\\):

\\[ P(T\_{max}\leq t)=F(t)^n \\]

Therefore:

\\[ P(T\_{max}>t)=1-F(t)^n \\]

If every dependency has a 1% probability of exceeding 100 ms:

\\[ F(100)=0.99 \\]

For ten dependencies:

\\[ P(T\_{max}>100)=1-0.99^{10} \\]

\\[ =9.56\\% \\]

| Fan-out | Probability at least one dependency exceeds threshold |
| ------- | ----------------------------------------------------- |
| 1       | 1.00%                                                 |
| 5       | 4.90%                                                 |
| 10      | 9.56%                                                 |
| 20      | 18.21%                                                |
| 50      | 39.50%                                                |
| 100     | 63.40%                                                |

Parallel dependencies

**20**

Slow probability per dependency

**1.0%**

Probability at least one dependency is slow

# **18.21%**

All complete within threshold

**81.79%**

Assumes independent, identically distributed dependency latencies and an all-results-required operation.

Real dependencies can share databases, network paths and infrastructure, creating correlated delays. Independence must not be assumed without justification.

# **12. Correctness, Consistency and Latency Invariants**

## **12.1. Performance correctness**

Performance optimizations must preserve functional and financial correctness.

A banking transfer cannot legitimately become faster by:

- Returning success before the required transaction commit.
- Removing required authorization checks.
- Ignoring duplicate transfer requests.
- Weakening required durability without approval.
- Returning an incorrect cached account balance.
- Silently dropping mandatory fraud checks.

A faster incorrect system is not a successful optimization.

## **12.2. Latency measurement invariants**

| Invariant | Requirement                                                            |
| --------- | ---------------------------------------------------------------------- |
| INV01     | Start and end timestamps use compatible clock domains                  |
| INV02     | Elapsed duration is nonnegative                                        |
| INV03     | Sequential components are not double-counted                           |
| INV04     | Overlapping durations use interval or critical-path analysis           |
| INV05     | Successful response semantics remain unchanged                         |
| INV06     | Cancellation is not interpreted as proof of rollback                   |
| INV07     | Timeouts are not interpreted as proof of operation failure             |
| INV08     | Failed and timed-out requests are represented in performance reporting |
| INV09     | Financial correctness survives retries                                 |
| INV10     | Latency optimization preserves required durability and security        |

## **12.3. Timeout versus deadline**

A timeout specifies an allowed duration.

\\[ Timeout=500\ ms \\]

A deadline specifies the latest acceptable completion point.

\\[ Deadline=StartTime+Timeout \\]

At a later time:

\\[ RemainingBudget= \max(0,Deadline-Now) \\]

Consider three sequential services, each configured with a 500 ms independent timeout.

The overall operation could consume approximately:

\\[ 3\times500=1500\ ms \\]

This violates a hypothetical end-to-end deadline of 500 ms.

Instead, propagate the remaining budget.

DatabaseApplicationGatewayClientDatabaseApplicationGatewayClient#chatgpt-mermaid-\_r_cfu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cfu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cfu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cfu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cfu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cfu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cfu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cfu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cfu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cfu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cfu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cfu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cfu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cfu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cfu\_ p{margin:0;}#chatgpt-mermaid-\_r_cfu\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cfu\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cfu\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cfu\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cfu\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cfu\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cfu\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cfu\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cfu\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cfu\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cfu\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cfu\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cfu\_ .labelText,#chatgpt-mermaid-\_r_cfu\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cfu\_ .loopText,#chatgpt-mermaid-\_r_cfu\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cfu\_ .sectionTitle,#chatgpt-mermaid-\_r_cfu\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cfu\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cfu\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cfu\_ .noteText,#chatgpt-mermaid-\_r_cfu\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cfu\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cfu\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cfu\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cfu\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cfu\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cfu\_ .actor-man circle,#chatgpt-mermaid-\_r_cfu\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cfu\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cfu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cfu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cfu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cfu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}40 ms consumed60 ms consumedTotal budget 500 msRemaining budget 460 msRemaining budget 400 msDatabase resultApplication responseFinal response

Monotonic timestamps cannot generally be transmitted directly between unrelated hosts because their reference points differ.

Distributed deadline propagation can use a protocol-defined relative timeout or a UTC deadline with an explicit clock-skew policy. Relative timeout propagation must account for elapsed time and transport overhead as far as the protocol allows.

## **12.4. Latency budget allocation**

Suppose the banking API has a 300 ms end-to-end engineering target.

| Component                      | Allocated budget |
| ------------------------------ | ---------------- |
| Client and network             | 70 ms            |
| Gateway                        | 10 ms            |
| Authentication                 | 20 ms            |
| Application processing         | 25 ms            |
| Connection acquisition         | 15 ms            |
| Database execution and locking | 70 ms            |
| Commit                         | 40 ms            |
| Serialization                  | 10 ms            |
| Contingency                    | 40 ms            |
| Total                          | 300 ms           |

These are engineering allocations, not independently guaranteed component percentiles.

## **12.5. Interactive latency-budget planner**

End-to-end latency target

**300 ms**

Client and network

**70 ms**

Gateway, authentication and application

**55 ms**

Connection pool

**15 ms**

Database execution and locking

**70 ms**

Commit

**40 ms**

Serialization allocation

**10 ms**

Total allocated

# **260 ms**

Remaining contingency

# **40 ms**

Serial planning model. Does not establish a statistical p99 guarantee.

## **12.6. Why component p99 values cannot simply be added**

In general:

\\[ Q\_{0.99}(X+Y)\neq Q\_{0.99}(X)+Q\_{0.99}(Y) \\]

Percentiles depend on the joint distribution and correlations.

A conservative probability bound can be constructed using the union bound.

If each component has an allocated budget \\(b_i\\), with:

\\[ P(X_i>b_i)\leq\epsilon_i \\]

Then:

\\[ P\left(\sum_iX_i>\sum_ib_i\right) \leq\sum_i\epsilon_i \\]

For ten sequential components, each violating its budget with probability at most 0.001:

\\[ \sum_i\epsilon_i=0.01 \\]

This provides a conservative 99% aggregate bound without requiring independence, assuming the complete latency is covered by those components.

It can be overly conservative. End-to-end measurement remains essential.

# **13. Failure Scenarios, Reliability and Security**

## **13.1. Unknown transaction outcomes**

A customer may experience a timeout even though a financial transaction committed successfully.

DatabaseApplicationCustomerDatabaseApplicationCustomer#chatgpt-mermaid-\_r_cgs\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cgs\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cgs\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cgs\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cgs\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgs\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cgs\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cgs\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cgs\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cgs\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cgs\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cgs\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgs\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgs\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cgs\_ p{margin:0;}#chatgpt-mermaid-\_r_cgs\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cgs\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cgs\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgs\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cgs\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cgs\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cgs\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cgs\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cgs\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cgs\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cgs\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cgs\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cgs\_ .labelText,#chatgpt-mermaid-\_r_cgs\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cgs\_ .loopText,#chatgpt-mermaid-\_r_cgs\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cgs\_ .sectionTitle,#chatgpt-mermaid-\_r_cgs\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cgs\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cgs\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cgs\_ .noteText,#chatgpt-mermaid-\_r_cgs\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cgs\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cgs\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cgs\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cgs\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cgs\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cgs\_ .actor-man circle,#chatgpt-mermaid-\_r_cgs\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cgs\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cgs\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cgs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cgs\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cgs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cgs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cgs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgs\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Response lost or delayedTransfer with idempotency key KExecute transactionCommit successfullyCommit acknowledgedRequest times outRetry with key KRetrieve existing transfer outcomeOriginal committed resultReturn original result

A timeout establishes that the caller did not observe completion within its allowed time.

It does not establish that the underlying operation failed.

## **13.2. Retry amplification**

Suppose three architectural layers each allow two retries after an initial attempt.

Maximum downstream attempts:

\\[ (1+2)^3=27 \\]

One customer request could generate 27 attempts at the deepest dependency.

During overload, retries can increase arrival rates, queueing delays and further timeouts.

## **13.3. Cascading latency failure**

\#chatgpt-mermaid-\_r_cgt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cgt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cgt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cgt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cgt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cgt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cgt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cgt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cgt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cgt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cgt\_ p{margin:0;}#chatgpt-mermaid-\_r_cgt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cgt\_ .label text,#chatgpt-mermaid-\_r_cgt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ .node rect,#chatgpt-mermaid-\_r_cgt\_ .node circle,#chatgpt-mermaid-\_r_cgt\_ .node ellipse,#chatgpt-mermaid-\_r_cgt\_ .node polygon,#chatgpt-mermaid-\_r_cgt\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .rough-node .label text,#chatgpt-mermaid-\_r_cgt\_ .node .label text,#chatgpt-mermaid-\_r_cgt\_ .image-shape .label,#chatgpt-mermaid-\_r_cgt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cgt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .rough-node .label,#chatgpt-mermaid-\_r_cgt\_ .node .label,#chatgpt-mermaid-\_r_cgt\_ .image-shape .label,#chatgpt-mermaid-\_r_cgt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cgt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cgt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cgt\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cgt\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cgt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cgt\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cgt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cgt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cgt\_ .icon-shape,#chatgpt-mermaid-\_r_cgt\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cgt\_ .icon-shape p,#chatgpt-mermaid-\_r_cgt\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cgt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cgt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cgt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cgt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cgt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cgt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cgt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cgt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cgt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cgt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cgt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cgt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cgt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cgt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .node rect,#chatgpt-mermaid-\_r_cgt\_ .node circle,#chatgpt-mermaid-\_r_cgt\_ .node ellipse,#chatgpt-mermaid-\_r_cgt\_ .node polygon,#chatgpt-mermaid-\_r_cgt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cgt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cgt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cgt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cgt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database slows downConnections held longerConnection pool saturatesApplication requestsaccumulateResponse latency increasesTimeouts increaseRetries increaseMemory and GC pressure

This is a positive feedback loop.

Potential mitigations include bounded queues, admission control, load shedding, deadline-aware execution, limited retry budgets and circuit breakers.

## **13.4. Failure diagnosis matrix**

| Symptom                                 | Possible cause                              | Evidence to investigate               |
| --------------------------------------- | ------------------------------------------- | ------------------------------------- |
| High client latency, low server latency | Network or client processing                | DNS, connection timing, client traces |
| High gateway latency                    | Gateway queueing or upstream wait           | Gateway spans and queue metrics       |
| High application latency, low CPU       | External waits                              | Dependency spans, thread-pool metrics |
| High connection acquisition latency     | Pool exhaustion or connection creation      | Active connections, pool waits        |
| High query elapsed time, low CPU        | Locks or storage waits                      | Database wait statistics              |
| High commit latency                     | Log flush or replication                    | WAL/log flush metrics, replica waits  |
| High p99, stable p50                    | Intermittent contention or long-tail events | Histograms, GC, slow traces           |
| Latency increases with concurrency      | Saturation                                  | Utilization and queue length          |
| Periodic latency spikes                 | Scheduled jobs, GC or maintenance           | Time-correlated telemetry             |
| High cold-request latency               | Initialization or connection setup          | Cold/warm measurements                |

## **13.5. Security considerations**

Latency optimizations must not expose sensitive information or weaken security controls.

Examples include:

- Do not place account numbers, access tokens or full financial payloads in tracing attributes.
- Do not disable TLS certificate validation to improve connection time.
- Do not bypass mandatory authorization checks.
- Do not make sensitive operations distinguishable through avoidable secret-dependent timing.
- Bound request size, execution time and concurrency to mitigate resource exhaustion.

# **14. Technology Comparison and Implementation Investigation**

## **14.1. Application and infrastructure instrumentation**

| Technology    | Relevant latency instrumentation                      |
| ------------- | ----------------------------------------------------- |
| ASP.NET Core  | Request duration, middleware timing, server metrics   |
| .NET runtime  | Thread-pool queue length, GC pauses, CPU metrics      |
| OpenTelemetry | Distributed traces, metrics and context propagation   |
| Prometheus    | Histograms and aggregated latency metrics             |
| Grafana       | Latency visualization and correlation                 |
| Azure Monitor | Application and infrastructure telemetry              |
| SQL Server    | Execution plans, Query Store, wait statistics         |
| PostgreSQL    | `pg_stat_activity`, wait events, `pg_stat_statements` |
| MySQL         | Performance Schema and execution analysis             |
| Redis         | Command latency and slow log                          |
| NGINX         | Request duration and upstream timing                  |

## **14.2. SQL Server latency investigation**

Useful starting points include:

```sql
SELECT TOP (20)
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms
FROM sys.dm_os_wait_stats
ORDER BY wait_time_ms DESC;
```

Common wait categories:

| Wait                  | General interpretation                                    |
| --------------------- | --------------------------------------------------------- |
| `WRITELOG`            | Transaction-log flush waiting                             |
| `PAGEIOLATCH_*`       | Waiting for database page I/O                             |
| `LCK_M_*`             | Transaction lock waiting                                  |
| `SOS_SCHEDULER_YIELD` | Scheduler yielding; investigate CPU pressure and workload |
| `RESOURCE_SEMAPHORE`  | Query memory-grant waiting                                |
| `HADR_SYNC_COMMIT`    | Synchronous availability replica acknowledgment waiting   |

These are diagnostic signals, not definitive root-cause conclusions.

Server-wide wait counters are cumulative and aggregate activity across requests. Use interval deltas and correlate them with the affected workload.

## **14.3. PostgreSQL latency investigation**

```sql
SELECT
    pid,
    state,
    wait_event_type,
    wait_event,
    clock_timestamp() - query_start AS query_age
FROM pg_stat_activity
WHERE state = 'active'
  AND pid <> pg_backend_pid()
ORDER BY query_age DESC;
```

This provides a point-in-time view of active queries and their reported waits.

`query_age` is elapsed time since query start, not CPU time.

Useful complementary facilities include:

```sql
EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM accounts
WHERE account_id = 123456;
```

`EXPLAIN ANALYZE` actually executes the statement. Exercise particular care with modifying statements and production workloads.

## **14.4. MySQL latency investigation**

```sql
SELECT
    DIGEST_TEXT,
    COUNT_STAR,
    SUM_TIMER_WAIT / 1000000000000 AS total_seconds,
    AVG_TIMER_WAIT / 1000000000 AS avg_ms
FROM performance_schema.events_statements_summary_by_digest
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

Performance Schema timer values are normalized to picoseconds for these timing fields.

Aggregated statement elapsed time must not be interpreted as pure CPU consumption.

## **14.5. Instrumentation overhead**

Instrumentation itself consumes resources.

Suppose:

- 10,000 requests per second.
- 20 spans per request.
- An illustrative 2 µs CPU cost per span.

Then:

\\[ CPU\_{instrumentation} =10000\times20\times2\times10^{-6} \\]

\\[ =0.4\ CPUSeconds/second \\]

Approximately 40% of one CPU core.

This excludes exporter processing, allocation, network traffic and backend ingestion.

Instrumentation design should consider:

| Mechanism          | Trade-off                                                          |
| ------------------ | ------------------------------------------------------------------ |
| Full tracing       | Maximum visibility, higher overhead                                |
| Head sampling      | Lower collection cost, may miss rare slow requests                 |
| Tail sampling      | Better retention of selected slow/error traces, requires buffering |
| Aggregated metrics | Efficient population-level monitoring                              |
| Detailed profiling | Deep execution insight, potentially higher overhead                |

The 2 µs span cost is illustrative. Measure actual overhead for the selected instrumentation and exporter configuration.

# **15. Practical Standalone C#/.NET and Python Implementations**

## **15.1. C# latency measurement and bounded concurrency laboratory**

Create a standalone .NET console application.

```bash
dotnet new console -n LatencyLab
cd LatencyLab
```

Replace `Program.cs` with:

```csharp

using System.Diagnostics;

public sealed record RequestTiming(
    int RequestId,
    double QueueMilliseconds,
    double ServiceMilliseconds,
    double ResponseMilliseconds
);

public static class LatencyExperiment
{
    public static async Task<RequestTiming[]> RunAsync(
        int requestCount,
        int concurrency,
        int serviceMilliseconds,
        CancellationToken cancellationToken = default)
    {
        if (requestCount <= 0 ||
            concurrency <= 0 ||
            serviceMilliseconds < 0)
        {
            throw new ArgumentOutOfRangeException();
        }

        using var gate = new SemaphoreSlim(concurrency);

        async Task<RequestTiming> ExecuteAsync(int id)
        {
            long arrival = Stopwatch.GetTimestamp();

            await gate.WaitAsync(cancellationToken);

            long serviceStart = Stopwatch.GetTimestamp();

            try
            {
                // Simulated asynchronous downstream I/O.
                await Task.Delay(
                    serviceMilliseconds,
                    cancellationToken
                );

                long completed = Stopwatch.GetTimestamp();

                return new RequestTiming(
                    id,
                    Stopwatch.GetElapsedTime(
                        arrival,
                        serviceStart
                    ).TotalMilliseconds,

                    Stopwatch.GetElapsedTime(
                        serviceStart,
                        completed
                    ).TotalMilliseconds,

                    Stopwatch.GetElapsedTime(
                        arrival,
                        completed
                    ).TotalMilliseconds
                );
            }
            finally
            {
                gate.Release();
            }
        }

        var tasks = Enumerable
            .Range(0, requestCount)
            .Select(ExecuteAsync)
            .ToArray();

        return await Task.WhenAll(tasks);
    }

    public static double Percentile(
        IEnumerable<double> values,
        double probability)
    {
        if (!double.IsFinite(probability) ||
            probability <= 0 ||
            probability > 1)
        {
            throw new ArgumentOutOfRangeException(
                nameof(probability)
            );
        }

        double[] sorted = values.OrderBy(x => x).ToArray();

        if (sorted.Length == 0 ||
            sorted.Any(x => !double.IsFinite(x) || x < 0))
        {
            throw new ArgumentException(
                "Invalid latency observations."
            );
        }

        int rank = (int)Math.Ceiling(
            probability * sorted.Length
        );

        return sorted[rank - 1];
    }
}

public static class Program
{
    public static async Task Main()
    {
        foreach (int concurrency in new[] { 2, 8 })
        {
            RequestTiming[] results =
                await LatencyExperiment.RunAsync(
                    requestCount: 16,
                    concurrency: concurrency,
                    serviceMilliseconds: 20
                );

            Console.WriteLine(
                $"Concurrency: {concurrency}"
            );

            Console.WriteLine(
                $"Mean queue: " +
                $"{results.Average(x => x.QueueMilliseconds):F3} ms"
            );

            Console.WriteLine(
                $"Mean service: " +
                $"{results.Average(x => x.ServiceMilliseconds):F3} ms"
            );

            Console.WriteLine(
                $"Mean response: " +
                $"{results.Average(x => x.ResponseMilliseconds):F3} ms"
            );

            Console.WriteLine(
                $"p95 response: " +
                $"{LatencyExperiment.Percentile(
                    results.Select(x => x.ResponseMilliseconds),
                    0.95
                ):F3} ms"
            );
        }
    }
}

```

Run:

```bash
dotnet run -c Release
```

The semaphore models a bounded service facility, such as a connection pool.

`Task.Delay` simulates waiting for an asynchronous dependency. It does not execute a real database query or consume 20 ms of CPU time.

The program measures latency for successful operations. Production instrumentation should also record cancellation and failure outcomes.

## **15.2. C# deadline-aware execution**

A monotonic deadline can be represented locally as a starting timestamp and total budget.

```csharp
using System.Diagnostics;

public sealed class RequestDeadline
{
    private readonly long _started =
        Stopwatch.GetTimestamp();

    private readonly TimeSpan _budget;

    public RequestDeadline(TimeSpan budget)
    {
        if (budget <= TimeSpan.Zero)
            throw new ArgumentOutOfRangeException();

        _budget = budget;
    }

    public TimeSpan Remaining
    {
        get
        {
            TimeSpan remaining =
                _budget -
                Stopwatch.GetElapsedTime(_started);

            return remaining > TimeSpan.Zero
                ? remaining
                : TimeSpan.Zero;
        }
    }

    public CancellationTokenSource CreateStageToken(
        TimeSpan stageLimit,
        CancellationToken callerToken)
    {
        if (stageLimit <= TimeSpan.Zero)
            throw new ArgumentOutOfRangeException();

        var source =
            CancellationTokenSource.CreateLinkedTokenSource(
                callerToken
            );

        TimeSpan remaining = Remaining;

        TimeSpan allowed =
            remaining < stageLimit
                ? remaining
                : stageLimit;

        if (allowed == TimeSpan.Zero)
            source.Cancel();
        else
            source.CancelAfter(allowed);

        return source;
    }
}
```

Usage:

```csharp
var deadline = new RequestDeadline(
    TimeSpan.FromMilliseconds(300)
);

using var authToken = deadline.CreateStageToken(
    TimeSpan.FromMilliseconds(50),
    CancellationToken.None
);

await AuthenticateAsync(authToken.Token);

using var databaseToken = deadline.CreateStageToken(
    TimeSpan.FromMilliseconds(150),
    CancellationToken.None
);

await ExecuteTransferAsync(databaseToken.Token);
```

The two business methods are integration points, not implemented database or authentication operations.

The remaining budget is recalculated before each stage.

Cancellation is cooperative. The database or downstream service may continue processing after the caller stops waiting.

## **15.3. ASP.NET Core request-duration instrumentation**

A standalone middleware example:

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

public sealed class RequestLatencyMiddleware
{
    private static readonly Meter Meter =
        new("Banking.Api");

    private static readonly Histogram<double> Duration =
        Meter.CreateHistogram<double>(
            "banking.request.duration",
            unit: "s"
        );

    private readonly RequestDelegate _next;

    public RequestLatencyMiddleware(
        RequestDelegate next)
    {
        _next = next;
    }

    public async Task InvokeAsync(HttpContext context)
    {
        long start = Stopwatch.GetTimestamp();

        string outcome = "completed";

        try
        {
            await _next(context);
        }
        catch (OperationCanceledException)
        {
            outcome = "cancelled";
            throw;
        }
        catch
        {
            outcome = "exception";
            throw;
        }
        finally
        {
            double elapsed =
                Stopwatch.GetElapsedTime(start)
                    .TotalSeconds;

            Duration.Record(
                elapsed,
                new KeyValuePair<string, object?>(
                    "http.request.method",
                    context.Request.Method
                ),
                new KeyValuePair<string, object?>(
                    "outcome",
                    outcome
                )
            );
        }
    }
}
```

Register it:

```csharp
app.UseMiddleware<RequestLatencyMiddleware>();
```

This measures elapsed time around the downstream middleware pipeline. It does not necessarily measure when the final response byte reaches the customer.

The example also requires a configured metrics listener or exporter for external collection. ASP.NET Core provides built-in HTTP server instrumentation, which should generally be preferred over unnecessary duplication.

## **15.4. C# distributed tracing**

```csharp
using System.Diagnostics;

public static class BankingTracing
{
    public static readonly ActivitySource Source =
        new("Banking.Transfers");
}

public sealed class TransferService
{
    public async Task ExecuteAsync(
        CancellationToken cancellationToken)
    {
        using Activity? transfer =
            BankingTracing.Source.StartActivity(
                "transfer.execute"
            );

        using (Activity? fraud =
            BankingTracing.Source.StartActivity(
                "transfer.fraud_check"
            ))
        {
            await Task.Delay(
                30,
                cancellationToken
            );
        }

        using (Activity? commit =
            BankingTracing.Source.StartActivity(
                "transfer.commit"
            ))
        {
            await Task.Delay(
                20,
                cancellationToken
            );
        }
    }
}
```

The operations are simulated.

`ActivitySource.StartActivity()` may return `null` when no interested listener is configured. OpenTelemetry or another tracing listener is required to collect and export the spans.

## **15.5. Python exclusive-duration calculation**

```python
def exclusive_duration(parent, children):
    start, end = parent

    if end < start:
        raise ValueError("Invalid parent interval")

    intervals = []

    for child_start, child_end in children:
        if child_end < child_start:
            raise ValueError("Invalid child interval")

        left = max(start, child_start)
        right = min(end, child_end)

        if right > left:
            intervals.append((left, right))

    intervals.sort()

    covered = 0
    merged = []

    for left, right in intervals:
        if not merged or left > merged[-1][1]:
            merged.append([left, right])
        else:
            merged[-1][1] = max(
                merged[-1][1],
                right
            )

    for left, right in merged:
        covered += right - left

    return end - start - covered


assert exclusive_duration(
    (0, 100),
    [(10, 60), (40, 90)]
) == 20
```

This algorithm handles overlapping child spans without subtracting the overlap twice.

## **15.6. Python critical-path algorithm**

```python

from collections import deque


def critical_path(durations, dependencies):
    if any(d < 0 for d in durations.values()):
        raise ValueError("Negative duration")

    successors = {v: [] for v in durations}
    indegree = {v: 0 for v in durations}

    for before, after in dependencies:
        successors[before].append(after)
        indegree[after] += 1

    ready = deque(
        v for v in durations
        if indegree[v] == 0
    )

    earliest = {v: 0 for v in durations}
    predecessor = {}
    finished = {}
    visited = 0

    while ready:
        v = ready.popleft()
        visited += 1

        finished[v] = earliest[v] + durations[v]

        for nxt in successors[v]:
            if finished[v] > earliest[nxt]:
                earliest[nxt] = finished[v]
                predecessor[nxt] = v

            indegree[nxt] -= 1

            if indegree[nxt] == 0:
                ready.append(nxt)

    if visited != len(durations):
        raise ValueError("Dependency graph contains a cycle")

    if not finished:
        return 0, []

    end = max(finished, key=finished.get)
    total = finished[end]

    path = [end]

    while end in predecessor:
        end = predecessor[end]
        path.append(end)

    return total, list(reversed(path))


durations = {
    "gateway": 5,
    "authentication": 15,
    "fraud": 40,
    "customer": 20,
    "transaction": 30,
    "response": 5,
}

dependencies = [
    ("gateway", "authentication"),
    ("authentication", "fraud"),
    ("authentication", "customer"),
    ("fraud", "transaction"),
    ("customer", "transaction"),
    ("transaction", "response"),
]

total, path = critical_path(
    durations,
    dependencies
)

print(total)
print(" -> ".join(path))

```

Expected output:

```plaintext
95
gateway -> authentication -> fraud -> transaction -> response
```

Complexity:

\\[ Time=O(V+E) \\]

\\[ Space=O(V+E) \\]

This computes a precedence-constrained critical path assuming unlimited resources. Real execution can additionally be constrained by worker availability, connection pools and other shared resources.

# **16. Enterprise Banking Engineering Scenario — Complete Transfer Latency Case Study**

We will use the conceptual banking workload from Lesson 011 and analyze the transfer request path.

## **16.1. Business and performance requirements**

| Requirement               | Illustrative target                                      |
| ------------------------- | -------------------------------------------------------- |
| Daily transfers           | 2 million                                                |
| Peak transfer rate        | Approximately 232 TPS                                    |
| Peak combined API traffic | Approximately 2,546 RPS                                  |
| Transfer latency SLO      | p99 at or below 300 ms                                   |
| Successful response       | Required financial commit completed                      |
| Financial correctness     | Double-entry conservation                                |
| Duplicate prevention      | Idempotency key                                          |
| Durability                | Local durable commit and required replica acknowledgment |
| Failure handling          | Recover unknown transaction outcomes                     |

The 300 ms SLO is an educational design assumption, not an observed production requirement.

## **16.2. High-level architecture**

\#chatgpt-mermaid-\_r_cjm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cjm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cjm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cjm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cjm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cjm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cjm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cjm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cjm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cjm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cjm\_ p{margin:0;}#chatgpt-mermaid-\_r_cjm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cjm\_ .label text,#chatgpt-mermaid-\_r_cjm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ .node rect,#chatgpt-mermaid-\_r_cjm\_ .node circle,#chatgpt-mermaid-\_r_cjm\_ .node ellipse,#chatgpt-mermaid-\_r_cjm\_ .node polygon,#chatgpt-mermaid-\_r_cjm\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .rough-node .label text,#chatgpt-mermaid-\_r_cjm\_ .node .label text,#chatgpt-mermaid-\_r_cjm\_ .image-shape .label,#chatgpt-mermaid-\_r_cjm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cjm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .rough-node .label,#chatgpt-mermaid-\_r_cjm\_ .node .label,#chatgpt-mermaid-\_r_cjm\_ .image-shape .label,#chatgpt-mermaid-\_r_cjm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cjm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cjm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cjm\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cjm\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cjm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cjm\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cjm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cjm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cjm\_ .icon-shape,#chatgpt-mermaid-\_r_cjm\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cjm\_ .icon-shape p,#chatgpt-mermaid-\_r_cjm\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cjm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cjm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cjm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cjm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cjm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cjm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cjm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cjm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cjm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cjm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cjm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cjm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cjm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cjm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .node rect,#chatgpt-mermaid-\_r_cjm\_ .node circle,#chatgpt-mermaid-\_r_cjm\_ .node ellipse,#chatgpt-mermaid-\_r_cjm\_ .node polygon,#chatgpt-mermaid-\_r_cjm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cjm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cjm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cjm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cjm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile banking clientAPI gatewayTransfer APIIdentity validationFraud detectionDatabase connection poolPrimary financial databaseDurable transaction logSynchronous replicaTransactional outboxBackground publisherMessaging infrastructureNotification service

The notification service is outside the synchronous financial completion path.

The fraud decision, authorization, transaction correctness and configured durability acknowledgment remain mandatory.

## **16.3. Low-level request sequence**

ReplicaDatabaseConnection poolFraud serviceTransfer APIGatewayClientReplicaDatabaseConnection poolFraud serviceTransfer APIGatewayClient#chatgpt-mermaid-\_r_cjn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cjn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cjn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cjn\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cjn\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cjn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cjn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cjn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cjn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cjn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cjn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cjn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjn\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cjn\_ p{margin:0;}#chatgpt-mermaid-\_r_cjn\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_cjn\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cjn\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cjn\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_cjn\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cjn\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cjn\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cjn\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cjn\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cjn\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_cjn\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cjn\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_cjn\_ .labelText,#chatgpt-mermaid-\_r_cjn\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cjn\_ .loopText,#chatgpt-mermaid-\_r_cjn\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cjn\_ .sectionTitle,#chatgpt-mermaid-\_r_cjn\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_cjn\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_cjn\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cjn\_ .noteText,#chatgpt-mermaid-\_r_cjn\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_cjn\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cjn\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cjn\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_cjn\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_cjn\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_cjn\_ .actor-man circle,#chatgpt-mermaid-\_r_cjn\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_cjn\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cjn\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cjn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cjn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cjn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cjn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cjn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cjn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}POST transferAuthorized requestValidate request and identityFraud decisionApprovedAcquire connectionConnection availableBEGIN TRANSACTIONCheck idempotency and lock accountsValidate balances and limitsWrite transfer and journal entriesWrite outbox recordCOMMITRequired local log flushRequired replicationRequired acknowledgmentCommit successfulRelease connectionTransfer receiptSuccessful response

The exact ordering and overlap of local log flush and replication depend on the database implementation.

## **16.4. Normal versus overloaded operation**

Consider the following modeled exclusive latency contributions.

| Component                      | Normal     | Overloaded |
| ------------------------------ | ---------- | ---------- |
| Client preparation             | 3 ms       | 3 ms       |
| DNS and connection setup, warm | 0 ms       | 0 ms       |
| Network ingress                | 25 ms      | 40 ms      |
| Gateway                        | 4 ms       | 12 ms      |
| Authentication                 | 8 ms       | 15 ms      |
| Application scheduling         | 2 ms       | 80 ms      |
| Validation and processing      | 5 ms       | 8 ms       |
| Fraud service                  | 25 ms      | 60 ms      |
| Connection pool acquisition    | 3 ms       | 150 ms     |
| Database lock waiting          | 5 ms       | 120 ms     |
| Query and write execution      | 18 ms      | 35 ms      |
| Commit                         | 12 ms      | 45 ms      |
| Serialization                  | 3 ms       | 5 ms       |
| Network egress                 | 25 ms      | 40 ms      |
| **Total**                      | **138 ms** | **613 ms** |

Normal modeled response

# **138 ms**

Overloaded modeled response

# **613 ms**

Network

Normal

50 ms

Overload

80 ms

Client, gateway, auth and application

Normal

22 ms

Overload

38 ms

Fraud service

Normal

25 ms

Overload

60 ms

Scheduling, pool and lock waits

Normal

10 ms

Overload

350 ms

Database execution

Normal

18 ms

Overload

35 ms

Commit

Normal

12 ms

Overload

45 ms

Serialization

Normal

3 ms

Overload

5 ms

Component-level illustrative comparison. The normal client/gateway/auth/application subtotal is 20 ms excluding scheduling; the detailed table is authoritative.

The detailed normal-case total is 138 ms. The overloaded total is 613 ms.

Latency amplification:

\\[ A_L=\frac{613}{138}=4.44 \\]

The three explicitly modeled scheduling, connection-pool and lock waits increase from:

\\[ 2+3+5=10\ ms \\]

To:

\\[ 80+150+120=350\ ms \\]

Additional waiting:

\\[ 350-10=340\ ms \\]

Total latency increase:

\\[ 613-138=475\ ms \\]

Waiting accounts for:

\\[ \frac{340}{475}\times100 =71.58\\% \\]

of the modeled degradation.

**The dominant problem is resource waiting, not simply slower application code.**

## **16.5. Cold-connection impact**

Assume the normal 138 ms request uses a warm connection.

For a cold request, assume:

- DNS resolution: 20 ms.
- TCP handshake: 50 ms.
- TLS 1.3 handshake: 50 ms.

Then:

\\[ T\_{cold}=138+20+50+50 \\]

\\[ T\_{cold}=258\ ms \\]

The same application and database processing can produce a substantially slower customer experience because of connection establishment.

## **16.6. Connection pool capacity**

Suppose the transfer workload peaks at:

\\[ \lambda=232\ TPS \\]

Assume the database connection is occupied during:

- Lock waiting.
- Query and write execution.
- Commit.

Normal occupancy duration:

\\[ S\_{normal}=5+18+12=35\ ms \\]

Average number of occupied connections:

\\[ L\_{normal}=232\times0.035=8.12 \\]

Overloaded occupancy:

\\[ S\_{overload}=120+35+45=200\ ms \\]

At the same sustained throughput:

\\[ L\_{overload}=232\times0.2=46.4 \\]

If the system has only 32 available transfer connections, it cannot sustain 232 TPS with 200 ms mean connection occupancy.

Its simplified service-capacity ceiling becomes:

\\[ \mu\_{pool}\approx\frac{32}{0.2} =160\ TPS \\]

Requests accumulate or must be rejected.

Increasing the pool to 64 connections is not automatically the correct solution. If the database is already saturated, more connections can increase contention and make occupancy durations even longer.

## **16.7. Commit latency and replication**

Suppose:

\\[ T\_{local}=5\ ms \\]

\\[ T\_{remote}=10\ ms \\]

\\[ T\_{coordination}=2\ ms \\]

If local and remote durability operations overlap:

\\[ T\_{commit}=2+\max(5,10) \\]

\\[ =12\ ms \\]

If the operations are sequential:

\\[ T\_{commit}=2+5+10=17\ ms \\]

If the remote replica requires 80 ms instead:

\\[ T\_{commit}=2+\max(5,80)=82\ ms \\]

Replica placement can therefore significantly affect commit latency.

This is a direct architectural trade-off between latency, failure-domain isolation and durability requirements.

## **16.8. Serial versus parallel prechecks**

Assume the normal 138 ms design includes a 25 ms fraud check.

A new independent customer-risk lookup requires 15 ms.

Serial implementation:

\\[ T\_{serial}=138+15=153\ ms \\]

Parallel implementation:

\\[ T\_{parallel}=138-25+\max(25,15) \\]

\\[ =138\ ms \\]

The additional lookup has no modeled critical-path cost when executed concurrently.

However, the parallel design increases dependency concurrency and may increase shared-resource demand.

Authorization dependencies and transactional checks must still be correctly ordered.

## **16.9. Synchronous versus asynchronous transfer processing**

Consider an alternative queued transfer design.

| Stage              | Illustrative duration |
| ------------------ | --------------------- |
| Client preparation | 3 ms                  |
| Network ingress    | 25 ms                 |
| Gateway            | 4 ms                  |
| Authentication     | 8 ms                  |
| Validation         | 5 ms                  |
| Durable acceptance | 10 ms                 |
| Serialization      | 3 ms                  |
| Network egress     | 25 ms                 |
| Acceptance latency | 83 ms                 |

The customer receives an acceptance response in approximately 83 ms.

But financial completion may require additional work:

| Background stage            | Duration |
| --------------------------- | -------- |
| Queue waiting               | 100 ms   |
| Fraud decision              | 25 ms    |
| Connection acquisition      | 3 ms     |
| Lock waiting                | 5 ms     |
| Database execution          | 18 ms    |
| Commit                      | 12 ms    |
| Background processing total | 163 ms   |

The durable acceptance occurs approximately 55 ms after client initiation.

If background processing begins immediately from that acceptance boundary:

\\[ T\_{financialCompletion}=55+163 \\]

\\[ =218\ ms \\]

This excludes customer notification or status-polling delay.

**Synchronous completion**

**Asynchronous acceptance and completion**

The asynchronous design has lower initial response latency but higher modeled financial completion latency.

The correct design depends on the business contract, not just the API timing metric.

## **16.10. Latency optimization strategy**

| Optimization                         | Modeled saving                     | Correctness consideration           |
| ------------------------------------ | ---------------------------------- | ----------------------------------- |
| Reuse established connections        | Up to 100 ms in cold example       | Preserve TLS validation             |
| Reduce connection occupancy          | Workload-dependent                 | Preserve transaction atomicity      |
| Reduce lock contention               | Potentially substantial            | Preserve isolation requirements     |
| Improve query plans                  | Reduce execution and lock duration | Preserve result correctness         |
| Parallelize independent checks       | 15 ms in example                   | Preserve dependency ordering        |
| Move notifications off critical path | Depends on notification latency    | Use reliable outbox                 |
| Reduce replica RTT                   | Reduce commit delay                | Preserve required failure isolation |
| Apply bounded admission              | Reduce overload queueing           | Return explicit overload outcomes   |

These savings are not necessarily additive because optimizations can interact and change the critical path.

# **17. Practical Laboratories and Controlled Experiments**

The following three Python experiments were actually executed during this lesson. They use simulated I/O and synthetic workloads rather than a deployed banking database.

## **Laboratory 1 — Serial versus parallel asynchronous execution**

### **Objective**

Demonstrate the difference between summed dependency durations and critical-path duration.

```python
import asyncio
import statistics
import time


async def trial(parallel):
    start = time.perf_counter_ns()

    if parallel:
        await asyncio.gather(
            *(asyncio.sleep(x)
              for x in [0.02, 0.04, 0.03])
        )
    else:
        for duration in [0.02, 0.04, 0.03]:
            await asyncio.sleep(duration)

    return (
        time.perf_counter_ns() - start
    ) / 1e6


async def main():
    for parallel in [False, True]:
        samples = [
            await trial(parallel)
            for _ in range(7)
        ]

        print(
            parallel,
            statistics.median(samples),
            min(samples),
            max(samples)
        )


asyncio.run(main())
```

### **Theoretical prediction**

Serial:

\\[ 20+40+30=90\ ms \\]

Parallel:

\\[ \max(20,40,30)=40\ ms \\]

### **Actual execution results**

| Measurement | Serial    | Parallel  |
| ----------- | --------- | --------- |
| Repetitions | 7         | 7         |
| Median      | 90.506 ms | 40.510 ms |
| Minimum     | 90.397 ms | 40.447 ms |
| Maximum     | 90.827 ms | 41.845 ms |

Serial — theoretical

**90.000 ms**

Serial — measured median

**90.506 ms**

Parallel — theoretical

**40.000 ms**

Parallel — measured median

**40.510 ms**

Measured median speedup:

\\[ \frac{90.506}{40.510}\approx2.23 \\]

The theoretical speedup was 2.25.

The difference reflects timer behavior, event-loop scheduling and execution overhead.

This demonstrates overlapping asynchronous waiting, not parallel CPU computation.

## **Laboratory 2 — Bounded worker pools and queueing latency**

### **Objective**

Demonstrate how limited concurrency creates waiting time even when individual service durations remain approximately constant.

### **Experimental configuration**

| Parameter                  | Value            |
| -------------------------- | ---------------- |
| Requests submitted         | 16               |
| Simulated service duration | 20 ms            |
| Pool configuration A       | 2 workers        |
| Pool configuration B       | 8 workers        |
| Workload                   | Burst submission |

```python
import concurrent.futures
import statistics
import time


def work(submitted):
    started = time.perf_counter_ns()

    time.sleep(0.02)

    completed = time.perf_counter_ns()

    return (
        (started - submitted) / 1e6,
        (completed - started) / 1e6,
        (completed - submitted) / 1e6
    )


for workers in [2, 8]:

    with concurrent.futures.ThreadPoolExecutor(
        max_workers=workers
    ) as executor:

        futures = [
            executor.submit(
                work,
                time.perf_counter_ns()
            )
            for _ in range(16)
        ]

        results = [
            future.result()
            for future in futures
        ]

    queue, service, response = zip(*results)

    print(
        workers,
        statistics.mean(queue),
        statistics.mean(service),
        statistics.mean(response),
        max(response)
    )
```

### **Mathematical prediction**

For \\(N\\) simultaneous requests, \\(c\\) workers and constant service time \\(S\\):

\\[ W_i= \left\lfloor\frac{i}{c}\right\rfloor S \\]

Where \\(i\\) begins at zero.

For two workers:

\\[ E[W]=70\ ms \\]

\\[ E[R]=90\ ms \\]

For eight workers:

\\[ E[W]=10\ ms \\]

\\[ E[R]=30\ ms \\]

### **Actual execution results**

| Measurement           | 2 workers  | 8 workers |
| --------------------- | ---------- | --------- |
| Mean queueing time    | 70.824 ms  | 9.392 ms  |
| Mean service time     | 20.266 ms  | 20.399 ms |
| Mean response time    | 91.090 ms  | 29.790 ms |
| Maximum response time | 162.923 ms | 41.415 ms |

**2 workers**

**91.090 ms**

Waiting: 70.824 ms · Service: 20.266 ms

**8 workers**

**29.790 ms**

Waiting: 9.392 ms · Service: 20.399 ms

Mean response-time reduction:

\\[ 1-\frac{29.790}{91.090} \approx67.30\\% \\]

The mean service time remained approximately 20 ms.

The improvement came primarily from reduced waiting.

### **Experimental limitation**

Workers were created by the executor as needed, and requests were submitted sequentially in a rapid burst rather than at exactly the same timestamp. Thread creation and scheduling are therefore included in the measured waiting intervals.

Only one burst per pool configuration was executed.

## **Laboratory 3 — M/M/1 discrete-event queue simulation**

### **Objective**

Compare theoretical queueing response time with a reproducible stochastic simulation.

Unlike the first two experiments, this simulation advances a virtual clock rather than waiting for real-time service completion.

```python

import random
import statistics


rng = random.Random(12)

service_rate = 100
observations = 110_000
warmup = 10_000

for utilization in [0.50, 0.80, 0.95]:

    arrival_rate = utilization * service_rate

    arrival = 0.0
    completion = 0.0

    response_times = []

    for i in range(observations):

        interarrival = rng.expovariate(
            arrival_rate
        )

        service = rng.expovariate(
            service_rate
        )

        arrival += interarrival

        start = max(arrival, completion)

        completion = start + service

        if i >= warmup:
            response_times.append(
                completion - arrival
            )

    simulated_ms = (
        statistics.mean(response_times) * 1000
    )

    theoretical_ms = (
        1000 / (service_rate - arrival_rate)
    )

    print(
        utilization,
        simulated_ms,
        theoretical_ms
    )

```

### **Actual simulation results**

| Utilization | Theoretical mean | Simulated mean | Relative difference |
| ----------- | ---------------- | -------------- | ------------------- |
| 50%         | 20.000 ms        | 20.142 ms      | +0.71%              |
| 80%         | 50.000 ms        | 52.105 ms      | +4.21%              |
| 95%         | 200.000 ms       | 210.710 ms     | +5.35%              |

Theoretical mean

Simulated mean

0 ms60 ms120 ms180 ms240 ms50%80%95%

Each configuration generated 110,000 requests and discarded the first 10,000 observations as warm-up.

The simulation exhibits the expected nonlinear latency growth.

The differences arise from finite stochastic sampling and correlated queue observations. No confidence intervals or independent replication runs were calculated, so these results should not be interpreted as a formal statistical validation.

## **Laboratory 4 — Local HTTP latency decomposition**

This laboratory is provided for local execution.

Start an ASP.NET Core API, then use `curl` to inspect connection and response timings.

```bash
curl -s -o /dev/null \
  -w 'DNS: %{time_namelookup}\nTCP: %{time_connect}\nTLS: %{time_appconnect}\nTTFB: %{time_starttransfer}\nTotal: %{time_total}\n' \
  https://localhost:5001/health
```

The reported times are generally cumulative from the start of the transfer.

For a conventional new HTTPS connection:

\\[ T\_{TCP}\approx time\_{connect}-time\_{namelookup} \\]

\\[ T\_{TLS}\approx time\_{appconnect}-time\_{connect} \\]

\\[ T\_{body}\approx time\_{total}-time\_{starttransfer} \\]

Connection reuse, redirects, proxies and protocol differences can change the interpretation.

Do not add the cumulative values directly.

## **Laboratory 5 — .NET runtime latency diagnosis**

Run an ASP.NET Core workload and inspect runtime counters:

```bash
dotnet-counters ps
```

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime,Microsoft.AspNetCore.Hosting
```

Investigate correlations between:

| Metric                   | Diagnostic question                         |
| ------------------------ | ------------------------------------------- |
| CPU usage                | Is execution CPU-bound?                     |
| Thread-pool queue length | Are work items waiting for workers?         |
| Thread count             | Is worker growth occurring?                 |
| Allocation rate          | Is excessive allocation contributing to GC? |
| GC pause behavior        | Are pauses correlated with latency spikes?  |
| Active requests          | Is concurrency increasing?                  |
| Request duration         | Is the user-facing service degrading?       |

Counter names and availability vary by .NET version.

This laboratory was not executed because the .NET SDK and a running ASP.NET Core service were unavailable.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Latency calculation tests**

The mathematical identities used in instrumentation should be tested independently of timing-sensitive benchmarks.

Example xUnit tests for the nearest-rank percentile implementation:

```csharp
using Xunit;

public sealed class LatencyTests
{
    [Fact]
    public void Percentile_UsesNearestRank()
    {
        double[] observations =
            { 10, 20, 30, 40, 50 };

        Assert.Equal(
            30,
            LatencyExperiment.Percentile(
                observations,
                0.50
            )
        );
    }

    [Fact]
    public void P99_IdentifiesSlowTail()
    {
        double[] observations =
            Enumerable.Repeat(50.0, 95)
                .Concat(
                    Enumerable.Repeat(1050.0, 5)
                )
                .ToArray();

        Assert.Equal(
            1050,
            LatencyExperiment.Percentile(
                observations,
                0.99
            )
        );
    }

    [Fact]
    public void EmptyObservations_AreRejected()
    {
        Assert.Throws<ArgumentException>(
            () => LatencyExperiment.Percentile(
                Array.Empty<double>(),
                0.99
            )
        );
    }
}
```

## **18.2. Property-based testing opportunities**

| Property                         | Expected invariant                             |
| -------------------------------- | ---------------------------------------------- |
| Queueing identity                | \\(R=W+S\\)                                    |
| Nonnegative latency              | \\(R\geq0\\)                                   |
| Serial composition               | \\(T=\sum_iT_i\\)                              |
| Independent parallel composition | \\(T=\max_iT_i\\)                              |
| Exclusive duration               | Between zero and parent duration               |
| Percentile monotonicity          | \\(Q(p_1)\leq Q(p_2)\\) when \\(p_1\leq p_2\\) |
| Deadline progression             | Remaining budget does not increase             |
| Critical-path lower bound        | At least the longest individual task           |
| Critical-path upper bound        | At most the sum of nonnegative task durations  |

## **18.3. Performance regression methodology**

A useful regression comparison should control:

| Variable               | Requirement                              |
| ---------------------- | ---------------------------------------- |
| Hardware               | Equivalent CPU, memory and storage       |
| Runtime                | Same version and configuration           |
| Workload               | Equivalent request mix and arrival model |
| Dataset                | Equivalent size and distribution         |
| Warm-up                | Explicit policy                          |
| Measurement boundary   | Identical                                |
| Sampling               | Sufficient observations                  |
| Error handling         | Include failed and timed-out requests    |
| Load                   | Equivalent concurrency or arrival rate   |
| Statistical comparison | Quantify variability and uncertainty     |

Avoid comparing the p99 of a lightly loaded baseline against the p99 of a saturated candidate system and attributing the entire difference to a code change.

## **18.4. Coordinated omission — introductory concept**

Suppose a load generator sends one request and waits for completion before sending the next.

When the server stalls for one second, the generator also stops submitting new requests.

The resulting measurements may omit requests that would have arrived during that stall under a real open workload.

This can underestimate latency experienced by production users.

We will study coordinated omission formally in Lesson 020.

## **18.5. Actual execution evidence**

| Experiment or implementation                 | Verification status               |
| -------------------------------------------- | --------------------------------- |
| Python serial asynchronous workload          | Executed, 7 repetitions           |
| Python parallel asynchronous workload        | Executed, 7 repetitions           |
| Two-worker bounded pool                      | Executed, 16 requests             |
| Eight-worker bounded pool                    | Executed, 16 requests             |
| M/M/1 simulation at 50% utilization          | Executed                          |
| M/M/1 simulation at 80% utilization          | Executed                          |
| M/M/1 simulation at 95% utilization          | Executed                          |
| Total simulated queue arrivals               | 330,000                           |
| Retained simulation observations             | 300,000                           |
| C# latency laboratory                        | Source provided, not compiled     |
| C# deadline implementation                   | Source provided, not compiled     |
| ASP.NET Core instrumentation                 | Not executed                      |
| Python critical-path implementation          | Provided, not separately executed |
| Python interval-union implementation         | Provided, not separately executed |
| xUnit tests                                  | Not executed                      |
| SQL Server, PostgreSQL and MySQL diagnostics | Provided, not executed            |
| Banking transfer latency case study          | Illustrative mathematical model   |

The execution environment did not contain the .NET SDK. No real database, network replication or production banking workload was benchmarked.

# **19. Best Practices, Anti-patterns and Performance Diagnosis Methodology**

## **19.1. Systematic latency optimization process**

\#chatgpt-mermaid-\_r_cob\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cob\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cob\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cob\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cob\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cob\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cob\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cob\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cob\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cob\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cob\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cob\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cob\_ p{margin:0;}#chatgpt-mermaid-\_r_cob\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cob\_ .label text,#chatgpt-mermaid-\_r_cob\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ .node rect,#chatgpt-mermaid-\_r_cob\_ .node circle,#chatgpt-mermaid-\_r_cob\_ .node ellipse,#chatgpt-mermaid-\_r_cob\_ .node polygon,#chatgpt-mermaid-\_r_cob\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .rough-node .label text,#chatgpt-mermaid-\_r_cob\_ .node .label text,#chatgpt-mermaid-\_r_cob\_ .image-shape .label,#chatgpt-mermaid-\_r_cob\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cob\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .rough-node .label,#chatgpt-mermaid-\_r_cob\_ .node .label,#chatgpt-mermaid-\_r_cob\_ .image-shape .label,#chatgpt-mermaid-\_r_cob\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cob\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cob\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cob\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cob\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cob\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cob\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cob\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cob\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cob\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cob\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cob\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cob\_ .icon-shape,#chatgpt-mermaid-\_r_cob\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cob\_ .icon-shape p,#chatgpt-mermaid-\_r_cob\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cob\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cob\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cob\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cob\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cob\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cob\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cob\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cob\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cob\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cob\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cob\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cob\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cob\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cob\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cob\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cob\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .node rect,#chatgpt-mermaid-\_r_cob\_ .node circle,#chatgpt-mermaid-\_r_cob\_ .node ellipse,#chatgpt-mermaid-\_r_cob\_ .node polygon,#chatgpt-mermaid-\_r_cob\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cob\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cob\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cob\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cob\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cob\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define user-visible latencySLOEstablish measurementboundariesCollect latency distributionsIdentify slow workloadclassesAnalyze representativetracesSeparate processing fromwaitingIdentify critical path andbottlenecksForm testable optimizationhypothesisPerform controlledexperimentVerify correctness andreliabilityTarget achieved?Deploy and monitorregressionsNoYes

Optimization should be evidence-driven.

A trace can identify where a request spent time, while resource metrics and profiling help explain why that time was consumed.

## **19.2. Common engineering anti-patterns**

| Anti-pattern                               | Consequence                                |
| ------------------------------------------ | ------------------------------------------ |
| Optimizing only average latency            | Tail-latency problems remain hidden        |
| Adding nested span durations               | Double-counted response time               |
| Adding component p99 values                | Invalid statistical inference              |
| Treating elapsed time as CPU time          | Incorrect bottleneck diagnosis             |
| Increasing thread count without evidence   | Scheduling and contention overhead         |
| Increasing connection pool size blindly    | Database overload                          |
| Creating a new HTTP connection per request | Repeated connection establishment          |
| Treating async/await as faster I/O         | Incorrect optimization expectations        |
| Parallelizing dependent operations         | Race conditions and incorrect results      |
| Using unlimited retries                    | Retry storms                               |
| Giving each service a full request timeout | End-to-end deadline violations             |
| Returning success before durable commit    | Financial correctness violations           |
| Excluding timeouts from latency reports    | Misleading performance statistics          |
| Logging every sensitive request field      | Security and performance problems          |
| Ignoring cold-start latency                | Incomplete customer experience measurement |

## **19.3. Architecture review checklist**

**Latency architecture review**

0/18

User-visible completion boundary is explicitly defined.

Latency SLO includes workload and measurement window.

p50, p95 and p99 are recorded alongside error rates.

Elapsed durations use monotonic clocks.

CPU time is separated from elapsed time.

Queueing and service durations are instrumented separately.

Connection acquisition is measured separately from query execution.

Database lock and commit waits are investigated.

DNS and connection setup are included where applicable.

Cold and warm requests are distinguished.

Overlapping trace spans are not double-counted.

Critical paths and dependency ordering are identified.

Fan-out and tail-latency amplification are evaluated.

Latency budgets and deadlines are propagated.

Retries are bounded and deadline-aware.

Unknown transaction outcomes are recoverable.

Financial correctness and durability remain unchanged.

Performance improvements are verified under representative load.

&#x20;Copy review checklist

This is an engineering review checklist, not a knowledge assessment.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Master mathematical formula reference**

| Concept                              | Formula                                    |
| ------------------------------------ | ------------------------------------------ |
| Response time                        | \\(R=W_q+S\\)                              |
| Waiting time                         | \\(W_i=b_i-a_i\\)                          |
| Service time                         | \\(S_i=c_i-b_i\\)                          |
| FIFO service start                   | \\(b_i=\max(a_i,c\_{i-1})\\)               |
| Serial execution                     | \\(\sum_iT_i\\)                            |
| Independent parallel execution       | \\(\max_iT_i\\)                            |
| Critical-path recurrence             | \\(F(v)=d(v)+\max F(Pred(v))\\)            |
| Propagation delay                    | \\(d/v\\)                                  |
| Transmission delay                   | \\(L/B\\)                                  |
| Mean latency                         | \\(\sum_ix_i/n\\)                          |
| Nearest-rank percentile              | \\(x\_{(\lceil pn\rceil)}\\)               |
| Cache-weighted mean latency          | \\(hT_h+(1-h)T_m\\)                        |
| Utilization                          | \\(\rho=\lambda/\mu\\)                     |
| M/M/1 mean response                  | \\(1/(\mu-\lambda)\\)                      |
| M/M/1 mean waiting                   | \\(\rho E[S]/(1-\rho)\\)                   |
| M/G/1 mean waiting                   | \\(\lambda E[S^2]/[2(1-\rho)]\\)           |
| Little's Law                         | \\(L=\lambda W\\)                          |
| Amdahl's Law                         | \\(1/[(1-f)+f/k]\\)                        |
| Independent fan-out tail probability | \\(1-F(t)^n\\)                             |
| Remaining deadline                   | \\(\max(0,D-now)\\)                        |
| Exclusive span duration              | Parent duration minus child-interval union |
| Latency amplification                | \\(T\_{new}/T\_{baseline}\\)               |

## **20.2. Fundamental engineering distinctions**

| Concept A          | Concept B                        |
| ------------------ | -------------------------------- |
| Latency            | Throughput                       |
| Response time      | Service time                     |
| Service time       | CPU time                         |
| Queueing delay     | Execution duration               |
| Propagation delay  | Transmission delay               |
| TTFB               | Full response completion         |
| Serial execution   | Parallel execution               |
| Async programming  | Asynchronous business processing |
| Timeout            | Deadline                         |
| Request acceptance | Financial completion             |
| Inclusive duration | Exclusive duration               |
| Average latency    | Tail latency                     |
| Cold execution     | Warm execution                   |
| Cache hit          | Cache miss                       |
| High utilization   | Resource saturation              |
| Client timeout     | Transaction rollback             |
| Theoretical model  | Actual measurement               |

## **20.3. Recommended books**

| Book                                                | Relevant topics                                       |
| --------------------------------------------------- | ----------------------------------------------------- |
| Systems Performance                                 | Latency analysis, CPU scheduling, resource contention |
| Performance Modeling and Design of Computer Systems | Response-time distributions and queueing theory       |
| High Performance Browser Networking                 | Network latency, TCP, TLS and HTTP                    |
| Designing Data-Intensive Applications               | Replication, transactions and distributed data        |
| Site Reliability Engineering                        | Latency SLOs, monitoring and overload                 |
| Release It!                                         | Timeouts, stability and cascading failures            |
| Operating Systems: Three Easy Pieces                | Scheduling, concurrency and I/O                       |

## **20.4. Research papers and technical references**

| Reference                                                                                                                                                                                | Relevant topic                         |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| [The Tail at Scale](https://research.google/pubs/the-tail-at-scale/?utm_source=chatgpt.com)                                                                                              | Tail latency and large-scale fan-out   |
| [Dapper, a Large-Scale Distributed Systems Tracing Infrastructure](https://research.google/pubs/dapper-a-large-scale-distributed-systems-tracing-infrastructure/?utm_source=chatgpt.com) | Distributed tracing architecture       |
| [RFC 9293](https://www.rfc-editor.org/rfc/rfc9293?utm_source=chatgpt.com)                                                                                                                | TCP                                    |
| [RFC 8446](https://www.rfc-editor.org/rfc/rfc8446?utm_source=chatgpt.com)                                                                                                                | TLS 1.3                                |
| [RFC 9000](https://www.rfc-editor.org/rfc/rfc9000?utm_source=chatgpt.com)                                                                                                                | QUIC                                   |
| [W3C Trace Context](https://www.w3.org/TR/trace-context/?utm_source=chatgpt.com)                                                                                                         | Distributed context propagation        |
| [OpenTelemetry specifications](https://opentelemetry.io/docs/specs/?utm_source=chatgpt.com)                                                                                              | Traces and metrics                     |
| [.NET distributed tracing](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing?utm_source=chatgpt.com)                                                         | Activity and ActivitySource            |
| [Python asyncio](https://docs.python.org/3/library/asyncio.html?utm_source=chatgpt.com)                                                                                                  | Asynchronous execution                 |
| [Python time](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                                                                                                        | Timing APIs                            |
| [Google SRE books](https://sre.google/books/?utm_source=chatgpt.com)                                                                                                                     | Production performance and reliability |
| [Brendan Gregg — Performance Engineering](https://www.brendangregg.com/?utm_source=chatgpt.com)                                                                                          | Performance diagnosis methodology      |

These are foundational references for further study. Their latest revisions were not independently checked during this lesson.

## **20.5. Lesson completion and limitations**

The principal engineering conclusions are:

- Response time includes both service and waiting.
- Resource saturation can produce nonlinear latency growth even when service time remains constant.
- Asynchronous execution can reduce resource occupancy without reducing downstream service duration.
- Parallel execution improves latency only when dependency ordering and resource availability permit it.
- Critical-path analysis identifies which optimizations can reduce end-to-end completion time.
- Tail latency becomes increasingly important as distributed fan-out grows.
- Banking latency optimization must preserve transaction correctness, security and required durability.

Three Python experiments were executed successfully: asynchronous serial/parallel timing, bounded worker-pool timing and stochastic queue simulation.

The C# implementations, SQL diagnostic queries and additional laboratories remain unexecuted. The banking workload, 300 ms SLO, component durations and architecture choices were selected as illustrative teaching assumptions rather than measured production facts.

## **20.6. Roadmap progress**

Phase 02 — Performance, Mathematics and Measurement Fundamentals

# **2 / 10 lessons**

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

**12 / 330 lessons**

3.64% completed by lesson delivery.

## **20.7. Next lesson**

**Lesson 013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS**

Lesson 012 focused on the time required to complete individual operations.

Lesson 013 will investigate how much useful work a system can complete per unit of time, how resource capacity limits throughput, and why increasing concurrency can initially improve throughput before producing saturation and performance degradation.

We will connect latency, bandwidth, CPU demand, storage IOPS, database transactions and useful business throughput into a unified quantitative engineering model.

## **20.8. Prompt for Lesson 013**

Start Lesson 013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS.\
\
Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including throughput, goodput, bandwidth, arrival rate, completion rate, offered load, admitted load, successful business throughput, requests per second (RPS), queries per second (QPS), transactions per second (TPS), messages per second, events per second, input/output operations per second (IOPS), read and write throughput, sequential versus random I/O, block sizes, I/O queue depth, network line rate, protocol overhead, retransmissions, payload efficiency, throughput versus latency, throughput versus concurrency, service demand, service capacity, resource utilization, operational analysis, bottleneck law, forced-flow law, utilization law, interactive response-time law, introductory Little's Law, maximum sustainable throughput, peak versus sustained throughput, throughput saturation curves, throughput collapse, batching, pipelining, parallel processing, connection pool capacity, CPU-bound versus I/O-bound workloads, database transaction throughput, WAL and transaction-log throughput, group commit, storage bandwidth limits, network bandwidth limits, workload mixtures, throughput amplification, retries, duplicate requests, useful work versus wasted work, load testing and throughput measurement methodology.\
\
Include detailed mathematical derivations, internal architecture diagrams, interactive throughput and bottleneck calculators, standalone C#/.NET and Python implementations, controlled throughput and concurrency experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete banking throughput and capacity case study covering API RPS, database QPS, committed transfer TPS, double-entry journal writes, transaction-log bandwidth, storage IOPS, CPU capacity, connection pool limits, replication traffic, message throughput, retry amplification and sustainable business goodput. Compare theoretical maximum capacity with measured synthetic workload results. Distinguish actual execution results from theoretical models and illustrative assumptions.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 013&#x20;
