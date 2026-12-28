# **Lesson 66 — ASP.NET Core Performance**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

ASP.NET Core performance engineering brings together everything we have studied in Lessons 59–65: operating-system scheduling, CPU and memory architecture, networking, CLR execution, garbage collection, asynchronous state machines and thread-pool management.

We will investigate the complete HTTP request lifecycle, from the operating-system network stack to Kestrel, middleware, endpoint execution, serialization and downstream database operations.

The central engineering principle is:

**A high-performance web server is not necessarily a high-performance application. Sustainable application throughput depends on the entire request-processing path, resource ownership, downstream capacity and financial correctness.**

## **1. ASP.NET Core fundamental architecture**

### **1.1 Complete application architecture**

\#chatgpt-mermaid-\_r_3fc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3fc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3fc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3fc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3fc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3fc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3fc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3fc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3fc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3fc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3fc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3fc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3fc\_ p{margin:0;}#chatgpt-mermaid-\_r_3fc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3fc\_ .label text,#chatgpt-mermaid-\_r_3fc\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ .node rect,#chatgpt-mermaid-\_r_3fc\_ .node circle,#chatgpt-mermaid-\_r_3fc\_ .node ellipse,#chatgpt-mermaid-\_r_3fc\_ .node polygon,#chatgpt-mermaid-\_r_3fc\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .rough-node .label text,#chatgpt-mermaid-\_r_3fc\_ .node .label text,#chatgpt-mermaid-\_r_3fc\_ .image-shape .label,#chatgpt-mermaid-\_r_3fc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3fc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .rough-node .label,#chatgpt-mermaid-\_r_3fc\_ .node .label,#chatgpt-mermaid-\_r_3fc\_ .image-shape .label,#chatgpt-mermaid-\_r_3fc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3fc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3fc\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3fc\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3fc\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3fc\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3fc\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3fc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3fc\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3fc\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3fc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3fc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3fc\_ .icon-shape,#chatgpt-mermaid-\_r_3fc\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3fc\_ .icon-shape p,#chatgpt-mermaid-\_r_3fc\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3fc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3fc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3fc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3fc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3fc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3fc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3fc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3fc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3fc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3fc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3fc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3fc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .node rect,#chatgpt-mermaid-\_r_3fc\_ .node circle,#chatgpt-mermaid-\_r_3fc\_ .node ellipse,#chatgpt-mermaid-\_r_3fc\_ .node polygon,#chatgpt-mermaid-\_r_3fc\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3fc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3fc\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3fc\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3fc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3fc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client applicationLoad balancer / ReverseproxyOperating system TCP/IPstackKestrel transportSystem.IO.PipelinesHTTP protocol processingASP.NET Core middlewareEndpoint routingMinimal API / MVC ControllerApplication servicesDatabase / Redis / MessagingResponse serialization

Each layer introduces potential CPU demand, allocation, waiting, synchronization and queueing.

| Layer                | Primary responsibility        | Performance concern               |
| -------------------- | ----------------------------- | --------------------------------- |
| Operating system     | Network and thread scheduling | Context switching, socket buffers |
| Kestrel              | HTTP server execution         | Connections, parsing, transport   |
| Pipelines            | Buffered data movement        | Memory ownership, backpressure    |
| Middleware           | Cross-cutting processing      | Per-request overhead              |
| Routing              | Endpoint selection            | Matching complexity               |
| Dependency injection | Service resolution            | Object construction and lifetime  |
| Application          | Business logic                | CPU, concurrency, correctness     |
| Data access          | Persistent state              | Connection pools, locks, I/O      |
| Serialization        | Response encoding             | Allocation, CPU, payload size     |

### **1.2 Generic Host**

The .NET Generic Host provides infrastructure for application lifetime management, configuration, logging, dependency injection and hosted background services.

```csharp
var builder = WebApplication.CreateBuilder(args);

builder.Services.AddSingleton<PaymentValidator>();
builder.Services.AddScoped<PaymentService>();

var app = builder.Build();

app.MapGet("/health", () => Results.Ok());

app.Run();
```

`WebApplication` integrates hosting and web application configuration.

The application startup path constructs the service provider, configures the request pipeline and starts the server. These startup costs should be measured separately from steady-state request execution.

### **1.3 Startup versus steady-state performance**

| Startup costs                    | Steady-state costs           |
| -------------------------------- | ---------------------------- |
| Assembly loading                 | HTTP parsing                 |
| Configuration loading            | Middleware execution         |
| Service-provider construction    | Service resolution           |
| Initial JIT compilation          | Business logic               |
| Endpoint registration            | Serialization                |
| Initial connection establishment | Database and network waiting |

A benchmark that measures only the first few requests can substantially misrepresent steady-state performance.

This directly connects to Lesson 63 and tiered JIT compilation.

### **1.4 Dependency injection lifetimes**

```csharp
builder.Services.AddSingleton<ExchangeRateCache>();
builder.Services.AddScoped<PaymentRepository>();
builder.Services.AddTransient<PaymentValidator>();
```

| Lifetime  | Ownership                    | Performance and correctness implications      |
| --------- | ---------------------------- | --------------------------------------------- |
| Singleton | Application service provider | Shared state must be thread-safe              |
| Scoped    | Normally one HTTP request    | Appropriate for request-owned resources       |
| Transient | Each resolution              | Can increase allocation and construction cost |

A singleton must not capture a request-scoped database context and use it across concurrent requests.

A scoped service is not automatically thread-safe either. Concurrent operations within the same request can still access it simultaneously.

### **1.5 Request-owned resources**

ASP.NET Core manages a request service scope and disposes its owned resources when the scope ends.

Asynchronous work must not outlive resources it still needs.

Incorrect:

```csharp
app.MapPost("/payments", (PaymentService service) =>
{
    _ = Task.Run(() => service.ProcessAsync());

    return Results.Accepted();
});
```

The background operation can continue after the request scope has been disposed.

A better architecture uses a supervised background service with its own service scopes and bounded admission. For accepted financial work, a durable queue or transactional outbox is usually required; an in-memory queue alone cannot guarantee survival after a process crash.

## **2. Mathematical foundations of HTTP performance**

### **2.1 End-to-end request latency**

A simplified request latency decomposition is:

\\[ R=W\_{admission}+W\_{scheduler}+D\_{CPU} +W\_{database}+W\_{network}+W\_{other} \\]

Consider a payment API with the following illustrative latency budget.

Admission queue

5 ms

Runtime scheduling

3 ms

HTTP and middleware

2 ms

Business validation

5 ms

Database execution

35 ms

Serialization

2 ms

Network transfer

8 ms

Total request latency

## **60 ms**

Illustrative sequential latency budget, not measured Kestrel performance.

If database execution dominates latency, optimizing endpoint routing alone is unlikely to produce a significant improvement.

### **2.2 Amdahl's Law**

Suppose serialization accounts for 10% of execution time and we make it five times faster.

\\[ Speedup=\frac{1}{(1-0.1)+0.1/5} \\]

\\[ Speedup=1.087 \\]

The overall execution speed improves by approximately 8.7%, not 500%.

This is why isolated microbenchmarks must be correlated with end-to-end profiles.

### **2.3 HTTP throughput and CPU service demand**

For \\(C\\) effective CPU cores, target utilization \\(U\\), and CPU demand \\(D\\) per request:

\\[ X\_{CPU}\leq\frac{CU}{D} \\]

Assume eight cores, 70% target utilization and 1.5 ms CPU demand per request.

\\[ X\_{CPU}\leq\frac{8\times0.7}{0.0015} =3733/s \\]

If mean response time is 50 ms:

\\[ L=3733\times0.05\approx187 \\]

Approximately 187 requests must be outstanding to sustain that modeled throughput.

### **2.4 Middleware overhead**

Suppose eight middleware components each consume an average of 5 microseconds of CPU time per request.

\\[ D\_{middleware}=8\times5=40\mu s \\]

At 50,000 requests/s:

\\[ CPU\_{middleware}=50000\times40\times10^{-6} =2 \\]

The middleware consumes the equivalent of two fully utilized CPU cores.

Small per-request costs become significant at high throughput.

### **2.5 Network bandwidth capacity**

Ignoring protocol overhead:

\\[ X\_{network}\leq\frac{B}{8S} \\]

Where \\(B\\) is available bandwidth in bits/s and \\(S\\) is response size in bytes.

For a 1 Gbps link:

| Response size | Ideal response rate |
| ------------- | ------------------- |
| 1 KiB         | 122,070/s           |
| 4 KiB         | 30,518/s            |
| 16 KiB        | 7,629/s             |
| 64 KiB        | 1,907/s             |
| 1 MiB         | 119/s               |

Actual throughput is lower because of headers, TLS, TCP/IP overhead, congestion, request traffic and other shared network demand.

### **2.6 Allocation and retained memory**

Allocation rate:

\\[ A\_{rate}=\lambda A\_{request} \\]

At 20,000 requests/s and 24 KiB allocated per request:

\\[ A\_{rate}=468.75\ MiB/s \\]

Retained memory is a different quantity.

\\[ M\_{retained}\approx L M\_{request} \\]

If 2,000 outstanding requests each retain 64 KiB:

\\[ M\_{retained}\approx125\ MiB \\]

This excludes connection state, application caches, GC fragmentation and native allocations.

### **2.7 Capacity engineering model**

### **HTTP application capacity calculator**

Effective CPU cores

**8**

CPU demand per request

**1.5 ms**

Mean response time

**50 ms**

Response payload

**16 KiB**

Database connections

**100**

Mean connection holding time

**25 ms**

CPU capacity

3,733/s

Network capacity

7,629/s

Connection capacity

4,000/s

Modeled limiting throughput

# **3,733/s**

Required outstanding requests

# **187**

Assumptions: 70% CPU target, 1 Gbps link, one database connection per request, stable mean demand and no additional bottlenecks.

### **2.8 Queueing near saturation**

For the illustrative M/M/1 model with capacity of 2,000 requests/s:

\\[ W=\frac{1}{\mu-\lambda} \\]

0 ms15 ms30 ms45 ms60 ms10%50%70%80%90%95%99%

Production ASP.NET Core applications are multistage queueing systems rather than single M/M/1 queues. Nevertheless, this model explains why running continuously near maximum capacity can be dangerous.

## **3. Kestrel server internals**

### **3.1 Connection processing architecture**

Kestrel is ASP.NET Core's cross-platform HTTP server.

\#chatgpt-mermaid-\_r_3jo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3jo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3jo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3jo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3jo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3jo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3jo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3jo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3jo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3jo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3jo\_ p{margin:0;}#chatgpt-mermaid-\_r_3jo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3jo\_ .label text,#chatgpt-mermaid-\_r_3jo\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ .node rect,#chatgpt-mermaid-\_r_3jo\_ .node circle,#chatgpt-mermaid-\_r_3jo\_ .node ellipse,#chatgpt-mermaid-\_r_3jo\_ .node polygon,#chatgpt-mermaid-\_r_3jo\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .rough-node .label text,#chatgpt-mermaid-\_r_3jo\_ .node .label text,#chatgpt-mermaid-\_r_3jo\_ .image-shape .label,#chatgpt-mermaid-\_r_3jo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3jo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .rough-node .label,#chatgpt-mermaid-\_r_3jo\_ .node .label,#chatgpt-mermaid-\_r_3jo\_ .image-shape .label,#chatgpt-mermaid-\_r_3jo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3jo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3jo\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jo\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jo\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3jo\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3jo\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3jo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3jo\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3jo\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3jo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3jo\_ .icon-shape,#chatgpt-mermaid-\_r_3jo\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3jo\_ .icon-shape p,#chatgpt-mermaid-\_r_3jo\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3jo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3jo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3jo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3jo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3jo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3jo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3jo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3jo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3jo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3jo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3jo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3jo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3jo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3jo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .node rect,#chatgpt-mermaid-\_r_3jo\_ .node circle,#chatgpt-mermaid-\_r_3jo\_ .node ellipse,#chatgpt-mermaid-\_r_3jo\_ .node polygon,#chatgpt-mermaid-\_r_3jo\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3jo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3jo\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3jo\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3jo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Listening socketAccept connectionTransport connectionConnection middlewareProtocol selectionHTTP/1.1HTTP/2HTTP/3 over QUICHTTP request featuresApplication request pipeline

The HTTP/3 path uses QUIC-specific transport rather than the ordinary TCP socket transport.

Kestrel separates protocol processing from transport abstractions, allowing the server to use platform-specific asynchronous I/O mechanisms.

### **3.2 Connection versus request**

A connection is a transport-level communication relationship.

A request is an application-level HTTP operation.

| Protocol | Connection behavior                                 |
| -------- | --------------------------------------------------- |
| HTTP/1.1 | Multiple sequential requests can reuse a connection |
| HTTP/2   | Multiple concurrent streams share a TCP connection  |
| HTTP/3   | Multiple streams share a QUIC connection            |

A connection limit is therefore not necessarily a request-concurrency limit.

### **3.3 Socket transport**

For a typical TCP connection:

