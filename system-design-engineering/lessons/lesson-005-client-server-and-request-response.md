# **Lesson 005 — Client-Server Architecture and Request-Response Models**

# **1. Lesson context and engineering motivation**

## **1.1 Why client-server architecture matters**

Client-server architecture is one of the most fundamental communication models in software engineering.

Almost every modern software system uses it somewhere:

- A web browser communicating with a web server.
- A mobile banking application communicating with a payment API.
- A C# application communicating with SQL Server.
- A backend service communicating with Redis.
- A Kafka producer communicating with a broker.
- A microservice communicating with another microservice.
- A Kubernetes worker communicating with the control plane.

Understanding client-server architecture is essential before studying networking, distributed systems, database connectivity, API design, load balancing and service reliability.

## **1.2 What is client-server architecture?**

Client-server architecture is a model in which a client requests a capability or resource from a server that provides it.

For example:

```http
GET /accounts/A001 HTTP/1.1
Host: banking.example
Accept: application/json
```

The server might respond:

```http
HTTP/1.1 200 OK
Content-Type: application/json

{
    "accountId": "A001",
    "balanceMinor": 100000,
    "currency": "SGD"
}
```

The client does not need to know how the server retrieves the balance. The server may use an in-memory dictionary, SQL Server, PostgreSQL or a distributed storage system.

That implementation detail is hidden behind the communication contract.

## **1.3 Client and server are roles, not machines**

A common misconception is that a server must be a powerful physical computer located in a data center.

A server is fundamentally a software role that provides a service.

Consider a three-tier banking application:

\#chatgpt-mermaid-\_r_6b8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6b8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6b8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6b8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6b8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6b8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6b8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6b8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6b8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6b8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6b8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6b8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6b8\_ p{margin:0;}#chatgpt-mermaid-\_r_6b8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6b8\_ .label text,#chatgpt-mermaid-\_r_6b8\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ .node rect,#chatgpt-mermaid-\_r_6b8\_ .node circle,#chatgpt-mermaid-\_r_6b8\_ .node ellipse,#chatgpt-mermaid-\_r_6b8\_ .node polygon,#chatgpt-mermaid-\_r_6b8\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .rough-node .label text,#chatgpt-mermaid-\_r_6b8\_ .node .label text,#chatgpt-mermaid-\_r_6b8\_ .image-shape .label,#chatgpt-mermaid-\_r_6b8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6b8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .rough-node .label,#chatgpt-mermaid-\_r_6b8\_ .node .label,#chatgpt-mermaid-\_r_6b8\_ .image-shape .label,#chatgpt-mermaid-\_r_6b8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6b8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6b8\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6b8\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6b8\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6b8\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6b8\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6b8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6b8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6b8\_ .icon-shape,#chatgpt-mermaid-\_r_6b8\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6b8\_ .icon-shape p,#chatgpt-mermaid-\_r_6b8\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6b8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6b8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6b8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6b8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6b8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6b8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6b8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6b8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .node rect,#chatgpt-mermaid-\_r_6b8\_ .node circle,#chatgpt-mermaid-\_r_6b8\_ .node ellipse,#chatgpt-mermaid-\_r_6b8\_ .node polygon,#chatgpt-mermaid-\_r_6b8\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6b8\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6b8\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6b8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6b8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile banking applicationBanking APISQL Server

The banking API performs two roles:

| Interaction                          | Banking API role |
| ------------------------------------ | ---------------- |
| Mobile application calls banking API | Server           |
| Banking API queries SQL Server       | Client           |

A process can be a client in one interaction and a server in another.

This principle becomes particularly important in distributed architectures, where services routinely call other services.

## **1.4 Separation of responsibilities**

| Client responsibilities   | Server responsibilities            |
| ------------------------- | ---------------------------------- |
| Initiate communication    | Listen for incoming communication  |
| Construct requests        | Accept and interpret requests      |
| Serialize request data    | Deserialize request data           |
| Display results           | Execute business logic             |
| Handle response errors    | Enforce authorization              |
| Apply client deadlines    | Protect authoritative state        |
| Manage connections        | Manage concurrent requests         |
| Apply safe retry policies | Return reliable operation outcomes |

A client may perform local validation for user experience. However, the server must independently enforce business constraints and security requirements.

# **2. Prerequisites and learning objectives**

This lesson builds directly upon:

- Lesson 001: Systems and system design.
- Lesson 002: Components, interfaces and boundaries.
- Lesson 003: Functional and business requirements.
- Lesson 004: Non-functional requirements and quality attributes.

The main technical domains covered are:

| Domain                | Learning objectives                                           |
| --------------------- | ------------------------------------------------------------- |
| Operating systems     | Processes, threads, file descriptors and sockets              |
| Networking            | IP addresses, ports, TCP, UDP and transport connections       |
| Application protocols | HTTP, RPC, serialization and message framing                  |
| Communication models  | Request-response, synchronous and asynchronous communication  |
| Server internals      | Accept queues, thread pools, event loops and asynchronous I/O |
| Connection management | Keep-alive, pooling and multiplexing                          |
| Architecture          | Proxies, reverse proxies and load balancers                   |
| Mathematics           | Latency, service rate, throughput and concurrency             |
| Reliability           | Deadlines, cancellation, partial failures and retries         |
| Implementation        | C# TCP clients, TCP servers and ASP.NET Core APIs             |
| Banking               | End-to-end payment request processing                         |

# **3. Terminology and foundational concepts**

## **3.1 Core terminology**

| Concept         | Definition                                                             |
| --------------- | ---------------------------------------------------------------------- |
| Host            | A physical or virtual computing environment on a network               |
| Process         | A running instance of a program                                        |
| Thread          | An execution path within a process                                     |
| Socket          | An operating-system communication endpoint                             |
| IP address      | Network-layer address used to identify and reach an interface          |
| Port            | Transport-layer identifier used to distinguish communication endpoints |
| Endpoint        | A specific communication target                                        |
| Connection      | Logical communication relationship between peers                       |
| Protocol        | Agreed rules governing communication                                   |
| Packet          | Network-layer unit of transmitted data                                 |
| Segment         | TCP transport-layer unit                                               |
| Datagram        | Independent message unit, such as a UDP datagram                       |
| Request         | Message asking for an operation or resource                            |
| Response        | Message communicating an operation's result                            |
| Payload         | Application data carried within a message                              |
| Serialization   | Converting a data structure into a transmissible representation        |
| Deserialization | Reconstructing a data structure from that representation               |
| Framing         | Identifying message boundaries within a communication channel          |
| Session         | Application-level logical interaction or state relationship            |

## **3.2 Host, process and socket**

A host can execute multiple applications simultaneously.

Illustrative applications using conventional service ports. Actual port assignments are configurable.

The operating system uses networking information to deliver incoming data to the appropriate socket.

## **3.3 IP addresses versus ports**

An IP address identifies a network-layer destination.

A port identifies a transport-layer endpoint within the relevant networking context.

For example:

```plaintext
192.168.1.10:443
```

- IP address: `192.168.1.10`
- Port: `443`
- Common service: HTTPS

A single IP address can host many different services.

| Conventional port | Common service |
| ----------------- | -------------- |
| 22                | SSH            |
| 53                | DNS            |
| 80                | HTTP           |
| 443               | HTTPS          |
| 1433              | SQL Server     |
| 5432              | PostgreSQL     |
| 5672              | AMQP           |
| 6379              | Redis          |
| 9092              | Kafka          |

A port number alone does not determine which application protocol is actually running.

## **3.4 The TCP connection four-tuple**

A TCP connection is commonly identified within a networking context using four values:

\\[ (SourceIP,SourcePort,DestinationIP,DestinationPort) \\]

For example:

```plaintext
Source IP:        192.168.1.50
Source port:      53124
Destination IP:   10.0.0.10
Destination port: 443
```

The server may maintain thousands of connections using the same destination port while distinguishing each connection by its other tuple values.

```plaintext
Client A: 192.168.1.50:53124 → 10.0.0.10:443
Client B: 192.168.1.51:53124 → 10.0.0.10:443
Client C: 192.168.1.50:53125 → 10.0.0.10:443
```

When the transport protocol is included, this is often described as a five-tuple.

## **3.5 URL anatomy**

Consider:

```plaintext
https://banking.example:443/accounts/A001?currency=SGD
```

| Part   | Value             | Purpose              |
| ------ | ----------------- | -------------------- |
| Scheme | `https`           | Communication scheme |
| Host   | `banking.example` | Target hostname      |
| Port   | `443`             | Transport endpoint   |
| Path   | `/accounts/A001`  | Application resource |
| Query  | `currency=SGD`    | Additional input     |

The application resource path is not an operating-system socket endpoint.

The underlying transport connection targets an IP address and port. The HTTP server interprets the resource path after receiving the request.

# **4. Conceptual mental models**

## **4.1 Client-server versus peer-to-peer communication**

**Client-server**

Clients access a service through defined server endpoints.

**Peer-to-peer**

Peers can both provide and consume capabilities.

| Characteristic     | Client-server              | Peer-to-peer                   |
| ------------------ | -------------------------- | ------------------------------ |
| Service role       | Typically explicit         | Peers may provide and consume  |
| Coordination       | Often centralized          | Often distributed              |
| Resource ownership | Server-oriented            | May be distributed among peers |
| Management         | Typically more centralized | More complex membership        |
| Failure model      | Server dependencies        | Peer churn and coordination    |

Systems can combine both models. Peer-to-peer protocols can still use client-server interactions internally.

## **4.2 Two-tier, three-tier and N-tier architectures**

\#chatgpt-mermaid-\_r_6c4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6c4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6c4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6c4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6c4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6c4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6c4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6c4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6c4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6c4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6c4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6c4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6c4\_ p{margin:0;}#chatgpt-mermaid-\_r_6c4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6c4\_ .label text,#chatgpt-mermaid-\_r_6c4\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ .node rect,#chatgpt-mermaid-\_r_6c4\_ .node circle,#chatgpt-mermaid-\_r_6c4\_ .node ellipse,#chatgpt-mermaid-\_r_6c4\_ .node polygon,#chatgpt-mermaid-\_r_6c4\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .rough-node .label text,#chatgpt-mermaid-\_r_6c4\_ .node .label text,#chatgpt-mermaid-\_r_6c4\_ .image-shape .label,#chatgpt-mermaid-\_r_6c4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6c4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .rough-node .label,#chatgpt-mermaid-\_r_6c4\_ .node .label,#chatgpt-mermaid-\_r_6c4\_ .image-shape .label,#chatgpt-mermaid-\_r_6c4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6c4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6c4\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6c4\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6c4\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6c4\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6c4\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6c4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6c4\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6c4\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6c4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6c4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6c4\_ .icon-shape,#chatgpt-mermaid-\_r_6c4\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6c4\_ .icon-shape p,#chatgpt-mermaid-\_r_6c4\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6c4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6c4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6c4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6c4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6c4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6c4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6c4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6c4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6c4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6c4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6c4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6c4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6c4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6c4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6c4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6c4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .node rect,#chatgpt-mermaid-\_r_6c4\_ .node circle,#chatgpt-mermaid-\_r_6c4\_ .node ellipse,#chatgpt-mermaid-\_r_6c4\_ .node polygon,#chatgpt-mermaid-\_r_6c4\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6c4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6c4\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6c4\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6c4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6c4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}N-tier architectureThree-tier architectureTwo-tier architectureClientAPI gatewayApplication serviceDomain serviceData serviceMobile or web clientApplication serverDatabase serverDesktop clientDatabase server

Two-tier architectures are common in older enterprise applications and controlled internal environments.

Three-tier architectures separate presentation, application behavior and data management.

N-tier architectures introduce additional runtime or logical tiers where appropriate.

A tier normally describes a deployment or runtime separation. A layer describes a logical organization of responsibilities. An application can have multiple logical layers within one tier.

## **4.3 Push versus pull**

| Model  | Behavior                            | Example                                   |
| ------ | ----------------------------------- | ----------------------------------------- |
| Pull   | Consumer requests updates           | Client periodically checks payment status |
| Push   | Producer sends updates              | Server sends a payment notification       |
| Hybrid | Initial request followed by updates | WebSocket or server-sent events           |

Polling can be simple but generate repetitive requests.

Push communication can reduce unnecessary requests but requires lifecycle, connection and backpressure management.

## **4.4 The communication stack mental model**

```plaintext
Application       HTTP / gRPC / SQL protocol
                        ↓
Security          TLS, when applicable
                        ↓
Transport         TCP / UDP
                        ↓
Network           IP
                        ↓
Link              Ethernet / Wi-Fi
                        ↓
Physical          Electrical, optical or radio signals
```

Each layer solves a different communication problem.

HTTP defines application-level interactions. TCP provides an ordered byte stream. IP provides packet addressing and routing.

We will investigate the full networking stack in Phase 04.

# **5. Mathematical foundations and formal definitions**

## **5.1 Request-response as a mathematical model**

A simplified request-response system can be represented as:

\\[ Response=F(Request,State) \\]

For a state-changing operation:

\\[ (State',Response)=F(State,Request) \\]

Consider a banking transfer request:

\\[ r=(source,destination,amount) \\]

The server processes it against its authoritative state.

The client receives the response but does not necessarily have direct access to that state.

This separation is fundamental to distributed computing. A client may observe an operation's result without knowing every internal action performed by the server.

## **5.2 End-to-end response time**

The complete client-observed response time can be decomposed into:

\\[ T\_{total}= T\_{DNS} +T\_{connect} +T\_{TLS} +T\_{send} +T\_{queue} +T\_{process} +T\_{receive} \\]

Some phases may be skipped or overlap. This equation is a simplified sequential model.

| Component          | Description                         |
| ------------------ | ----------------------------------- |
| \\(T\_{DNS}\\)     | Hostname resolution                 |
| \\(T\_{connect}\\) | Transport connection establishment  |
| \\(T\_{TLS}\\)     | Secure connection negotiation       |
| \\(T\_{send}\\)    | Request transmission                |
| \\(T\_{queue}\\)   | Waiting for server resources        |
| \\(T\_{process}\\) | Server-side processing              |
| \\(T\_{receive}\\) | Response transmission and reception |

For persistent connections, DNS, TCP and TLS setup costs may be amortized across many requests.

## **5.3 Network latency components**

Network delay includes several distinct mechanisms.

\\[ T\_{network}= T\_{propagation} +T\_{transmission} +T\_{queueing} +T\_{processing} \\]

### **Propagation delay**

\\[ T\_{propagation}=\frac{Distance}{SignalSpeed} \\]

Assuming signal propagation through optical fiber at approximately \\(2\times10^8\\) m/s, a 1,000 km path introduces approximately:

\\[ T=\frac{1000000}{200000000}=5ms \\]

This is one-way propagation alone. Routing distance, network equipment and queueing introduce additional latency.

### **Transmission delay**

\\[ T\_{transmission}=\frac{MessageSize\_{bits}}{Bandwidth\_{bits/s}} \\]

For a 1 MB message transmitted over a 100 Mbit/s connection:

\\[ T=\frac{8,000,000}{100,000,000}=80ms \\]

A high-bandwidth connection can still have a high round-trip time.

Bandwidth and latency are independent engineering dimensions.

## **5.4 Round-trip time**

Round-trip time (RTT) measures the elapsed time for a signal or packet exchange to travel to a peer and back.

Under a simplified symmetric-path model:

\\[ RTT\approx2T\_{one-way} \\]

For systems involving multiple sequential network round trips:

\\[ T\_{communication}\approx N\_{RTT}\times RTT \\]

This is why communication-intensive applications can perform poorly when deployed across geographically distant regions.

## **5.5 Connection establishment overhead**

Consider a simplified HTTPS request using a full TLS 1.3 handshake over TCP:

- TCP handshake: approximately one RTT.
- TLS handshake: approximately one RTT.
- HTTP request and first response bytes: approximately one RTT, excluding processing and transfer delay.

For an RTT of 50 ms:

\\[ T\_{cold}\approx3(50)=150ms \\]

With a reusable established connection:

\\[ T\_{warm}\approx50ms \\]

These are approximate models. DNS, protocol resumption, TCP Fast Open, TLS early data, packet loss and response size can change the result.

### **Connection establishment and reuse**

Network RTT

**50 ms**

Server processing time

**30 ms**

Sequential requests

**10**

New TCP and TLS connection per request

180 ms

Existing secure connection

80 ms

Total without reuse

# **1,800 ms**

Total with reuse

# **900 ms**

Analytical model for sequential exchanges with negligible message-transfer time, no DNS cost and no packet loss.

## **5.6 Throughput and concurrency**

For a stable request-processing system:

\\[ L=\lambda W \\]

Suppose a server processes 5,000 requests/s with an average response time of 100 ms.

\\[ L=5000\times0.1=500 \\]

There are approximately 500 requests in the system on average.

The server does not necessarily require 500 threads. It depends on its concurrency architecture and the nature of the workload.

# **6. Internal architecture and communication mechanisms**

## **6.1 Socket architecture**

A socket is an abstraction provided by the operating system for communication.

Applications generally do not manipulate network hardware directly.

Conceptual implementation layers. Networking and I/O details vary by operating system and runtime.

The kernel typically maintains structures for:

- Local and remote endpoint information.
- Connection state.
- Send and receive buffers.
- Flow-control information.
- Congestion-control information.
- Retransmission state.
- Socket options.
- Pending I/O operations.

## **6.2 Server socket lifecycle**

A traditional TCP server follows this lifecycle:

```plaintext
socket()
    ↓
bind()
    ↓
listen()
    ↓
accept()
    ↓
read() / write()
    ↓
close()
```

| Operation  | Purpose                                                 |
| ---------- | ------------------------------------------------------- |
| `socket()` | Creates a socket                                        |
| `bind()`   | Associates it with a local address and port             |
| `listen()` | Places a connection-oriented socket into listening mode |
| `accept()` | Obtains a connected socket for an incoming connection   |
| `read()`   | Receives data                                           |
| `write()`  | Sends data                                              |
| `close()`  | Releases the socket                                     |

The listening socket continues accepting incoming connections. Each accepted connection has its own connected socket.

This is how a server can use one listening port to serve many concurrent connections.

## **6.3 Connection queues**

On Linux, a useful conceptual distinction exists between connections that are still establishing TCP state and connections that have completed establishment but have not yet been accepted by the application.

\#chatgpt-mermaid-\_r_6fc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6fc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fc\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fc\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6fc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6fc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6fc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6fc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6fc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fc\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6fc\_ p{margin:0;}#chatgpt-mermaid-\_r_6fc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6fc\_ .label text,#chatgpt-mermaid-\_r_6fc\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ .node rect,#chatgpt-mermaid-\_r_6fc\_ .node circle,#chatgpt-mermaid-\_r_6fc\_ .node ellipse,#chatgpt-mermaid-\_r_6fc\_ .node polygon,#chatgpt-mermaid-\_r_6fc\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .rough-node .label text,#chatgpt-mermaid-\_r_6fc\_ .node .label text,#chatgpt-mermaid-\_r_6fc\_ .image-shape .label,#chatgpt-mermaid-\_r_6fc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6fc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .rough-node .label,#chatgpt-mermaid-\_r_6fc\_ .node .label,#chatgpt-mermaid-\_r_6fc\_ .image-shape .label,#chatgpt-mermaid-\_r_6fc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6fc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6fc\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fc\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fc\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6fc\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6fc\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fc\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6fc\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6fc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6fc\_ .icon-shape,#chatgpt-mermaid-\_r_6fc\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6fc\_ .icon-shape p,#chatgpt-mermaid-\_r_6fc\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6fc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6fc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6fc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6fc\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6fc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6fc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6fc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6fc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6fc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6fc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .node rect,#chatgpt-mermaid-\_r_6fc\_ .node circle,#chatgpt-mermaid-\_r_6fc\_ .node ellipse,#chatgpt-mermaid-\_r_6fc\_ .node polygon,#chatgpt-mermaid-\_r_6fc\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6fc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6fc\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6fc\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6fc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming TCP SYNPending handshakeEstablished connectionqueueApplication accept loopConnection handler

These queues have finite capacity.

If a server cannot accept connections quickly enough, clients may experience connection delays, retransmissions or connection failures.

Queue behavior, settings and overflow handling are operating-system-specific.

Increasing the listen backlog can absorb some bursts, but it cannot solve sustained application overload.

## **6.4 Connection-oriented versus connectionless communication**

| Characteristic          | TCP                                    | UDP                                           |
| ----------------------- | -------------------------------------- | --------------------------------------------- |
| Communication model     | Connection-oriented                    | Connectionless                                |
| Application abstraction | Byte stream                            | Datagrams                                     |
| Delivery ordering       | Ordered                                | Not guaranteed                                |
| Reliability mechanism   | Retransmission and sequencing          | Not supplied by UDP itself                    |
| Flow control            | Built in                               | Not built in                                  |
| Congestion control      | Built in                               | Application or higher protocol responsibility |
| Message boundaries      | Not preserved                          | Datagram boundaries preserved                 |
| Typical applications    | HTTP/1.1, HTTP/2, database connections | DNS, media transport, QUIC                    |

TCP delivers an ordered stream of bytes, retransmitting lost data as necessary while the connection remains usable. It does not guarantee that the remote application processed those bytes or committed a database operation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



UDP provides a simpler datagram service. Applications requiring additional reliability can implement it above UDP, as QUIC does.

## **6.5 TCP three-way handshake**

ServerClientServerClient#chatgpt-mermaid-\_r_6fn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6fn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fn\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fn\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6fn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6fn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6fn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6fn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6fn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6fn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fn\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6fn\_ p{margin:0;}#chatgpt-mermaid-\_r_6fn\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_6fn\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fn\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fn\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6fn\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fn\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fn\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fn\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fn\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fn\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fn\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fn\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_6fn\_ .labelText,#chatgpt-mermaid-\_r_6fn\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fn\_ .loopText,#chatgpt-mermaid-\_r_6fn\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fn\_ .sectionTitle,#chatgpt-mermaid-\_r_6fn\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fn\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_6fn\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fn\_ .noteText,#chatgpt-mermaid-\_r_6fn\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6fn\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6fn\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6fn\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6fn\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6fn\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6fn\_ .actor-man circle,#chatgpt-mermaid-\_r_6fn\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_6fn\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fn\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6fn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6fn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6fn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6fn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6fn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}TCP connection establishedSYN, seq=xSYN-ACK, seq=y, ack=x+1ACK, ack=y+1Application request bytesApplication response bytes

The handshake establishes connection state and initial sequence numbers.

TCP options can also negotiate parameters such as maximum segment size and window scaling.

### **Simplified TCP state transitions**

\#chatgpt-mermaid-\_r_6fo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6fo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fo\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fo\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6fo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6fo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6fo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6fo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6fo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6fo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fo\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6fo\_ p{margin:0;}#chatgpt-mermaid-\_r_6fo\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fo\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6fo\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6fo\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fo\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_6fo\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_6fo\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_6fo\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_6fo\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fo\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6fo\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_6fo\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_6fo\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6fo\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fo\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_6fo\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fo\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fo\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6fo\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6fo\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6fo\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6fo\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fo\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6fo\_ .cluster-label,#chatgpt-mermaid-\_r_6fo\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fo\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fo\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fo\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6fo\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_6fo\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_6fo\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_6fo\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_6fo\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fo\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6fo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6fo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6fo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6fo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6fo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CLOSEDSYN_SENTESTABLISHEDFIN_WAIT_1FIN_WAIT_2TIME_WAITClient connectSYN-ACK receivedActive closeFIN acknowledgedPeer FIN receivedWait period expires

This represents a simplified active-close path. TCP has additional states and transition paths, including `LISTEN`, `SYN_RECEIVED`, `CLOSE_WAIT`, `CLOSING` and `LAST_ACK`.

## **6.6 TCP flow control versus congestion control**

These mechanisms solve different problems.

| Mechanism          | Protects against                               |
| ------------------ | ---------------------------------------------- |
| Flow control       | Overwhelming the receiving endpoint            |
| Congestion control | Overloading the network path                   |
| Retransmission     | Loss of transmitted data                       |
| Sequence numbering | Incorrect ordering and duplicate byte delivery |

The effective amount of unacknowledged data a sender can transmit is constrained by factors including the receiver's advertised window and the congestion window.

A simplified relationship is:

\\[ Window\_{effective}=\min(rwnd,cwnd) \\]

These mechanisms affect throughput, particularly on high-bandwidth, high-latency networks.

## **6.7 TLS connection establishment**

HTTPS adds a security protocol to HTTP communication.

ServerHTTPS clientServerHTTPS client#chatgpt-mermaid-\_r_6fv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6fv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6fv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6fv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6fv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6fv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6fv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6fv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6fv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6fv\_ p{margin:0;}#chatgpt-mermaid-\_r_6fv\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_6fv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fv\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6fv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6fv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fv\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fv\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6fv\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fv\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6fv\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fv\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_6fv\_ .labelText,#chatgpt-mermaid-\_r_6fv\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fv\_ .loopText,#chatgpt-mermaid-\_r_6fv\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fv\_ .sectionTitle,#chatgpt-mermaid-\_r_6fv\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6fv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_6fv\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6fv\_ .noteText,#chatgpt-mermaid-\_r_6fv\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6fv\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6fv\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6fv\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6fv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6fv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6fv\_ .actor-man circle,#chatgpt-mermaid-\_r_6fv\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_6fv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6fv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6fv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Validate server identity and negotiate keysTCP connection establishmentTLS ClientHelloServerHello and encrypted handshake messagesTLS FinishedEncrypted HTTP requestEncrypted HTTP response

This is a conceptual full TLS 1.3 handshake over TCP. It omits optional messages, resumption, client authentication and other protocol details.

TLS can protect confidentiality and integrity and authenticate the peer according to the negotiated configuration.

It does not establish application-level authorization. An authenticated server must still decide whether a given customer is permitted to access a particular account.

## **6.8 Complete HTTP request lifecycle**

A request passes through multiple software and infrastructure boundaries.

1

**Client application**

Construct request and apply deadline

2

**DNS resolver**

Resolve hostname if needed

3

**Transport and TLS**

Establish or reuse secure connection

4

**Client operating system**

Buffer and transmit bytes

5

**Network**

Route packets to destination

6

**Server operating system**

Receive and buffer bytes

7

**HTTP web server**

Handle connection and parse protocol

8

**Application middleware**

Authenticate, authorize and route

9

**Business component**

Validate and execute operation

10

**Data infrastructure**

Read or modify authoritative state

11

**Response pipeline**

Serialize and transmit result

12

**Client application**

Deserialize and interpret response

When troubleshooting slow requests, determine which stage contributes the delay before choosing an optimization.

# **7. Communication protocols, algorithms and message framing**

## **7.1 Protocol structure**

A protocol defines communication rules understood by both endpoints.

A typical application protocol specifies:

- Message representation.
- Message framing.
- Valid operation types.
- Required and optional fields.
- Response semantics.
- Error handling.
- Version compatibility.
- Connection lifecycle.
- Security requirements.

A conceptual binary message might consist of:

```plaintext
+----------+----------+-------------+----------------+
| Version  | Opcode   | Body length | Payload        |
| 1 byte   | 1 byte   | 4 bytes     | N bytes        |
+----------+----------+-------------+----------------+
```

If sender and receiver disagree about the byte order, length field or field types, the protocol cannot be interpreted correctly.

## **7.2 HTTP request-response structure**

An illustrative HTTP/1.1 request:

```http
POST /transfers HTTP/1.1
Host: banking.example
Content-Type: application/json
Content-Length: 48

{"from":"A001","to":"A002","amountMinor":10000}
```

The message contains:

1. Request line.
2. Header fields.
3. Empty line.
4. Message content.

In a real serialized message, `Content-Length` must equal the actual byte count. It must be calculated, not hard-coded; the example JSON body is 45 ASCII bytes without a trailing newline.

An illustrative response:

```http
HTTP/1.1 200 OK
Content-Type: application/json
Content-Length: 22

{"status":"completed"}
```

Here the JSON content is 22 ASCII bytes.

HTTP/1.1 has specifically defined rules for message length, transfer coding and methods or status codes that do not permit content.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



Use established protocol implementations rather than designing an HTTP parser from scratch for production.

## **7.3 Serialization and deserialization**

Serialization converts in-memory data into bytes suitable for storage or communication.

```plaintext
C# object
   ↓ Serialize
JSON / Protobuf / MessagePack bytes
   ↓ Network transmission
Received bytes
   ↓ Deserialize
Object in receiving application
```

For example:

```csharp
public record TransferRequest(
    string From,
    string To,
    long AmountMinor
);
```

JSON representation:

```json
{
  "from": "A001",
  "to": "A002",
  "amountMinor": 10000
}
```

Serialization and framing solve separate problems.

Serialization describes how data is encoded. Framing describes how the receiver determines where that data begins and ends.

## **7.4 Serialization format comparison**

| Format           | Representation      | Strength                            | Trade-off                                 |
| ---------------- | ------------------- | ----------------------------------- | ----------------------------------------- |
| JSON             | Text                | Readability and widespread support  | Repeated names and parsing overhead       |
| XML              | Text                | Established integration ecosystems  | Verbose representation                    |
| CSV              | Delimited text      | Simple tabular exchange             | Limited type and nested structure support |
| Protocol Buffers | Schema-based binary | Compact structured encoding         | Requires schema management                |
| MessagePack      | Binary              | Compact generic representation      | Less human-readable                       |
| Avro             | Schema-based binary | Data pipelines and schema evolution | Schema handling complexity                |

The smallest serialized payload does not automatically produce the fastest end-to-end operation.

Measure serialization CPU cost, payload size, allocation behavior, compatibility and network constraints.

## **7.5 Byte order — endianness**

Multi-byte integer values can be stored in different byte orders.

Consider hexadecimal value:

```plaintext
0x12345678
```

**Big-endian**

12

34

56

78

Most significant byte first.

**Little-endian**

78

56

34

12

Least significant byte first.

Many network protocols specify big-endian byte order for fixed-width integers.

A custom protocol must explicitly define its byte order instead of assuming that all machines represent integers identically.

## **7.6 TCP byte streams and the message boundary problem**

TCP does not preserve application message boundaries.

Consider:

```plaintext
Client sends message 1: HELLO
Client sends message 2: WORLD
```

The receiving application may observe:

```plaintext
Read 1: HEL
Read 2: LOWOR
Read 3: LD
```

Or:

```plaintext
Read 1: HELLOWORLD
```

Or many other valid partitions of the same ordered byte stream.

### **TCP message framing**

Two application messages sent

HELLO

WORLD

One possible sequence of receive calls

HEL

LOWOR

LD

Application protocol reconstructs message boundaries

HELLO

WORLD

Never assume:

```plaintext
One send() = one receive()
```

TCP guarantees ordered bytes, not preservation of individual write boundaries.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



## **7.7 Framing strategies**

| Strategy                 | Example                                | Limitation                            |
| ------------------------ | -------------------------------------- | ------------------------------------- |
| Fixed-length messages    | Every message is 128 bytes             | Wasted space or limited message sizes |
| Delimiter-based          | Newline-separated messages             | Escaping and delimiter handling       |
| Length-prefixed          | Four-byte length followed by payload   | Must validate declared length         |
| Self-delimiting encoding | Structured format with complete parser | Parser complexity                     |
| Protocol frames          | HTTP/2 HEADERS and DATA frames         | Protocol state management             |

Length-prefixed framing is particularly useful for demonstrating how application protocols operate over TCP.

## **7.8 Length-prefixed protocol**

Define a message as:

```plaintext
[4-byte big-endian length][N bytes of UTF-8 data]
```

The message `"HELLO"` is five bytes.

```plaintext
00 00 00 05 48 45 4C 4C 4F
```

The message `"WORLD"` is five bytes.

```plaintext
00 00 00 05 57 4F 52 4C 44
```

The receiver:

1. Reads exactly four bytes.
2. Decodes the payload length.
3. Validates the length against a configured limit.
4. Reads exactly that number of bytes.
5. Decodes the payload.
6. Repeats for the next message.

### **Interactive binary protocol encoder**

UTF-8 message

Payload bytes

# **5**

Total frame bytes

# **9**

Length prefix — four bytes, big-endian

`00`

`00`

`00`

`05`

UTF-8 payload (first 80 bytes shown)

`48`

`45`

`4C`

`4C`

`4F`

&#x20;Copy complete frameNotice that the number of Unicode characters and the number of UTF-8 bytes can differ.

## **7.9 Robust framing algorithm**

A frame-reading algorithm must handle:

```plaintext
READ_FRAME(stream):

    header = READ_EXACTLY(4)

    length = DECODE_BIG_ENDIAN(header)

    if length exceeds configured maximum:
        reject and close connection

    payload = READ_EXACTLY(length)

    return payload
```

`READ_EXACTLY` must continue reading until all required bytes arrive or an error, deadline or end-of-stream occurs.

A single successful socket read does not necessarily return the complete message.

# **8. Communication models and internal diagrams**

## **8.1 Synchronous request-response**

In synchronous request-response communication, a caller's logical operation waits for the corresponding response before continuing with dependent work.

ServerClientServerClient#chatgpt-mermaid-\_r_6lo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lo\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6lo\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6lo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6lo\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6lo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lo\_ p{margin:0;}#chatgpt-mermaid-\_r_6lo\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_6lo\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lo\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6lo\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6lo\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lo\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lo\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lo\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6lo\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lo\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lo\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lo\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_6lo\_ .labelText,#chatgpt-mermaid-\_r_6lo\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lo\_ .loopText,#chatgpt-mermaid-\_r_6lo\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lo\_ .sectionTitle,#chatgpt-mermaid-\_r_6lo\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lo\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_6lo\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6lo\_ .noteText,#chatgpt-mermaid-\_r_6lo\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6lo\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6lo\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6lo\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6lo\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6lo\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6lo\_ .actor-man circle,#chatgpt-mermaid-\_r_6lo\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_6lo\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6lo\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Logical operation waitsContinue operationGet account balanceProcess requestAccount balance

This is familiar and appropriate for many interactive operations.

However, chains of synchronous dependencies can accumulate latency and propagate failures.

## **8.2 Asynchronous business communication**

An asynchronous business operation may return an acknowledgment before final processing is complete.

WorkerMessage brokerPayment APIClientWorkerMessage brokerPayment APIClient#chatgpt-mermaid-\_r_6lv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6lv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6lv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6lv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6lv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lv\_ p{margin:0;}#chatgpt-mermaid-\_r_6lv\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_6lv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lv\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6lv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6lv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lv\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lv\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6lv\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lv\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6lv\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lv\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_6lv\_ .labelText,#chatgpt-mermaid-\_r_6lv\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lv\_ .loopText,#chatgpt-mermaid-\_r_6lv\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lv\_ .sectionTitle,#chatgpt-mermaid-\_r_6lv\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6lv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_6lv\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6lv\_ .noteText,#chatgpt-mermaid-\_r_6lv\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6lv\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6lv\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6lv\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6lv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6lv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6lv\_ .actor-man circle,#chatgpt-mermaid-\_r_6lv\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_6lv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6lv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Initiate paymentPersist accepted workAcknowledgment202 Accepted + payment IDDeliver workProcess paymentRetrieve payment statusCurrent recorded outcome

HTTP `202 Accepted` does not guarantee that the business operation has completed. A reliable architecture must define its own acceptance, persistence, status-query and recovery guarantees.

## **8.3 Synchronous versus asynchronous I/O**

Communication semantics and I/O execution are different dimensions.

| Dimension                         | Question                                                                       |
| --------------------------------- | ------------------------------------------------------------------------------ |
| Synchronous business interaction  | Does the caller need the response to progress?                                 |
| Asynchronous business interaction | Can work continue before the final business outcome?                           |
| Blocking I/O                      | Does the calling thread wait during I/O?                                       |
| Non-blocking I/O                  | Does the call return immediately if progress cannot be made?                   |
| Asynchronous I/O                  | Can completion be reported later without retaining a dedicated waiting thread? |

An important example:

```csharp
var account = await httpClient.GetStringAsync(url);
```

The business interaction remains a request-response operation. The caller logically needs the response.

However, the implementation uses asynchronous I/O, allowing the waiting managed thread to perform other work when appropriate.

**Asynchronous programming does not automatically turn a synchronous business workflow into an asynchronous messaging architecture.**

## **8.4 Blocking I/O**

```csharp
int bytesRead = stream.Read(buffer, 0, buffer.Length);
```

If no data is available, a blocking implementation may suspend the calling thread until data, an error, a timeout or closure occurs.

```plaintext
Thread
  ├── Execute code
  ├── Start socket read
  ├── BLOCKED while waiting for network data
  ├── Receive data
  └── Resume execution
```

Blocking does not necessarily mean the thread continuously consumes CPU. The operating system can schedule other work while that thread waits.

However, the thread still consumes resources.

## **8.5 Non-blocking I/O**

With a non-blocking socket, an operation can return immediately when progress is not possible.

A simplified algorithm:

```plaintext
attempt receive

if data available:
    process data
else if operation would block:
    wait for readiness notification
else:
    handle error
```

Repeatedly checking the socket in a tight loop can waste CPU.

Efficient implementations typically use readiness or completion mechanisms.

## **8.6 Asynchronous I/O execution**

### **Blocking versus asynchronous execution**

Conceptual model showing how asynchronous waiting allows a thread to initiate other work. Real continuations may execute on different threads.

While asynchronous I/O waits, the runtime may release the managed thread to perform other work.

When the operating system reports readiness or completion, the runtime schedules the continuation.

Asynchronous execution improves resource efficiency primarily for I/O-bound workloads. It does not make CPU-intensive algorithms inherently faster.

# **9. Connection management, persistence and multiplexing**

## **9.1 Short-lived versus persistent connections**

A short-lived connection is established, used and closed relatively quickly.

A persistent connection can carry multiple application exchanges.

ServerClientServerClient#chatgpt-mermaid-\_r_6mp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6mp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6mp\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6mp\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6mp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6mp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6mp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6mp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6mp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6mp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6mp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mp\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6mp\_ p{margin:0;}#chatgpt-mermaid-\_r_6mp\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_6mp\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6mp\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6mp\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6mp\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6mp\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6mp\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6mp\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6mp\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6mp\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6mp\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6mp\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_6mp\_ .labelText,#chatgpt-mermaid-\_r_6mp\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6mp\_ .loopText,#chatgpt-mermaid-\_r_6mp\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6mp\_ .sectionTitle,#chatgpt-mermaid-\_r_6mp\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6mp\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_6mp\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6mp\_ .noteText,#chatgpt-mermaid-\_r_6mp\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6mp\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6mp\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6mp\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6mp\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6mp\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6mp\_ .actor-man circle,#chatgpt-mermaid-\_r_6mp\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_6mp\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6mp\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6mp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6mp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6mp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Short-lived connectionsPersistent connectionEstablish connectionRequest 1Response 1Close connectionEstablish another connectionRequest 2Response 2Establish reusable connectionRequest 3Response 3Request 4Response 4

Persistent connections reduce repeated connection establishment and can reduce DNS lookups, TLS negotiation, CPU consumption and connection churn.

They also require idle timeout policies, connection failure detection and lifecycle management.

## **9.2 HTTP persistence versus TCP keepalive**

These terms are often confused.

| Concept                    | Purpose                                                           |
| -------------------------- | ----------------------------------------------------------------- |
| HTTP persistent connection | Reuse a transport connection for subsequent HTTP messages         |
| TCP keepalive              | Optional TCP mechanism for probing an idle connection             |
| Application heartbeat      | Application-defined message proving application-level interaction |
| Idle timeout               | Close a connection after inactivity                               |
| Connection lifetime        | Rotate a connection after a configured duration                   |

A live TCP connection does not necessarily mean that the remote application is healthy.

Similarly, a heartbeat response does not necessarily prove that every business dependency is functioning.

## **9.3 Connection pooling**

A connection pool maintains reusable connections.

Conceptually:

```plaintext
Acquire connection
    ↓
Use existing idle connection if possible
    ↓
Otherwise create or wait for capacity
    ↓
Execute operation
    ↓
Return healthy connection to pool
```

Pools are widely used in HTTP clients, database drivers, Redis clients and other networked applications.

## **9.4 Connection pool configuration**

| Parameter                | Purpose                                        |
| ------------------------ | ---------------------------------------------- |
| Maximum connections      | Limit concurrent connection resources          |
| Minimum pool size        | Maintain a baseline of reusable connections    |
| Connection timeout       | Bound connection establishment                 |
| Pool acquisition timeout | Bound time waiting for an available connection |
| Idle timeout             | Remove unused connections                      |
| Connection lifetime      | Periodically rotate connections                |
| Validation               | Avoid reusing invalid or broken connections    |

Support for specific parameters depends on the protocol and client implementation.

## **9.5 Database connection pool exhaustion**

Suppose an application has a database connection pool of 100 connections.

Each database operation holds a connection for an average of 50 ms.

Under simplified conditions:

\\[ X\_{pool}\leq\frac{100}{0.05} \\]

\\[ X\_{pool}\leq2000\ operations/s \\]

If the average connection holding time increases to 500 ms:

\\[ X\_{pool}\leq\frac{100}{0.5}=200 \\]

The application can now execute only approximately 200 operations/s through that pool, assuming one operation per occupied connection and no earlier bottleneck.

This explains why database slowdowns can cause application connection pool exhaustion even when the application itself has sufficient CPU.

## **9.6 Multiplexing**

Multiplexing allows multiple logical streams to share an underlying communication connection.

The receiver uses identifiers and protocol state to associate incoming frames with the correct logical streams.

HTTP/2 supports concurrent streams within one connection and associates a request with its corresponding response through stream identifiers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



## **9.7 HTTP/1.1, HTTP/2 and HTTP/3**

| Characteristic                                     | HTTP/1.1                            | HTTP/2        | HTTP/3                                   |
| -------------------------------------------------- | ----------------------------------- | ------------- | ---------------------------------------- |
| Transport                                          | TCP                                 | TCP           | QUIC over UDP                            |
| Framing                                            | Textual headers and message framing | Binary frames | HTTP frames over QUIC streams            |
| Persistent connections                             | Supported                           | Supported     | Supported                                |
| Concurrent multiplexed streams                     | No native independent streams       | Supported     | Supported                                |
| Header compression                                 | Not native HPACK/QPACK              | HPACK         | QPACK                                    |
| Transport-level cross-stream head-of-line blocking | TCP-related                         | Possible      | Reduced through independent QUIC streams |
| Connection migration                               | Not inherent                        | Not inherent  | Supported by QUIC subject to conditions  |

HTTP/1.1 supports pipelining, but responses must follow request order. Typical clients instead use multiple connections or newer HTTP versions when concurrency is needed.

HTTP/2 solves much of the application-level ordering limitation through multiplexed streams.

However, because the streams share one ordered TCP byte stream, packet loss can delay data belonging to multiple HTTP/2 streams.

HTTP/3 uses QUIC, which provides independently ordered streams and reduces cross-stream blocking caused by packet loss. Shared congestion control and other dependencies still influence overall performance.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org+2



### **Head-of-line blocking comparison**

Illustrative response progress during packet lossQUIC allows unaffected streams to make progress in this modeled loss scenario. Not every QUIC stream is immune to packet loss or resource contention.

# **10. Server concurrency architecture and engineering trade-offs**

A server must manage many clients, requests and network connections simultaneously.

The concurrency model determines how the server allocates operating-system threads, memory, CPU and I/O resources.

## **10.1 Iterative server**

The simplest server handles one connection or request at a time.

```plaintext
while running:
    accept connection
    receive request
    process request
    send response
    close connection
```

\#chatgpt-mermaid-\_r_6oi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6oi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6oi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6oi\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6oi\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6oi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6oi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6oi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6oi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6oi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6oi\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6oi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6oi\_ p{margin:0;}#chatgpt-mermaid-\_r_6oi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6oi\_ .label text,#chatgpt-mermaid-\_r_6oi\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ .node rect,#chatgpt-mermaid-\_r_6oi\_ .node circle,#chatgpt-mermaid-\_r_6oi\_ .node ellipse,#chatgpt-mermaid-\_r_6oi\_ .node polygon,#chatgpt-mermaid-\_r_6oi\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .rough-node .label text,#chatgpt-mermaid-\_r_6oi\_ .node .label text,#chatgpt-mermaid-\_r_6oi\_ .image-shape .label,#chatgpt-mermaid-\_r_6oi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6oi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .rough-node .label,#chatgpt-mermaid-\_r_6oi\_ .node .label,#chatgpt-mermaid-\_r_6oi\_ .image-shape .label,#chatgpt-mermaid-\_r_6oi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6oi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6oi\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6oi\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6oi\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6oi\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6oi\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6oi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6oi\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6oi\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6oi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6oi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6oi\_ .icon-shape,#chatgpt-mermaid-\_r_6oi\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6oi\_ .icon-shape p,#chatgpt-mermaid-\_r_6oi\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6oi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6oi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6oi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6oi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6oi\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6oi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6oi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6oi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6oi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6oi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .node rect,#chatgpt-mermaid-\_r_6oi\_ .node circle,#chatgpt-mermaid-\_r_6oi\_ .node ellipse,#chatgpt-mermaid-\_r_6oi\_ .node polygon,#chatgpt-mermaid-\_r_6oi\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6oi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6oi\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6oi\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6oi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6oi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client 1Waiting connectionsClient 2Client 3Single workerResponses

If request processing takes 100 ms on average:

\\[ Throughput\_{\max}\approx\frac{1}{0.1}=10\ requests/s \\]

This architecture is simple but particularly vulnerable to slow clients and expensive requests.

It is useful for learning and certain tightly controlled workloads.

## **10.2 Process-per-connection model**

A server may create or assign a separate process to handle each incoming connection.

| Advantage                                 | Disadvantage                           |
| ----------------------------------------- | -------------------------------------- |
| Stronger process-level isolation          | Higher memory consumption              |
| Separate address spaces                   | Interprocess communication overhead    |
| Individual process can fail independently | Process scheduling and lifecycle costs |
| Simple local state management             | Difficult shared-state coordination    |

This model appears in various traditional server architectures.

## **10.3 Thread-per-connection model**

Each active connection receives a dedicated thread.

Client 1

Socket 1

Thread 1

Client 2

Socket 2

Thread 2

Client 3

Socket 3

Thread 3

Client 4

Socket 4

Thread 4

Each connection retains a thread, including when waiting for data.

Thread-per-connection is straightforward, but maintaining tens of thousands of mostly idle connections can consume substantial thread resources.

### **Thread memory estimation**

Assume each thread reserves 1 MiB of virtual address space for its stack.

For 10,000 threads:

\\[ M\_{reserved}=10000\times1MiB \\]

\\[ M\_{reserved}\approx9.77GiB \\]

This is reserved virtual address space, not necessarily committed physical RAM.

Additional memory is required for thread metadata, socket buffers, application state and runtime structures.

The assumption of a 1 MiB stack is illustrative; actual stack sizes vary.

## **10.4 Thread-per-request model**

Unlike thread-per-connection, threads are assigned to requests rather than permanently associated with connections.

For HTTP persistent connections, an idle connection need not retain the same request-processing thread.

This distinction matters because:

\\[ Connections\neq InFlightRequests\neq Threads \\]

A web server may maintain 20,000 connections while actively processing only 1,000 requests using far fewer threads.

## **10.5 Thread pool model**

A thread pool maintains reusable worker threads.

\#chatgpt-mermaid-\_r_6pa\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6pa\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6pa\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6pa\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6pa\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6pa\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6pa\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6pa\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6pa\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6pa\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pa\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pa\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6pa\_ p{margin:0;}#chatgpt-mermaid-\_r_6pa\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6pa\_ .label text,#chatgpt-mermaid-\_r_6pa\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ .node rect,#chatgpt-mermaid-\_r_6pa\_ .node circle,#chatgpt-mermaid-\_r_6pa\_ .node ellipse,#chatgpt-mermaid-\_r_6pa\_ .node polygon,#chatgpt-mermaid-\_r_6pa\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .rough-node .label text,#chatgpt-mermaid-\_r_6pa\_ .node .label text,#chatgpt-mermaid-\_r_6pa\_ .image-shape .label,#chatgpt-mermaid-\_r_6pa\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6pa\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .rough-node .label,#chatgpt-mermaid-\_r_6pa\_ .node .label,#chatgpt-mermaid-\_r_6pa\_ .image-shape .label,#chatgpt-mermaid-\_r_6pa\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6pa\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6pa\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pa\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pa\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6pa\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6pa\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6pa\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6pa\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6pa\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6pa\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pa\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6pa\_ .icon-shape,#chatgpt-mermaid-\_r_6pa\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6pa\_ .icon-shape p,#chatgpt-mermaid-\_r_6pa\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6pa\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6pa\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6pa\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6pa\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6pa\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6pa\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pa\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6pa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pa\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6pa\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6pa\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6pa\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6pa\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .node rect,#chatgpt-mermaid-\_r_6pa\_ .node circle,#chatgpt-mermaid-\_r_6pa\_ .node ellipse,#chatgpt-mermaid-\_r_6pa\_ .node polygon,#chatgpt-mermaid-\_r_6pa\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6pa\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6pa\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6pa\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6pa\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pa\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestsRequest queueWorker thread 1Worker thread 2Worker thread 3Worker thread NCompleted responses

Benefits include:

- Reduced thread creation and destruction.
- Controlled worker concurrency.
- Reusable execution resources.
- Improved scheduling efficiency.

The request queue must be appropriately bounded or governed.

Otherwise, overload can produce excessive waiting time and resource consumption.

## **10.6 Thread pool starvation**

Thread pool starvation occurs when available worker execution capacity is insufficient to promptly execute queued work.

Consider a server where many workers execute blocking network calls.

\#chatgpt-mermaid-\_r_6pb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6pb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6pb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6pb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6pb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6pb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6pb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6pb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6pb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6pb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6pb\_ p{margin:0;}#chatgpt-mermaid-\_r_6pb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6pb\_ .label text,#chatgpt-mermaid-\_r_6pb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ .node rect,#chatgpt-mermaid-\_r_6pb\_ .node circle,#chatgpt-mermaid-\_r_6pb\_ .node ellipse,#chatgpt-mermaid-\_r_6pb\_ .node polygon,#chatgpt-mermaid-\_r_6pb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .rough-node .label text,#chatgpt-mermaid-\_r_6pb\_ .node .label text,#chatgpt-mermaid-\_r_6pb\_ .image-shape .label,#chatgpt-mermaid-\_r_6pb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6pb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .rough-node .label,#chatgpt-mermaid-\_r_6pb\_ .node .label,#chatgpt-mermaid-\_r_6pb\_ .image-shape .label,#chatgpt-mermaid-\_r_6pb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6pb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6pb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6pb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6pb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6pb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6pb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6pb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6pb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6pb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6pb\_ .icon-shape,#chatgpt-mermaid-\_r_6pb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6pb\_ .icon-shape p,#chatgpt-mermaid-\_r_6pb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6pb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6pb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6pb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6pb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6pb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6pb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6pb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6pb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6pb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6pb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6pb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6pb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .node rect,#chatgpt-mermaid-\_r_6pb\_ .node circle,#chatgpt-mermaid-\_r_6pb\_ .node ellipse,#chatgpt-mermaid-\_r_6pb\_ .node polygon,#chatgpt-mermaid-\_r_6pb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6pb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6pb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6pb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6pb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6pb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestsThread pool queueWorker threadsBlocking dependency callsWorkers unavailable forqueued workQueue growsLatency and timeoutsincreaseRetry traffic

Common .NET causes include:

```csharp
var result = SomeAsyncOperation().Result;
```

```csharp
SomeAsyncOperation().Wait();
```

```csharp
Thread.Sleep(1000);
```

These operations can retain worker threads while work is pending.

Microsoft recommends preserving asynchronous execution along I/O-intensive ASP.NET Core call paths rather than synchronously blocking on asynchronous tasks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **10.7 Event-driven concurrency**

An event-driven server monitors many I/O resources and reacts when progress becomes possible.

\#chatgpt-mermaid-\_r_6q5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6q5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6q5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6q5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6q5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6q5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6q5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6q5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6q5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6q5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6q5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6q5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6q5\_ p{margin:0;}#chatgpt-mermaid-\_r_6q5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6q5\_ .label text,#chatgpt-mermaid-\_r_6q5\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ .node rect,#chatgpt-mermaid-\_r_6q5\_ .node circle,#chatgpt-mermaid-\_r_6q5\_ .node ellipse,#chatgpt-mermaid-\_r_6q5\_ .node polygon,#chatgpt-mermaid-\_r_6q5\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .rough-node .label text,#chatgpt-mermaid-\_r_6q5\_ .node .label text,#chatgpt-mermaid-\_r_6q5\_ .image-shape .label,#chatgpt-mermaid-\_r_6q5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6q5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .rough-node .label,#chatgpt-mermaid-\_r_6q5\_ .node .label,#chatgpt-mermaid-\_r_6q5\_ .image-shape .label,#chatgpt-mermaid-\_r_6q5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6q5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6q5\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6q5\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6q5\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6q5\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6q5\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6q5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6q5\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6q5\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6q5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6q5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6q5\_ .icon-shape,#chatgpt-mermaid-\_r_6q5\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6q5\_ .icon-shape p,#chatgpt-mermaid-\_r_6q5\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6q5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6q5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6q5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6q5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6q5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6q5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6q5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6q5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6q5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6q5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6q5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6q5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .node rect,#chatgpt-mermaid-\_r_6q5\_ .node circle,#chatgpt-mermaid-\_r_6q5\_ .node ellipse,#chatgpt-mermaid-\_r_6q5\_ .node polygon,#chatgpt-mermaid-\_r_6q5\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6q5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6q5\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6q5\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6q5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6q5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Socket 1Readiness or completionmechanismSocket 2Socket 3Socket NEvent loop or schedulerExecute ready handlersInitiate further I/O

A conceptual readiness-based event loop:

```plaintext
while running:
    events = wait_for_ready_io()

    for event in events:
        process_available_data(event)
        schedule_required_writes(event)
        update_connection_state(event)
```

The event-driven model can efficiently manage large numbers of connections, especially when many are idle or waiting for I/O.

## **10.8 select, poll, epoll, kqueue and IOCP**

| Mechanism  | Environment                | General model                     |
| ---------- | -------------------------- | --------------------------------- |
| `select`   | Cross-platform legacy APIs | Monitor sets of ready descriptors |
| `poll`     | POSIX systems              | Monitor descriptor arrays         |
| `epoll`    | Linux                      | Registered event notification     |
| `kqueue`   | BSD-derived systems, macOS | Kernel event notification         |
| IOCP       | Windows                    | Asynchronous I/O completion       |
| `io_uring` | Linux                      | Submission and completion queues  |

Readiness notification indicates that an operation may make progress.

Completion notification indicates that a previously submitted operation has completed or reached a reported outcome.

These mechanisms have different semantics, capabilities and limitations.

## **10.9 Reactor versus Proactor**

**Reactor**

Register socket interest

Receive readiness event

Application performs I/O

Process data

Notified when I/O can make progress.

**Proactor**

Submit asynchronous I/O

System performs operation

Receive completion event

Process result

Notified when submitted I/O completes.

Modern runtimes frequently combine or abstract these models.

Application developers using `.NET async/await` do not usually interact directly with those kernel-level APIs.

## **10.10 Concurrency model comparison**

| Model                            | Complexity    | Main resource constraint            | Suitable workload                 |
| -------------------------------- | ------------- | ----------------------------------- | --------------------------------- |
| Iterative                        | Low           | Sequential execution                | Small demonstrations              |
| Process-per-connection           | Moderate      | Process resources                   | Isolation-oriented services       |
| Thread-per-connection            | Low–moderate  | Thread resources                    | Controlled connection counts      |
| Thread pool with blocking I/O    | Moderate      | Available workers                   | Bounded workloads                 |
| Asynchronous I/O and thread pool | Moderate–high | CPU, memory and downstream capacity | High-concurrency network services |
| Event loops                      | Moderate–high | Event processing efficiency         | High I/O concurrency              |
| Hybrid model                     | High          | Multiple resource boundaries        | Modern general-purpose servers    |

No concurrency model eliminates the need for backpressure, admission control or resource limits.

# **11. Performance engineering and capacity calculations**

## **11.1 I/O-bound versus CPU-bound processing**

| Characteristic                          | I/O-bound workload                      | CPU-bound workload                 |
| --------------------------------------- | --------------------------------------- | ---------------------------------- |
| Main cost                               | Waiting for external resources          | Computation                        |
| Example                                 | Database query                          | Cryptographic computation          |
| Potential benefit from asynchronous I/O | Often substantial                       | Limited                            |
| Primary scaling constraint              | Dependency capacity and concurrent work | CPU capacity                       |
| Typical optimization                    | Reduce waits and manage concurrency     | Improve algorithms and parallelism |

A payment operation may contain both types of work.

For example:

```plaintext
JSON parsing         CPU-bound
Database connection  I/O-bound
Business validation  CPU-bound
Remote risk request  I/O-bound
Response encoding    CPU-bound
```

## **11.2 Thread requirements under blocking I/O**

Suppose the server receives 1,000 requests/s.

Each request consumes:

- 5 ms of CPU.
- 95 ms waiting for I/O.
- 100 ms total response time, ignoring queueing.

Using Little's Law:

\\[ L\_{requests}=1000\times0.1=100 \\]

Approximately 100 requests are concurrently active.

With a dedicated blocking thread for each active request, the system would need approximately 100 occupied threads on average.

CPU demand is:

\\[ CPU\ Demand=1000\times0.005=5 \\]

The workload consumes approximately five CPU-core-seconds per second.

The system might require considerably more than five physical or logical execution contexts for stable operation, but asynchronous I/O can avoid retaining a dedicated thread for every network wait.

## **11.3 Interactive worker-capacity model**

### **CPU demand versus in-flight concurrency**

Request throughput

**1,000 RPS**

CPU time per request

**5 ms**

I/O waiting time per request

**95 ms**

Target CPU utilization

**70%**

Average in-flight requests

# **100.0**

CPU-core demand

# **5.0**

Estimated CPU cores with headroom

# **8**

Mean request duration in model

# **100 ms**

Assumes additive CPU and waiting time, steady throughput, ideal CPU capacity and no additional queueing or coordination overhead.

This is a useful first-pass model for distinguishing CPU requirements from concurrency requirements.

## **11.4 Connection pool throughput model**

For a resource pool with \\(C\\) available connections, each held for \\(W\\) seconds on average:

\\[ X\_{\max}\leq\frac{C}{W} \\]

### **Connection pool capacity estimator**

Maximum connections

**100**

Average connection holding time

**50 ms**

Requested operation rate

**1,500/s**

Theoretical pool throughput ceiling

# **2,000/s**

Required average connections

# **75.0**

The simplified model has spare connection capacity.

One operation per occupied connection, constant mean holding time and no earlier resource bottleneck.

Increasing the pool size is not always beneficial. An overloaded database may become slower when additional connections introduce more contention.

## **11.5 Bandwidth-delay product**

The bandwidth-delay product (BDP) estimates how much data must be in flight to fully utilize a network path.

\\[ BDP=Bandwidth\times RTT \\]

For a 1 Gbit/s network with a 50 ms RTT:

\\[ BDP=10^9\times0.05 \\]

\\[ BDP=50,000,000\ bits \\]

\\[ BDP=6.25\ MB \\]

If effective TCP window capacity is only 64 KiB, an approximate window-limited throughput bound is:

\\[ X\leq\frac{65536}{0.05} \\]

\\[ X\leq1.31\ MB/s \\]

Approximately 10.49 Mbit/s.

The network may have a nominal capacity of 1 Gbit/s, but insufficient in-flight data, congestion or application behavior can prevent that capacity from being utilized.

## **11.6 Server resource inventory**

A client-server application can become constrained by many resources.

| Resource                    | Example constraint                |
| --------------------------- | --------------------------------- |
| CPU                         | Processing capacity               |
| Memory                      | Connection and request state      |
| Socket buffers              | Buffered communication data       |
| File descriptors or handles | Number of accessible sockets      |
| Ephemeral ports             | Outbound connection capacity      |
| Thread pool                 | Available execution workers       |
| Connection pools            | Downstream connection capacity    |
| Accept queues               | Incoming connection bursts        |
| Network bandwidth           | Data transmission capacity        |
| Database transactions       | Commit throughput                 |
| Locks                       | Concurrent access to shared state |

Capacity is determined by the most restrictive combination of these resources.

# **12. Correctness, consistency and communication contracts**

## **12.1 Successful transmission versus successful execution**

Consider four distinct events:

```plaintext
1. Client writes request bytes
2. Remote TCP stack receives request bytes
3. Remote application executes the operation
4. Remote application durably commits the operation
```

These events are not equivalent.

A TCP acknowledgment indicates transport-level progress.

It does not prove that the business operation was validated, authorized, committed or durably recorded.

## **12.2 Operation outcome classification**

| Outcome                                     | What the client can establish                                      |
| ------------------------------------------- | ------------------------------------------------------------------ |
| Validation rejection                        | Operation was rejected according to defined contract               |
| Successful response                         | Server reports success according to the response contract          |
| Connection refused                          | This connection was not established                                |
| Timeout before response                     | Business outcome may be unknown                                    |
| Connection reset after request transmission | Business outcome may be unknown                                    |
| HTTP 500                                    | Server reports unexpected failure; effects may still have occurred |
| HTTP 202                                    | Request accepted for processing, not necessarily completed         |

The transport failure model must not be confused with the business transaction model.

## **12.3 Idempotency**

An operation is idempotent if repeating it has the same intended effect as performing it once.

Mathematically:

\\[ f(f(x))=f(x) \\]

For a conventional resource assignment:

```plaintext
SET account preference = "EMAIL"
SET account preference = "EMAIL"
```

The second assignment produces the same intended final preference.

A financial transfer is different:

```plaintext
Transfer 100 SGD
Transfer 100 SGD
```

Without duplicate protection, the system may move 200 SGD.

HTTP defines safe methods, PUT and DELETE as idempotent in their intended effects. POST does not inherently provide that guarantee. Automatic retry of non-idempotent requests requires additional knowledge about the operation or whether the original request took effect.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



## **12.4 Request identifiers versus correlation identifiers**

| Identifier         | Purpose                                            |
| ------------------ | -------------------------------------------------- |
| Request ID         | Identify an individual request attempt             |
| Correlation ID     | Associate related operations across components     |
| Trace ID           | Associate spans belonging to a distributed trace   |
| Idempotency key    | Identify equivalent business operation submissions |
| Transaction ID     | Identify authoritative transaction execution       |
| Business reference | Identify a customer-visible business operation     |

A retry may have a new request ID while retaining the original idempotency key.

This allows the system to distinguish communication attempts from business operations.

## **12.5 Request-response contracts**

A reliable API should specify:

- Input format.
- Required and optional fields.
- Authentication and authorization conditions.
- Valid domain outcomes.
- Error semantics.
- Timeout assumptions.
- Retry behavior.
- Idempotency scope.
- Version compatibility.
- Maximum message size.
- Consistency and completion guarantees.

These requirements become especially important when independent teams implement clients and servers.

## **12.6 Stateless protocol versus stateful application**

HTTP has stateless request semantics. Nevertheless, HTTP servers can manage connections, and applications frequently maintain user sessions, persistent business records or other state.

A reused connection does not automatically establish an authenticated user session.

Similarly, a stateless application tier does not imply that the overall system contains no state.

We will investigate these distinctions in Lesson 006.

# **13. Timeouts, cancellation, failures and resilience**

## **13.1 Types of timeouts**

| Timeout                  | Boundary                                         |
| ------------------------ | ------------------------------------------------ |
| DNS timeout              | Name resolution                                  |
| Connect timeout          | Transport connection establishment               |
| TLS handshake timeout    | Secure connection negotiation                    |
| Request timeout          | Defined request operation interval               |
| Read timeout             | Waiting for incoming data                        |
| Write timeout            | Waiting for outgoing progress                    |
| Pool acquisition timeout | Waiting for connection capacity                  |
| Idle timeout             | Connection inactivity                            |
| Business deadline        | Maximum acceptable end-to-end operation duration |

A system can have multiple timeouts simultaneously.

The semantics of each timeout must be understood rather than assuming all timeouts cover the entire request lifecycle.

## **13.2 Deadlines versus timeouts**

A timeout is commonly expressed as a duration.

A deadline represents an absolute completion limit or a remaining end-to-end time budget.

Suppose a payment request has a 500 ms deadline.

### **End-to-end deadline propagation**

50

100

150

200

Gateway processing

450 ms remaining

50 ms

Authentication

350 ms remaining

100 ms

Risk validation

200 ms remaining

150 ms

Remaining ledger and response budget

Deadline boundary

200 ms

Each downstream operation should respect the remaining budget.

Giving every downstream service an independent 500 ms timeout could allow total execution to exceed the original deadline substantially.

## **13.3 Cancellation propagation**

Downstream serviceBanking APIClientDownstream serviceBanking APIClient#chatgpt-mermaid-\_r_6t6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6t6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6t6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6t6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6t6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6t6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6t6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6t6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6t6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6t6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6t6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6t6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6t6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6t6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6t6\_ p{margin:0;}#chatgpt-mermaid-\_r_6t6\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_6t6\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6t6\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6t6\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6t6\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6t6\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6t6\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6t6\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6t6\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6t6\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_6t6\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6t6\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_6t6\_ .labelText,#chatgpt-mermaid-\_r_6t6\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6t6\_ .loopText,#chatgpt-mermaid-\_r_6t6\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6t6\_ .sectionTitle,#chatgpt-mermaid-\_r_6t6\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_6t6\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_6t6\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6t6\_ .noteText,#chatgpt-mermaid-\_r_6t6\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6t6\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6t6\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6t6\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_6t6\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6t6\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6t6\_ .actor-man circle,#chatgpt-mermaid-\_r_6t6\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_6t6\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6t6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6t6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6t6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6t6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6t6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6t6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6t6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Deadline expiresOperation may already have completedRequest with deadlineDownstream requestClient disconnectsObserve cancellation if detectedRequest cancellation

Cancellation is cooperative.

It does not automatically reverse a committed transaction.

For writes, the application must handle the possibility that cancellation affects communication while the underlying business operation has already succeeded.

## **13.4 Retry amplification**

Suppose a system receives 1,000 original requests/s.

Each attempt independently fails with probability \\(p=0.2\\), and callers permit three total attempts.

\\[ E[N]=1+p+p^2 \\]

\\[ E[N]=1.24 \\]

Expected attempt rate:

\\[ \lambda\_{effective}=1000\times1.24 \\]

\\[ \lambda\_{effective}=1240\ attempts/s \\]

If the service has a sustainable capacity of 1,100 attempts/s, retries can push it into overload.

Real failures may be correlated, making the independent-failure calculation overly optimistic.

## **13.5 Backpressure**

Backpressure communicates resource limitations toward upstream components.

\#chatgpt-mermaid-\_r_6td\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6td\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6td\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6td\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6td\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6td\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6td\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6td\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6td\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6td\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6td\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6td\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6td\_ p{margin:0;}#chatgpt-mermaid-\_r_6td\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6td\_ .label text,#chatgpt-mermaid-\_r_6td\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ .node rect,#chatgpt-mermaid-\_r_6td\_ .node circle,#chatgpt-mermaid-\_r_6td\_ .node ellipse,#chatgpt-mermaid-\_r_6td\_ .node polygon,#chatgpt-mermaid-\_r_6td\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .rough-node .label text,#chatgpt-mermaid-\_r_6td\_ .node .label text,#chatgpt-mermaid-\_r_6td\_ .image-shape .label,#chatgpt-mermaid-\_r_6td\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6td\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .rough-node .label,#chatgpt-mermaid-\_r_6td\_ .node .label,#chatgpt-mermaid-\_r_6td\_ .image-shape .label,#chatgpt-mermaid-\_r_6td\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6td\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6td\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6td\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6td\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6td\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6td\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6td\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6td\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6td\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6td\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6td\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6td\_ .icon-shape,#chatgpt-mermaid-\_r_6td\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6td\_ .icon-shape p,#chatgpt-mermaid-\_r_6td\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6td\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6td\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6td\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6td\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6td\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6td\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6td\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6td\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6td\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6td\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6td\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6td\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6td\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6td\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6td\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6td\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .node rect,#chatgpt-mermaid-\_r_6td\_ .node circle,#chatgpt-mermaid-\_r_6td\_ .node ellipse,#chatgpt-mermaid-\_r_6td\_ .node polygon,#chatgpt-mermaid-\_r_6td\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6td\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6td\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6td\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6td\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6td\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProducerBounded bufferConsumerCapacity feedbackSlow down or reject

Backpressure can exist at different layers:

| Layer       | Example                                   |
| ----------- | ----------------------------------------- |
| Transport   | TCP advertised receive window             |
| Protocol    | HTTP/2 stream and connection flow control |
| Application | Bounded work queue                        |
| Service     | Admission control                         |
| Messaging   | Consumer credit or bounded prefetch       |
| Client      | Bounded outgoing concurrency              |

These mechanisms are complementary.

TCP flow control cannot independently protect the memory, business logic or database resources of an overloaded application.

## **13.6 Slow clients and server resource protection**

A client may establish a connection but transmit request data very slowly or consume response data very slowly.

Without suitable controls, it can retain:

- Open sockets.
- Connection buffers.
- Unfinished request state.
- Application concurrency slots.
- Queued response data.

Defensive mechanisms include header and body time limits, idle timeouts, maximum request sizes, bounded buffers, rate limits and connection limits.

## **13.7 Failure handling principles**

| Failure                          | Recommended architectural response                         |
| -------------------------------- | ---------------------------------------------------------- |
| Temporary network interruption   | Retry only when operation semantics permit                 |
| Connection establishment failure | Bound attempts and respect deadlines                       |
| Downstream overload              | Backpressure or load shedding                              |
| Invalid payload                  | Reject before expensive processing                         |
| Broken pooled connection         | Discard or reconnect safely                                |
| Slow dependency                  | Apply deadlines and isolation                              |
| Unknown payment outcome          | Query authoritative status and reconcile                   |
| Partial frame                    | Reject incomplete message and close safely                 |
| Server shutdown                  | Stop new admission and drain active work within a deadline |

We will study circuit breakers, bulkheads, failure isolation and retry budgets in Phase 15.

# **14. Reverse proxies, load balancers and technology comparison**

## **14.1 Direct client-server communication**

\#chatgpt-mermaid-\_r_6tk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6tk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6tk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6tk\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6tk\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6tk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6tk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6tk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6tk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6tk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tk\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6tk\_ p{margin:0;}#chatgpt-mermaid-\_r_6tk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6tk\_ .label text,#chatgpt-mermaid-\_r_6tk\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ .node rect,#chatgpt-mermaid-\_r_6tk\_ .node circle,#chatgpt-mermaid-\_r_6tk\_ .node ellipse,#chatgpt-mermaid-\_r_6tk\_ .node polygon,#chatgpt-mermaid-\_r_6tk\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .rough-node .label text,#chatgpt-mermaid-\_r_6tk\_ .node .label text,#chatgpt-mermaid-\_r_6tk\_ .image-shape .label,#chatgpt-mermaid-\_r_6tk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6tk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .rough-node .label,#chatgpt-mermaid-\_r_6tk\_ .node .label,#chatgpt-mermaid-\_r_6tk\_ .image-shape .label,#chatgpt-mermaid-\_r_6tk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6tk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6tk\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tk\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tk\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6tk\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6tk\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tk\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6tk\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6tk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6tk\_ .icon-shape,#chatgpt-mermaid-\_r_6tk\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6tk\_ .icon-shape p,#chatgpt-mermaid-\_r_6tk\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6tk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6tk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6tk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6tk\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6tk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6tk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6tk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6tk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6tk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6tk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .node rect,#chatgpt-mermaid-\_r_6tk\_ .node circle,#chatgpt-mermaid-\_r_6tk\_ .node ellipse,#chatgpt-mermaid-\_r_6tk\_ .node polygon,#chatgpt-mermaid-\_r_6tk\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6tk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6tk\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6tk\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6tk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientApplication server

Direct communication is simple but exposes the application server directly to its clients.

Larger deployments frequently introduce intermediaries.

## **14.2 Forward proxy**

A forward proxy represents clients when accessing upstream servers.

\#chatgpt-mermaid-\_r_6tl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6tl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6tl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6tl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6tl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6tl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6tl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6tl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6tl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6tl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6tl\_ p{margin:0;}#chatgpt-mermaid-\_r_6tl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6tl\_ .label text,#chatgpt-mermaid-\_r_6tl\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ .node rect,#chatgpt-mermaid-\_r_6tl\_ .node circle,#chatgpt-mermaid-\_r_6tl\_ .node ellipse,#chatgpt-mermaid-\_r_6tl\_ .node polygon,#chatgpt-mermaid-\_r_6tl\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .rough-node .label text,#chatgpt-mermaid-\_r_6tl\_ .node .label text,#chatgpt-mermaid-\_r_6tl\_ .image-shape .label,#chatgpt-mermaid-\_r_6tl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6tl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .rough-node .label,#chatgpt-mermaid-\_r_6tl\_ .node .label,#chatgpt-mermaid-\_r_6tl\_ .image-shape .label,#chatgpt-mermaid-\_r_6tl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6tl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6tl\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tl\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tl\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6tl\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6tl\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tl\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6tl\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6tl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6tl\_ .icon-shape,#chatgpt-mermaid-\_r_6tl\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6tl\_ .icon-shape p,#chatgpt-mermaid-\_r_6tl\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6tl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6tl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6tl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6tl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6tl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6tl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6tl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6tl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6tl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6tl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6tl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6tl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6tl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .node rect,#chatgpt-mermaid-\_r_6tl\_ .node circle,#chatgpt-mermaid-\_r_6tl\_ .node ellipse,#chatgpt-mermaid-\_r_6tl\_ .node polygon,#chatgpt-mermaid-\_r_6tl\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6tl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6tl\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6tl\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6tl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientForward proxyInternet server AInternet server B

Typical responsibilities include outbound access control, network policy enforcement and caching.

## **14.3 Reverse proxy**

A reverse proxy represents backend services to incoming clients.

\#chatgpt-mermaid-\_r_6tm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6tm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6tm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6tm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6tm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6tm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6tm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6tm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6tm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6tm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6tm\_ p{margin:0;}#chatgpt-mermaid-\_r_6tm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6tm\_ .label text,#chatgpt-mermaid-\_r_6tm\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ .node rect,#chatgpt-mermaid-\_r_6tm\_ .node circle,#chatgpt-mermaid-\_r_6tm\_ .node ellipse,#chatgpt-mermaid-\_r_6tm\_ .node polygon,#chatgpt-mermaid-\_r_6tm\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .rough-node .label text,#chatgpt-mermaid-\_r_6tm\_ .node .label text,#chatgpt-mermaid-\_r_6tm\_ .image-shape .label,#chatgpt-mermaid-\_r_6tm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6tm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .rough-node .label,#chatgpt-mermaid-\_r_6tm\_ .node .label,#chatgpt-mermaid-\_r_6tm\_ .image-shape .label,#chatgpt-mermaid-\_r_6tm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6tm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6tm\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tm\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tm\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6tm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6tm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tm\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6tm\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6tm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6tm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6tm\_ .icon-shape,#chatgpt-mermaid-\_r_6tm\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6tm\_ .icon-shape p,#chatgpt-mermaid-\_r_6tm\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6tm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6tm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6tm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6tm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6tm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6tm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6tm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6tm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6tm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6tm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6tm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6tm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6tm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6tm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6tm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .node rect,#chatgpt-mermaid-\_r_6tm\_ .node circle,#chatgpt-mermaid-\_r_6tm\_ .node ellipse,#chatgpt-mermaid-\_r_6tm\_ .node polygon,#chatgpt-mermaid-\_r_6tm\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6tm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6tm\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6tm\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6tm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6tm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientReverse proxyApplication service AApplication service B

Potential responsibilities include:

- TLS termination.
- HTTP routing.
- Request normalization.
- Load balancing.
- Authentication integration.
- Response compression.
- Access logging.
- Rate limiting.

A reverse proxy establishes separate communication relationships on the client-facing and backend-facing sides.

## **14.4 Load balancing**

A load balancer distributes incoming connections or requests among available backend instances.

Health-aware routing can remove unhealthy backends from future selection. Existing connections require their own failure handling.

## **14.5 Layer 4 versus Layer 7**

| Characteristic           | Layer 4                       | Layer 7                                     |
| ------------------------ | ----------------------------- | ------------------------------------------- |
| Main routing information | Transport addresses and ports | Application protocol information            |
| Routing granularity      | Typically connection or flow  | HTTP requests and other understood messages |
| HTTP path awareness      | Not inherently                | Supported by HTTP-aware implementations     |
| Header awareness         | Not inherently                | Possible                                    |
| Typical complexity       | Lower                         | Higher protocol-processing complexity       |
| Example                  | TCP load balancer             | HTTP reverse proxy                          |

A Layer 4 load balancer may distribute TCP flows without parsing HTTP.

A Layer 7 load balancer can route requests based on hostname, path, headers or other application-level information.

## **14.6 Proxy versus API gateway versus load balancer**

| Component     | Primary concern                         |
| ------------- | --------------------------------------- |
| Forward proxy | Client-side intermediary                |
| Reverse proxy | Server-side intermediary                |
| Load balancer | Distribute traffic across backends      |
| API gateway   | Manage and govern API interactions      |
| Service mesh  | Manage service-to-service communication |

These responsibilities overlap.

A single product may implement several roles. They should be selected according to required behavior rather than treated as mandatory architectural layers.

## **14.7 Load balancing algorithms**

| Algorithm                  | Description                                | Potential limitation                  |
| -------------------------- | ------------------------------------------ | ------------------------------------- |
| Round robin                | Rotate across backends                     | Ignores current load                  |
| Weighted round robin       | Distribute according to configured weights | Static weights may become outdated    |
| Least connections          | Prefer backend with fewer connections      | Connection count may not reflect work |
| Least outstanding requests | Prefer backend with fewer active requests  | Requires suitable tracking            |
| Random                     | Select backend randomly                    | Statistical imbalance                 |
| Power of two choices       | Sample two backends and choose less loaded | Needs load indicator                  |
| Consistent hashing         | Route related keys consistently            | Hotspot risks and rebalancing         |

HTTP/2 multiplexing complicates connection-based load estimates because a single connection can contain many concurrent requests.

## **14.8 Common server technologies**

| Technology | Common architectural role                      |
| ---------- | ---------------------------------------------- |
| Kestrel    | ASP.NET Core web server                        |
| NGINX      | Web server, reverse proxy, load balancing      |
| Envoy      | Application-aware network proxy                |
| HAProxy    | Load balancing and proxying                    |
| YARP       | .NET reverse proxy toolkit                     |
| Netty      | JVM asynchronous networking framework          |
| Node.js    | Event-driven application runtime               |
| libuv      | Cross-platform asynchronous I/O infrastructure |
| SQL Server | Stateful database server                       |
| Redis      | Network-accessible data service                |

Each has different implementation details and operational characteristics. The underlying client-server principles remain applicable.

# **15. Standalone C#/.NET implementations**

## **15.1 Basic TCP server with persistent framed communication**

We will implement a small custom protocol:

```plaintext
4-byte unsigned big-endian payload length
followed by UTF-8 payload bytes
```

This example uses a recent .NET SDK, such as .NET 10.

Create a console project:

```bash
dotnet new console -n TcpServerLab
cd TcpServerLab
```

Replace `Program.cs` with:

```csharp
using System.Buffers.Binary;
using System.Net;
using System.Net.Sockets;
using System.Text;

const int MaxFrame = 1024 * 1024;

var listener = new TcpListener(
    IPAddress.Loopback, 9000);

listener.Start(backlog: 128);

using var shutdown = new CancellationTokenSource();

Console.CancelKeyPress += (_, e) =>
{
    e.Cancel = true;
    shutdown.Cancel();
};

Console.WriteLine("Listening on 127.0.0.1:9000");

try
{
    // Educational server: one connected client at a time.
    while (!shutdown.IsCancellationRequested)
    {
        using TcpClient client =
            await listener.AcceptTcpClientAsync(
                shutdown.Token);

        Console.WriteLine(
            $"Connected: {client.Client.RemoteEndPoint}");

        await HandleClientAsync(
            client, shutdown.Token);
    }
}
catch (OperationCanceledException)
    when (shutdown.IsCancellationRequested)
{
    Console.WriteLine("Server stopping.");
}
finally
{
    listener.Stop();
}

static async Task HandleClientAsync(
    TcpClient client,
    CancellationToken shutdownToken)
{
    NetworkStream stream = client.GetStream();

    try
    {
        while (!shutdownToken.IsCancellationRequested)
        {
            using var deadline =
                CancellationTokenSource
                    .CreateLinkedTokenSource(shutdownToken);

            deadline.CancelAfter(TimeSpan.FromSeconds(10));

            byte[] header = new byte[4];

            int received = await stream.ReadAsync(
                header.AsMemory(0, 1), deadline.Token);

            // Clean EOF between frames.
            if (received == 0)
                return;

            await stream.ReadExactlyAsync(
                header.AsMemory(1), deadline.Token);

            uint length =
                BinaryPrimitives.ReadUInt32BigEndian(header);

            if (length > MaxFrame)
                throw new InvalidDataException("Frame too large.");

            byte[] payload = new byte[(int)length];

            await stream.ReadExactlyAsync(
                payload, deadline.Token);

            string message = Encoding.UTF8.GetString(payload);

            Console.WriteLine($"Received: {message}");

            byte[] response = Encoding.UTF8.GetBytes(
                message.ToUpperInvariant());

            BinaryPrimitives.WriteUInt32BigEndian(
                header, (uint)response.Length);

            await stream.WriteAsync(header, deadline.Token);
            await stream.WriteAsync(response, deadline.Token);
        }
    }
    catch (Exception ex) when (
        ex is IOException
        or SocketException
        or InvalidDataException
        or OperationCanceledException)
    {
        Console.WriteLine(
            $"Connection ended: {ex.GetType().Name}");
    }
}
```

### **Important engineering behavior**

The example:

- Binds only to the local loopback interface.
- Accepts TCP connections.
- Reads an exact four-byte header.
- Validates the declared message size.
- Reads the entire payload.
- Returns a framed response.
- Supports multiple messages per connection.
- Limits the duration of each message exchange.
- Handles incomplete messages and disconnects.
- Supports cancellation with Ctrl+C.

It intentionally processes one connected client at a time. A slow client can therefore delay acceptance of other clients. Section 15.3 shows a bounded-concurrency extension.

This is a learning protocol, not a production banking protocol.

## **15.2 Persistent TCP client**

Create a separate console project:

```bash
dotnet new console -n TcpClientLab
```

Replace its `Program.cs`:

```csharp
using System.Buffers.Binary;
using System.Net.Sockets;
using System.Text;

const int MaxFrame = 1024 * 1024;

using var deadline = new CancellationTokenSource(
    TimeSpan.FromSeconds(15));

using var client = new TcpClient();

await client.ConnectAsync(
    "127.0.0.1", 9000, deadline.Token);

using NetworkStream stream = client.GetStream();

foreach (string message in new[]
{
    "hello",
    "client-server architecture",
    "banking system"
})
{
    byte[] payload = Encoding.UTF8.GetBytes(message);
    byte[] header = new byte[4];

    BinaryPrimitives.WriteUInt32BigEndian(
        header, (uint)payload.Length);

    await stream.WriteAsync(header, deadline.Token);
    await stream.WriteAsync(payload, deadline.Token);

    await stream.ReadExactlyAsync(
        header, deadline.Token);

    uint length =
        BinaryPrimitives.ReadUInt32BigEndian(header);

    if (length > MaxFrame)
        throw new InvalidDataException(
            "Response frame too large.");

    byte[] response = new byte[(int)length];

    await stream.ReadExactlyAsync(
        response, deadline.Token);

    Console.WriteLine(
        Encoding.UTF8.GetString(response));
}
```

Expected client output:

```plaintext
HELLO
CLIENT-SERVER ARCHITECTURE
BANKING SYSTEM
```

All three operations reuse one TCP connection.

This demonstrates persistence at the transport level without using HTTP.

## **15.3 Bounded concurrent server**

An application should not create an unlimited number of request-processing tasks without resource controls.

The following alternative accept loop illustrates connection admission using a semaphore.

Use it in place of the sequential accept loop in the TCP server, retaining its `HandleClientAsync` method.

```csharp
using var slots = new SemaphoreSlim(100);
var active = new HashSet<Task>();

try
{
    while (!shutdown.IsCancellationRequested)
    {
        // Remove completed connection handlers.
        active.RemoveWhere(t => t.IsCompleted);

        await slots.WaitAsync(shutdown.Token);

        TcpClient client;

        try
        {
            client = await listener
                .AcceptTcpClientAsync(shutdown.Token);
        }
        catch
        {
            slots.Release();
            throw;
        }

        active.Add(RunClientAsync(client));
    }
}
catch (OperationCanceledException)
    when (shutdown.IsCancellationRequested)
{
    // Stop accepting new connections.
}
finally
{
    listener.Stop();
    await Task.WhenAll(active);
}

async Task RunClientAsync(TcpClient client)
{
    try
    {
        using (client)
        {
            await HandleClientAsync(
                client, shutdown.Token);
        }
    }
    catch (Exception ex)
    {
        Console.WriteLine(ex);
    }
    finally
    {
        slots.Release();
    }
}
```

This demonstrates a connection concurrency limit.

It does not establish a maximum request rate. A single admitted connection can send multiple requests.

Production servers typically require separate controls for:

| Limit                   | Purpose                                  |
| ----------------------- | ---------------------------------------- |
| Concurrent connections  | Protect socket and connection resources  |
| Concurrent requests     | Protect processing capacity              |
| Requests per second     | Control arrival rate                     |
| Pending work queue size | Bound waiting work                       |
| Maximum request size    | Protect memory                           |
| Per-client quota        | Prevent one client monopolizing capacity |

## **15.4 ASP.NET Core request-response server**

ASP.NET Core supplies a much more complete communication framework than a hand-written socket server.

Create an application:

```bash
dotnet new web -n HttpServerLab
cd HttpServerLab
```

Example `Program.cs`:

```csharp
var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

app.MapGet("/accounts/{id}", async (
    string id,
    CancellationToken cancellationToken) =>
{
    // Simulate asynchronous database or network I/O.
    await Task.Delay(50, cancellationToken);

    return Results.Ok(new
    {
        AccountId = id,
        Currency = "SGD",
        BalanceMinor = 100000
    });
});

app.Run();
```

Run:

```bash
dotnet run --urls http://127.0.0.1:5080
```

Call the server:

```bash
curl -i http://127.0.0.1:5080/accounts/A001
```

Expected response body:

```json
{
  "accountId": "A001",
  "currency": "SGD",
  "balanceMinor": 100000
}
```

The balance is synthetic. There is no real database, banking authorization or financial operation.

## **15.5 ASP.NET Core internal execution flow**

\#chatgpt-mermaid-\_r_704\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_704\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_704\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_704\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_704\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_704\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_704\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_704\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_704\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_704\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_704\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_704\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_704\_ p{margin:0;}#chatgpt-mermaid-\_r_704\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_704\_ .label text,#chatgpt-mermaid-\_r_704\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ .node rect,#chatgpt-mermaid-\_r_704\_ .node circle,#chatgpt-mermaid-\_r_704\_ .node ellipse,#chatgpt-mermaid-\_r_704\_ .node polygon,#chatgpt-mermaid-\_r_704\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .rough-node .label text,#chatgpt-mermaid-\_r_704\_ .node .label text,#chatgpt-mermaid-\_r_704\_ .image-shape .label,#chatgpt-mermaid-\_r_704\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_704\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .rough-node .label,#chatgpt-mermaid-\_r_704\_ .node .label,#chatgpt-mermaid-\_r_704\_ .image-shape .label,#chatgpt-mermaid-\_r_704\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_704\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_704\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_704\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_704\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_704\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_704\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_704\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_704\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_704\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_704\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_704\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_704\_ .icon-shape,#chatgpt-mermaid-\_r_704\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_704\_ .icon-shape p,#chatgpt-mermaid-\_r_704\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_704\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_704\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_704\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_704\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_704\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_704\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_704\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_704\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_704\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_704\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_704\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_704\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_704\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_704\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_704\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_704\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_704\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .node rect,#chatgpt-mermaid-\_r_704\_ .node circle,#chatgpt-mermaid-\_r_704\_ .node ellipse,#chatgpt-mermaid-\_r_704\_ .node polygon,#chatgpt-mermaid-\_r_704\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_704\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_704\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_704\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_704\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_704\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operating system socketKestrel transport handlingHTTP connection andprotocol processingHTTP contextMiddleware pipelineRoutingEndpoint handlerAsynchronous dependencycallEndpoint continuationJSON response serializationKestrel response processingOperating system socket

This is a conceptual request path, not a source-code trace of a specific Kestrel release.

## **15.6 Correct HttpClient lifetime management**

Avoid repeatedly creating and disposing independent HTTP connection pools for every request.

A long-lived HTTP client can be configured with `SocketsHttpHandler`:

```csharp
using System.Net;

public static class BankingHttp
{
    private static readonly SocketsHttpHandler Handler =
        new()
        {
            ConnectTimeout =
                TimeSpan.FromSeconds(2),

            PooledConnectionLifetime =
                TimeSpan.FromMinutes(5),

            PooledConnectionIdleTimeout =
                TimeSpan.FromMinutes(1),

            MaxConnectionsPerServer = 100,

            AutomaticDecompression =
                DecompressionMethods.GZip |
                DecompressionMethods.Deflate
        };

    public static readonly HttpClient Client =
        new(Handler)
        {
            Timeout = TimeSpan.FromSeconds(10)
        };
}
```

Microsoft documents both long-lived clients with appropriate connection lifetime management and clients managed through `IHttpClientFactory` as valid lifetime strategies. Periodic connection rotation can help account for changes in hostname resolution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The five-minute lifetime and connection limit above are illustrative settings, not universally optimal values.

## **15.7 Deadline-aware HTTP client**

```csharp
public static async Task<string> GetBalanceAsync(
    string accountId,
    CancellationToken callerToken)
{
    using var deadline =
        CancellationTokenSource
            .CreateLinkedTokenSource(callerToken);

    deadline.CancelAfter(
        TimeSpan.FromMilliseconds(500));

    using HttpResponseMessage response =
        await BankingHttp.Client.GetAsync(
            $"https://banking.example/accounts/" +
            Uri.EscapeDataString(accountId),
            deadline.Token);

    response.EnsureSuccessStatusCode();

    return await response.Content.ReadAsStringAsync(
        deadline.Token);
}
```

The hostname is illustrative. The code demonstrates deadline management, not access to a real banking service.

For large responses, applications should consider streaming and explicit response-body deadlines rather than buffering everything in memory.

## **15.8 Asynchronous versus blocking code comparison**

| Blocking                       | Asynchronous                            |
| ------------------------------ | --------------------------------------- |
| `Thread.Sleep(...)`            | `await Task.Delay(...)`                 |
| `stream.Read(...)`             | `await stream.ReadAsync(...)`           |
| `socket.Accept(...)`           | `await socket.AcceptAsync(...)`         |
| `task.Result`                  | `await task`                            |
| Synchronous database execution | Driver-specific async execution methods |

Simply wrapping blocking I/O in `Task.Run` normally moves the blocking work to another worker; it does not transform the underlying operation into scalable asynchronous I/O.

The entire relevant call path should use appropriate asynchronous APIs where available.

# **16. Enterprise banking system design scenario**

## **16.1 Digital banking client-server architecture**

Consider a hypothetical enterprise bank with mobile clients, web clients, an application tier and an authoritative transactional database.

\#chatgpt-mermaid-\_r_70p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_70p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70p\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_70p\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_70p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_70p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_70p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_70p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_70p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_70p\_ p{margin:0;}#chatgpt-mermaid-\_r_70p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_70p\_ .label text,#chatgpt-mermaid-\_r_70p\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .node rect,#chatgpt-mermaid-\_r_70p\_ .node circle,#chatgpt-mermaid-\_r_70p\_ .node ellipse,#chatgpt-mermaid-\_r_70p\_ .node polygon,#chatgpt-mermaid-\_r_70p\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .rough-node .label text,#chatgpt-mermaid-\_r_70p\_ .node .label text,#chatgpt-mermaid-\_r_70p\_ .image-shape .label,#chatgpt-mermaid-\_r_70p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_70p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .rough-node .label,#chatgpt-mermaid-\_r_70p\_ .node .label,#chatgpt-mermaid-\_r_70p\_ .image-shape .label,#chatgpt-mermaid-\_r_70p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_70p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_70p\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_70p\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_70p\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70p\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_70p\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_70p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_70p\_ .icon-shape,#chatgpt-mermaid-\_r_70p\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_70p\_ .icon-shape p,#chatgpt-mermaid-\_r_70p\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_70p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_70p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_70p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_70p\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_70p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_70p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_70p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_70p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .node rect,#chatgpt-mermaid-\_r_70p\_ .node circle,#chatgpt-mermaid-\_r_70p\_ .node ellipse,#chatgpt-mermaid-\_r_70p\_ .node polygon,#chatgpt-mermaid-\_r_70p\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_70p\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_70p\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_70p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile banking clientsGlobal traffic routingWeb banking clientsEdge proxy and WAFAPI gatewayIdentity serviceAccount servicePayment serviceAccount data accessRisk validationTransactional ledgerTransactional outboxMessage brokerNotification consumerReconciliation consumer

Different communication mechanisms can be used for different requirements.

| Interaction                     | Potential communication choice |
| ------------------------------- | ------------------------------ |
| Mobile client to API            | HTTPS                          |
| Account service to database     | Database wire protocol         |
| Payment service to risk service | HTTP or gRPC                   |
| Ledger to outbox                | Local database transaction     |
| Outbox publisher to broker      | Reliable messaging protocol    |
| Broker to notification consumer | Asynchronous delivery          |
| Payment status retrieval        | Request-response API           |

The selection depends on latency, correctness, compatibility and recovery requirements.

## **16.2 Banking payment request sequence**

Ledger databaseRisk servicePayment serviceAPI gatewayLedger databaseRisk servicePayment serviceAPI gateway#chatgpt-mermaid-\_r_70q\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_70q\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70q\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70q\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_70q\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70q\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_70q\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_70q\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_70q\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_70q\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_70q\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_70q\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70q\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70q\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_70q\_ p{margin:0;}#chatgpt-mermaid-\_r_70q\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_70q\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_70q\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70q\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_70q\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_70q\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_70q\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_70q\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70q\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_70q\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_70q\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_70q\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_70q\_ .labelText,#chatgpt-mermaid-\_r_70q\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_70q\_ .loopText,#chatgpt-mermaid-\_r_70q\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_70q\_ .sectionTitle,#chatgpt-mermaid-\_r_70q\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_70q\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_70q\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_70q\_ .noteText,#chatgpt-mermaid-\_r_70q\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_70q\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_70q\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_70q\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_70q\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_70q\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_70q\_ .actor-man circle,#chatgpt-mermaid-\_r_70q\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_70q\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_70q\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_70q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_70q\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_70q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_70q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_70q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70q\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomerPOST transfer + idempotency keyAuthenticate and authorizeForward request and remaining deadlineValidate business requestEvaluate riskRisk decisionExecute financial transactionEnforce invariants and durable commitTransaction outcomePayment resultPayment confirmationCustomer

This represents a proposed synchronous payment processing path. Real banks may require additional approval states, asynchronous settlement and regulatory controls.

## **16.3 Latency budget**

Suppose the payment initiation requirement specifies a 500 ms end-to-end latency target.

| Component                        | Preliminary budget |
| -------------------------------- | ------------------ |
| Customer network and gateway     | 70 ms              |
| Authentication and authorization | 60 ms              |
| Application validation           | 30 ms              |
| Risk service                     | 100 ms             |
| Database connection acquisition  | 20 ms              |
| Ledger transaction               | 120 ms             |
| Response processing              | 30 ms              |
| Headroom                         | 70 ms              |
| Total                            | 500 ms             |

70

60

30

100

20

120

30

70

500 ms illustrative latency budget. Allocated component budgets must be verified using end-to-end measurements; individual p99 measurements cannot generally be added.

## **16.4 Database connection capacity calculation**

Assume:

- 20 application instances.
- Maximum database pool size of 100 per instance.
- Average transaction connection holding time of 80 ms.

Potential maximum pooled connections:

\\[ C\_{total}=20\times100=2000 \\]

At 2,000 payment TPS:

\\[ L=2000\times0.08=160 \\]

The workload needs approximately 160 concurrently occupied database connections on average under this simplified model.

Provisioning pool limits totaling 2,000 connections may therefore create unnecessary potential load on the database.

The correct design considers:

- Peak concurrency rather than only the average.
- Database maximum useful concurrency.
- Existing non-payment workload.
- Connection acquisition latency.
- Transaction duration distribution.
- Application instance count and autoscaling.
- Database failure and failover capacity.
- Per-tenant workload isolation.

## **16.5 Unknown payment outcome scenario**

The database commits a transfer, but the mobile network disconnects before confirmation.

LedgerPayment APILedgerPayment API#chatgpt-mermaid-\_r_71h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_71h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_71h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_71h\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_71h\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_71h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_71h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_71h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_71h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_71h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_71h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_71h\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_71h\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_71h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_71h\_ p{margin:0;}#chatgpt-mermaid-\_r_71h\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_71h\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_71h\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_71h\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_71h\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_71h\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_71h\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_71h\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_71h\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_71h\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_71h\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_71h\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_71h\_ .labelText,#chatgpt-mermaid-\_r_71h\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_71h\_ .loopText,#chatgpt-mermaid-\_r_71h\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_71h\_ .sectionTitle,#chatgpt-mermaid-\_r_71h\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_71h\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_71h\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_71h\_ .noteText,#chatgpt-mermaid-\_r_71h\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_71h\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_71h\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_71h\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_71h\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_71h\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_71h\_ .actor-man circle,#chatgpt-mermaid-\_r_71h\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_71h\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_71h\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_71h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_71h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_71h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_71h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_71h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_71h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Outcome unknownCustomerTransfer request, key KCommit payment KCommittedResponse lostRepeat request with key KFind recorded outcome for KAlready committedReturn existing payment resultCustomer

The second request should not create a second financial transaction.

Achieving this behavior requires a durable idempotency design coordinated with financial execution. An HTTP connection, TCP retransmission or correlation identifier alone is insufficient.

# **17. Practical laboratories and controlled experiments**

## **Laboratory 01 — Inspect the HTTP request-response exchange**

Start the ASP.NET Core server from Section 15.4.

Run:

```bash
curl -v http://127.0.0.1:5080/accounts/A001
```

Inspect:

- Remote IP address.
- Remote port.
- Request method.
- Request path.
- Request headers.
- Response status.
- Response headers.
- Response content.

Use `curl` timing fields:

```bash
curl -s -o /dev/null \
  -w 'DNS: %{time_namelookup}s\nConnect: %{time_connect}s\nTTFB: %{time_starttransfer}s\nTotal: %{time_total}s\n' \
  http://127.0.0.1:5080/accounts/A001
```

These are cumulative timing values from the start of the operation, not independent phase durations.

For example:

\\[ ApproximateConnectPhase= time\_{connect}-time\_{namelookup} \\]

TTFB means time to first byte. It includes setup, request transmission, server waiting and processing.

## **Laboratory 02 — Inspect active connections**

On Linux:

```bash
ss -ltnp
```

Inspect listening TCP sockets.

```bash
ss -tan
```

Inspect TCP connections and their states.

Filter connections for the local TCP experiment:

```bash
ss -tan | grep ':9000'
```

On macOS:

```bash
lsof -nP -iTCP:9000
```

On Windows PowerShell:

```powershell
Get-NetTCPConnection -LocalPort 9000
```

Depending on permissions and operating-system behavior, some process information may not be visible.

Observe the listening socket and active connected sockets.

## **Laboratory 03 — Capture a TCP handshake**

On Linux, for the local educational TCP server:

```bash
sudo tcpdump -i lo -nn tcp port 9000
```

On macOS:

```bash
sudo tcpdump -i lo0 -nn tcp port 9000
```

Start the TCP client.

A new TCP connection should normally produce SYN, SYN-ACK and ACK exchange observations, followed by application data.

Use packet capture only on systems and traffic you are authorized to inspect.

With HTTPS, encrypted application content will not ordinarily be visible as plaintext simply by capturing network packets.

## **Laboratory 04 — Demonstrate TCP framing in Python**

A small framing implementation makes the receive-boundary problem easy to reproduce.

```python
import struct

MAX_FRAME = 1024

def encode_frame(payload):
    return struct.pack("!I", len(payload)) + payload


def read_exact(sock, n):
    result = bytearray()

    while len(result) < n:
        # Deliberately use small reads to exercise framing.
        chunk = sock.recv(min(2, n - len(result)))

        if not chunk:
            raise EOFError("Truncated message")

        result.extend(chunk)

    return bytes(result)


def read_frame(sock):
    header = read_exact(sock, 4)

    length = struct.unpack("!I", header)[0]

    if length > MAX_FRAME:
        raise ValueError("Frame too large")

    return read_exact(sock, length)
```

A simple receiver must repeatedly call `recv()` rather than assuming that the four-byte header or full body arrives in one operation.

The deliberately small receive size is a controlled testing technique. It is not a performance optimization.

## **Laboratory 05 — Connection reuse experiment**

Using a local HTTP/1.1 test server that supports persistent connections, perform:

### **Experiment A**

Create and close a separate connection for each request.

### **Experiment B**

Reuse one connection for all requests.

For both experiments record:

| Metric                  | Measurement    |
| ----------------------- | -------------- |
| Completed requests      | Count          |
| Connections established | Count          |
| Total elapsed time      | Milliseconds   |
| Latency distribution    | p50, p95, p99  |
| Failed requests         | Count          |
| TIME_WAIT sockets       | Observed count |

Keep the request data, server configuration and workload identical.

Do not assume that connection reuse will produce a particular speedup. Localhost results may differ greatly from a remote TLS connection.

## **Laboratory 06 — Blocking versus asynchronous workloads**

Compare these two ASP.NET Core endpoints:

```csharp
app.MapGet("/blocking", () =>
{
    Thread.Sleep(100);
    return Results.Ok();
});

app.MapGet("/async", async (
    CancellationToken cancellationToken) =>
{
    await Task.Delay(100, cancellationToken);
    return Results.Ok();
});
```

Use a controlled local load generator against both endpoints.

Measure:

- Offered arrival rate.
- Successful throughput.
- Mean and percentile latency.
- Thread pool thread count.
- Queue length.
- CPU utilization.
- Process memory.
- Errors and dropped iterations.

The experiment compares thread occupancy during artificial waiting. It does not compare real database engines or CPU-bound algorithms.

## **Laboratory 07 — Observe .NET runtime and networking diagnostics**

With an appropriate .NET diagnostics tool installed:

```bash
dotnet-counters ps
```

Identify the local application process and monitor runtime counters:

```bash
dotnet-counters monitor -p <PID> System.Runtime
```

Useful observations include CPU usage, allocation rate, garbage collection and thread pool behavior.

The exact available counters and command options depend on the installed runtime and diagnostics tool versions.

# **18. Software testing and engineering verification**

## **18.1 Client-server verification strategy**

A communication protocol must be tested against more than ordinary successful messages.

| Test category              | Purpose                                          |
| -------------------------- | ------------------------------------------------ |
| Framing                    | Reconstruct complete messages from partial reads |
| Coalesced messages         | Parse multiple messages arriving together        |
| Truncated header           | Reject incomplete message metadata               |
| Truncated payload          | Detect end-of-stream before body completion      |
| Oversized length           | Prevent unbounded allocation                     |
| Persistent connection      | Correctly process multiple exchanges             |
| Timeout                    | Bound incomplete operations                      |
| Cancellation               | Release resources and propagate cancellation     |
| Concurrent connections     | Verify isolation and capacity controls           |
| Malformed application data | Reject invalid serialized input                  |
| Duplicate requests         | Verify declared business semantics               |
| Graceful shutdown          | Drain or cancel active operations safely         |

## **18.2 Actual executed TCP experiment**

I executed a small Python socket experiment in the available environment to verify framing behavior.

The experiment used:

- A real TCP connection on the local loopback interface.
- Four-byte big-endian length prefixes.
- Two application messages on one persistent connection.
- Deliberately split writes.
- Receiver calls limited to two bytes.
- Separate local socket-pair tests for invalid or truncated frames.

Actual results:

| Verification                                                    | Observed result |
| --------------------------------------------------------------- | --------------- |
| Framed response reconstructed from split writes and small reads | Passed          |
| Two messages processed on one persistent TCP connection         | Passed          |
| Truncated payload detected                                      | Passed          |
| Oversized declared length rejected                              | Passed          |
| Truncated header detected                                       | Passed          |

The five checks completed successfully on the corrected test harness.

## **18.3 Reproducible persistent-connection test**

Using the functions from Laboratory 04:

```python
import socket
import threading

with socket.socket() as listener:
    listener.bind(("127.0.0.1", 0))
    listener.listen(1)

    address = listener.getsockname()
    errors = []

    def serve():
        try:
            conn, _ = listener.accept()

            with conn:
                conn.settimeout(3)

                for _ in range(2):
                    message = read_frame(conn)

                    conn.sendall(
                        encode_frame(message.upper())
                    )
        except Exception as exc:
            errors.append(exc)

    worker = threading.Thread(target=serve)
    worker.start()

    with socket.create_connection(
        address, timeout=3
    ) as client:

        frame = encode_frame(b"hello")

        # Split the first frame across separate writes.
        client.sendall(frame[:1])

        # Append another message to the remaining bytes.
        client.sendall(
            frame[1:] + encode_frame(b"bank")
        )

        assert read_frame(client) == b"HELLO"
        assert read_frame(client) == b"BANK"

    worker.join(4)

    assert not worker.is_alive()
    assert not errors

print("Persistent framing test passed")
```

The test verifies successful frame reconstruction independently of receive-call boundaries.

Separate writes do not guarantee that the operating system generates separate network packets. The controlled small reads ensure the parser must handle partial input nevertheless.

## **18.4 Execution limitations**

The Python socket experiment was actually executed.

The C# examples were authored for this lesson, but compilation and runtime execution could not be verified because the available environment has no .NET SDK.

The capacity calculations, latency budgets, connection-pool estimators and concurrency visualizations are analytical or illustrative models, not measured production performance.

# **19. Best practices, anti-patterns and engineering decision guides**

## **19.1 Client-side best practices**

- Reuse connections where supported.
- Define connection, operation and end-to-end deadlines.
- Bound concurrent outgoing requests.
- Respect cancellation and server overload signals.
- Retry only when business semantics permit.
- Classify errors by meaning rather than treating all failures identically.
- Preserve correlation and business identifiers.
- Dispose of response resources correctly.
- Monitor connection acquisition delays and downstream latency.
- Avoid unbounded response buffering.

## **19.2 Server-side best practices**

- Limit message, request and header sizes.
- Treat incomplete messages as protocol failures.
- Bound concurrent connections and active requests.
- Protect queue and buffer capacity.
- Separate transport handling from business logic.
- Maintain explicit authentication and authorization boundaries.
- Use asynchronous I/O when appropriate.
- Propagate deadlines.
- Protect authoritative financial state.
- Support graceful shutdown.
- Instrument latency, traffic, errors and saturation.

## **19.3 Common client-server anti-patterns**

| Anti-pattern                                      | Consequence                                   | Better approach                       |
| ------------------------------------------------- | --------------------------------------------- | ------------------------------------- |
| Assuming one read equals one message              | Message parsing failures                      | Explicit framing and exact reads      |
| Creating independent HttpClient pools per request | Connection churn and possible port exhaustion | Reusable clients or managed factories |
| Blocking on asynchronous tasks                    | Worker starvation                             | Preserve asynchronous execution       |
| Unlimited active connections                      | Resource exhaustion                           | Connection admission controls         |
| Unlimited application queues                      | Increasing latency and memory                 | Bounded queues                        |
| Unlimited retries                                 | Retry storms                                  | Budgets, deadlines, backoff           |
| Retrying financial writes blindly                 | Duplicate financial effects                   | Durable idempotency                   |
| Ignoring request cancellation                     | Wasted resources                              | Cooperative propagation               |
| Relying on TCP ACK for business success           | Incorrect completion assumptions              | Application acknowledgment contract   |
| Oversized database connection pools               | Database contention                           | Workload-based sizing                 |
| Monitoring mean latency only                      | Hidden tail delays                            | Percentiles and histograms            |
| Treating load balancers as unlimited capacity     | Hidden bottlenecks                            | End-to-end capacity engineering       |
| Parsing arbitrary HTTP manually                   | Protocol correctness and security risks       | Established HTTP implementations      |

## **19.4 Communication model decision guide**

| Requirement                             | Suitable starting approach                      |
| --------------------------------------- | ----------------------------------------------- |
| Immediate query result                  | HTTP request-response                           |
| Typed internal RPC                      | gRPC or a suitable RPC protocol                 |
| Long-running background operation       | Asynchronous job and status resource            |
| High-volume durable event processing    | Message broker or event log                     |
| Browser receives one-way updates        | Server-sent events                              |
| Interactive bidirectional communication | WebSocket or suitable streaming protocol        |
| Low-latency datagram use case           | UDP-based architecture with explicit guarantees |
| Reliable multiplexed browser traffic    | HTTP/2 or HTTP/3 where supported                |
| Database transactions                   | Appropriate database driver and protocol        |

Protocol choice must follow requirements for correctness, latency, interoperability, operational complexity and security.

## **19.5 Architecture review questions**

When evaluating a client-server design, establish:

| Review area          | Engineering concern                                                  |
| -------------------- | -------------------------------------------------------------------- |
| Protocol             | Are message semantics and boundaries defined?                        |
| Connections          | How are connections established, reused and closed?                  |
| Concurrency          | What limits connections, requests and workers?                       |
| Resource consumption | What memory, CPU and downstream capacity is required?                |
| Overload             | Are queues bounded and admission policies defined?                   |
| Failure semantics    | Can clients distinguish rejection from an unknown outcome?           |
| Retry behavior       | Are repeated operations safe?                                        |
| Security             | Are transport protection and application authorization separated?    |
| Observability        | Can setup, waiting, processing and response delays be distinguished? |
| Compatibility        | Can independently deployed clients and servers evolve safely?        |

# **20. Summary, references and next lesson**

## **20.1 Essential engineering concepts**

| Concept               | Key takeaway                                               |
| --------------------- | ---------------------------------------------------------- |
| Client and server     | Communication roles, not necessarily separate machines     |
| Process               | Executing instance of a program                            |
| Socket                | Operating-system communication endpoint                    |
| TCP                   | Reliable ordered byte stream                               |
| UDP                   | Datagram-oriented transport                                |
| TLS                   | Communication security mechanism                           |
| HTTP                  | Application-level request and response semantics           |
| Serialization         | Convert structured data into encoded representation        |
| Framing               | Identify message boundaries                                |
| Persistent connection | Reuse an established connection                            |
| Connection pooling    | Manage reusable connection resources                       |
| Multiplexing          | Share one connection among multiple logical streams        |
| Blocking I/O          | Calling thread may wait                                    |
| Non-blocking I/O      | Return rather than wait when progress is unavailable       |
| Asynchronous I/O      | Complete operations through asynchronous notification      |
| Thread pool           | Reusable execution workers                                 |
| Event loop            | Dispatch available events and work                         |
| Reverse proxy         | Client-facing intermediary for backend servers             |
| Load balancer         | Distribute incoming traffic                                |
| Deadline              | Limit the overall operation duration                       |
| Backpressure          | Communicate resource constraints upstream                  |
| Idempotency           | Avoid repeated intended business effects                   |
| Unknown outcome       | Client cannot determine whether remote execution succeeded |

## **20.2 Engineering formula handbook**

| Concept                              | Formula                               |
| ------------------------------------ | ------------------------------------- |
| Network propagation delay            | \\(T=d/v\\)                           |
| Transmission delay                   | \\(T=Size/Bandwidth\\)                |
| Response time                        | \\(T=T\_{completion}-T\_{arrival}\\)  |
| Throughput                           | \\(X=N/\Delta t\\)                    |
| Little's Law                         | \\(L=\lambda W\\)                     |
| Connection pool ceiling              | \\(X\leq C/E[W\_{hold}]\\)            |
| CPU-core demand                      | \\(D=\lambda S\_{CPU}\\)              |
| CPU capacity with headroom           | \\(N\geq\lceil D/U\_{target}\rceil\\) |
| Bandwidth-delay product              | \\(BDP=Bandwidth\times RTT\\)         |
| Window-limited throughput            | \\(X\leq Window/RTT\\)                |
| Effective TCP window, simplified     | \\(\min(rwnd,cwnd)\\)                 |
| Expected retry attempts              | \\(\sum\_{i=0}^{k-1}p^i\\)            |
| Retry amplification, unbounded model | \\(1/(1-p)\\)                         |
| General idempotency condition        | \\(f(f(x))=f(x)\\)                    |

Each formula has explicit assumptions and measurement boundaries.

## **20.3 Recommended reference books**

| Reference                                                                | Relevant coverage                                                 |
| ------------------------------------------------------------------------ | ----------------------------------------------------------------- |
| **Computer Systems: A Programmer's Perspective** — Bryant and O'Hallaron | Network programming, sockets, processes, concurrency              |
| **High Performance Browser Networking** — Ilya Grigorik                  | TCP, TLS, HTTP, connection reuse and browser networking           |
| **Operating Systems: Three Easy Pieces** — Arpaci-Dusseau                | Processes, threads, concurrency and operating-system foundations  |
| **Systems Performance** — Brendan Gregg                                  | Networking, operating-system performance and resource analysis    |
| **Distributed Systems** — van Steen and Tanenbaum                        | Communication models, distributed processes and remote invocation |
| **Understanding Distributed Systems** — Roberto Vitillo                  | Communication failures, resilience and distributed engineering    |
| **Designing Data-Intensive Applications**                                | Distributed communication, replication and consistency            |
| **Building Microservices** — Sam Newman                                  | Service integration and communication choices                     |
| **Release It!** — Michael Nygard                                         | Timeouts, resource exhaustion and stability mechanisms            |

The book mappings are thematic; exact chapter numbers depend on the edition.

## **20.4 Standards and technical documentation**

| Resource                                                                                                                                         | Engineering focus                             |
| ------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------- |
| [RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.html?utm_source=chatgpt.com)                                                                   | TCP specification                             |
| [RFC 768](https://www.rfc-editor.org/rfc/rfc768.html?utm_source=chatgpt.com)                                                                     | UDP                                           |
| [RFC 8446](https://www.rfc-editor.org/rfc/rfc8446.html?utm_source=chatgpt.com)                                                                   | TLS 1.3                                       |
| [RFC 9110](https://www.rfc-editor.org/rfc/rfc9110.html?utm_source=chatgpt.com)                                                                   | HTTP semantics                                |
| [RFC 9112](https://www.rfc-editor.org/rfc/rfc9112.html?utm_source=chatgpt.com)                                                                   | HTTP/1.1                                      |
| [RFC 9113](https://www.rfc-editor.org/rfc/rfc9113.html?utm_source=chatgpt.com)                                                                   | HTTP/2                                        |
| [RFC 9114](https://www.rfc-editor.org/rfc/rfc9114.html?utm_source=chatgpt.com)                                                                   | HTTP/3                                        |
| [RFC 9000](https://www.rfc-editor.org/rfc/rfc9000.html?utm_source=chatgpt.com)                                                                   | QUIC                                          |
| [.NET HttpClient guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines?utm_source=chatgpt.com) | HTTP connection lifetime and pooling          |
| [ASP.NET Core best practices](https://learn.microsoft.com/aspnet/core/fundamentals/best-practices?utm_source=chatgpt.com)                        | Request processing and asynchronous execution |
| [High Performance Browser Networking](https://hpbn.co/?utm_source=chatgpt.com)                                                                   | Networking fundamentals                       |

## **20.5 Key engineering principles**

The most important ideas to carry forward are:

1. Client-server communication crosses a failure boundary.
2. TCP provides ordered bytes, not complete application messages or business transaction guarantees.
3. Connection setup, request processing and response transmission impose different costs.
4. Asynchronous I/O reduces unnecessary thread occupancy but does not eliminate resource limits.
5. Connection pooling, multiplexing and persistence solve different performance problems.
6. Increasing concurrency without understanding downstream capacity can reduce overall performance.
7. Timeouts and cancellation do not prove that a remote business operation failed.
8. Architectural intermediaries must be justified by requirements.
9. Correct communication protocols require explicit framing, contracts and failure semantics.
10. End-to-end measurements matter more than isolated component performance.

## **Next lesson**

**Lesson 006 — State, Statelessness, Sessions and Persistence**

Start Lesson 006 — State, Statelessness, Sessions and Persistence.

Follow our System Design Engineering Master Roadmap and established 20-section learning standard.

Teach me in full technical detail, including application state, connection state, session state, business state, transient and durable state, stateful versus stateless architectures, memory and persistent storage, state ownership, state transitions, cookies, session identifiers, server-side sessions, client-side sessions, JWT, access and refresh tokens, distributed session stores, Redis session management, session replication, sticky sessions, session affinity, expiration, sliding and absolute TTL, session invalidation, session consistency, connection state, authentication state, state synchronization, state reconstruction, crash recovery, horizontal scalability, failure scenarios, mathematical models, internal architecture diagrams, C#/.NET implementations, enterprise banking scenarios and practical laboratories.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy next lesson prompt