HTTP parserKestrel transport.NET socketOS kernelNetwork interfaceHTTP parserKestrel transport.NET socketOS kernelNetwork interface#chatgpt-mermaid-\_r_3jp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3jp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3jp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3jp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3jp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3jp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3jp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3jp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3jp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3jp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3jp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3jp\_ p{margin:0;}#chatgpt-mermaid-\_r_3jp\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_3jp\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3jp\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jp\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3jp\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3jp\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3jp\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3jp\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3jp\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3jp\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3jp\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3jp\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_3jp\_ .labelText,#chatgpt-mermaid-\_r_3jp\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3jp\_ .loopText,#chatgpt-mermaid-\_r_3jp\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3jp\_ .sectionTitle,#chatgpt-mermaid-\_r_3jp\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3jp\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_3jp\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3jp\_ .noteText,#chatgpt-mermaid-\_r_3jp\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3jp\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3jp\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3jp\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3jp\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3jp\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3jp\_ .actor-man circle,#chatgpt-mermaid-\_r_3jp\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_3jp\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3jp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3jp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3jp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3jp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3jp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3jp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming packetsSocket readiness or completionReceive bytesBuffered inputParse request

On Linux, asynchronous socket processing commonly integrates with readiness notification. Windows uses completion-oriented mechanisms such as IOCP.

The precise runtime implementation depends on version and configuration.

### **3.4 Kestrel limits**

```csharp
builder.WebHost.ConfigureKestrel(options =>
{
    options.Limits.MaxConcurrentConnections = 1000;

    options.Limits.MaxRequestBodySize =
        1024 * 1024;

    options.Limits.RequestHeadersTimeout =
        TimeSpan.FromSeconds(10);

    options.Limits.KeepAliveTimeout =
        TimeSpan.FromSeconds(60);

    options.Limits.Http2.MaxStreamsPerConnection =
        100;
});
```

These are illustrative configuration values, not universal production recommendations.

A banking API should select limits based on measured payload distributions, client behavior, available memory, reverse-proxy policies and downstream capacity.

### **3.5 HTTP parsing**

HTTP parsing involves processing:

- Request methods and targets.
- Header names and values.
- Content framing.
- Protocol state.
- Request-body boundaries.
- Protocol-specific flow-control information.

Efficient parsing minimizes unnecessary copying, string construction and allocation.

For example, parsing UTF-8 bytes directly can avoid constructing intermediate UTF-16 strings.

### **3.6 HTTP/1.1 keep-alive**

Without connection reuse:

ServerClientServerClient#chatgpt-mermaid-\_r_3k5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3k5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3k5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3k5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3k5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3k5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3k5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3k5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3k5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3k5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3k5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3k5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3k5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3k5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3k5\_ p{margin:0;}#chatgpt-mermaid-\_r_3k5\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_3k5\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3k5\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3k5\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3k5\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3k5\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3k5\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3k5\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3k5\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3k5\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3k5\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3k5\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_3k5\_ .labelText,#chatgpt-mermaid-\_r_3k5\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3k5\_ .loopText,#chatgpt-mermaid-\_r_3k5\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3k5\_ .sectionTitle,#chatgpt-mermaid-\_r_3k5\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3k5\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_3k5\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3k5\_ .noteText,#chatgpt-mermaid-\_r_3k5\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3k5\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3k5\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3k5\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3k5\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3k5\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3k5\_ .actor-man circle,#chatgpt-mermaid-\_r_3k5\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_3k5\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3k5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3k5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3k5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Close connectionEstablish TCP connectionHTTP request AResponse AEstablish another connectionHTTP request BResponse B

With keep-alive, subsequent requests can reuse the existing connection.

Connection reuse reduces connection-establishment overhead and can reduce TLS handshake costs.

It does not eliminate HTTP request processing or TCP congestion control.

### **3.7 HTTP/2 multiplexing**

HTTP/2 provides stream multiplexing, binary framing, HPACK header compression and stream/connection flow control.

However, TCP packet loss can still delay data belonging to multiple streams sharing the connection.

### **3.8 HTTP/3 and QUIC**

HTTP/3 runs over QUIC, which uses UDP and integrates encrypted transport.

Independent QUIC streams can reduce transport-level head-of-line blocking between streams compared with HTTP/2 over TCP.

Shared congestion control, application bottlenecks and certain protocol dependencies can still affect multiple streams.

| Dimension                        | HTTP/1.1                      | HTTP/2         | HTTP/3        |
| -------------------------------- | ----------------------------- | -------------- | ------------- |
| Transport                        | TCP                           | TCP            | QUIC over UDP |
| Multiplexing                     | Limited                       | Yes            | Yes           |
| Header compression               | No equivalent built-in scheme | HPACK          | QPACK         |
| Transport-level stream isolation | No                            | Limited by TCP | Improved      |
| Encryption                       | Optional TLS                  | Commonly TLS   | Integrated    |

### **3.9 TLS performance**

TLS introduces handshake processing, certificate validation, encryption and decryption.

Connection reuse and session resumption can reduce some of these costs.

Never disable certificate validation or weaken transport security simply to improve a banking performance benchmark.

## **4. System.IO.Pipelines and memory ownership**

### **4.1 Why pipelines exist**

Traditional stream-processing code often performs repeated buffer allocation, copying and manual management of partially received messages.

`System.IO.Pipelines` provides abstractions for efficient buffered producer-consumer data processing.

\#chatgpt-mermaid-\_r_3l4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3l4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3l4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3l4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3l4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3l4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3l4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3l4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3l4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3l4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3l4\_ p{margin:0;}#chatgpt-mermaid-\_r_3l4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3l4\_ .label text,#chatgpt-mermaid-\_r_3l4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ .node rect,#chatgpt-mermaid-\_r_3l4\_ .node circle,#chatgpt-mermaid-\_r_3l4\_ .node ellipse,#chatgpt-mermaid-\_r_3l4\_ .node polygon,#chatgpt-mermaid-\_r_3l4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .rough-node .label text,#chatgpt-mermaid-\_r_3l4\_ .node .label text,#chatgpt-mermaid-\_r_3l4\_ .image-shape .label,#chatgpt-mermaid-\_r_3l4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3l4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .rough-node .label,#chatgpt-mermaid-\_r_3l4\_ .node .label,#chatgpt-mermaid-\_r_3l4\_ .image-shape .label,#chatgpt-mermaid-\_r_3l4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3l4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3l4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3l4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3l4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3l4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3l4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3l4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3l4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3l4\_ .icon-shape,#chatgpt-mermaid-\_r_3l4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3l4\_ .icon-shape p,#chatgpt-mermaid-\_r_3l4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3l4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3l4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3l4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3l4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3l4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3l4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3l4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3l4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3l4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3l4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3l4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3l4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3l4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3l4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .node rect,#chatgpt-mermaid-\_r_3l4\_ .node circle,#chatgpt-mermaid-\_r_3l4\_ .node ellipse,#chatgpt-mermaid-\_r_3l4\_ .node polygon,#chatgpt-mermaid-\_r_3l4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3l4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3l4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3l4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3l4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Socket receiverPipeWriterBuffered memory segmentsPipeReaderHTTP parserAdvance consumed position

### **4.2 PipeWriter**

```csharp
Memory<byte> memory = writer.GetMemory(4096);

int received = await socket.ReceiveAsync(
    memory,
    SocketFlags.None,
    cancellationToken);

writer.Advance(received);

FlushResult flush =
    await writer.FlushAsync(cancellationToken);
```

The writer obtains memory, fills it, advances the written position and publishes the data through flushing.

A production receive loop must also handle zero-byte reads, cancellation, completed readers and exceptions.

### **4.3 PipeReader**

```csharp
ReadResult result =
    await reader.ReadAsync(cancellationToken);

ReadOnlySequence<byte> buffer = result.Buffer;

// Parse available bytes.

reader.AdvanceTo(consumed, examined);
```

The consumed position indicates which bytes are no longer needed.

The examined position indicates how far the reader inspected the available data.

Incorrect position management can cause unnecessary buffering, repeated processing or stalled reads.

### **4.4 Segmented memory**

A `ReadOnlySequence<byte>` can represent data across multiple segments without first copying all bytes into a contiguous array.

### **4.5 MemoryPool and ownership**

```csharp
using IMemoryOwner<byte> owner =
    MemoryPool<byte>.Shared.Rent(4096);

Memory<byte> memory =
    owner.Memory[..4096];

await ProcessAsync(memory, cancellationToken);
```

The memory owner must remain valid until all consumers have finished.

Do not dispose the owner while asynchronous operations still reference its memory.

### **4.6 Pipeline backpressure**

```csharp
var pipe = new Pipe(new PipeOptions(
    pauseWriterThreshold: 64 * 1024,
    resumeWriterThreshold: 32 * 1024));
```

When buffered data reaches the pause threshold, flushing can wait for the reader to consume enough data.

These thresholds provide flow-control behavior, not an absolute guarantee that memory can never exceed the pause threshold.

This is the same engineering principle as bounded channels in Lesson 65: upstream producers must respect downstream consumption capacity.

## **5. Middleware, routing and endpoint execution**

### **5.1 Middleware pipeline construction**

ASP.NET Core middleware forms a nested execution pipeline.

```csharp
app.Use(async (context, next) =>
{
    // Before downstream execution.

    await next(context);

    // After downstream execution.
});
```

The fundamental request delegate is:

```csharp
public delegate Task RequestDelegate(
    HttpContext context);
```

During application construction, middleware components are composed into a request delegate chain.

### **5.2 Internal middleware execution trace**

Execution enters the outer middleware and proceeds inward toward the endpoint. After downstream execution completes, control returns through the outer middleware in reverse order.

```plaintext
Exception middleware: Before
    Telemetry middleware: Before
        Authentication middleware: Before
            Endpoint executes
        Authentication middleware: After
    Telemetry middleware: After
Exception middleware: After
```

### **5.3 Short-circuiting**

Middleware can return without invoking the next component.

```csharp
app.Use(async (context, next) =>
{
    if (context.Request.ContentLength > 1048576)
    {
        context.Response.StatusCode = 413;
        return;
    }

    await next(context);
});
```

This example only checks a known `Content-Length`. It does not replace Kestrel request-body limits or protect against every streaming request.

Short-circuiting can prevent unnecessary application processing.

### **5.4 Middleware ordering**

A representative banking API pipeline:

```csharp
app.UseExceptionHandler("/error");

app.UseHttpsRedirection();

app.UseRouting();

app.UseAuthentication();

app.UseAuthorization();

app.UseRateLimiter();

app.MapControllers();
```

The correct ordering depends on application requirements.

For example, endpoint-specific rate limiting requires routing information. Identity-based rate limiting may require authentication to have completed.

| Incorrect arrangement                         | Potential consequence                  |
| --------------------------------------------- | -------------------------------------- |
| Authentication after authorization            | Incorrect authorization behavior       |
| Expensive processing before admission control | Unnecessary resource consumption       |
| Response modification after headers are sent  | Exceptions or invalid behavior         |
| Request buffering for every endpoint          | Excessive memory or storage usage      |
| Unbounded request-body logging                | Sensitive-data exposure and allocation |

### **5.5 Middleware allocation**

Consider:

```csharp
app.Use(async (context, next) =>
{
    var timer = Stopwatch.StartNew();

    await next(context);

    logger.LogInformation(
        "Elapsed: {Elapsed}",
        timer.ElapsedMilliseconds);
});
```

Potential overhead includes the stopwatch object, async state-machine storage, logging arguments, context capture and logging-provider processing.

An allocation-sensitive version can use timestamp-based measurement:

```csharp
app.Use(async (context, next) =>
{
    long start = Stopwatch.GetTimestamp();

    try
    {
        await next(context);
    }
    finally
    {
        TimeSpan elapsed =
            Stopwatch.GetElapsedTime(start);

        RequestMetrics.Record(elapsed);
    }
});
```

This avoids creating a `Stopwatch` instance but does not guarantee zero allocation for the complete middleware path.

### **5.6 Endpoint routing**

Routing associates incoming requests with registered endpoints.

```csharp
app.MapGet(
    "/accounts/{accountId:long}",
    async (
        long accountId,
        AccountService service,
        CancellationToken ct) =>
    {
        return await service.GetAsync(
            accountId, ct);
    });
```

Endpoint metadata can describe authorization, rate-limiting policies, HTTP methods and other behavior.

Routing is not simply a linear search through every registered URL. ASP.NET Core uses optimized matching structures for common endpoint configurations.

### **5.7 Minimal APIs versus MVC controllers**

| Dimension         | Minimal APIs                   | MVC controllers                  |
| ----------------- | ------------------------------ | -------------------------------- |
| Programming model | Endpoint delegates             | Controller actions               |
| Binding           | Minimal API parameter binding  | MVC model binding                |
| Filters           | Endpoint filters               | MVC filter pipeline              |
| Conventions       | Lightweight                    | Extensive                        |
| Extensibility     | Endpoint-oriented              | Rich MVC infrastructure          |
| Performance       | Often lower framework overhead | Depends on features and workload |

Minimal APIs are useful for focused service endpoints.

MVC remains appropriate when its conventions, filters, validation and extensibility provide meaningful engineering value.

The correct choice should be based on application architecture and representative benchmarks.

### **5.8 Model binding**

```csharp
public record PaymentRequest(
    long AccountId,
    long AmountMinor,
    string Currency);
```

```csharp
app.MapPost(
    "/payments",
    (PaymentRequest payment) =>
    {
        if (payment.AmountMinor <= 0)
            return Results.BadRequest();

        return Results.Ok();
    });
```

Binding and validation may involve:

| Operation           | Potential cost               |
| ------------------- | ---------------------------- |
| JSON parsing        | CPU and allocation           |
| Object construction | Managed allocation           |
| Type conversion     | CPU and exceptions           |
| Validation          | Business-rule execution      |
| Error formatting    | Serialization and allocation |

Rejecting invalid requests early prevents unnecessary downstream work.

## **6. JSON serialization, buffering and caching**

### **6.1 Serialization architecture**

\#chatgpt-mermaid-\_r_3op\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3op\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3op\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3op\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3op\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3op\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3op\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3op\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3op\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3op\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3op\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3op\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3op\_ p{margin:0;}#chatgpt-mermaid-\_r_3op\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3op\_ .label text,#chatgpt-mermaid-\_r_3op\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ .node rect,#chatgpt-mermaid-\_r_3op\_ .node circle,#chatgpt-mermaid-\_r_3op\_ .node ellipse,#chatgpt-mermaid-\_r_3op\_ .node polygon,#chatgpt-mermaid-\_r_3op\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .rough-node .label text,#chatgpt-mermaid-\_r_3op\_ .node .label text,#chatgpt-mermaid-\_r_3op\_ .image-shape .label,#chatgpt-mermaid-\_r_3op\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3op\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .rough-node .label,#chatgpt-mermaid-\_r_3op\_ .node .label,#chatgpt-mermaid-\_r_3op\_ .image-shape .label,#chatgpt-mermaid-\_r_3op\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3op\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3op\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3op\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3op\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3op\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3op\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3op\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3op\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3op\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3op\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3op\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3op\_ .icon-shape,#chatgpt-mermaid-\_r_3op\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3op\_ .icon-shape p,#chatgpt-mermaid-\_r_3op\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3op\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3op\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3op\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3op\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3op\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3op\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3op\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3op\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3op\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3op\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3op\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3op\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3op\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3op\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3op\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3op\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .node rect,#chatgpt-mermaid-\_r_3op\_ .node circle,#chatgpt-mermaid-\_r_3op\_ .node ellipse,#chatgpt-mermaid-\_r_3op\_ .node polygon,#chatgpt-mermaid-\_r_3op\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3op\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3op\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3op\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3op\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3op\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application resultSerialization metadataSystem.Text.JsonUTF-8 encoded bytesResponse pipelineKestrel transportClient

Serialization can become a dominant CPU cost for large analytical responses, transaction histories and high-frequency APIs.

### **6.2 Reflection-based serialization**

```csharp
string json =
    JsonSerializer.Serialize(payment);
```

The serializer may use runtime-discovered metadata and cached serialization contracts.

It does not necessarily repeat full reflection discovery for every object.

### **6.3 Source-generated serialization**

```csharp
using System.Text.Json.Serialization;

public record PaymentResponse(
    long PaymentId,
    long AmountMinor,
    string Currency);

[JsonSerializable(typeof(PaymentResponse))]
public partial class PaymentJsonContext
    : JsonSerializerContext
{
}
```

Usage:

```csharp
app.MapGet("/payment", () =>
{
    var response = new PaymentResponse(
        12345, 150000, "SGD");

    return Results.Json(
        response,
        PaymentJsonContext.Default.PaymentResponse);
});
```

Source generation can reduce runtime metadata discovery, improve startup behavior and support trimming or Native AOT scenarios.

The exact steady-state benefit depends on serialization mode, data shape and runtime implementation.

### **6.4 Avoid unnecessary UTF-16 intermediate strings**

Less efficient when the ultimate destination is an HTTP response:

```csharp
string json =
    JsonSerializer.Serialize(response);

byte[] bytes =
    Encoding.UTF8.GetBytes(json);
```

This constructs an intermediate UTF-16 string and a UTF-8 byte array.

Direct serialization:

```csharp
await JsonSerializer.SerializeAsync(
    context.Response.Body,
    response,
    cancellationToken: context.RequestAborted);
```

Direct streaming can avoid that particular intermediate string allocation.

### **6.5 Financial numeric representation**

For financial APIs, use a representation that preserves the required precision.

```csharp
public record LedgerEntry(
    long AccountId,
    long AmountMinor,
    string Currency);
```

For SGD:

```plaintext
AmountMinor = 125075
Currency    = SGD
Amount      = SGD 1,250.75
```

Integer minor units can be useful where currency scale and arithmetic bounds are explicitly defined.

Not all currencies or financial instruments use two decimal places.

Also consider that JavaScript clients cannot exactly represent every 64-bit integer as a JavaScript `Number`. Large identifiers or amounts may require a documented string representation.

### **6.6 Buffered versus streamed responses**

**Buffered response**

Potentially higher peak memory and time to first byte.

**Streamed response**

Lower buffering potential, but resource ownership can last longer.

Streaming is especially useful for large reports.

However, streaming directly from a database reader to a slow client can hold a database connection for a prolonged period.

That can reduce overall application capacity.

### **6.7 Response compression**

```csharp
builder.Services.AddResponseCompression();

var app = builder.Build();

app.UseResponseCompression();
```

Compression trades CPU consumption for reduced network traffic.

For a 100 KiB response compressed to 25 KiB:

\\[ Reduction=75\\% \\]

If compression consumes an additional 0.5 ms CPU per request at 10,000 requests/s:

\\[ CPU\_{compression}=5\text{ core equivalents} \\]

Compression is not automatically beneficial for small responses or CPU-saturated applications.

Compression of sensitive data over encrypted connections also requires security review because of compression side-channel risks.

### **6.8 Output caching**

```csharp
builder.Services.AddOutputCache();

var app = builder.Build();

app.UseOutputCache();

app.MapGet("/public/exchange-rates", GetRates)
   .CacheOutput();
```

Output caching can avoid repeated endpoint execution and serialization for eligible responses.

It must not be applied indiscriminately to personalized account balances, transaction histories or authorization-sensitive responses.

### **6.9 Distributed caching**

A Redis-backed application cache can reduce database demand across application instances.

However, cache latency, serialization, invalidation, consistency and failure handling remain important.

This connects to our distributed caching architecture from Lesson 56 and prepares us for Lesson 69.

## **7. Asynchronous execution and overload protection**

### **7.1 Request execution and thread ownership**

An ASP.NET Core request does not necessarily execute entirely on one managed thread.

Worker 2RuntimeDatabaseWorker 1Worker 2RuntimeDatabaseWorker 1#chatgpt-mermaid-\_r_3qh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3qh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3qh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3qh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3qh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3qh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3qh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3qh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3qh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3qh\_ p{margin:0;}#chatgpt-mermaid-\_r_3qh\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_3qh\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3qh\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qh\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3qh\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3qh\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3qh\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3qh\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3qh\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3qh\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_3qh\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3qh\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_3qh\_ .labelText,#chatgpt-mermaid-\_r_3qh\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3qh\_ .loopText,#chatgpt-mermaid-\_r_3qh\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3qh\_ .sectionTitle,#chatgpt-mermaid-\_r_3qh\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3qh\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_3qh\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3qh\_ .noteText,#chatgpt-mermaid-\_r_3qh\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3qh\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3qh\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3qh\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3qh\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3qh\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3qh\_ .actor-man circle,#chatgpt-mermaid-\_r_3qh\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_3qh\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3qh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3qh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3qh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3qh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3qh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3qh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Available for other workExecute asynchronous queryQuery completionResume requestSerialize response

This is why request state should be associated with the logical request rather than thread-local storage.

### **7.2 Blocking anti-pattern**

```csharp
app.MapGet("/balance", () =>
{
    return repository.GetBalanceAsync().Result;
});
```

This can block a thread-pool worker while waiting for an asynchronous operation.

Preferred:

```csharp
app.MapGet("/balance", async (
    CancellationToken ct) =>
{
    return await repository.GetBalanceAsync(ct);
});
```

As studied in Lesson 65, worker starvation can occur even when CPU utilization remains below saturation.

### **7.3 Request cancellation**

```csharp
app.MapGet("/transactions", async (
    HttpContext context,
    TransactionRepository repository) =>
{
    var result =
        await repository.ReadAsync(
            context.RequestAborted);

    return Results.Ok(result);
});
```

The request-aborted token can signal client disconnection or other request-abort conditions.

It does not guarantee that an already submitted database transaction has been rolled back.

### **7.4 Request timeout middleware**

ASP.NET Core supports request-timeout policies.

```csharp
builder.Services.AddRequestTimeouts(options =>
{
    options.AddPolicy(
        "payment-read",
        TimeSpan.FromSeconds(2));
});
```

```csharp
app.UseRequestTimeouts();

app.MapGet("/payment/{id}", ReadPaymentAsync)
   .WithRequestTimeout("payment-read");
```

Timeout policies should be coordinated with reverse-proxy timeouts, database command timeouts and downstream deadlines.

A timeout policy is not a substitute for cancellation-aware application code.

### **7.5 Concurrency limiter**

```csharp
builder.Services.AddRateLimiter(options =>
{
    options.RejectionStatusCode = 429;

    options.AddConcurrencyLimiter(
        "database",
        limiter =>
        {
            limiter.PermitLimit = 64;
            limiter.QueueLimit = 128;

            limiter.QueueProcessingOrder =
                QueueProcessingOrder.OldestFirst;
        });
});
```

```csharp
app.UseRateLimiter();

app.MapGet("/transactions", GetTransactions)
   .RequireRateLimiting("database");
```

This limits admitted concurrency and the number of queued requests.

The appropriate limit must reflect the actual downstream resource capacity.

### **7.6 Fixed-window rate limiter**

```csharp
options.AddFixedWindowLimiter(
    "payment-rate",
    limiter =>
    {
        limiter.PermitLimit = 1000;
        limiter.Window = TimeSpan.FromSeconds(1);
        limiter.QueueLimit = 0;
    });
```

A fixed-window limiter controls admissions per window but can permit bursts near window boundaries.

Token-bucket and sliding-window policies provide different admission characteristics.

### **7.7 Overload protection architecture**

\#chatgpt-mermaid-\_r_3s0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3s0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3s0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3s0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3s0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3s0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3s0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3s0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3s0\_ p{margin:0;}#chatgpt-mermaid-\_r_3s0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3s0\_ .label text,#chatgpt-mermaid-\_r_3s0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ .node rect,#chatgpt-mermaid-\_r_3s0\_ .node circle,#chatgpt-mermaid-\_r_3s0\_ .node ellipse,#chatgpt-mermaid-\_r_3s0\_ .node polygon,#chatgpt-mermaid-\_r_3s0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .rough-node .label text,#chatgpt-mermaid-\_r_3s0\_ .node .label text,#chatgpt-mermaid-\_r_3s0\_ .image-shape .label,#chatgpt-mermaid-\_r_3s0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3s0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .rough-node .label,#chatgpt-mermaid-\_r_3s0\_ .node .label,#chatgpt-mermaid-\_r_3s0\_ .image-shape .label,#chatgpt-mermaid-\_r_3s0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3s0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3s0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3s0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3s0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3s0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3s0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3s0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3s0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3s0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3s0\_ .icon-shape,#chatgpt-mermaid-\_r_3s0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3s0\_ .icon-shape p,#chatgpt-mermaid-\_r_3s0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3s0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3s0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3s0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3s0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3s0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3s0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3s0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3s0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3s0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3s0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3s0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3s0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3s0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3s0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .node rect,#chatgpt-mermaid-\_r_3s0\_ .node circle,#chatgpt-mermaid-\_r_3s0\_ .node ellipse,#chatgpt-mermaid-\_r_3s0\_ .node polygon,#chatgpt-mermaid-\_r_3s0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3s0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3s0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3s0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3s0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3s0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestsRate limit429 responseConcurrency limitExecute requestBounded queueOverload rejectionDownstream dependencyRejectedAdmittedCapacity availableQueue capacity availableQueue full

Rejecting excessive work can preserve useful throughput for admitted requests.

### **7.8 Unbounded versus bounded overload**

Illustrative unbounded goodputIllustrative bounded goodput

6501.3K2K2.6K3.2K1k/s2k/s3k/s4k/s5k/s6k/s

This hypothetical model illustrates throughput collapse when excessive admitted work increases contention and resource consumption.

A bounded system can potentially maintain goodput by rejecting excess demand. Actual behavior must be measured.

### **7.9 Health checks**

```csharp
builder.Services.AddHealthChecks();

app.MapHealthChecks("/health/live");
```

Distinguish:

| Health signal     | Meaning                                 |
| ----------------- | --------------------------------------- |
| Liveness          | Process is functioning                  |
| Readiness         | Instance can receive traffic            |
| Startup           | Initialization is complete              |
| Dependency health | Required external systems are available |

Expensive dependency checks performed at high frequency can themselves contribute to overload.

### **7.10 Graceful shutdown**

A financial service should stop accepting new work, drain eligible requests, preserve unresolved operation state and release resources safely.

\#chatgpt-mermaid-\_r_3se\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3se\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3se\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3se\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3se\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3se\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3se\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3se\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3se\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3se\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3se\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3se\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3se\_ p{margin:0;}#chatgpt-mermaid-\_r_3se\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3se\_ .label text,#chatgpt-mermaid-\_r_3se\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ .node rect,#chatgpt-mermaid-\_r_3se\_ .node circle,#chatgpt-mermaid-\_r_3se\_ .node ellipse,#chatgpt-mermaid-\_r_3se\_ .node polygon,#chatgpt-mermaid-\_r_3se\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .rough-node .label text,#chatgpt-mermaid-\_r_3se\_ .node .label text,#chatgpt-mermaid-\_r_3se\_ .image-shape .label,#chatgpt-mermaid-\_r_3se\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3se\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .rough-node .label,#chatgpt-mermaid-\_r_3se\_ .node .label,#chatgpt-mermaid-\_r_3se\_ .image-shape .label,#chatgpt-mermaid-\_r_3se\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3se\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3se\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3se\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3se\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3se\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3se\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3se\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3se\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3se\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3se\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3se\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3se\_ .icon-shape,#chatgpt-mermaid-\_r_3se\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3se\_ .icon-shape p,#chatgpt-mermaid-\_r_3se\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3se\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3se\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3se\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3se\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3se\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3se\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3se\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3se\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3se\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3se\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3se\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3se\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3se\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3se\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3se\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3se\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .node rect,#chatgpt-mermaid-\_r_3se\_ .node circle,#chatgpt-mermaid-\_r_3se\_ .node ellipse,#chatgpt-mermaid-\_r_3se\_ .node polygon,#chatgpt-mermaid-\_r_3se\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3se\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3se\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3se\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3se\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3se\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Shutdown signalMark instance unreadyStop new admissionDrain outstanding requestsDeadline reached?Complete operationsCancel eligible workPreserve unknown outcomesDispose servicesNoYes

A graceful server shutdown does not independently guarantee financial settlement or exactly-once processing.

## **8. Authentication, authorization and security performance**

### **8.1 Authentication versus authorization**

Authentication establishes identity.

Authorization determines whether the authenticated identity may perform an operation.

Both contribute to request-processing cost.

### **8.2 JWT validation**

Typical JWT validation involves token parsing, signature verification, issuer and audience validation, lifetime checks and claims construction.

A useful CPU model is:

\\[ D\_{request}=D\_{HTTP}+D\_{auth}+D\_{business} +D\_{serialization} \\]

If token validation consumes 0.2 ms CPU per request at 20,000 requests/s:

\\[ CPU\_{auth}=4\text{ core equivalents} \\]

This is an illustrative calculation, not a measured JWT validation cost.

### **8.3 Authorization policies**

```csharp
builder.Services.AddAuthorization(options =>
{
    options.AddPolicy(
        "PaymentWrite",
        policy => policy.RequireClaim(
            "permission", "payment.write"));
});
```

```csharp
app.MapPost("/payments", ProcessPayment)
   .RequireAuthorization("PaymentWrite");
```

Account-level authorization may require additional authoritative business checks beyond the presence of a general permission claim.

### **8.4 Authentication caching**

Appropriate candidates for carefully controlled caching include public signing keys and validated identity-provider metadata.

Caching authorization decisions requires more caution because permissions can change.

Never skip signature verification or authorization merely to improve benchmark results.

### **8.5 Logging overhead and sensitive information**

Avoid logging complete payment request bodies by default.

```csharp
logger.LogInformation(
    "Payment operation {OperationId} completed",
    operationId);
```

Prefer structured operational identifiers over account numbers, credentials, authentication tokens and sensitive payloads.

### **8.6 Source-generated logging**

```csharp
public static partial class PaymentLog
{
    [LoggerMessage(
        EventId = 1001,
        Level = LogLevel.Information,
        Message = "Payment {OperationId} completed")]
    public static partial void Completed(
        ILogger logger,
        string operationId);
}
```

Source-generated logging can reduce formatting and boxing overhead in suitable workloads.

The logging provider, output destination and enabled log level can still dominate the total cost.

## **9. Cross-platform and web-server architecture comparison**

### **9.1 Kestrel and IIS**

ASP.NET Core supports different IIS hosting models.

| Hosting model                | Request execution                                                         |
| ---------------------------- | ------------------------------------------------------------------------- |
| IIS in-process               | ASP.NET Core executes inside the IIS worker process using IIS integration |
| IIS out-of-process           | IIS forwards requests to an ASP.NET Core process, commonly using Kestrel  |
| Standalone Kestrel           | Kestrel directly serves configured HTTP endpoints                         |
| Kestrel behind reverse proxy | Proxy handles external traffic and forwards requests                      |

It is incorrect to assume that every IIS-hosted ASP.NET Core request passes through Kestrel.

### **9.2 NGINX reverse proxy**

\#chatgpt-mermaid-\_r_3tf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3tf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3tf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3tf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3tf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3tf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3tf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3tf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3tf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3tf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3tf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3tf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3tf\_ p{margin:0;}#chatgpt-mermaid-\_r_3tf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3tf\_ .label text,#chatgpt-mermaid-\_r_3tf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ .node rect,#chatgpt-mermaid-\_r_3tf\_ .node circle,#chatgpt-mermaid-\_r_3tf\_ .node ellipse,#chatgpt-mermaid-\_r_3tf\_ .node polygon,#chatgpt-mermaid-\_r_3tf\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .rough-node .label text,#chatgpt-mermaid-\_r_3tf\_ .node .label text,#chatgpt-mermaid-\_r_3tf\_ .image-shape .label,#chatgpt-mermaid-\_r_3tf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3tf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .rough-node .label,#chatgpt-mermaid-\_r_3tf\_ .node .label,#chatgpt-mermaid-\_r_3tf\_ .image-shape .label,#chatgpt-mermaid-\_r_3tf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3tf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3tf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3tf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3tf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3tf\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3tf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3tf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3tf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3tf\_ .icon-shape,#chatgpt-mermaid-\_r_3tf\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3tf\_ .icon-shape p,#chatgpt-mermaid-\_r_3tf\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3tf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3tf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3tf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3tf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3tf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3tf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3tf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3tf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .node rect,#chatgpt-mermaid-\_r_3tf\_ .node circle,#chatgpt-mermaid-\_r_3tf\_ .node ellipse,#chatgpt-mermaid-\_r_3tf\_ .node polygon,#chatgpt-mermaid-\_r_3tf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3tf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3tf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3tf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3tf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientNGINXKestrel instance 1Kestrel instance 2Kestrel instance 3

A reverse proxy may provide TLS termination, load balancing, buffering, connection management and other traffic policies.

It also introduces another queueing and processing boundary.

Forwarded headers must be configured with appropriate trusted-proxy restrictions.

### **9.3 Spring Boot**

Spring Boot can use different execution models depending on its web stack and server configuration.

Traditional servlet execution differs from reactive WebFlux execution. Java virtual threads introduce additional execution-model choices.

### **9.4 Go HTTP server**

Go's HTTP server uses goroutines and runtime-managed network polling.

A large number of concurrent goroutines can still consume substantial memory and overwhelm databases.

### **9.5 Node.js**

Node.js generally executes JavaScript callbacks on an event loop while integrating native asynchronous I/O and worker facilities.

CPU-intensive JavaScript execution can block event-loop progress unless appropriately isolated.

### **9.6 Engineering comparison**

| Platform       | Representative execution model          | Important bottleneck                      |
| -------------- | --------------------------------------- | ----------------------------------------- |
| ASP.NET Core   | Tasks and runtime workers               | Blocking, GC, downstream limits           |
| Spring MVC     | Servlet execution, configurable threads | Worker and connection capacity            |
| Spring WebFlux | Reactive execution                      | Blocking event-loop work                  |
| Go             | Goroutines and runtime scheduling       | Excessive goroutine concurrency           |
| Node.js        | Event loop and asynchronous callbacks   | Event-loop blocking                       |
| NGINX          | Event-driven worker architecture        | Connections, buffering, upstream capacity |

Framework-level benchmark rankings do not establish which platform will perform best for a particular banking workload.

## **10. ASP.NET Core and Kestrel source-code investigation**

### **10.1 Representative source map**

The primary repository is [dotnet/aspnetcore](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com).

| Source component            | Investigation target              |
| --------------------------- | --------------------------------- |
| `KestrelServerImpl`         | Server lifecycle                  |
| `ConnectionDispatcher`      | Accepted connection dispatch      |
| `HttpConnection`            | Protocol processing coordination  |
| `HttpProtocol`              | Request lifecycle                 |
| `Http1Connection`           | HTTP/1.1 processing               |
| `Http2Connection`           | HTTP/2 connection state           |
| `Http2Stream`               | Stream processing                 |
| `Http3Connection`           | HTTP/3 connection processing      |
| `SocketConnection`          | Socket transport                  |
| `ApplicationBuilder`        | Middleware composition            |
| `EndpointRoutingMiddleware` | Endpoint matching                 |
| `EndpointMiddleware`        | Endpoint execution                |
| `RequestDelegateFactory`    | Minimal API delegate construction |
| `RateLimitingMiddleware`    | Admission control                 |

Exact filenames and implementation details vary across releases.

### **10.2 Representative source investigation commands**

```bash
git clone --depth 1 \
  https://github.com/dotnet/aspnetcore.git

cd aspnetcore

git rev-parse HEAD
```

Locate protocol implementations:

```bash
find src/Servers/Kestrel \
  -name '*HttpConnection*' \
  -o -name '*HttpProtocol*'
```

Investigate middleware composition:

```bash
rg -n 'class ApplicationBuilder' src
```

Investigate Minimal API request delegates:

```bash
rg -n 'class RequestDelegateFactory' src
```

Investigate transport buffering:

```bash
rg -n 'PipeReader|PipeWriter|FlushAsync' \
  src/Servers/Kestrel
```

### **10.3 Conceptual middleware construction algorithm**

A simplified implementation of middleware composition is:

```csharp
RequestDelegate BuildPipeline(
    IEnumerable<Func<RequestDelegate,
                     RequestDelegate>> components)
{
    RequestDelegate app = context =>
    {
        context.Response.StatusCode = 404;
        return Task.CompletedTask;
    };

    foreach (var component
             in components.Reverse())
    {
        app = component(app);
    }

    return app;
}
```

This demonstrates how the final delegate can be constructed by wrapping the downstream delegate in reverse registration order.

It is educational code, not a verbatim extraction of ASP.NET Core source.

### **10.4 Source investigation evidence boundary**

No upstream ASP.NET Core or CoreCLR source checkout was inspected during this lesson.

The source map and execution diagrams describe representative architecture and proposed investigation targets. They should not be treated as verification of the exact implementation in a particular runtime release.

## **11. Build from scratch — BankPerf v0.8**

### **11.1 Actual implementation and regression evidence**

The actual BankPerf v0.7 archive was available and extracted. Its inherited orchestration interfaces were inspected, and the complete inherited regression suite was executed before adding the HTTP laboratory.

## **BankPerf v0.8**

ASP.NET Core and HTTP performance laboratory

Download complete BankPerf v0.8 source code

Inherited regression

# **73/73**

5.524 seconds

Complete regression

# **81/81**

12.113 seconds

Inherited files preserved

# **51/51**

Byte-for-byte verified

Actual HTTP experiment cases

# **6**

Python loopback fixture

Archive contains 59 files. ZIP integrity verified. No managed execution was available.

### **11.2 Implementation architecture**

\#chatgpt-mermaid-\_r_3v4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3v4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3v4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3v4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3v4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3v4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3v4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3v4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3v4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3v4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3v4\_ p{margin:0;}#chatgpt-mermaid-\_r_3v4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3v4\_ .label text,#chatgpt-mermaid-\_r_3v4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ .node rect,#chatgpt-mermaid-\_r_3v4\_ .node circle,#chatgpt-mermaid-\_r_3v4\_ .node ellipse,#chatgpt-mermaid-\_r_3v4\_ .node polygon,#chatgpt-mermaid-\_r_3v4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .rough-node .label text,#chatgpt-mermaid-\_r_3v4\_ .node .label text,#chatgpt-mermaid-\_r_3v4\_ .image-shape .label,#chatgpt-mermaid-\_r_3v4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3v4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .rough-node .label,#chatgpt-mermaid-\_r_3v4\_ .node .label,#chatgpt-mermaid-\_r_3v4\_ .image-shape .label,#chatgpt-mermaid-\_r_3v4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3v4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3v4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3v4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3v4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3v4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3v4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3v4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3v4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3v4\_ .icon-shape,#chatgpt-mermaid-\_r_3v4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3v4\_ .icon-shape p,#chatgpt-mermaid-\_r_3v4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3v4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3v4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3v4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3v4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3v4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3v4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3v4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3v4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3v4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3v4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3v4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3v4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3v4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3v4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .node rect,#chatgpt-mermaid-\_r_3v4\_ .node circle,#chatgpt-mermaid-\_r_3v4\_ .node ellipse,#chatgpt-mermaid-\_r_3v4\_ .node polygon,#chatgpt-mermaid-\_r_3v4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3v4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3v4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3v4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3v4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Actual BankPerf v0.7BankPerf v0.8RuntimeLabGcLabAsyncLabNew HttpLabPython HTTP load generatorCapability detectionBounded local Python fixtureexperimentsdotnet available?Explicit unavailable managedreportAttempt inherited managedvalidationBuild and start HttpLabHTTP benchmarkIndependent responsevalidationStructured reportNoYes

### **11.3 New implementation files**

| File                     | Responsibility                         |
| ------------------------ | -------------------------------------- |
| `HttpLab/HttpLab.csproj` | ASP.NET Core project                   |
| `HttpLab/Program.cs`     | Synthetic payment HTTP API             |
| `http_lab.py`            | HTTP client, fixture and orchestration |
| `test_http_lab.py`       | Eight new regression tests             |
| `http-benchmarks.json`   | Actual HTTP experiment results         |
| `baseline-v08.txt`       | Inherited regression evidence          |
| `regression-v08.txt`     | Complete regression evidence           |
| `README-v08.md`          | Reproduction and limitations           |

### **11.4 ASP.NET Core project configuration**

The actual project targets .NET 8.

```xml
<Project Sdk="Microsoft.NET.Sdk.Web">
  <PropertyGroup>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
  </PropertyGroup>
</Project>
```

No additional NuGet packages are required by the project source.

The installed SDK, ASP.NET Core runtime and targeting-pack compatibility must still be established by actual compilation and execution.

### **11.5 Implemented HTTP endpoints**

| Endpoint    | Purpose                                     |
| ----------- | ------------------------------------------- |
| `/health`   | Basic health response                       |
| `/metrics`  | Process-wide runtime counters               |
| `/pay/{id}` | Deterministic synthetic payment calculation |

The payment endpoint uses GET because it is a read-only synthetic calculation.

It does not submit or commit a real payment. A production payment-creation API would require appropriate write semantics, authentication, authorization, idempotency and durable transaction handling.

### **11.6 Workload modes**

| Mode       | Intended execution                  |
| ---------- | ----------------------------------- |
| `plain`    | Minimal synthetic response          |
| `async`    | 10 ms asynchronous timer wait       |
| `blocking` | 10 ms blocking thread wait          |
| `cpu`      | Deterministic integer computation   |
| `source`   | Source-generated JSON serialization |

All modes return deterministic numeric results.

The managed `async` and `blocking` modes remain unexecuted in this environment.

The Python fixture implements both waiting modes using blocking sleep. It cannot demonstrate the performance distinction between CLR asynchronous waiting and worker blocking.

### **11.7 Actual managed server configuration**

```csharp
builder.WebHost.UseUrls(
    "http://127.0.0.1:5088");

builder.WebHost.ConfigureKestrel(o =>
{
    o.Limits.MaxConcurrentConnections = 64;
    o.Limits.MaxRequestBodySize = 8192;
});
```

The server is restricted to the local loopback interface for controlled experimentation.

It intentionally does not implement production TLS or authentication.

### **11.8 Actual admission control**

```csharp
using var gate = new SemaphoreSlim(4);
```

Within the payment endpoint:

```csharp
if (!await gate.WaitAsync(0, ct))
{
    return Results.StatusCode(429);
}

try
{
    // Bounded endpoint processing.
}
finally
{
    gate.Release();
}
```

The gate permits at most four concurrent endpoint computations.

It does not cover the entire HTTP response-transmission lifecycle because it is released when the endpoint returns its result.

The managed project also defines a fixed-window rate limiter of 1,000 permits per second, with no admission queue.

### **11.9 Actual synthetic payment model**

```csharp
record Payment(
    int id,
    int debit,
    int credit,
    long work,
    string padding);
```

For operation index \\(i\\):

\\[ Amount_i=100((i\bmod251)+1) \\]

\\[ Debit_i=Amount_i \\]

\\[ Credit_i=-Amount_i \\]

The synthetic conservation invariant is:

\\[ Debit_i+Credit_i=0 \\]

For the first five operations:

| ID | Debit | Credit | Net |
| -- | ----- | ------ | --- |
| 0  | 100   | -100   | 0   |
| 1  | 200   | -200   | 0   |
| 2  | 300   | -300   | 0   |
| 3  | 400   | -400   | 0   |
| 4  | 500   | -500   | 0   |

This checks a numeric conservation property, not the complete correctness of a double-entry ledger.

### **11.10 Independent checksum**

For 64 successful operations:

\\[ Checksum=100\sum\_{i=1}^{64}i \\]

\\[ Checksum=100\frac{64\times65}{2} \\]

\\[ Checksum=208000 \\]

The Python client independently verifies each response rather than trusting an HTTP 200 status.

### **11.11 Actual response validation**

```python
def verify(d, i, size, mode):
    amount = (i % 251 + 1) * 100

    return (
        isinstance(d, dict)
        and all(
            type(d.get(k)) is int
            and d[k] == v
            for k, v in dict(
                id=i,
                debit=amount,
                credit=-amount,
                work=49995000
                    if mode == "cpu" else 0
            ).items()
        )
        and d.get("padding") == "x" * size
    )
```

For CPU mode:

\\[ \sum\_{j=0}^{9999}j =\frac{9999\times10000}{2} =49995000 \\]

The validator detects incorrect identifiers, incorrect amounts, incorrect CPU results and invalid payloads.

### **11.12 Actual HTTP load generator**

The Python client uses a fixed number of worker threads. Each worker owns its HTTP connection and processes a deterministic sequence of operation identifiers.

\#chatgpt-mermaid-\_r_40a\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_40a\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_40a\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_40a\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_40a\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_40a\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_40a\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_40a\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_40a\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_40a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40a\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40a\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_40a\_ p{margin:0;}#chatgpt-mermaid-\_r_40a\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_40a\_ .label text,#chatgpt-mermaid-\_r_40a\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ .node rect,#chatgpt-mermaid-\_r_40a\_ .node circle,#chatgpt-mermaid-\_r_40a\_ .node ellipse,#chatgpt-mermaid-\_r_40a\_ .node polygon,#chatgpt-mermaid-\_r_40a\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .rough-node .label text,#chatgpt-mermaid-\_r_40a\_ .node .label text,#chatgpt-mermaid-\_r_40a\_ .image-shape .label,#chatgpt-mermaid-\_r_40a\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_40a\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .rough-node .label,#chatgpt-mermaid-\_r_40a\_ .node .label,#chatgpt-mermaid-\_r_40a\_ .image-shape .label,#chatgpt-mermaid-\_r_40a\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_40a\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_40a\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40a\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40a\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_40a\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_40a\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40a\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40a\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_40a\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_40a\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40a\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_40a\_ .icon-shape,#chatgpt-mermaid-\_r_40a\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_40a\_ .icon-shape p,#chatgpt-mermaid-\_r_40a\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_40a\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_40a\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40a\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_40a\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_40a\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_40a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_40a\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_40a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_40a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40a\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_40a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40a\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_40a\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_40a\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_40a\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_40a\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .node rect,#chatgpt-mermaid-\_r_40a\_ .node circle,#chatgpt-mermaid-\_r_40a\_ .node ellipse,#chatgpt-mermaid-\_r_40a\_ .node polygon,#chatgpt-mermaid-\_r_40a\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_40a\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_40a\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_40a\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_40a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40a\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Deterministic operation IDsWorker 1Worker 2Worker 3HTTP serverIndependent validationGoodput and latency report

The client supports:

| Configuration                  | Implemented bounds  |
| ------------------------------ | ------------------- |
| Operations                     | 1–512               |
| Worker concurrency             | 1–16                |
| Padding size                   | 0–4,096 characters  |
| Scheduled offered rate         | 0–1,000 requests/s  |
| Connection reuse               | Enabled or disabled |
| Socket timeout                 | 1 second            |
| Maximum accepted response read | 16 KiB              |

These bounds are educational engineering choices.

The one-second socket timeout is an inactivity timeout, not a strict end-to-end absolute deadline.

### **11.13 Scheduled arrivals**

For a positive configured offered rate:

```python
due = origin + i / rate
```

Each worker waits until the scheduled arrival time when possible.

If a worker falls behind, subsequent scheduled requests can be dispatched late.

This is a bounded scheduled-arrival model, not a fully independent open-loop generator.

It can exhibit catch-up bursts and client-side scheduling limitations.

### **11.14 Latency accounting**

The actual implementation records:

\\[ Q_i=\max(0,t\_{start,i}-t\_{due,i}) \\]

\\[ S_i=t\_{end,i}-t\_{start,i} \\]

\\[ R_i=Q_i+S_i \\]

`service_s` includes client connection handling, HTTP transfer, server processing, response reading and validation.

It is not pure server execution time.

`queue_s` measures client schedule lag, not Kestrel's internal request queue.

### **11.15 Failure classification**

| Outcome           | Interpretation                                |
| ----------------- | --------------------------------------------- |
| `success`         | HTTP 200 and independently validated response |
| `rejected`        | HTTP 429                                      |
| `http_error`      | Other non-200 status                          |
| `invalid`         | Invalid JSON, checksum or payload             |
| `timeout`         | Client socket timeout                         |
| `transport_error` | Network or HTTP transport failure             |
| `canceled`        | Work canceled before dispatch                 |

No automatic retry is performed.

The cancellation mechanism currently supports stopping admission before dispatch. It does not interrupt an already active blocking Python HTTP request.

### **11.16 Runtime metrics endpoint**

The managed source exposes process-wide measurements using:

```csharp
GC.GetTotalAllocatedBytes(true);

GC.CollectionCount(0);
GC.CollectionCount(1);
GC.CollectionCount(2);

ThreadPool.ThreadCount;
ThreadPool.PendingWorkItemCount;
ThreadPool.CompletedWorkItemCount;

ThreadPool.GetAvailableThreads(
    out int workers,
    out int io);
```

Process CPU and working-set values are obtained from `Process.GetCurrentProcess()`.

The orchestrator is designed to collect snapshots before and after managed workload cases.

These counters are process-wide and include infrastructure activity. They are not exact per-request measurements.

No managed counter values were obtained during this lesson.

## **12. Actual HTTP performance experiments**

### **12.1 Environment and capability detection**

| Capability               | Actual status              |
| ------------------------ | -------------------------- |
| Python orchestration     | Executed                   |
| Local TCP networking     | Available                  |
| Python HTTP fixture      | Executed                   |
| HTTP response validation | Executed                   |
| .NET executable          | Not found                  |
| .NET SDK                 | Unavailable for inspection |
| ASP.NET Core runtime     | Unavailable for inspection |
| Targeting packs          | Unavailable for inspection |
| RuntimeLab compilation   | Not executed               |
| GcLab compilation        | Not executed               |
| AsyncLab compilation     | Not executed               |
| HttpLab compilation      | Not executed               |
| Managed measurements     | None                       |

The unresolved managed-execution limitation from Lessons 63–65 remains outstanding.

### **12.2 Actual Python fixture**

The fixture uses Python's standard-library `ThreadingHTTPServer`.

It provides HTTP/1.1 responses, deterministic payment calculations, a four-operation processing gate and optional simulated waiting.

```python
class Fixture(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    gate = threading.BoundedSemaphore(4)
```

The fixture is intended for the bounded local client. Its server implementation is not independently hardened against arbitrary clients.

### **12.3 Actual experiment matrix**

Six controlled cases were executed, each with 64 attempted HTTP operations.

### **Actual loopback HTTP experiment results**

Python fixture server — not ASP.NET Core or Kestrel

Total attempted requests

# **384**

Validated successful requests

# **377**

Explicit overload rejections

# **7**

Other observed failures

# **0**

| Case | Workers | Mode                  | Reuse | Success | Goodput/s | p99       |
| ---- | ------- | --------------------- | ----- | ------- | --------- | --------- |
| A    | 1       | Plain                 | Yes   | 64      | 22.89     | 54.40 ms  |
| B    | 4       | Wait                  | Yes   | 64      | 76.74     | 60.41 ms  |
| C    | 8       | Wait                  | Yes   | 57      | 133.34    | 68.96 ms  |
| D    | 4       | 4 KiB padding         | Yes   | 64      | 96.01     | 47.71 ms  |
| E    | 4       | Plain                 | No    | 64      | 1,241.49  | 6.30 ms   |
| F    | 4       | Wait, 100/s scheduled | Yes   | 64      | 74.55     | 235.39 ms |

Each row represents one measured trial. The reported p99 uses successful responses only.

Download actual structured HTTP measurements

### **12.4 Actual goodput comparison**

03507001K1.4KABCDEF

The connection-per-request case achieved much higher goodput than the persistent-connection cases in this particular fixture.

This is not evidence that disabling HTTP keep-alive improves ASP.NET Core performance.

Potential explanations include Python HTTP response-writing behavior, TCP delayed acknowledgments, Nagle interactions and other fixture-specific scheduling effects.

Packet traces and matched repeated experiments would be required to establish the cause.

### **12.5 Actual tail latency**

0 ms65 ms130 ms195 ms260 msABCDEF

Case F demonstrates that scheduled-arrival response latency can increase when the client cannot maintain its requested dispatch schedule.

The p99 for a 64-sample workload is the maximum observation under nearest-rank calculation.

These samples are insufficient for robust production tail-latency conclusions.

### **12.6 Overload rejection experiment**

Case C used eight client workers against a fixture permitting four active processing operations.

### **64 attempted operations**

**89.06% successful**

57

7

Validated success

HTTP 429

The fixture returned seven explicit overload rejections.

This demonstrates that the client correctly distinguishes rejected requests from successful operations.

It does not establish Kestrel rate-limiter behavior.

### **12.7 Financial checksum evidence**

| Case | Successful operations | Observed checksum |
| ---- | --------------------- | ----------------- |
| A    | 64                    | 208,000           |
| B    | 64                    | 208,000           |
| C    | 57                    | 197,600           |
| D    | 64                    | 208,000           |
| E    | 64                    | 208,000           |
| F    | 64                    | 208,000           |

For Case C:

\\[ 208000-197600=10400 \\]

The rejected operation identifiers account for the missing synthetic amounts.

Every successful response was independently validated.

### **12.8 Scheduled offered load**

Case F requested a scheduled rate of 100 requests/s.

Actual successful goodput was 74.55 requests/s.

Approximate batch duration:

\\[ T=\frac{64}{74.55}\approx0.8585s \\]

The ideal scheduled arrival span was:

\\[ T\_{arrival}=\frac{63}{100}=0.63s \\]

The difference includes client dispatch lag, outstanding request completion and other overhead.

A configured offered rate should never be reported as achieved throughput without measuring actual dispatch and completion behavior.

### **12.9 Managed benchmark status**

The managed orchestrator defines 15 workload cases:

\\[ 5\ modes\times3\ worker\ widths=15 \\]

Worker widths are 1, 4 and 8.

All 15 managed cases remain unexecuted.

Managed payload-size, connection-reuse and scheduled-load comparisons are not yet included in that automated matrix, although the client supports those configuration dimensions.

### **12.10 Actual regression results**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 73 tests in 5.524s

OK
```

Complete regression:

```plaintext
----------------------------------------------------------------------
Ran 81 tests in 12.113s

OK
```

&#x20;Complete Python regression passed

**81/81**

73 inherited tests8 new tests

Inherited baseline evidence · Complete regression evidence

### **12.11 New regression coverage**

| Test               | Verified behavior                                                                  | Result |
| ------------------ | ---------------------------------------------------------------------------------- | ------ |
| `test_bounds`      | Invalid workload configuration                                                     | Pass   |
| `test_checksum`    | Correct and incorrect synthetic amounts                                            | Pass   |
| `test_status`      | HTTP rejection, failure and invalid-response classification                        | Pass   |
| `test_cancel`      | Cancellation before dispatch                                                       | Pass   |
| `test_fixture`     | Actual HTTP execution, checksums, latency accounting and client concurrency bounds | Pass   |
| `test_failure`     | Actual child-process failure                                                       | Pass   |
| `test_timeout`     | Actual child-process timeout                                                       | Pass   |
| `test_unavailable` | Explicit unavailable-runtime handling                                              | Pass   |

The fixture regression test executes the six HTTP cases again.

All 81 tests are Python tests. They do not establish managed compilation or ASP.NET Core correctness.

## **13. Observability, profiling and practical laboratories**

### **13.1 ASP.NET Core observability architecture**

\#chatgpt-mermaid-\_r_42g\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_42g\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_42g\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_42g\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_42g\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_42g\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_42g\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_42g\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_42g\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_42g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42g\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42g\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_42g\_ p{margin:0;}#chatgpt-mermaid-\_r_42g\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_42g\_ .label text,#chatgpt-mermaid-\_r_42g\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ .node rect,#chatgpt-mermaid-\_r_42g\_ .node circle,#chatgpt-mermaid-\_r_42g\_ .node ellipse,#chatgpt-mermaid-\_r_42g\_ .node polygon,#chatgpt-mermaid-\_r_42g\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .rough-node .label text,#chatgpt-mermaid-\_r_42g\_ .node .label text,#chatgpt-mermaid-\_r_42g\_ .image-shape .label,#chatgpt-mermaid-\_r_42g\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_42g\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .rough-node .label,#chatgpt-mermaid-\_r_42g\_ .node .label,#chatgpt-mermaid-\_r_42g\_ .image-shape .label,#chatgpt-mermaid-\_r_42g\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_42g\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_42g\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42g\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42g\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_42g\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_42g\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_42g\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_42g\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_42g\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_42g\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42g\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_42g\_ .icon-shape,#chatgpt-mermaid-\_r_42g\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_42g\_ .icon-shape p,#chatgpt-mermaid-\_r_42g\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_42g\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_42g\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_42g\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_42g\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_42g\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_42g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_42g\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_42g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_42g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42g\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_42g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42g\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_42g\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_42g\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_42g\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_42g\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .node rect,#chatgpt-mermaid-\_r_42g\_ .node circle,#chatgpt-mermaid-\_r_42g\_ .node ellipse,#chatgpt-mermaid-\_r_42g\_ .node polygon,#chatgpt-mermaid-\_r_42g\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_42g\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_42g\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_42g\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_42g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42g\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP request metricsCorrelated telemetryKestrel connection metricsCLR runtime metricsOS resource metricsDatabase and dependencymetricsDashboards and tracesPerformance diagnosis

### **13.2 Important application metrics**

| Metric                | Diagnostic purpose                |
| --------------------- | --------------------------------- |
| Request rate          | Offered and admitted workload     |
| Validated goodput     | Useful successful processing      |
| Request duration      | End-to-end latency                |
| Active requests       | Outstanding concurrency           |
| Active connections    | Transport occupancy               |
| HTTP 429 rate         | Admission pressure                |
| HTTP 5xx rate         | Application or dependency failure |
| Thread-pool queue     | Scheduling pressure               |
| Allocation rate       | Managed memory demand             |
| GC pause time         | Runtime interruption              |
| Connection-pool waits | Database admission bottleneck     |
| Downstream latency    | Dependency performance            |

Metric names vary by ASP.NET Core and runtime version.

### **13.3 OpenTelemetry integration**

Representative configuration using the relevant OpenTelemetry packages:

```csharp
builder.Services.AddOpenTelemetry()
    .WithTracing(tracing =>
    {
        tracing
            .AddAspNetCoreInstrumentation()
            .AddHttpClientInstrumentation()
            .AddOtlpExporter();
    })
    .WithMetrics(metrics =>
    {
        metrics
            .AddAspNetCoreInstrumentation()
            .AddRuntimeInstrumentation()
            .AddOtlpExporter();
    });
```

This example requires the appropriate instrumentation and exporter dependencies.

It is not part of the dependency-free HttpLab implementation.

### **13.4 Distributed request tracing**

DatabaseRisk servicePayment APIClientDatabaseRisk servicePayment APIClient#chatgpt-mermaid-\_r_42m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_42m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_42m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_42m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_42m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_42m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_42m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_42m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_42m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_42m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_42m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_42m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_42m\_ p{margin:0;}#chatgpt-mermaid-\_r_42m\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_42m\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_42m\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_42m\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_42m\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_42m\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_42m\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_42m\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_42m\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_42m\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_42m\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_42m\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_42m\_ .labelText,#chatgpt-mermaid-\_r_42m\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_42m\_ .loopText,#chatgpt-mermaid-\_r_42m\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_42m\_ .sectionTitle,#chatgpt-mermaid-\_r_42m\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_42m\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_42m\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_42m\_ .noteText,#chatgpt-mermaid-\_r_42m\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_42m\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_42m\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_42m\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_42m\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_42m\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_42m\_ .actor-man circle,#chatgpt-mermaid-\_r_42m\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_42m\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_42m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_42m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_42m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_42m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_42m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_42m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment request / trace contextRisk validationDecisionAuthoritative transactionCommit resultPayment response

A distributed trace can correlate the latency contribution of each dependency.

Trace context should not be confused with an authoritative financial operation identifier.

### **13.5 dotnet-counters**

```bash
dotnet tool install --global dotnet-counters
```

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime,Microsoft.AspNetCore.Hosting
```

Investigate request activity, CPU, GC, allocation and thread-pool behavior.

Use the installed tool's available counter and meter listings to identify the exact supported names.

### **13.6 dotnet-trace**

```bash
dotnet tool install --global dotnet-trace
```

```bash
dotnet-trace collect \
  --process-id <PID> \
  --duration 00:00:30
```

Use EventPipe traces to investigate CPU samples, GC activity, contention and runtime scheduling.

Additional provider configuration may be necessary for particular ASP.NET Core or task events.

### **13.7 PerfView and operating-system diagnostics**

| Platform | Representative tools                    |
| -------- | --------------------------------------- |
| Windows  | PerfView, ETW, WPA, Performance Monitor |
| Linux    | perf, pidstat, ss, tcpdump, eBPF        |
| macOS    | Instruments, sample, netstat, tcpdump   |

Linux socket inspection:

```bash
ss -tinp
```

Linux per-thread CPU inspection:

```bash
pidstat -t -p <PID> 1
```

Loopback packet investigation:

```bash
sudo tcpdump -i lo -nn tcp port 5088
```

Packet captures can contain sensitive application data. Restrict collection, access and retention appropriately.

### **13.8 Lab A — reproduce BankPerf v0.8**

```bash
unzip bankperf_v08.zip -d bankperf_v08

cd bankperf_v08

python3 -m unittest -v
```

Execute the actual Python HTTP laboratory:

```bash
python3 http_lab.py > http-local.json
```

Without a suitable managed runtime, this still executes the local Python fixture experiments and records the managed-unavailable status.

### **13.9 Lab B — managed prerequisite verification**

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

Look for compatible SDK and runtime support, including `Microsoft.AspNetCore.App` for the selected target framework.

Compile the inherited projects:

```bash
dotnet build RuntimeLab -c Release

dotnet build GcLab -c Release

dotnet build AsyncLab -c Release
```

Then compile the new project:

```bash
dotnet build HttpLab -c Release
```

Successful compilation is necessary but not sufficient. The inherited managed workloads must also execute and pass independent result validation.

### **13.10 Lab C — start HttpLab**

Reserve local port 5088 before running the server.

```bash
dotnet run \
  --project HttpLab \
  --configuration Release \
  --no-launch-profile
```

In another terminal:

```bash
curl http://127.0.0.1:5088/health
```

Execute a deterministic payment calculation:

```bash
curl \
  'http://127.0.0.1:5088/pay/0?mode=plain&size=0'
```

Expected logical result:

```json
{
  "id": 0,
  "debit": 100,
  "credit": -100,
  "work": 0,
  "padding": ""
}
```

This is an expected result derived from the source, not an observed managed HTTP response.

### **13.11 Lab D — matched HTTP workload comparisons**

```python
from http_lab import load

for mode in (
    "plain",
    "async",
    "blocking",
    "cpu",
    "source"
):
    for width in (1, 4, 8):
        result = load(
            port=5088,
            n=64,
            width=width,
            size=0,
            mode=mode,
            rate=0,
            reuse=True
        )

        print(
            mode,
            width,
            result["success"],
            result["goodput"],
            result["percentiles_s"]
        )
```

Use repeated trials, controlled warm-up and consistent server configuration before drawing performance conclusions.

### **13.12 Lab E — investigate connection reuse**

```python
from http_lab import load

for reuse in (True, False):
    result = load(
        port=5088,
        n=128,
        width=4,
        size=0,
        mode="plain",
        reuse=reuse
    )

    print(reuse, result["goodput"])
```

Collect packet-level evidence if persistent connections perform unexpectedly poorly.

This proposed managed comparison has not been executed.

### **13.13 Lab F — payload-size experiment**

```python
from http_lab import load

for size in (0, 256, 1024, 4096):
    result = load(
        port=5088,
        n=128,
        width=4,
        size=size,
        mode="plain"
    )

    print(
        size,
        result["goodput"],
        result["percentiles_s"]
    )
```

Correlate payload size with allocation, serialization CPU, network bytes and request latency.

### **13.14 Lab G — BenchmarkDotNet serialization comparison**

```csharp
using BenchmarkDotNet.Attributes;
using System.Text.Json;

[MemoryDiagnoser]
public class JsonBenchmarks
{
    private readonly PaymentResponse _payment =
        new(12345, 150000, "SGD");

    [Benchmark(Baseline = true)]
    public byte[] Reflection()
    {
        return JsonSerializer
            .SerializeToUtf8Bytes(_payment);
    }

    [Benchmark]
    public byte[] SourceGenerated()
    {
        return JsonSerializer
            .SerializeToUtf8Bytes(
                _payment,
                PaymentJsonContext
                    .Default.PaymentResponse);
    }
}
```

Both methods return byte arrays, so their measured allocations include output-array allocation.

A separate benchmark would be required to investigate serialization into reusable buffers.

This example remains uncompiled and unexecuted.

## **14. Enterprise banking application performance**

### **14.1 Payment API reference architecture**

\#chatgpt-mermaid-\_r_46a\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_46a\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46a\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46a\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_46a\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_46a\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_46a\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_46a\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_46a\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_46a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46a\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46a\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_46a\_ p{margin:0;}#chatgpt-mermaid-\_r_46a\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_46a\_ .label text,#chatgpt-mermaid-\_r_46a\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ .node rect,#chatgpt-mermaid-\_r_46a\_ .node circle,#chatgpt-mermaid-\_r_46a\_ .node ellipse,#chatgpt-mermaid-\_r_46a\_ .node polygon,#chatgpt-mermaid-\_r_46a\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .rough-node .label text,#chatgpt-mermaid-\_r_46a\_ .node .label text,#chatgpt-mermaid-\_r_46a\_ .image-shape .label,#chatgpt-mermaid-\_r_46a\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_46a\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .rough-node .label,#chatgpt-mermaid-\_r_46a\_ .node .label,#chatgpt-mermaid-\_r_46a\_ .image-shape .label,#chatgpt-mermaid-\_r_46a\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_46a\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_46a\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46a\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46a\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_46a\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_46a\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_46a\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_46a\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_46a\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_46a\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46a\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_46a\_ .icon-shape,#chatgpt-mermaid-\_r_46a\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_46a\_ .icon-shape p,#chatgpt-mermaid-\_r_46a\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_46a\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_46a\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_46a\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_46a\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_46a\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_46a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_46a\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_46a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_46a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46a\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_46a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46a\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_46a\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_46a\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_46a\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_46a\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .node rect,#chatgpt-mermaid-\_r_46a\_ .node circle,#chatgpt-mermaid-\_r_46a\_ .node ellipse,#chatgpt-mermaid-\_r_46a\_ .node polygon,#chatgpt-mermaid-\_r_46a\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_46a\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_46a\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_46a\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_46a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46a\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile / Corporate bankingclientAPI gatewayASP.NET Core payment APIAuthentication andauthorizationAdmission controlIdempotency verificationBusiness validationAuthoritative databasetransactionLedger postingsDurable operation receiptTransactional outboxHTTP responseAsynchronous eventconsumers

The authoritative database transaction remains responsible for financial consistency.

HTTP performance optimization must not bypass this boundary.

### **14.2 Payment throughput capacity**

Assume a banking platform receives 12,000 payment requests/s.

| Resource               | Modeled capacity |
| ---------------------- | ---------------- |
| API CPU                | 15,000/s         |
| Authentication         | 20,000/s         |
| Risk service           | 10,000/s         |
| Database transactions  | 8,000/s          |
| Response serialization | 25,000/s         |

API CPU

15,000/s

Authentication

20,000/s

Risk service

10,000/s

Database transactions

8,000/s

Serialization

25,000/s

Limiting capacity

# **8,000/s**

The database is the modeled bottleneck.

Scaling the API tier alone cannot increase sustainable end-to-end throughput beyond that bottleneck.

### **14.3 Idempotency**

A payment request should carry a stable operation identifier.

```http
POST /payments HTTP/1.1
Idempotency-Key: PAYMENT-2026-000123
Content-Type: application/json
```

The authoritative service should persist the operation identifier and its associated outcome according to the financial transaction protocol.

Repeated requests with the same identifier and equivalent payload should not create duplicate financial effects.

Conflicting payloads associated with the same identifier should be rejected.

### **14.4 Unknown outcomes**

DatabasePayment APIClientDatabasePayment APIClient#chatgpt-mermaid-\_r_470\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_470\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_470\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_470\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_470\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_470\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_470\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_470\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_470\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_470\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_470\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_470\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_470\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_470\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_470\_ p{margin:0;}#chatgpt-mermaid-\_r_470\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_470\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_470\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_470\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_470\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_470\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_470\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_470\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_470\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_470\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_470\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_470\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_470\_ .labelText,#chatgpt-mermaid-\_r_470\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_470\_ .loopText,#chatgpt-mermaid-\_r_470\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_470\_ .sectionTitle,#chatgpt-mermaid-\_r_470\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_470\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_470\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_470\_ .noteText,#chatgpt-mermaid-\_r_470\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_470\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_470\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_470\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_470\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_470\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_470\_ .actor-man circle,#chatgpt-mermaid-\_r_470\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_470\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_470\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_470\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_470\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_470\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_470\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_470\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_470\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_470\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Response connection failsSubmit paymentCommit transactionCommittedQuery operation identifierRead durable receiptCommittedAuthoritative outcome

An HTTP timeout does not establish whether the payment succeeded.

This is a critical connection between Lesson 49 distributed transactions, Lesson 58 distributed data architecture and Lesson 65 asynchronous cancellation.

### **14.5 Database connection-pool exhaustion**

Suppose 20 application instances each allow 100 database connections.

\\[ Connections\_{potential}=20\times100=2000 \\]

If the database can efficiently support only 600 concurrently active connections, unconstrained application scaling can worsen database contention.

The architecture should coordinate application admission limits with actual database capacity rather than treating each application instance independently.

### **14.6 Slow-client resource retention**

Consider a transaction-history endpoint streaming rows directly from a database.

| Client behavior           | Potential resource effect           |
| ------------------------- | ----------------------------------- |
| Fast reader               | Short connection occupancy          |
| Slow reader               | Prolonged database-reader ownership |
| Disconnected reader       | Cancellation and cleanup required   |
| Large export              | Long-lived transaction or snapshot  |
| Many simultaneous exports | Pool exhaustion and memory pressure |

Large reports may require bounded export jobs, pagination or durable asynchronous generation rather than indefinitely holding database connections open.

### **14.7 Retry storm engineering**

For an original request rate of 8,000/s and an average of 0.25 additional retries per request:

\\[ \lambda\_{effective}=8000(1.25)=10000/s \\]

If the downstream capacity is 8,500/s, retry amplification pushes it beyond sustainable throughput.

Retry policies must respect idempotency, remaining deadline, failure classification and an overall retry budget.

### **14.8 Illustrative production incident**

### **Payment API incident dashboard**

Hypothetical

Incoming requests

# **12,000/s**

Validated goodput

# **6,800/s**

Request p99

# **3.2 s**

Database pool occupancy

# **100%**

API CPU utilization

# **42%**

Thread-pool pending work

# **Rising**

Incoming requests/sValidated goodput/s

6K8K10K12K14K0m1m2m3m4m

Illustrative downstream saturation scenario, not actual BankPerf measurements.

The evidence suggests investigating database admission, connection holding time, excessive concurrency and blocking.

Adding more Kestrel instances without understanding the downstream bottleneck could increase the incident's severity.

## **15. Production runbooks, architecture decisions and technical debt**

### **15.1 Runbook — high HTTP latency**

| Step | Investigation                                           |
| ---- | ------------------------------------------------------- |
| 1    | Confirm affected endpoints and request classes          |
| 2    | Compare attempted throughput with validated goodput     |
| 3    | Examine latency percentiles and failure classifications |
| 4    | Inspect admission and queueing                          |
| 5    | Inspect CPU, GC and allocation                          |
| 6    | Inspect thread-pool scheduling and blocking             |
| 7    | Correlate database and downstream latency               |
| 8    | Investigate network and connection behavior             |
| 9    | Apply controlled remediation                            |
| 10   | Verify performance and financial correctness            |

### **15.2 Runbook — excessive allocation**

\#chatgpt-mermaid-\_r_47n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_47n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_47n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_47n\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_47n\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_47n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_47n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_47n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_47n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_47n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47n\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_47n\_ p{margin:0;}#chatgpt-mermaid-\_r_47n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_47n\_ .label text,#chatgpt-mermaid-\_r_47n\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ .node rect,#chatgpt-mermaid-\_r_47n\_ .node circle,#chatgpt-mermaid-\_r_47n\_ .node ellipse,#chatgpt-mermaid-\_r_47n\_ .node polygon,#chatgpt-mermaid-\_r_47n\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .rough-node .label text,#chatgpt-mermaid-\_r_47n\_ .node .label text,#chatgpt-mermaid-\_r_47n\_ .image-shape .label,#chatgpt-mermaid-\_r_47n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_47n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .rough-node .label,#chatgpt-mermaid-\_r_47n\_ .node .label,#chatgpt-mermaid-\_r_47n\_ .image-shape .label,#chatgpt-mermaid-\_r_47n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_47n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_47n\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47n\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47n\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_47n\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_47n\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_47n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_47n\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_47n\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_47n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_47n\_ .icon-shape,#chatgpt-mermaid-\_r_47n\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_47n\_ .icon-shape p,#chatgpt-mermaid-\_r_47n\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_47n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_47n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_47n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_47n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_47n\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_47n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_47n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_47n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_47n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_47n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_47n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_47n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_47n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_47n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .node rect,#chatgpt-mermaid-\_r_47n\_ .node circle,#chatgpt-mermaid-\_r_47n\_ .node ellipse,#chatgpt-mermaid-\_r_47n\_ .node polygon,#chatgpt-mermaid-\_r_47n\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_47n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_47n\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_47n\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_47n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}High allocation rateIdentify affected endpointsCollect allocation profileDominant allocation sourceSerializationRequest bufferingLogging and middlewareBusiness objectsOptimize and remeasureVerify correctness and GCbehavior

### **15.3 Runbook — connection reuse anomaly**

Our actual Python fixture showed unexpectedly poor persistent-connection performance.

A rigorous investigation would compare identical workload modes and concurrency, repeat trials, inspect TCP packet timing, measure server write behavior and test relevant socket options.

Do not attribute the observed result to delayed acknowledgments or Nagle's algorithm without packet-level evidence.

### **15.4 Engineering decision matrix**

| Requirement                  | Candidate architecture         | Important consideration             |
| ---------------------------- | ------------------------------ | ----------------------------------- |
| Lightweight focused endpoint | Minimal API                    | Binding and validation requirements |
| Rich application conventions | MVC                            | Additional framework features       |
| Frequent JSON responses      | Source-generated serialization | Actual allocation and CPU benefit   |
| Large response               | Streaming or pagination        | Long-lived resource ownership       |
| Public reusable data         | Output caching                 | Correct cache keys and freshness    |
| Shared application cache     | Distributed cache              | Consistency and invalidation        |
| CPU-intensive operation      | Bounded parallelism            | CPU quota and memory bandwidth      |
| Network-bound operation      | Async I/O                      | Downstream capacity                 |
| Excessive incoming load      | Rate limiting                  | Admission policy                    |
| Limited database capacity    | Concurrency limiting           | Connection holding time             |
| Financial write retry        | Idempotency protocol           | Unknown commit outcomes             |
| Large asynchronous export    | Durable background job         | Recovery and authorization          |

### **15.5 Architecture decision records**

Continuing from ADR-PERF-106:

| ADR          | Decision                                                   |
| ------------ | ---------------------------------------------------------- |
| ADR-PERF-107 | Extend the actual BankPerf v0.7 archive                    |
| ADR-PERF-108 | Preserve all 51 inherited files                            |
| ADR-PERF-109 | Execute the inherited regression baseline                  |
| ADR-PERF-110 | Retain the .NET 8 target                                   |
| ADR-PERF-111 | Add a separate ASP.NET Core HttpLab project                |
| ADR-PERF-112 | Restrict managed server binding to loopback                |
| ADR-PERF-113 | Use synthetic read-only payment calculations               |
| ADR-PERF-114 | Validate amounts independently                             |
| ADR-PERF-115 | Bound client worker concurrency                            |
| ADR-PERF-116 | Bound workload size and payload                            |
| ADR-PERF-117 | Distinguish HTTP success from validated success            |
| ADR-PERF-118 | Classify overload rejection separately                     |
| ADR-PERF-119 | Record client schedule lag and service interval            |
| ADR-PERF-120 | Calculate success-only latency percentiles                 |
| ADR-PERF-121 | Support connection reuse experiments                       |
| ADR-PERF-122 | Use a Python fixture when managed execution is unavailable |
| ADR-PERF-123 | Keep fixture and managed results explicitly separate       |
| ADR-PERF-124 | Preserve process-wide runtime measurement semantics        |

### **15.6 Risk register**

| Risk                              | Severity | Engineering control                               |
| --------------------------------- | -------- | ------------------------------------------------- |
| Duplicate financial effects       | Critical | Durable idempotency                               |
| Incorrect authorization           | Critical | Authoritative policy enforcement                  |
| Sensitive-data logging            | Critical | Data minimization and access control              |
| Incorrect financial serialization | High     | Explicit precision and schema                     |
| Database saturation               | High     | Bounded concurrency                               |
| Thread-pool starvation            | High     | Remove unnecessary blocking                       |
| Unbounded request buffering       | High     | Body limits and streaming policies                |
| Retry amplification               | High     | Retry budgets                                     |
| Slow-client resource retention    | High     | Deadlines and bounded exports                     |
| Premature resource disposal       | High     | Structured ownership                              |
| Misleading benchmark results      | High     | Independent validation and measurement boundaries |
| Unverified managed implementation | High     | Actual compilation and execution                  |

### **15.7 Technical debt**

Continuing from PERF-TD201:

| ID         | Outstanding capability                          |
| ---------- | ----------------------------------------------- |
| PERF-TD202 | Compile and execute HttpLab                     |
| PERF-TD203 | Resolve inherited RuntimeLab validation         |
| PERF-TD204 | Resolve inherited GcLab validation              |
| PERF-TD205 | Resolve inherited AsyncLab validation           |
| PERF-TD206 | Independent targeting-pack enumeration          |
| PERF-TD207 | Verify ASP.NET Core runtime compatibility       |
| PERF-TD208 | Dynamically allocated managed server port       |
| PERF-TD209 | Strong server identity and startup verification |
| PERF-TD210 | Gate managed execution on inherited validation  |
| PERF-TD211 | Strict absolute client deadlines                |
| PERF-TD212 | Active HTTP request cancellation                |
| PERF-TD213 | Independent open-loop HTTP arrival generator    |
| PERF-TD214 | Sustained steady-state workloads                |
| PERF-TD215 | Explicit warm-up                                |
| PERF-TD216 | Repeated trials and confidence intervals        |
| PERF-TD217 | Matched connection-reuse experiments            |
| PERF-TD218 | Automated managed payload-size matrix           |
| PERF-TD219 | Packet-level investigation of fixture anomaly   |
| PERF-TD220 | Independent managed metrics validation          |
| PERF-TD221 | Process resource time series                    |
| PERF-TD222 | Server-side queue-delay attribution             |
| PERF-TD223 | Request-level distributed tracing               |
| PERF-TD224 | Actual EventPipe collection                     |
| PERF-TD225 | HTTP/2 benchmark                                |
| PERF-TD226 | HTTP/3 and QUIC benchmark                       |
| PERF-TD227 | TLS benchmark                                   |
| PERF-TD228 | Authentication and authorization benchmark      |
| PERF-TD229 | Request-body and POST workload                  |
| PERF-TD230 | Response compression benchmark                  |
| PERF-TD231 | Output caching benchmark                        |
| PERF-TD232 | Streaming response benchmark                    |
| PERF-TD233 | Full response-lifetime concurrency control      |
| PERF-TD234 | Graceful shutdown under load                    |
| PERF-TD235 | Real database integration                       |
| PERF-TD236 | Durable financial idempotency                   |
| PERF-TD237 | Automated performance regression gates          |

### **15.8 Explicit implementation limitations**

The following distinctions are essential when evaluating BankPerf v0.8:

- The actual previous package was extended, and all 51 inherited files were preserved byte-for-byte.
- All 81 Python regression tests passed.
- Six actual loopback HTTP experiment cases were executed against a Python fixture, not Kestrel.
- No .NET executable was discoverable. None of the four managed projects has been compiled or executed in this environment.
- No managed allocation, GC, thread-pool, Kestrel or ASP.NET Core performance measurements were obtained.
- The managed orchestration attempts inherited validation but does not yet require its success before starting HttpLab.
- The managed server uses a fixed local port and assumes exclusive ownership of that port.
- The client uses socket inactivity timeouts rather than strict absolute deadlines.
- Cancellation is supported before dispatch, not during active Python HTTP operations.
- Scheduled arrivals use fixed worker lanes and are not fully independent open-loop traffic.
- Managed metrics are snapshots and are not yet independently validated.
- The processing gate covers endpoint computation rather than the complete response lifetime.
- No actual database transaction, TLS, authentication, HTTP/2 or HTTP/3 experiment was executed.
- No upstream source checkout or native diagnostic session was performed.
- The Python fixture's connection-reuse anomaly remains unexplained.
- The workload sizes, .NET target, concurrency limits, timeout values and experiment configurations were selected for this educational implementation.

BankPerf v0.8 is therefore a tested HTTP orchestration and validation foundation with a reproducible but unverified managed server project.

## **16. References, engineering summary and next milestone**

### **16.1 Official technical references**

| Topic                | Reference                                                                                                                                                       |
| -------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ASP.NET Core         | [Microsoft ASP.NET Core documentation](https://learn.microsoft.com/en-us/aspnet/core/?utm_source=chatgpt.com)                                                   |
| Kestrel              | [Kestrel web server](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/kestrel?utm_source=chatgpt.com)                                         |
| Middleware           | [ASP.NET Core middleware](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/middleware/?utm_source=chatgpt.com)                                        |
| Performance          | [ASP.NET Core performance best practices](https://learn.microsoft.com/en-us/aspnet/core/performance/performance-best-practices?utm_source=chatgpt.com)          |
| Pipelines            | [System.IO.Pipelines](https://learn.microsoft.com/en-us/dotnet/standard/io/pipelines?utm_source=chatgpt.com)                                                    |
| Serialization        | [System.Text.Json source generation](https://learn.microsoft.com/en-us/dotnet/standard/serialization/system-text-json/source-generation?utm_source=chatgpt.com) |
| Rate limiting        | [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?utm_source=chatgpt.com)                                       |
| Runtime source       | [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                                      |
| Web framework source | [dotnet/aspnetcore](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com)                                                                                |
| Telemetry            | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/?utm_source=chatgpt.com)                                                                    |
| HTTP semantics       | [RFC 9110](https://www.rfc-editor.org/rfc/rfc9110?utm_source=chatgpt.com)                                                                                       |
| HTTP/2               | [RFC 9113](https://www.rfc-editor.org/rfc/rfc9113?utm_source=chatgpt.com)                                                                                       |
| HTTP/3               | [RFC 9114](https://www.rfc-editor.org/rfc/rfc9114?utm_source=chatgpt.com)                                                                                       |
| QUIC                 | [RFC 9000](https://www.rfc-editor.org/rfc/rfc9000?utm_source=chatgpt.com)                                                                                       |
| Benchmarking         | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                          |

These are further-study references and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                           | Engineering implication                          |
| --------------------------------------------------- | ------------------------------------------------ |
| Connections are not requests                        | Model protocol-specific concurrency              |
| Kestrel is only one processing layer                | Investigate the complete request path            |
| Middleware overhead accumulates                     | Measure per-request CPU demand                   |
| Async does not create downstream capacity           | Bound outstanding work                           |
| Dependency lifetimes affect correctness             | Preserve request ownership                       |
| Pipelines reduce copying opportunities              | Manage consumed and examined positions correctly |
| Serialization consumes CPU and memory               | Measure representative payloads                  |
| Streaming can retain connections                    | Consider downstream ownership duration           |
| HTTP multiplexing is not unlimited                  | Respect stream and connection limits             |
| Rate limiting differs from concurrency limiting     | Apply appropriate admission policies             |
| HTTP 200 does not prove financial correctness       | Validate business invariants                     |
| Timeout does not establish rollback                 | Resolve unknown outcomes                         |
| Goodput is more important than attempted throughput | Count validated successful operations            |
| Fixture benchmarks are not framework benchmarks     | Preserve measurement boundaries                  |

### **16.3 BankPerf implementation evolution**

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

**BankPerf v0.8**

Lesson 66 — ASP.NET Core Performance

81 tests

Managed validation remains outstanding for v0.5–v0.8. Regression counts represent Python test coverage.

**BankPerf v0.9 — Next**

EF Core Performance Engineering

### **16.4 Phase 05 roadmap**

| Lesson | Topic                                  | BankPerf | Status                     |
| ------ | -------------------------------------- | -------- | -------------------------- |
| 59     | End-to-End Performance Engineering     | v0.1     | Completed                  |
| 60     | Operating System Performance           | v0.2     | Completed                  |
| 61     | CPU & Memory Performance               | v0.3     | Completed                  |
| 62     | Network Performance Engineering        | v0.4     | Completed                  |
| 63     | .NET Runtime & CLR Internals           | v0.5     | Managed validation pending |
| 64     | .NET Garbage Collection                | v0.6     | Managed validation pending |
| 65     | C# Async/Await & Thread Pool Internals | v0.7     | Managed validation pending |
| 66     | ASP.NET Core Performance               | v0.8     | Managed validation pending |
| 67     | EF Core Performance Engineering        | v0.9     | Next                       |
| 68     | ADO.NET & Connection Pooling           | v0.10    | Pending                    |
| 69     | Redis Performance Engineering          | v0.11    | Pending                    |
| 70     | Messaging Performance Engineering      | v0.12    | Pending                    |
| 71     | API & Microservices Performance        | v0.13    | Pending                    |
| 72     | Container & Kubernetes Performance     | v0.14    | Pending                    |
| 73     | Distributed Tracing & Profiling        | v0.15    | Pending                    |
| 74     | End-to-End Performance Capstone        | v1.0     | Pending                    |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **63.46%**

66 of 104 lessons

Phase 05 coverage

# **50%**

8 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

8/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

38 lessons remaining. Progress represents curriculum coverage, not independently assessed mastery.

# **Next lesson — Lesson 67: EF Core Performance Engineering**

Lesson 67 connects ASP.NET Core application execution to our advanced database performance and database internals curriculum.

We will investigate how C# LINQ expressions become database execution plans, how ORM abstractions influence database workload and how entity materialization, tracking and connection ownership affect application performance.

### **Proposed BankPerf v0.9 architecture**

\#chatgpt-mermaid-\_r_4b8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4b8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4b8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4b8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4b8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4b8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4b8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4b8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4b8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4b8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4b8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4b8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4b8\_ p{margin:0;}#chatgpt-mermaid-\_r_4b8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4b8\_ .label text,#chatgpt-mermaid-\_r_4b8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ .node rect,#chatgpt-mermaid-\_r_4b8\_ .node circle,#chatgpt-mermaid-\_r_4b8\_ .node ellipse,#chatgpt-mermaid-\_r_4b8\_ .node polygon,#chatgpt-mermaid-\_r_4b8\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .rough-node .label text,#chatgpt-mermaid-\_r_4b8\_ .node .label text,#chatgpt-mermaid-\_r_4b8\_ .image-shape .label,#chatgpt-mermaid-\_r_4b8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4b8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .rough-node .label,#chatgpt-mermaid-\_r_4b8\_ .node .label,#chatgpt-mermaid-\_r_4b8\_ .image-shape .label,#chatgpt-mermaid-\_r_4b8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4b8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4b8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4b8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4b8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4b8\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_4b8\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4b8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4b8\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_4b8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4b8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4b8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4b8\_ .icon-shape,#chatgpt-mermaid-\_r_4b8\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_4b8\_ .icon-shape p,#chatgpt-mermaid-\_r_4b8\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_4b8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4b8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4b8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4b8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4b8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4b8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4b8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4b8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4b8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4b8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4b8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4b8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .node rect,#chatgpt-mermaid-\_r_4b8\_ .node circle,#chatgpt-mermaid-\_r_4b8\_ .node ellipse,#chatgpt-mermaid-\_r_4b8\_ .node polygon,#chatgpt-mermaid-\_r_4b8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4b8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4b8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4b8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4b8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4b8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core payment APIEF Core DbContextLINQ expression treeQuery compilation andtranslationRelational SQL commandADO.NET providerDatabase execution engineResult readerEntity materializationChange tracker / ProjectionHTTP responseSQL and execution-plandiagnosticsEnd-to-end benchmarkreport

### **Complete Lesson 67 prompt**

Start Lesson 67 — EF Core Performance Engineering.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Entity Framework Core architecture, ORM fundamentals, DbContext, DbSet, model metadata, entity configuration, dependency injection, context lifetime, context pooling, service-provider caching, model caching, compiled models and provider architecture.

Include LINQ fundamentals, IEnumerable versus IQueryable, deferred execution, expression trees, expression visitors, query translation, query compilation, parameterization, query caching, compiled queries, relational command generation, client versus server evaluation and provider-specific SQL translation.

Include entity materialization, identity resolution, change tracking, state manager, entity states, original-value snapshots, relationship fixup, DetectChanges, tracking queries, AsNoTracking, AsNoTrackingWithIdentityResolution, projections, DTOs, navigation loading, eager loading, explicit loading, lazy loading and N+1 query problems.

Include Include, ThenInclude, filtered Include, single versus split queries, cartesian explosion, duplicated payloads, pagination, offset versus keyset pagination, streaming versus buffering, asynchronous enumeration, cancellation, connection ownership and DbContext thread-safety.

Include SaveChanges internals, modification commands, batching, transactions, savepoints, optimistic concurrency, concurrency tokens, rowversion, ExecuteUpdate, ExecuteDelete, bulk-operation trade-offs, retry execution strategies, transaction boundaries, unknown commit outcomes and financial idempotency.

Include mathematical models for ORM overhead, query round trips, network amplification, entity materialization cost, change-tracker memory, identity resolution, cartesian explosion, batching, database connection occupancy, CPU demand, allocation, GC pressure and end-to-end latency.

Correlate EF Core behavior with Lessons 01–32 and 59–66, including SQL execution plans, cardinality estimation, indexes, joins, memory grants, transaction isolation, locking, MVCC, operating-system scheduling, CLR compilation, managed allocation, async execution and ASP.NET Core request lifetimes.

Compare EF Core with raw ADO.NET, Dapper, Java Hibernate, SQLAlchemy and direct SQL approaches. Compare SQL Server, PostgreSQL, MySQL and SQLite provider behavior where technically relevant. Distinguish portable EF Core semantics from provider-specific implementation details.

Implement BankPerf v0.8 to v0.9 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–66. Detect actual .NET SDK, runtime, ASP.NET Core runtime, targeting packs, NuGet dependency availability, EF Core provider availability and diagnostic capabilities. Where compatible execution is available, compile and validate inherited RuntimeLab, GcLab, AsyncLab and HttpLab projects.

Implement a reproducible EF Core banking data-access laboratory using deterministic synthetic accounts, transactions, ledger entries and related entities. Use an appropriate local relational provider where feasible. Include database initialization, deterministic fixtures, indexes, independent financial invariants, tracking and no-tracking queries, DTO projections, N+1 comparisons, eager loading, split queries, pagination, compiled queries, context pooling, SaveChanges batching and set-based updates.

Capture generated SQL, actual command counts, returned row counts, validated checksums, elapsed time, throughput, allocation, GC counts and available process metrics. Where supported, capture actual database execution plans and correlate them with EF Core query shapes.

Use bounded datasets, explicit transaction ownership, cancellation-safe resource handling, reproducible setup and independent correctness validation. Do not execute concurrent operations on a single DbContext.

If a suitable .NET SDK or required EF Core packages are unavailable, provide the complete reproducible managed project and execute Python orchestration, capability detection and regression tests. Where feasible, execute equivalent SQL experiments using Python SQLite to independently investigate query counts, indexing, joins, pagination, batching and financial invariants. Explicitly distinguish actual SQLite SQL measurements from unavailable EF Core measurements.

Implement meaningful regression tests covering configuration validation, deterministic fixture generation, financial invariants, checksum validation, query-count accounting, pagination correctness, transaction rollback, subprocess failure handling, timeout handling, unavailable-runtime handling and inherited compatibility.

Execute the complete inherited and new regression suite.

Include representative EF Core source-code investigation, LINQ expression-tree diagrams, query translation traces, entity materialization diagrams, change-tracker internals, SQL examples, execution-plan analysis, C# implementations, BenchmarkDotNet examples, EF Core logging, DbCommandInterceptor, DiagnosticListener, OpenTelemetry, dotnet-counters, dotnet-trace and database-native diagnostic tools.

Include enterprise banking scenarios for account lookup, transaction history, ledger posting, financial reconciliation, payment APIs, excessive ORM query amplification, connection-pool exhaustion, transaction correctness, optimistic concurrency, idempotency and high-volume batch processing.

Include practical laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit limitations.

Provide downloadable BankPerf v0.9 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 67 — EF Core Performance Engineering&#x20;

**Lesson 66 completed at the curriculum level.** BankPerf v0.8 preserves all inherited files, passes all 81 Python regression tests and includes actual HTTP experiment evidence covering 384 attempted requests.

Managed compilation, Kestrel performance validation and ASP.NET Core runtime measurements remain outstanding and will carry forward into Lesson 67.
