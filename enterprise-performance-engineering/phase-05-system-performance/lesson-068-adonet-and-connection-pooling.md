# **Lesson 68 — ADO.NET & Connection Pooling**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

In Lesson 67, we investigated EF Core query compilation, entity materialization, change tracking and relational query performance.

We now move beneath EF Core into the database connectivity layer: ADO.NET, database providers, physical connections, logical connection leases, wire protocols, command execution and transaction ownership.

The central engineering principle of this lesson is:

**A database connection is a scarce, stateful resource. Efficient database access requires minimizing unnecessary work while controlling how long and how frequently applications occupy that resource.**

## **1. ADO.NET fundamentals and architecture**

### **1.1 What is ADO.NET?**

ADO.NET is the .NET data-access architecture that provides common abstractions for communicating with data sources.

It defines interfaces and base classes that database providers implement using their own protocols and database-specific capabilities.

\#chatgpt-mermaid-\_r_6bi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6bi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6bi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6bi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6bi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6bi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6bi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6bi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6bi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6bi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6bi\_ p{margin:0;}#chatgpt-mermaid-\_r_6bi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6bi\_ .label text,#chatgpt-mermaid-\_r_6bi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ .node rect,#chatgpt-mermaid-\_r_6bi\_ .node circle,#chatgpt-mermaid-\_r_6bi\_ .node ellipse,#chatgpt-mermaid-\_r_6bi\_ .node polygon,#chatgpt-mermaid-\_r_6bi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .rough-node .label text,#chatgpt-mermaid-\_r_6bi\_ .node .label text,#chatgpt-mermaid-\_r_6bi\_ .image-shape .label,#chatgpt-mermaid-\_r_6bi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6bi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .rough-node .label,#chatgpt-mermaid-\_r_6bi\_ .node .label,#chatgpt-mermaid-\_r_6bi\_ .image-shape .label,#chatgpt-mermaid-\_r_6bi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6bi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6bi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6bi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6bi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6bi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6bi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6bi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6bi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6bi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6bi\_ .icon-shape,#chatgpt-mermaid-\_r_6bi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6bi\_ .icon-shape p,#chatgpt-mermaid-\_r_6bi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6bi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6bi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6bi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6bi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6bi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6bi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6bi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6bi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6bi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6bi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6bi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .node rect,#chatgpt-mermaid-\_r_6bi\_ .node circle,#chatgpt-mermaid-\_r_6bi\_ .node ellipse,#chatgpt-mermaid-\_r_6bi\_ .node polygon,#chatgpt-mermaid-\_r_6bi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6bi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6bi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6bi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6bi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6bi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core applicationBusiness serviceEF CoreDapperRaw ADO.NETADO.NET providerConnection managementCommand executionResult processingDatabase protocolDatabase engine

### **1.2 Core ADO.NET abstractions**

| Component                   | Responsibility                                            |
| --------------------------- | --------------------------------------------------------- |
| `DbProviderFactory`         | Create provider-specific objects                          |
| `DbConnection`              | Manage a logical database connection                      |
| `DbCommand`                 | Represent an executable database command                  |
| `DbParameter`               | Represent a typed command parameter                       |
| `DbDataReader`              | Consume result rows                                       |
| `DbTransaction`             | Manage a local database transaction                       |
| `DbDataAdapter`             | Transfer data between sources and disconnected structures |
| `DataTable`                 | In-memory tabular data                                    |
| `DataSet`                   | In-memory relational data collections                     |
| `DbConnectionStringBuilder` | Construct and parse connection strings                    |
| `DbException`               | Base abstraction for provider database exceptions         |

These abstractions do not guarantee identical performance or behavior across providers.

### **1.3 Database providers**

| Database   | Common .NET provider     | Protocol                    |
| ---------- | ------------------------ | --------------------------- |
| SQL Server | Microsoft.Data.SqlClient | TDS                         |
| PostgreSQL | Npgsql                   | PostgreSQL frontend/backend |
| MySQL      | MySqlConnector           | MySQL client/server         |
| SQLite     | Microsoft.Data.Sqlite    | Embedded native API         |
| Oracle     | Oracle.ManagedDataAccess | Oracle-specific protocol    |

### **1.4 Connected versus disconnected access**

**Connected access**

Connection remains occupied while results are consumed.

**Disconnected access**

Application retains results after releasing the connection.

Connected access can reduce application memory consumption through streaming. Disconnected access can reduce connection holding time at the expense of buffering.

### **1.5 Basic asynchronous ADO.NET implementation**

```csharp
using Microsoft.Data.SqlClient;
using System.Data;

public sealed record AccountDto(
    long AccountId,
    long BalanceMinor);

public static async Task<AccountDto?> GetAccountAsync(
    string connectionString,
    long accountId,
    CancellationToken ct)
{
    await using var connection =
        new SqlConnection(connectionString);

    await connection.OpenAsync(ct);

    await using var command =
        connection.CreateCommand();

    command.CommandText = """
        SELECT AccountId, BalanceMinor
        FROM Accounts
        WHERE AccountId = @id
        """;

    command.CommandTimeout = 5;

    command.Parameters.Add(
        "@id", SqlDbType.BigInt).Value = accountId;

    await using var reader =
        await command.ExecuteReaderAsync(ct);

    if (!await reader.ReadAsync(ct))
        return null;

    return new AccountDto(
        reader.GetInt64(0),
        reader.GetInt64(1));
}
```

The ownership hierarchy is important:

```plaintext
Connection
└── Command
    └── Data reader
        └── Result consumption
```

Disposal occurs in reverse order.

When pooling is enabled, disposing a logical connection normally returns its underlying physical connection to the provider's pool, provided it is suitable for reuse.

## **2. Mathematical foundations of connection management**

### **2.1 Database operation latency**

A database operation can be decomposed into:

\\[ T\_{operation}= T\_{acquire}+T\_{prepare}+T\_{execute} +T\_{consume}+T\_{release} \\]

For a newly established physical connection:

\\[ T\_{acquire}= T\_{DNS}+T\_{TCP}+T\_{TLS} +T\_{authentication}+T\_{session} \\]

For a pooled connection:

\\[ T\_{acquire}\approx T\_{lookup}+T\_{wait}+T\_{reset} \\]

The reset operation may be deferred or combined with subsequent communication depending on the provider.

### **2.2 Connection holding time**

Connection holding time is the duration between acquiring a connection and returning it.

\\[ H=T\_{release}-T\_{acquired} \\]

This may include much more than database execution:

- Transaction processing.
- Result materialization.
- Application computation.
- External service calls.
- Lock waits.
- Slow result consumption.
- Application scheduling delays.

### **2.3 Little's Law**

From Lesson 59:

\\[ L=\lambda W \\]

For connection management:

\\[ L\_{connections}=\lambda H \\]

Suppose a banking API processes 2,000 database operations per second, with an average connection holding time of 25 ms.

\\[ L=2000\times0.025=50 \\]

Approximately 50 connections are occupied on average under stable conditions.

If holding time increases to 100 ms:

\\[ L=2000\times0.1=200 \\]

Connection demand increases fourfold even though the incoming operation rate remains unchanged.

### **2.4 Connection-pool capacity**

For a pool containing \\(C\\) connections:

\\[ X\_{ideal}=\frac{C}{H} \\]

Where \\(H\\) is expressed in seconds.

| Pool capacity | Holding time | Ideal lease throughput |
| ------------- | ------------ | ---------------------- |
| 50            | 10 ms        | 5,000/s                |
| 50            | 25 ms        | 2,000/s                |
| 50            | 50 ms        | 1,000/s                |
| 50            | 100 ms       | 500/s                  |
| 50            | 500 ms       | 100/s                  |

These are theoretical lease-capacity bounds, not guaranteed database throughput.

The database may saturate before the pool reaches its capacity.

### **2.5 Interactive connection capacity model**

### **Database connection capacity calculator**

Application instances

**4**

Pool size per instance

**100**

Mean connection holding time

**40 ms**

Total incoming database operations

**1,500/s**

Aggregate pool capacity

# **400**

Offered connection demand

# **60.0**

Ideal lease throughput

# **10,000/s**

Offered utilization

# **15.0%**

Modeled unused lease capacity: 340.0 connections.Assumes evenly distributed traffic, one lease per operation and stable mean holding time. Database execution capacity and workload variability are not modeled.

### **2.6 Queueing theory**

A connection pool can be approximated by an M/M/c queue under restrictive assumptions.

Let:

\\[ \lambda=\text{arrival rate} \\]

\\[ \mu=\frac{1}{H} \\]

\\[ c=\text{connection capacity} \\]

\\[ \rho=\frac{\lambda}{c\mu} \\]

A stable infinite-waiting-room M/M/c system requires:

\\[ \rho<1 \\]

Define offered traffic:

\\[ a=\frac{\lambda}{\mu} \\]

The Erlang C waiting probability is:

\\[ P_W= \frac{\frac{a^c}{c!(1-\rho)}} {\sum\_{k=0}^{c-1}\frac{a^k}{k!} +\frac{a^c}{c!(1-\rho)}} \\]

Expected queueing delay:

\\[ E[W_q]=\frac{P_W}{c\mu-\lambda} \\]

Under the same assumptions:

\\[ P(W_q>t)=P_W e^{-(c\mu-\lambda)t} \\]

Real connection pools differ because arrivals are bursty, service times are not necessarily exponential, waiting may be bounded, callers cancel and providers may not guarantee FIFO scheduling.

### **2.7 Utilization and nonlinear latency**

For a simplified single-resource M/M/1 system:

\\[ E[T]=\frac{H}{1-\rho} \\]

Assuming a mean service time of 10 ms:

0 ms300 ms600 ms900 ms1.2K ms10%30%50%70%80%90%95%99%

This illustrates why systems become latency-sensitive near saturation.

It is not a measured ADO.NET latency curve.

### **2.8 Connection establishment amortization**

Suppose establishing a physical connection costs 30 ms and obtaining a reusable connection costs 0.1 ms.

If one physical connection serves 1,000 logical leases:

\\[ T\_{average}\approx \frac{30+999(0.1)}{1000} =0.1299ms \\]

Pooling amortizes expensive connection establishment.

It does not eliminate database query execution or transaction costs.

## **3. Connection-pool internal architecture**

### **3.1 Physical versus logical connections**

A physical connection may contain:

- An operating-system socket.
- TCP connection state.
- TLS session state.
- Authentication state.
- A database server session.
- Protocol buffers.
- Transaction and session state.

A logical connection is the application-facing object through which a physical connection may be leased.

A new `SqlConnection` object does not necessarily create a new TCP connection.

### **3.2 Connection lease state machine**

\#chatgpt-mermaid-\_r_6fj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6fj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6fj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6fj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6fj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6fj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6fj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6fj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6fj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6fj\_ p{margin:0;}#chatgpt-mermaid-\_r_6fj\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6fj\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6fj\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6fj\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_6fj\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_6fj\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_6fj\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_6fj\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6fj\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6fj\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6fj\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_6fj\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6fj\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6fj\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6fj\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ .cluster-label,#chatgpt-mermaid-\_r_6fj\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6fj\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6fj\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6fj\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6fj\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_6fj\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_6fj\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_6fj\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6fj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6fj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CreatingIdleDestroyedLeasedResettingEstablish sessionFailureAcquireReleaseReusableInvalid stateFatal connection failureExpiry or pool clearing

This is a conceptual provider-independent state machine.

Actual providers may reset connections at acquisition, defer reset commands or represent states differently.

### **3.3 Acquisition algorithm**

A simplified pool acquisition algorithm:

```plaintext
Acquire(deadline):

    Identify pool key

    Repeat:
        If cancellation requested:
            return Cancelled

        If reusable idle connection exists:
            reserve connection
            validate/reset as required
            return lease

        If capacity permits new physical connection:
            reserve creation capacity
            establish connection
            return lease

        If deadline expired:
            return Timeout

        Wait for:
            released connection
            capacity change
            cancellation
            deadline
```

Production implementations must also handle creation failures, pool clearing, authentication changes, broken sockets and concurrent disposal.

### **3.4 Pool keys and fragmentation**

Providers generally partition pools according to connection configuration.

For SQL Server, connection-string differences and authentication identity can produce separate pools.

```plaintext
Application process
│
├── Pool A: Database=Payments
├── Pool B: Database=Reporting
├── Pool C: Database=Payments;Application Name=Worker
└── Pool D: Different authentication identity
```

Even semantically similar connection strings can produce distinct pools depending on provider-specific key construction.

Use consistent configuration and provider connection-string builders.

### **3.5 Pool fragmentation mathematics**

Suppose:

- 20 application instances.
- 5 distinct pool keys per instance.
- Maximum pool size of 100.

The potential configured upper bound is:

\\[ 20\times5\times100=10000 \\]

This does not mean 10,000 connections will be created. It shows why aggregate capacity planning must consider all pool partitions.

### **3.6 Pool configuration**

Representative SQL Server configuration:

```csharp
var builder = new SqlConnectionStringBuilder
{
    DataSource = "database.example",
    InitialCatalog = "Banking",
    IntegratedSecurity = true,
    Pooling = true,
    MinPoolSize = 0,
    MaxPoolSize = 100,
    ConnectTimeout = 5,
    ApplicationName = "PaymentService"
};
```

Authentication and TLS settings must be appropriate for the actual deployment environment.

| Setting             | Engineering purpose                                               |
| ------------------- | ----------------------------------------------------------------- |
| Pooling             | Enable physical connection reuse                                  |
| Min Pool Size       | Configure minimum pool retention behavior                         |
| Max Pool Size       | Bound pool capacity                                               |
| Connect Timeout     | Bound provider-defined connection opening or acquisition behavior |
| Connection Lifetime | Provider-specific physical connection retirement                  |
| Idle Lifetime       | Provider-specific idle connection retirement                      |

These settings are not completely portable.

### **3.7 Connection reset**

A returned physical connection may contain session state left by a previous borrower.

Examples include transaction state, session variables, temporary objects, isolation settings and provider-specific session configuration.

Request BDatabaseProvider poolRequest ARequest BDatabaseProvider poolRequest A#chatgpt-mermaid-\_r_6g7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6g7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6g7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6g7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6g7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6g7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6g7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6g7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6g7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6g7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6g7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6g7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6g7\_ p{margin:0;}#chatgpt-mermaid-\_r_6g7\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6g7\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6g7\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6g7\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6g7\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6g7\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6g7\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6g7\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6g7\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6g7\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6g7\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6g7\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6g7\_ .labelText,#chatgpt-mermaid-\_r_6g7\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6g7\_ .loopText,#chatgpt-mermaid-\_r_6g7\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6g7\_ .sectionTitle,#chatgpt-mermaid-\_r_6g7\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6g7\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6g7\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6g7\_ .noteText,#chatgpt-mermaid-\_r_6g7\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6g7\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6g7\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6g7\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6g7\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6g7\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6g7\_ .actor-man circle,#chatgpt-mermaid-\_r_6g7\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6g7\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6g7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6g7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6g7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6g7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6g7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6g7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6g7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Acquire connectionExecute transactionDispose logical connectionAcquire connectionReset session as requiredReusable connectionExecute new operation

Never assume arbitrary application-defined session state will be preserved or safely cleared without checking provider behavior.

### **3.8 Pool clearing**

SQL Server provider examples:

```csharp
SqlConnection.ClearPool(connection);

SqlConnection.ClearAllPools();
```

Pool clearing can be useful in specific failover, credential rotation or connection-corruption scenarios.

It can also trigger a connection-establishment storm. It should not be a routine response to slow queries.

## **4. Database wire protocols and network internals**

### **4.1 Physical connection establishment**

Database serverDNS resolverApplicationDatabase serverDNS resolverApplication#chatgpt-mermaid-\_r_6gj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6gj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6gj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6gj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6gj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6gj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6gj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6gj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6gj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6gj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6gj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6gj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6gj\_ p{margin:0;}#chatgpt-mermaid-\_r_6gj\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6gj\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gj\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gj\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6gj\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gj\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gj\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gj\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6gj\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gj\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gj\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gj\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6gj\_ .labelText,#chatgpt-mermaid-\_r_6gj\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gj\_ .loopText,#chatgpt-mermaid-\_r_6gj\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gj\_ .sectionTitle,#chatgpt-mermaid-\_r_6gj\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gj\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6gj\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6gj\_ .noteText,#chatgpt-mermaid-\_r_6gj\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6gj\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gj\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gj\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gj\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6gj\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6gj\_ .actor-man circle,#chatgpt-mermaid-\_r_6gj\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6gj\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6gj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6gj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6gj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6gj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6gj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6gj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Resolve database hostnameAddressTCP establishmentTCP establishedProtocol and encryption negotiationAuthenticationSession establishedDatabase commandMetadata and rows

The exact order of TLS negotiation and protocol-specific handshake messages varies.

This connects directly to Lesson 62 — Network Performance Engineering.

### **4.2 SQL Server TDS**

Tabular Data Stream is the protocol used for communication with SQL Server.

Representative message categories include:

| Category      | Purpose                                  |
| ------------- | ---------------------------------------- |
| Prelogin      | Connection negotiation                   |
| Login         | Authentication and session establishment |
| SQL batch     | SQL statement execution                  |
| RPC           | Parameterized remote procedure execution |
| Attention     | Cancellation signaling                   |
| Result tokens | Metadata, rows, status and errors        |

SQL ServerSqlClientSQL ServerSqlClient#chatgpt-mermaid-\_r_6gq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6gq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6gq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6gq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6gq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6gq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6gq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6gq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6gq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6gq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6gq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6gq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6gq\_ p{margin:0;}#chatgpt-mermaid-\_r_6gq\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6gq\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gq\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gq\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6gq\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gq\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gq\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gq\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6gq\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gq\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gq\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gq\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6gq\_ .labelText,#chatgpt-mermaid-\_r_6gq\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gq\_ .loopText,#chatgpt-mermaid-\_r_6gq\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gq\_ .sectionTitle,#chatgpt-mermaid-\_r_6gq\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gq\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6gq\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6gq\_ .noteText,#chatgpt-mermaid-\_r_6gq\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6gq\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gq\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gq\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gq\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6gq\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6gq\_ .actor-man circle,#chatgpt-mermaid-\_r_6gq\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6gq\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6gq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6gq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Prelogin / negotiationLogin and authenticationLogin acknowledgementParameterized RPCColumn metadataRow tokensCompletion tokens

TDS packet framing, encryption and login sequencing depend on the protocol version.

### **4.3 PostgreSQL frontend/backend protocol**

PostgreSQL supports simple and extended query flows.

Representative extended query flow:

PostgreSQLNpgsqlPostgreSQLNpgsql#chatgpt-mermaid-\_r_6gr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6gr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6gr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6gr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6gr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6gr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6gr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6gr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6gr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6gr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6gr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6gr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6gr\_ p{margin:0;}#chatgpt-mermaid-\_r_6gr\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6gr\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gr\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6gr\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6gr\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gr\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gr\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gr\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6gr\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gr\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6gr\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gr\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6gr\_ .labelText,#chatgpt-mermaid-\_r_6gr\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gr\_ .loopText,#chatgpt-mermaid-\_r_6gr\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gr\_ .sectionTitle,#chatgpt-mermaid-\_r_6gr\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6gr\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6gr\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6gr\_ .noteText,#chatgpt-mermaid-\_r_6gr\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6gr\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gr\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gr\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6gr\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6gr\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6gr\_ .actor-man circle,#chatgpt-mermaid-\_r_6gr\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6gr\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6gr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6gr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6gr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6gr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6gr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6gr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6gr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ParseBindDescribeExecuteSyncParseCompleteBindCompleteRowDescriptionDataRow messagesCommandCompleteReadyForQuery

These messages may be transmitted together rather than requiring one network round trip each.

Prepared statements can reduce repeated parsing and planning work, subject to PostgreSQL plan selection and provider behavior.

### **4.4 MySQL protocol**

Representative prepared-statement execution:

MySQLMySqlConnectorMySQLMySqlConnector#chatgpt-mermaid-\_r_6h2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6h2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6h2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6h2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6h2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6h2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6h2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6h2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6h2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6h2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6h2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6h2\_ p{margin:0;}#chatgpt-mermaid-\_r_6h2\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6h2\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6h2\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h2\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6h2\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6h2\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6h2\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6h2\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h2\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6h2\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6h2\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6h2\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6h2\_ .labelText,#chatgpt-mermaid-\_r_6h2\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6h2\_ .loopText,#chatgpt-mermaid-\_r_6h2\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6h2\_ .sectionTitle,#chatgpt-mermaid-\_r_6h2\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6h2\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6h2\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6h2\_ .noteText,#chatgpt-mermaid-\_r_6h2\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6h2\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6h2\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6h2\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6h2\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6h2\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6h2\_ .actor-man circle,#chatgpt-mermaid-\_r_6h2\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6h2\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6h2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6h2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6h2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6h2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6h2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6h2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}COM_STMT_PREPAREStatement identifier and metadataCOM_STMT_EXECUTEResult metadataBinary result rowsCompletionCOM_STMT_CLOSE

MySQL also supports text-protocol query execution.

Prepared-statement identifiers are associated with server session state, so physical connection ownership matters.

### **4.5 SQLite architecture**

\#chatgpt-mermaid-\_r_6h9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6h9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6h9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6h9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6h9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6h9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6h9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6h9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6h9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6h9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6h9\_ p{margin:0;}#chatgpt-mermaid-\_r_6h9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6h9\_ .label text,#chatgpt-mermaid-\_r_6h9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ .node rect,#chatgpt-mermaid-\_r_6h9\_ .node circle,#chatgpt-mermaid-\_r_6h9\_ .node ellipse,#chatgpt-mermaid-\_r_6h9\_ .node polygon,#chatgpt-mermaid-\_r_6h9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .rough-node .label text,#chatgpt-mermaid-\_r_6h9\_ .node .label text,#chatgpt-mermaid-\_r_6h9\_ .image-shape .label,#chatgpt-mermaid-\_r_6h9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6h9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .rough-node .label,#chatgpt-mermaid-\_r_6h9\_ .node .label,#chatgpt-mermaid-\_r_6h9\_ .image-shape .label,#chatgpt-mermaid-\_r_6h9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6h9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6h9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6h9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6h9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6h9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6h9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6h9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6h9\_ .icon-shape,#chatgpt-mermaid-\_r_6h9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6h9\_ .icon-shape p,#chatgpt-mermaid-\_r_6h9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6h9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6h9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6h9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6h9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6h9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6h9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6h9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6h9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6h9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6h9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6h9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6h9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6h9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6h9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6h9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .node rect,#chatgpt-mermaid-\_r_6h9\_ .node circle,#chatgpt-mermaid-\_r_6h9\_ .node ellipse,#chatgpt-mermaid-\_r_6h9\_ .node polygon,#chatgpt-mermaid-\_r_6h9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6h9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6h9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6h9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6h9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6h9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}C# applicationMicrosoft.Data.SqliteNative SQLite APISQLite virtual machinePager and B-treeDatabase file or memory

SQLite does not use a remote database wire protocol in this architecture.

Consequently, SQLite experiments cannot establish:

- TCP connection reuse performance.
- TLS handshake overhead.
- Remote authentication costs.
- SQL Server connection-pool saturation behavior.
- PostgreSQL multiplexing behavior.
- Remote database network latency.

### **4.6 Network transfer model**

For result payload size \\(B\\) and effective bandwidth \\(R\\):

\\[ T\_{transfer}\gtrsim\frac{B}{R} \\]

For 100 MiB transferred over an effective 100 MiB/s connection:

\\[ T\_{transfer}\gtrsim1s \\]

Database execution, protocol framing, TLS, application parsing and flow control can increase the observed duration.

### **4.7 Round-trip amplification**

A query pattern requiring 100 sequential remote exchanges with a 3 ms RTT introduces approximately:

\\[ 100\times3=300ms \\]

This explains why EF Core N+1 behavior from Lesson 67 can be substantially more expensive against remote databases than against embedded SQLite.

## **5. Command execution, parameter binding and preparation**

### **5.1 Command execution methods**

| Method                 | Intended result                    |
| ---------------------- | ---------------------------------- |
| `ExecuteNonQuery`      | Modification or command execution  |
| `ExecuteScalar`        | First column of first result row   |
| `ExecuteReader`        | Result-set reader                  |
| `ExecuteNonQueryAsync` | Asynchronous command execution API |
| `ExecuteScalarAsync`   | Asynchronous scalar API            |
| `ExecuteReaderAsync`   | Asynchronous reader API            |

The asynchronous contract does not guarantee nonblocking implementation by every provider.

### **5.2 Parameter binding**

Avoid concatenating user-controlled values into SQL.

```csharp
command.CommandText = """
    SELECT TransactionId, AmountMinor
    FROM Transactions
    WHERE AccountId = @accountId
    """;

command.Parameters.Add(
    "@accountId", SqlDbType.BigInt
).Value = accountId;
```

Parameters protect data values from being interpreted as SQL syntax and can improve plan reuse.

SQL identifiers and structural SQL fragments require separate validation or allowlisting.

### **5.3 Explicit parameter types**

Consider a SQL Server column:

```sql
AccountNumber VARCHAR(20)
```

Prefer a matching parameter:

```csharp
command.Parameters.Add(
    "@accountNumber",
    SqlDbType.VarChar,
    20
).Value = accountNumber;
```

Automatically inferred types may produce mismatched data types or varying parameter lengths.

Potential consequences include implicit conversions, less efficient index access and unnecessary plan-cache variation.

The actual effect must be verified using execution plans.

### **5.4 Decimal parameters**

```csharp
var amount = command.Parameters.Add(
    "@amount", SqlDbType.Decimal);

amount.Precision = 19;
amount.Scale = 4;
amount.Value = 1250.3750m;
```

Financial precision should be part of the data contract.

Do not rely on floating-point conversion for authoritative monetary amounts.

### **5.5 Prepared commands**

```csharp
await using var command =
    connection.CreateCommand();

command.CommandText = """
    INSERT INTO StagingTransactions
        (TransactionId, AmountMinor)
    VALUES (@id, @amount)
    """;

var id = command.Parameters.Add(
    "@id", SqlDbType.BigInt);

var amount = command.Parameters.Add(
    "@amount", SqlDbType.BigInt);

await command.PrepareAsync(ct);

foreach (var item in transactions)
{
    id.Value = item.Id;
    amount.Value = item.AmountMinor;

    await command.ExecuteNonQueryAsync(ct);
}
```

Preparation can reduce repeated command preparation work.

It does not necessarily reduce the number of executions or network exchanges.

### **5.6 Prepared statements versus batching**

| Optimization     | Primary effect                                   |
| ---------------- | ------------------------------------------------ |
| Parameterization | Safe typed value binding and possible plan reuse |
| Preparation      | Reuse prepared execution state                   |
| Batching         | Reduce command exchanges                         |
| Set-based SQL    | Reduce individual database operations            |
| Bulk copy        | Efficient large-volume data transfer             |

For SQL Server, `SqlBulkCopy` is a specialized option for bulk insertion. PostgreSQL supports COPY, and MySQL provides its own bulk-loading mechanisms.

### **5.7 Scalar aggregation**

Inefficient:

```csharp
long sum = 0;

while (await reader.ReadAsync(ct))
{
    sum = checked(sum + reader.GetInt64(0));
}
```

If the application only needs the total, consider:

```sql
SELECT SUM(AmountMinor)
FROM Transactions
WHERE AccountId = @accountId;
```

The database-side aggregation reduces result transfer and application materialization.

Verify database aggregate overflow and null semantics for the selected data type and provider.

## **6. Data readers, streaming and memory management**

### **6.1 Reader execution pipeline**

\#chatgpt-mermaid-\_r_6ip\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6ip\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ip\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ip\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6ip\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6ip\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6ip\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6ip\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6ip\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6ip\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ip\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ip\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6ip\_ p{margin:0;}#chatgpt-mermaid-\_r_6ip\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6ip\_ .label text,#chatgpt-mermaid-\_r_6ip\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ .node rect,#chatgpt-mermaid-\_r_6ip\_ .node circle,#chatgpt-mermaid-\_r_6ip\_ .node ellipse,#chatgpt-mermaid-\_r_6ip\_ .node polygon,#chatgpt-mermaid-\_r_6ip\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .rough-node .label text,#chatgpt-mermaid-\_r_6ip\_ .node .label text,#chatgpt-mermaid-\_r_6ip\_ .image-shape .label,#chatgpt-mermaid-\_r_6ip\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6ip\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .rough-node .label,#chatgpt-mermaid-\_r_6ip\_ .node .label,#chatgpt-mermaid-\_r_6ip\_ .image-shape .label,#chatgpt-mermaid-\_r_6ip\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6ip\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6ip\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ip\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ip\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6ip\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6ip\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ip\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ip\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6ip\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6ip\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ip\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6ip\_ .icon-shape,#chatgpt-mermaid-\_r_6ip\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6ip\_ .icon-shape p,#chatgpt-mermaid-\_r_6ip\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6ip\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6ip\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ip\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6ip\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6ip\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6ip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6ip\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6ip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6ip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ip\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6ip\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ip\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6ip\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6ip\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6ip\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6ip\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .node rect,#chatgpt-mermaid-\_r_6ip\_ .node circle,#chatgpt-mermaid-\_r_6ip\_ .node ellipse,#chatgpt-mermaid-\_r_6ip\_ .node polygon,#chatgpt-mermaid-\_r_6ip\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ip\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6ip\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6ip\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6ip\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ip\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database executionoperatorsProtocol row encodingNetwork buffersProvider receive bufferDbDataReaderTyped field accessDTO or entity constructionApplication processing

Every stage can introduce allocation, copying, buffering or backpressure.

### **6.2 Typed accessors**

```csharp
long id = reader.GetInt64(0);

string currency = reader.GetString(1);

decimal amount = reader.GetDecimal(2);
```

Typed accessors can avoid unnecessary object conversion and boxing compared with general object-valued access.

Actual allocation differences depend on the provider.

### **6.3 Sequential access**

For large binary or text values:

```csharp
await using var reader =
    await command.ExecuteReaderAsync(
        CommandBehavior.SequentialAccess,
        ct);

while (await reader.ReadAsync(ct))
{
    await using Stream stream =
        reader.GetStream(0);

    await stream.CopyToAsync(destination, ct);
}
```

Sequential access may permit incremental consumption of large values.

Provider-specific restrictions can apply to column ordering and repeated field access.

### **6.4 Buffered versus streamed results**

**Buffered**

**Streamed**

Streaming does not guarantee constant total memory because providers and downstream processing can buffer data.

### **6.5 Connection occupancy trade-off**

Suppose 100,000 rows can be read in 500 ms.

The application then performs 1 ms of external processing per row.

If external processing occurs while the reader remains open:

\\[ H\approx0.5+100000(0.001)=100.5s \\]

If results are buffered first:

\\[ H\approx0.5s \\]

The connection can potentially be released about 200 times sooner, but application memory consumption increases.

A bounded batch pipeline can balance both concerns.

### **6.6 Memory amplification**

\\[ M\_{total}=M\_{provider}+M\_{reader} +M\_{objects}+M\_{collections}+M\_{serialization} \\]

A 10 MiB wire payload can consume considerably more than 10 MiB of managed memory after object materialization.

This connects to Lessons 63 and 64:

| Runtime mechanism | Data-access impact                               |
| ----------------- | ------------------------------------------------ |
| Boxing            | Additional allocations for value representations |
| Object headers    | Per-object memory overhead                       |
| GC promotion      | Long-lived result collections                    |
| Large Object Heap | Large arrays and buffers                         |
| Pinned memory     | Native and socket interoperability               |
| CPU caches        | Materialization and iteration locality           |

## **7. Asynchronous execution, deadlines and cancellation**

### **7.1 True asynchronous database I/O**

DatabaseOS network I/ODatabase providerApplication workerDatabaseOS network I/ODatabase providerApplication worker#chatgpt-mermaid-\_r_6jc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6jc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6jc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6jc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6jc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6jc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6jc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6jc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6jc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6jc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6jc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6jc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6jc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6jc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6jc\_ p{margin:0;}#chatgpt-mermaid-\_r_6jc\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6jc\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6jc\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6jc\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6jc\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6jc\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6jc\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6jc\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6jc\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6jc\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6jc\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6jc\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6jc\_ .labelText,#chatgpt-mermaid-\_r_6jc\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6jc\_ .loopText,#chatgpt-mermaid-\_r_6jc\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6jc\_ .sectionTitle,#chatgpt-mermaid-\_r_6jc\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6jc\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6jc\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6jc\_ .noteText,#chatgpt-mermaid-\_r_6jc\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6jc\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6jc\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6jc\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6jc\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6jc\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6jc\_ .actor-man circle,#chatgpt-mermaid-\_r_6jc\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6jc\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6jc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6jc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6jc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6jc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6jc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6jc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6jc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Worker can execute other workExecuteReaderAsyncSend commandRequestResult availableI/O completionSchedule continuationConsume result

A provider implementing genuine asynchronous network I/O can avoid occupying a worker during much of the wait.

SQLite asynchronous APIs generally execute synchronously through Microsoft.Data.Sqlite.

### **7.2 Connection timeout versus command timeout**

| Timeout            | Scope                                               |
| ------------------ | --------------------------------------------------- |
| Connection timeout | Provider-defined opening or pool acquisition        |
| Command timeout    | Provider-defined command execution or communication |
| Cancellation token | Cooperative cancellation request                    |
| HTTP timeout       | Request-level policy                                |
| Absolute deadline  | Overall remaining operation budget                  |

These mechanisms are not interchangeable.

A command timeout does not necessarily represent a strict wall-clock deadline covering the entire application operation.

### **7.3 Absolute deadline propagation**

```csharp
public static async Task<AccountDto?> ExecuteWithBudget(
    string connectionString,
    long accountId,
    TimeSpan budget,
    CancellationToken requestCancellation)
{
    using var deadline =
        CancellationTokenSource.CreateLinkedTokenSource(
            requestCancellation);

    deadline.CancelAfter(budget);

    return await GetAccountAsync(
        connectionString,
        accountId,
        deadline.Token);
}
```

The linked token requests cancellation after the budget expires.

It does not guarantee that the database has stopped executing or that resource cleanup has completed by that instant.

### **7.4 Deadline budget allocation**

For a 200 ms payment API budget:

Admission and queueing

20 ms

Connection acquisition

30 ms

Database execution

90 ms

Result consumption

20 ms

Response serialization

15 ms

Safety margin

25 ms

Illustrative total deadline

**200 ms**

Giving every individual operation an independent 200 ms timeout would not enforce a 200 ms end-to-end deadline.

### **7.5 Cancellation propagation**

Cancellation can involve:

1. Application cancellation token.
2. Provider cancellation processing.
3. Protocol-specific cancellation message or connection handling.
4. Database interrupt processing.
5. Transaction-state resolution.
6. Connection cleanup or retirement.

Cancellation is a request to stop work, not proof that no work occurred.

### **7.6 Sync-over-async anti-pattern**

```csharp
var result = command.ExecuteReaderAsync().Result;
```

This can occupy a managed worker while waiting for asynchronous completion.

Under load, it may contribute to thread-pool starvation, increased queueing and longer connection occupancy.

Prefer asynchronous propagation:

```csharp
await using var reader =
    await command.ExecuteReaderAsync(ct);
```

### **7.7 Bounded database concurrency**

```csharp
public sealed class DatabaseAdmission
{
    private readonly SemaphoreSlim _gate =
        new(initialCount: 32, maxCount: 32);

    public async Task<T> ExecuteAsync<T>(
        Func<CancellationToken, Task<T>> operation,
        CancellationToken ct)
    {
        await _gate.WaitAsync(ct);

        try
        {
            return await operation(ct);
        }
        finally
        {
            _gate.Release();
        }
    }
}
```

The gate must cover the complete connection-owning operation.

Returning a reader or deferred enumerable after releasing the gate would invalidate the intended ownership boundary.

A semaphore bounds active operations but does not independently bound the number of waiting callers.

## **8. Transactions, session ownership and financial correctness**

### **8.1 Local transactions**

```csharp
await using var connection =
    new SqlConnection(connectionString);

await connection.OpenAsync(ct);

await using var transaction =
    await connection.BeginTransactionAsync(
        IsolationLevel.ReadCommitted, ct);

await using var command =
    connection.CreateCommand();

command.Transaction = (SqlTransaction)transaction;
```

All commands participating in the transaction must use the appropriate connection and transaction.

### **8.2 Transaction lifetime**

\#chatgpt-mermaid-\_r_6l0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6l0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6l0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6l0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6l0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6l0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6l0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6l0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6l0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6l0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6l0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6l0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6l0\_ p{margin:0;}#chatgpt-mermaid-\_r_6l0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6l0\_ .label text,#chatgpt-mermaid-\_r_6l0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ .node rect,#chatgpt-mermaid-\_r_6l0\_ .node circle,#chatgpt-mermaid-\_r_6l0\_ .node ellipse,#chatgpt-mermaid-\_r_6l0\_ .node polygon,#chatgpt-mermaid-\_r_6l0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .rough-node .label text,#chatgpt-mermaid-\_r_6l0\_ .node .label text,#chatgpt-mermaid-\_r_6l0\_ .image-shape .label,#chatgpt-mermaid-\_r_6l0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6l0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .rough-node .label,#chatgpt-mermaid-\_r_6l0\_ .node .label,#chatgpt-mermaid-\_r_6l0\_ .image-shape .label,#chatgpt-mermaid-\_r_6l0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6l0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6l0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6l0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6l0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6l0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6l0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6l0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6l0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6l0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6l0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6l0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6l0\_ .icon-shape,#chatgpt-mermaid-\_r_6l0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6l0\_ .icon-shape p,#chatgpt-mermaid-\_r_6l0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6l0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6l0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6l0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6l0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6l0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6l0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6l0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6l0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6l0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6l0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6l0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6l0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6l0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6l0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6l0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6l0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .node rect,#chatgpt-mermaid-\_r_6l0\_ .node circle,#chatgpt-mermaid-\_r_6l0\_ .node ellipse,#chatgpt-mermaid-\_r_6l0\_ .node polygon,#chatgpt-mermaid-\_r_6l0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6l0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6l0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6l0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6l0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6l0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Acquire connectionBegin transactionExecute command 1Execute command 2Validate invariantsValid?CommitRollbackRelease connectionYesNo

The connection generally remains occupied throughout this sequence.

Long transactions can retain locks, row versions, log resources and database session capacity.

### **8.3 Ambient transactions**

```csharp
using var scope = new TransactionScope(
    TransactionScopeOption.Required,
    new TransactionOptions
    {
        IsolationLevel =
            System.Transactions.IsolationLevel.ReadCommitted
    },
    TransactionScopeAsyncFlowOption.Enabled);

await ExecuteFirstOperationAsync(ct);

await ExecuteSecondOperationAsync(ct);

scope.Complete();
```

`TransactionScope` provides ambient transaction coordination.

Depending on provider support and enlisted resources, additional connections may cause distributed transaction escalation.

Support varies by operating system, runtime and database provider.

### **8.4 Savepoints**

```sql
SAVE TRANSACTION BeforeOptionalOperation;
```

SQL Server example.

PostgreSQL and MySQL use their respective `SAVEPOINT` syntax.

Savepoints allow partial rollback within a transaction, but they do not release the entire transaction's connection or all associated resources.

### **8.5 MARS**

SQL Server Multiple Active Result Sets allows certain overlapping command and reader activities on one connection.

```plaintext
MultipleActiveResultSets=True
```

MARS is not equivalent to:

- Multiple independent physical connections.
- General-purpose parallel execution.
- Thread-safe connection usage.
- PostgreSQL multiplexing.
- Unlimited simultaneous transactions.

It also changes some transaction and session behavior.

### **8.6 Unknown commit outcomes**

DatabaseProviderPayment serviceDatabaseProviderPayment service#chatgpt-mermaid-\_r_6lf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6lf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lf\_ p{margin:0;}#chatgpt-mermaid-\_r_6lf\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_6lf\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6lf\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lf\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6lf\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6lf\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6lf\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6lf\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lf\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6lf\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_6lf\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6lf\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_6lf\_ .labelText,#chatgpt-mermaid-\_r_6lf\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6lf\_ .loopText,#chatgpt-mermaid-\_r_6lf\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6lf\_ .sectionTitle,#chatgpt-mermaid-\_r_6lf\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6lf\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6lf\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6lf\_ .noteText,#chatgpt-mermaid-\_r_6lf\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6lf\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6lf\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6lf\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6lf\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6lf\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6lf\_ .actor-man circle,#chatgpt-mermaid-\_r_6lf\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_6lf\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6lf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Communication failureCommitAsyncCOMMITCommit transactionExceptionQuery durable operation receiptAuthoritative committed result

The application must distinguish:

| Outcome            | Appropriate action                   |
| ------------------ | ------------------------------------ |
| Known rollback     | Retry if permitted                   |
| Known commit       | Return committed result              |
| Unknown outcome    | Resolve durable operation identifier |
| Business rejection | Return authoritative rejection       |

Blind retries after connection failures can duplicate financial effects.

### **8.7 Connection lifetime and external calls**

Dangerous pattern:

```csharp
await connection.OpenAsync(ct);

await using var tx =
    await connection.BeginTransactionAsync(ct);

await DebitAsync(connection, tx, ct);

await externalPaymentGateway.CallAsync(ct);

await CreditAsync(connection, tx, ct);

await tx.CommitAsync(ct);
```

An external service call now extends database connection and transaction ownership.

A better architecture may use an outbox, durable workflow, reservation or saga, depending on the business consistency requirements.

Simply moving the external call outside the transaction without redesigning the financial protocol can introduce correctness failures.

## **9. Provider-specific implementation comparison**

### **9.1 Provider capabilities**

| Dimension                | SqlClient             | Npgsql                            | MySqlConnector       | Sqlite                               |
| ------------------------ | --------------------- | --------------------------------- | -------------------- | ------------------------------------ |
| Remote database protocol | TDS                   | PostgreSQL                        | MySQL                | None                                 |
| Physical session pooling | Yes                   | Yes                               | Yes                  | Native-handle reuse where configured |
| Network asynchronous I/O | Supported             | Supported                         | Supported            | Not applicable                       |
| Prepared commands        | Supported             | Supported                         | Supported            | Supported                            |
| Server session reset     | Provider-specific     | Provider-specific                 | Provider-specific    | Different embedded semantics         |
| Multiple active readers  | MARS where configured | Restricted by connector ownership | Generally restricted | Different local semantics            |
| Bulk loading             | SqlBulkCopy           | COPY                              | Bulk APIs            | Local SQL transactions               |

Exact behavior depends on provider and package versions.

### **9.2 NpgsqlDataSource**

Modern Npgsql applications can use a long-lived data source:

```csharp
await using var dataSource =
    NpgsqlDataSource.Create(connectionString);

await using var connection =
    await dataSource.OpenConnectionAsync(ct);
```

The data source can encapsulate pooling and configuration.

In a production application, its lifetime should generally extend across many operations rather than being recreated for every request.

### **9.3 Multiplexing**

Conceptually, multiplexing can allow multiple logical command streams to share fewer physical connections under supported conditions.

\#chatgpt-mermaid-\_r_6m6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6m6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6m6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6m6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6m6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6m6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6m6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6m6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6m6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6m6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6m6\_ p{margin:0;}#chatgpt-mermaid-\_r_6m6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6m6\_ .label text,#chatgpt-mermaid-\_r_6m6\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ .node rect,#chatgpt-mermaid-\_r_6m6\_ .node circle,#chatgpt-mermaid-\_r_6m6\_ .node ellipse,#chatgpt-mermaid-\_r_6m6\_ .node polygon,#chatgpt-mermaid-\_r_6m6\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .rough-node .label text,#chatgpt-mermaid-\_r_6m6\_ .node .label text,#chatgpt-mermaid-\_r_6m6\_ .image-shape .label,#chatgpt-mermaid-\_r_6m6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6m6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .rough-node .label,#chatgpt-mermaid-\_r_6m6\_ .node .label,#chatgpt-mermaid-\_r_6m6\_ .image-shape .label,#chatgpt-mermaid-\_r_6m6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6m6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6m6\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m6\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m6\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6m6\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6m6\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6m6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6m6\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6m6\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6m6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6m6\_ .icon-shape,#chatgpt-mermaid-\_r_6m6\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6m6\_ .icon-shape p,#chatgpt-mermaid-\_r_6m6\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6m6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6m6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6m6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6m6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6m6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6m6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6m6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6m6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6m6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6m6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .node rect,#chatgpt-mermaid-\_r_6m6\_ .node circle,#chatgpt-mermaid-\_r_6m6\_ .node ellipse,#chatgpt-mermaid-\_r_6m6\_ .node polygon,#chatgpt-mermaid-\_r_6m6\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6m6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6m6\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6m6\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6m6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Logical command AMultiplexing schedulerLogical command BLogical command CPhysical connection 1Physical connection 2

Session affinity, transaction state, protocol ordering and provider capabilities restrict when multiplexing is possible.

Multiplexing is not a universal ADO.NET contract.

### **9.4 Dapper versus raw ADO.NET**

Dapper example:

```csharp
var account =
    await connection.QuerySingleOrDefaultAsync<AccountDto>(
        new CommandDefinition(
            """
            SELECT AccountId, BalanceMinor
            FROM Accounts
            WHERE AccountId = @id
            """,
            new { id = accountId },
            cancellationToken: ct));
```

Dapper provides object mapping and parameter conveniences over ADO.NET.

| Layer       | Additional responsibilities                                   |
| ----------- | ------------------------------------------------------------- |
| Raw ADO.NET | Manual commands, parameters and readers                       |
| Dapper      | Lightweight object mapping                                    |
| EF Core     | LINQ translation, entity state, relationships and persistence |

All three ultimately depend on provider behavior and database execution efficiency.

### **9.5 Provider abstraction limitations**

```csharp
DbConnection connection;
```

Using a common base class improves portability, but does not make these properties portable:

- Connection-pool reset behavior.
- Error classification.
- Command preparation semantics.
- Database type mappings.
- Cancellation implementation.
- Distributed transaction support.
- Diagnostic event names.
- Multiplexing.

## **10. Source-code investigation**

### **10.1 Representative repositories**

| Repository                                                                                     | Investigation area                |
| ---------------------------------------------------------------------------------------------- | --------------------------------- |
| [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                     | ADO.NET base contracts            |
| [dotnet/SqlClient](https://github.com/dotnet/SqlClient?utm_source=chatgpt.com)                 | SQL Server provider               |
| [npgsql/npgsql](https://github.com/npgsql/npgsql?utm_source=chatgpt.com)                       | PostgreSQL provider               |
| [mysql-net/MySqlConnector](https://github.com/mysql-net/MySqlConnector?utm_source=chatgpt.com) | MySQL provider                    |
| [dotnet/efcore](https://github.com/dotnet/efcore?utm_source=chatgpt.com)                       | Microsoft.Data.Sqlite and EF Core |

### **10.2 SqlClient investigation targets**

Representative internal components include:

| Component                  | Responsibility                    |
| -------------------------- | --------------------------------- |
| `SqlConnection`            | Public connection API             |
| `SqlCommand`               | SQL command execution             |
| `SqlDataReader`            | Result processing                 |
| `SqlInternalConnectionTds` | Internal SQL Server connection    |
| `TdsParser`                | TDS processing                    |
| `TdsParserStateObject`     | Protocol state and buffers        |
| `DbConnectionPool`         | Connection pooling infrastructure |
| `DbConnectionFactory`      | Connection creation coordination  |

Internal class names and source locations can change.

### **10.3 Npgsql investigation targets**

```bash
git clone https://github.com/npgsql/npgsql.git
cd npgsql

git rev-parse HEAD

rg -n 'class NpgsqlConnector' src
rg -n 'class NpgsqlCommand' src
rg -n 'class NpgsqlDataReader' src
rg -n 'class PoolingDataSource' src
```

Investigate the relationship between logical connection objects, physical connectors, pool management and protocol buffers.

### **10.4 MySqlConnector investigation targets**

```bash
git clone https://github.com/mysql-net/MySqlConnector.git

cd MySqlConnector

git rev-parse HEAD

rg -n 'class ConnectionPool' src
rg -n 'class ServerSession' src
rg -n 'class MySqlDataReader' src
```

### **10.5 Conceptual acquisition internals**

```csharp
internal async ValueTask<ConnectionLease> AcquireAsync(
    CancellationToken ct)
{
    while (true)
    {
        if (TryRentIdle(out var connection))
        {
            return new ConnectionLease(connection);
        }

        if (TryReserveCreationSlot())
        {
            return await CreateConnectionAsync(ct);
        }

        await WaitForAvailabilityAsync(ct);
    }
}
```

This is educational pseudocode, not extracted provider source.

A real implementation must atomically manage capacity reservations, connection failures, waiter cancellation and resource retirement.

**Evidence boundary:** no upstream provider repository was checked out or inspected during this lesson. The source investigation targets are supplied as reproducible research instructions.

## **11. Build from scratch — BankPerf v0.10**

### **11.1 Actual implementation evidence**

The actual BankPerf v0.9 archive was available in the working environment.

I extracted it, inspected its inherited relational fixture, audit functions, resource measurement utilities and managed-runtime orchestration, then executed the complete inherited regression suite before adding the new implementation.

## **BankPerf v0.10**

ADO.NET and connection-lease laboratory

Download BankPerf v0.10 source code

Inherited regression

# **90/90**

10.779 seconds

Complete regression

# **100/100**

11.698 seconds

Inherited files preserved

# **67/67**

Byte-for-byte verified

Archive files

# **75**

ZIP integrity verified

Actual Python regression results. Managed compilation and remote provider validation remain outstanding.

### **11.2 Implementation architecture**

\#chatgpt-mermaid-\_r_6no\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6no\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6no\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6no\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6no\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6no\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6no\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6no\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6no\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6no\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6no\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6no\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6no\_ p{margin:0;}#chatgpt-mermaid-\_r_6no\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6no\_ .label text,#chatgpt-mermaid-\_r_6no\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ .node rect,#chatgpt-mermaid-\_r_6no\_ .node circle,#chatgpt-mermaid-\_r_6no\_ .node ellipse,#chatgpt-mermaid-\_r_6no\_ .node polygon,#chatgpt-mermaid-\_r_6no\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .rough-node .label text,#chatgpt-mermaid-\_r_6no\_ .node .label text,#chatgpt-mermaid-\_r_6no\_ .image-shape .label,#chatgpt-mermaid-\_r_6no\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6no\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .rough-node .label,#chatgpt-mermaid-\_r_6no\_ .node .label,#chatgpt-mermaid-\_r_6no\_ .image-shape .label,#chatgpt-mermaid-\_r_6no\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6no\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6no\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6no\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6no\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6no\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6no\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6no\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6no\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6no\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6no\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6no\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6no\_ .icon-shape,#chatgpt-mermaid-\_r_6no\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6no\_ .icon-shape p,#chatgpt-mermaid-\_r_6no\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6no\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6no\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6no\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6no\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6no\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6no\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6no\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6no\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6no\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6no\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6no\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6no\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6no\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .node rect,#chatgpt-mermaid-\_r_6no\_ .node circle,#chatgpt-mermaid-\_r_6no\_ .node ellipse,#chatgpt-mermaid-\_r_6no\_ .node polygon,#chatgpt-mermaid-\_r_6no\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6no\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6no\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6no\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6no\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6no\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf v0.9BankPerf v0.10Inherited performancelaboratoriesado_lab.pyAdoLab C# sourceCapability detectionSynthetic connection leasepoolActual SQLite relationallaboratoryCapacity and timeoutexperimentsParameterized queriesResult consumptionTransaction rollbackStructured JSON evidence

### **11.3 New files**

| File                   | Responsibility                                  |
| ---------------------- | ----------------------------------------------- |
| `ado_lab.py`           | Synthetic pool and SQLite experiments           |
| `test_ado_lab.py`      | Ten new regression tests                        |
| `AdoLab/AdoLab.csproj` | Managed project configuration                   |
| `AdoLab/Program.cs`    | Managed reader, scalar and transaction examples |
| `ado-benchmarks.json`  | Structured measurements                         |
| `baseline-v10.txt`     | Inherited regression evidence                   |
| `regression-v10.txt`   | Complete regression evidence                    |
| `README-v10.md`        | Reproduction instructions and limitations       |

### **11.4 Actual connection-lease model**

The implemented Python pool uses:

- A condition variable.
- A bounded active-lease set.
- Unique lease tokens.
- Acquisition timeouts.
- Cancellation polling.
- Exception-safe release.
- Duplicate and foreign-token rejection.
- Maximum active-lease accounting.

The model does not create physical database connections.

### **11.5 Actual acquisition implementation**

```python
def acquire(self, timeout=.1, cancel=None):
    if not 0 <= timeout <= 5:
        raise ValueError('timeout')

    end = time.monotonic() + timeout

    with self.cv:
        while True:
            if cancel is not None and cancel.is_set():
                raise InterruptedError('cancelled')

            if len(self.active) < self.capacity:
                token = object()

                self.active.add(token)

                self.peak = max(
                    self.peak,
                    len(self.active)
                )

                return token

            left = end - time.monotonic()

            if left <= 0:
                raise TimeoutError('pool')

            self.cv.wait(min(left, .005))
```

The condition variable allows waiting threads to release the synchronization lock while waiting for capacity.

### **11.6 Actual release implementation**

```python
def release(self, token):
    with self.cv:
        if token not in self.active:
            raise ValueError('invalid lease')

        self.active.remove(token)

        self.cv.notify()
```

The token must belong to the active set.

This prevents duplicate release and release of a token belonging to another pool.

It does not enforce thread identity or prohibit transferring a valid token to another thread.

### **11.7 Exception-safe ownership**

```python
@contextmanager
def lease(self, timeout=.1, cancel=None):
    token = self.acquire(timeout, cancel)

    try:
        yield token
    finally:
        self.release(token)
```

Usage:

```python
with pool.lease(timeout=.05):
    perform_operation()
```

If the operation raises an exception, the context manager returns the lease.

### **11.8 Pool invariants**

For capacity \\(C\\):

\\[ 0\le |Active|\le C \\]

For every successful acquisition:

\\[ Token\notin Active\_{before} \\]

For every successful release:

\\[ Token\in Active\_{before} \\]

After all benchmark operations finish:

\\[ |Active|=0 \\]

The implementation validates the final active set and deterministic successful-operation values.

### **11.9 Actual workload configuration**

| Parameter               | Bound       |
| ----------------------- | ----------- |
| Pool capacity           | 1–16        |
| Worker count            | 1–32        |
| Operations per trial    | 1–1,024     |
| Simulated holding delay | 0–50 ms     |
| Acquisition timeout     | 0–5 seconds |

The benchmark uses `ThreadPoolExecutor` and `time.sleep()` to model blocking resource ownership.

It does not simulate database execution, sockets, TLS, provider connection reset or CLR scheduling.

### **11.10 Actual relational fixture**

The implementation reuses the actual Lesson 67 fixture:

Accounts

# **200**

Transactions

# **8,000**

Ledger entries

# **16,000**

The inherited financial audit is executed before and after the transaction experiment.

### **11.11 Actual parameterized query**

```python
cur = c.execute(
    """
    SELECT id, amount
    FROM tx
    WHERE account = ?
    ORDER BY id
    """,
    (10,)
)
```

The expected rows are independently generated:

```python
expected = [
    (i, i % 251 + 1)
    for i in range(361, 401)
]

assert rows == expected
```

Actual validated result:

| Property             | Value |
| -------------------- | ----- |
| Account identifier   | 10    |
| Rows                 | 40    |
| First transaction ID | 361   |
| Last transaction ID  | 400   |
| Amount checksum      | 5,220 |

### **11.12 Actual rollback validation**

```python
c.execute('BEGIN')

c.execute(
    """
    UPDATE account
    SET balance = balance + ?
    WHERE id = ?
    """,
    (10, 1)
)

assert c.execute(
    "SELECT balance FROM account WHERE id=1"
).fetchone() == (10,)

c.rollback()

assert c.execute(
    "SELECT sum(balance) FROM account"
).fetchone() == (0,)

assert audit(c)
```

This verifies a synthetic balance modification, rollback and inherited ledger audit.

It does not implement a complete authoritative banking transfer.

### **11.13 Managed project**

The new C# project targets .NET 8 and pins Microsoft.Data.Sqlite 8.0.11 for educational reproducibility.

```xml
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
  </PropertyGroup>

  <ItemGroup>
    <PackageReference
      Include="Microsoft.Data.Sqlite"
      Version="8.0.11" />
  </ItemGroup>
</Project>
```

The source contains deterministic parameterized inserts, reader consumption, scalar aggregation, managed allocation accounting and transaction rollback.

It is a local SQLite ADO.NET project, not a remote connection-pool benchmark.

### **11.14 Actual capability detection**

| Capability                           | Observed status |
| ------------------------------------ | --------------- |
| Operating system                     | Linux 6.18.64   |
| Architecture                         | x86-64          |
| Python                               | 3.13.5          |
| SQLite                               | 3.46.1          |
| dotnet executable                    | Not found       |
| dotnet-counters                      | Not found       |
| dotnet-trace                         | Not found       |
| dotnet-dump                          | Not found       |
| perf                                 | Not found       |
| psql                                 | Not found       |
| sqlcmd                               | Not found       |
| mysql                                | Not found       |
| postgres executable                  | Not found       |
| mysqld executable                    | Not found       |
| .NET targeting packs                 | Unverified      |
| NuGet package availability           | Unverified      |
| Remote database service availability | Unverified      |

Executable discovery does not establish that no remote database service exists.

No compatible managed execution environment was established, so inherited RuntimeLab, GcLab, AsyncLab, HttpLab and EfLab validation remains outstanding.

## **12. Actual controlled performance experiments**

### **12.1 Experiment methodology**

Nine synthetic connection-lease trials were executed.

Each trial submitted 96 bounded operations with a nominal 5 ms holding delay.

| Configuration           | Capacity | Workers | Acquisition timeout | Trials |
| ----------------------- | -------- | ------- | ------------------- | ------ |
| A — matched concurrency | 4        | 4       | 50 ms               | 3      |
| B — oversubscribed      | 4        | 16      | 50 ms               | 3      |
| C — constrained pool    | 2        | 16      | 2 ms                | 3      |

Total submitted synthetic operations:

\\[ 9\times96=864 \\]

The workload validates successful operation values, counts, maximum active leases and final resource release.

### **12.2 Actual configuration A results**

Pool capacity: 4. Workers: 4.

| Trial | Completed | Timeouts | Goodput/s | Acquisition p99 |
| ----- | --------- | -------- | --------- | --------------- |
| 1     | 96        | 0        | 770.2     | 0.027 ms        |
| 2     | 96        | 0        | 766.5     | 0.125 ms        |
| 3     | 96        | 0        | 753.7     | 0.012 ms        |

All trials observed a maximum of four active leases.

The median goodput was 766.5 successful operations/s.

The theoretical nominal holding-time capacity is:

\\[ \frac{4}{0.005}=800/s \\]

The difference includes scheduling, synchronization, measurement and executor overhead.

### **12.3 Actual configuration B results**

Pool capacity: 4. Workers: 16.

| Trial | Completed | Timeouts | Goodput/s | Acquisition p99 |
| ----- | --------- | -------- | --------- | --------------- |
| 1     | 82        | 14       | 748.5     | 49.443 ms       |
| 2     | 80        | 16       | 753.7     | 47.894 ms       |
| 3     | 81        | 15       | 724.4     | 49.840 ms       |

Increasing worker concurrency fourfold did not increase the underlying resource capacity.

Instead, it introduced acquisition waiting and timeouts.

### **12.4 Actual configuration C results**

Pool capacity: 2. Workers: 16.

| Trial | Completed | Timeouts | Goodput/s | Acquisition p99 |
| ----- | --------- | -------- | --------- | --------------- |
| 1     | 9         | 87       | 286.4     | 2.261 ms        |
| 2     | 8         | 88       | 375.4     | 2.048 ms        |
| 3     | 8         | 88       | 374.5     | 2.054 ms        |

The acquisition timeout is shorter than the nominal resource holding time.

Most operations cannot acquire a lease before their waiting budget expires.

The measured acquisition times can slightly exceed the configured timeout because condition-variable wakeups and thread scheduling are not hard real-time mechanisms. The implementation also checks availability before checking the expired deadline on each iteration.

### **12.5 Actual median goodput comparison**

02505007501KA: 4 leases, 4 workersB: 4 leases, 16 workersC: 2 leases, 16 workers

### **12.6 Actual success and timeout totals**

Completed

Timed out

080160240320ABC

| Configuration | Success rate | Timeout rate |
| ------------- | ------------ | ------------ |
| A             | 100%         | 0%           |
| B             | 84.38%       | 15.63%       |
| C             | 8.68%        | 91.32%       |

Across all trials:

\\[ 556+308=864 \\]

Submitted

# **864**

Completed

# **556**

Timed out

# **308**

### **12.7 Interpretation**

The actual experiment demonstrates a general resource-management principle:

**Increasing application concurrency does not increase the capacity of a fixed-size downstream resource pool.**

When resource capacity is exhausted, additional concurrency can increase queueing, timeout rates and wasted work.

However, these measurements are from a synthetic Python lease pool. They do not establish how SqlClient, Npgsql or MySqlConnector schedules waiters.

### **12.8 Actual relational command experiments**

Six actual SQLite read experiments were executed:

- Three using `fetchall()`.
- Three using cursor iteration followed by list construction.

Both approaches retain all 40 result rows.

Therefore, this is a result-consumption API comparison, not a bounded-memory streaming comparison.

| Mode    | Trial | Execute interval | Consume interval |
| ------- | ----- | ---------------- | ---------------- |
| Buffer  | 1     | 44.616 µs        | 33.049 µs        |
| Buffer  | 2     | 11.036 µs        | 15.463 µs        |
| Buffer  | 3     | 6.730 µs         | 14.682 µs        |
| Iterate | 1     | 5.508 µs         | 15.543 µs        |
| Iterate | 2     | 5.037 µs         | 15.022 µs        |
| Iterate | 3     | 4.657 µs         | 14.782 µs        |

### **12.9 Median result-consumption comparison**

Execute interval

Consume interval

0 µs5 µs10 µs15 µs20 µsfetchallCursor iteration

Both modes returned identical independently validated results.

The consumption intervals were similar. The experiment is too small, and its execution order too limited, to establish a reliable general performance advantage.

SQLite may perform additional database execution during row consumption, so the execute and consume intervals are API timing boundaries rather than isolated engine and materialization costs.

### **12.10 Measurement accounting**

The synthetic pool records:

\\[ T\_{latency}\ge T\_{acquire}+T\_{hold} \\]

The remaining time includes release and surrounding application overhead.

The structured report contains raw per-operation samples, percentile summaries and inherited process-resource accounting.

Important boundaries:

| Measurement           | Meaning                                          |
| --------------------- | ------------------------------------------------ |
| Acquisition latency   | Worker-side acquisition interval                 |
| Holding time          | Measured work interval while lease is owned      |
| Operation latency     | Worker-side total interval                       |
| Goodput               | Successful operations divided by trial wall time |
| Maximum active leases | Observed synthetic token count                   |
| Process metrics       | Whole Python process measurements                |

Operation latency excludes time spent waiting in the executor's submission queue.

### **12.11 Actual regression evidence**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 90 tests in 10.779s

OK
```

Complete regression:

```plaintext
----------------------------------------------------------------------
Ran 100 tests in 11.698s

OK
```

| New regression test       | Verified behavior                         |
| ------------------------- | ----------------------------------------- |
| `test_bounds`             | Invalid pool capacities rejected          |
| `test_release`            | Duplicate release rejected                |
| `test_foreign`            | Foreign lease token rejected              |
| `test_timeout`            | Acquisition timeout                       |
| `test_cancel`             | Pre-cancelled acquisition                 |
| `test_cleanup`            | Exception-safe release                    |
| `test_trial`              | Capacity, checksum and latency accounting |
| `test_sql`                | Relational fixture and rollback           |
| `test_failure`            | Actual subprocess failure handling        |
| `test_subprocess_timeout` | Actual subprocess timeout handling        |

&#x20;Complete Python regression passed

**100/100**

90 inherited tests10 new tests

Evidence: Structured measurements · Inherited baseline · Complete regression · Reproduction instructions.

## **13. Observability, profiling and practical laboratories**

### **13.1 Complete diagnostic architecture**

\#chatgpt-mermaid-\_r_6qt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6qt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6qt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6qt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6qt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6qt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6qt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6qt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6qt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6qt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6qt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6qt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6qt\_ p{margin:0;}#chatgpt-mermaid-\_r_6qt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6qt\_ .label text,#chatgpt-mermaid-\_r_6qt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ .node rect,#chatgpt-mermaid-\_r_6qt\_ .node circle,#chatgpt-mermaid-\_r_6qt\_ .node ellipse,#chatgpt-mermaid-\_r_6qt\_ .node polygon,#chatgpt-mermaid-\_r_6qt\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .rough-node .label text,#chatgpt-mermaid-\_r_6qt\_ .node .label text,#chatgpt-mermaid-\_r_6qt\_ .image-shape .label,#chatgpt-mermaid-\_r_6qt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6qt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .rough-node .label,#chatgpt-mermaid-\_r_6qt\_ .node .label,#chatgpt-mermaid-\_r_6qt\_ .image-shape .label,#chatgpt-mermaid-\_r_6qt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6qt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6qt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6qt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6qt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6qt\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6qt\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6qt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6qt\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6qt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6qt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6qt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6qt\_ .icon-shape,#chatgpt-mermaid-\_r_6qt\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6qt\_ .icon-shape p,#chatgpt-mermaid-\_r_6qt\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6qt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6qt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6qt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6qt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6qt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6qt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6qt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6qt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6qt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6qt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6qt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6qt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6qt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .node rect,#chatgpt-mermaid-\_r_6qt\_ .node circle,#chatgpt-mermaid-\_r_6qt\_ .node ellipse,#chatgpt-mermaid-\_r_6qt\_ .node polygon,#chatgpt-mermaid-\_r_6qt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6qt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6qt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6qt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6qt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6qt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP request telemetryCorrelated investigationConnection acquisitionhistogramConnection holdinghistogramProvider connection countersDatabase session monitoringDatabase execution plansand waitsCLR and OS diagnosticsIdentify limiting resourceControlled remediation

### **13.2 Essential connection metrics**

| Metric                            | Diagnostic value                     |
| --------------------------------- | ------------------------------------ |
| Active logical leases             | Current application occupancy        |
| Idle physical connections         | Available reusable resources         |
| Physical connection creation rate | Churn or cold-start pressure         |
| Acquisition latency               | Pool waiting and establishment costs |
| Acquisition timeout count         | Capacity or connectivity problems    |
| Connection holding time           | Ownership duration                   |
| Command execution time            | Database and protocol processing     |
| Result consumption time           | Reader and application overhead      |
| Transaction duration              | Lock and session retention           |
| Pool key count                    | Fragmentation                        |
| Database active sessions          | Server-side demand                   |
| Validated business goodput        | Useful completed work                |

Application lease counts and server session counts are related but not necessarily identical.

### **13.3 Application-side instrumentation**

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

public static class DatabaseMetrics
{
    private static readonly Meter Meter =
        new("Banking.DataAccess");

    public static readonly Histogram<double>
        AcquireMs = Meter.CreateHistogram<double>(
            "banking.db.acquire.duration",
            unit: "ms");

    public static readonly Histogram<double>
        HoldMs = Meter.CreateHistogram<double>(
            "banking.db.hold.duration",
            unit: "ms");
}
```

Representative usage:

```csharp
await using var connection =
    new SqlConnection(connectionString);

var start = Stopwatch.GetTimestamp();

await connection.OpenAsync(ct);

var acquired = Stopwatch.GetTimestamp();

DatabaseMetrics.AcquireMs.Record(
    Stopwatch.GetElapsedTime(
        start, acquired).TotalMilliseconds);

try
{
    await ExecuteBusinessOperationAsync(
        connection, ct);
}
finally
{
    await connection.CloseAsync();

    DatabaseMetrics.HoldMs.Record(
        Stopwatch.GetElapsedTime(
            acquired).TotalMilliseconds);
}
```

A production implementation should separately record acquisition failures, cancellations, cleanup failures and command durations.

### **13.4 SQL Server session monitoring**

```sql
SELECT
    s.session_id,
    s.program_name,
    s.host_name,
    s.status,
    s.open_transaction_count,
    c.connect_time,
    c.net_transport,
    c.encrypt_option,
    r.command,
    r.wait_type,
    r.blocking_session_id
FROM sys.dm_exec_sessions AS s
LEFT JOIN sys.dm_exec_connections AS c
    ON c.session_id = s.session_id
LEFT JOIN sys.dm_exec_requests AS r
    ON r.session_id = s.session_id
WHERE s.is_user_process = 1;
```

Appropriate database permissions are required.

A sleeping database session is not automatically a leaked connection. It may represent a legitimate idle pooled connection.

### **13.5 PostgreSQL monitoring**

```sql
SELECT
    application_name,
    state,
    wait_event_type,
    wait_event,
    COUNT(*) AS sessions
FROM pg_stat_activity
WHERE backend_type = 'client backend'
GROUP BY
    application_name,
    state,
    wait_event_type,
    wait_event
ORDER BY sessions DESC;
```

Long-running transactions:

```sql
SELECT
    pid,
    application_name,
    state,
    now() - xact_start AS transaction_age,
    wait_event_type,
    wait_event
FROM pg_stat_activity
WHERE xact_start IS NOT NULL
ORDER BY transaction_age DESC;
```

Pay particular attention to `idle in transaction`.

### **13.6 MySQL monitoring**

```sql
SHOW GLOBAL STATUS LIKE 'Threads_connected';

SHOW GLOBAL STATUS LIKE 'Threads_running';

SHOW GLOBAL STATUS LIKE 'Connections';

SHOW GLOBAL STATUS LIKE 'Aborted_connects';
```

These metrics describe different aspects of connection and execution activity.

`Connections` is cumulative and should be interpreted using interval deltas when calculating rates.

### **13.7 Runtime diagnostics**

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

For compatible SqlClient versions, investigate its provider EventSource counters.

```bash
dotnet-trace collect \
  --process-id <PID> \
  --duration 00:00:30
```

Investigate:

- Thread-pool queue length.
- Thread count.
- CPU consumption.
- Allocation rate.
- GC activity.
- Blocking and continuation behavior.
- Provider-specific connection events.

These diagnostic commands were not executed in the current environment.

### **13.8 Operating-system diagnostics**

Linux examples:

```bash
ss -tanp

ss -s

pidstat -p <PID> 1

cat /proc/<PID>/status
```

macOS examples:

```bash
netstat -anv -p tcp

lsof -nP -p <PID> -i

vmmap <PID>
```

Socket counts can help investigate physical connection churn but do not directly establish logical pool occupancy.

### **13.9 Lab A — reproduce BankPerf v0.10**

```bash
unzip bankperf_v10.zip -d bankperf_v10

cd bankperf_v10

python3 -m unittest -v

python3 ado_lab.py > ado-local.json
```

### **13.10 Lab B — pool capacity sweep**

```python
from ado_lab import trial

for capacity in (1, 2, 4, 8, 16):
    result = trial(
        capacity=capacity,
        workers=16,
        n=96,
        hold=.005,
        timeout=.05
    )

    print(
        capacity,
        result["completed"],
        result["timeouts"],
        result["goodput"],
        result["wait"]["p99_ms"]
    )
```

This extended sweep was not executed during the lesson.

### **13.11 Lab C — cancellation and cleanup**

```python
import threading
from ado_lab import Pool

pool = Pool(1)

cancel = threading.Event()
cancel.set()

try:
    with pool.lease(cancel=cancel):
        raise AssertionError("unexpected acquisition")
except InterruptedError:
    print("Acquisition cancelled")

assert not pool.active
```

Pre-cancelled acquisition is covered by the actual regression suite.

Cancellation occurring during a blocked acquisition is not yet covered by a dedicated regression test.

### **13.12 Lab D — managed project validation**

On a compatible .NET development environment:

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

Build the inherited projects:

```bash
for project in RuntimeLab GcLab AsyncLab HttpLab EfLab
do
    dotnet build "$project" -c Release || exit 1
done
```

Build and run the new project:

```bash
dotnet restore AdoLab

dotnet build AdoLab -c Release

dotnet run --project AdoLab -c Release
```

The managed fixture contains 8,000 transaction amounts.

Expected checksum:

\\[ 1,004,715 \\]

This value is source-derived and has not been observed from actual AdoLab execution.

### **13.13 Lab E — remote connection-pool benchmark**

The following is a proposed SQL Server experiment, separate from the implemented package.

```csharp
public static async Task<double> MeasureOpenAsync(
    string connectionString,
    CancellationToken ct)
{
    await using var connection =
        new SqlConnection(connectionString);

    var start = Stopwatch.GetTimestamp();

    await connection.OpenAsync(ct);

    return Stopwatch.GetElapsedTime(
        start).TotalMilliseconds;
}
```

Compare equivalent connection configurations with pooling enabled and disabled.

A complete experiment should record cold versus warm conditions, repeated trials, physical connection creation evidence and actual server sessions.

Do not infer physical connection reuse solely from fast `OpenAsync()` execution.

### **13.14 Lab F — BenchmarkDotNet**

```csharp
[MemoryDiagnoser]
public class ConnectionBenchmarks
{
    private string _pooled = null!;
    private string _unpooled = null!;

    [GlobalSetup]
    public void Setup()
    {
        string original =
            Environment.GetEnvironmentVariable(
                "BANKPERF_SQL_CONNECTION")
            ?? throw new InvalidOperationException();

        _pooled = new SqlConnectionStringBuilder(
            original)
        {
            Pooling = true
        }.ConnectionString;

        _unpooled = new SqlConnectionStringBuilder(
            original)
        {
            Pooling = false
        }.ConnectionString;
    }

    [Benchmark(Baseline = true)]
    public async Task Pooled()
    {
        await using var connection =
            new SqlConnection(_pooled);

        await connection.OpenAsync();
    }

    [Benchmark]
    public async Task Unpooled()
    {
        await using var connection =
            new SqlConnection(_unpooled);

        await connection.OpenAsync();
    }
}
```

Use an isolated database test environment and explicitly bound benchmark execution.

This example is illustrative and was not compiled or executed.

## **14. Enterprise banking connection-management architecture**

### **14.1 Database capacity protection**

\#chatgpt-mermaid-\_r_6u0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6u0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6u0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6u0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6u0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6u0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6u0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6u0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6u0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6u0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6u0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6u0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6u0\_ p{margin:0;}#chatgpt-mermaid-\_r_6u0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6u0\_ .label text,#chatgpt-mermaid-\_r_6u0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ .node rect,#chatgpt-mermaid-\_r_6u0\_ .node circle,#chatgpt-mermaid-\_r_6u0\_ .node ellipse,#chatgpt-mermaid-\_r_6u0\_ .node polygon,#chatgpt-mermaid-\_r_6u0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .rough-node .label text,#chatgpt-mermaid-\_r_6u0\_ .node .label text,#chatgpt-mermaid-\_r_6u0\_ .image-shape .label,#chatgpt-mermaid-\_r_6u0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6u0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .rough-node .label,#chatgpt-mermaid-\_r_6u0\_ .node .label,#chatgpt-mermaid-\_r_6u0\_ .image-shape .label,#chatgpt-mermaid-\_r_6u0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6u0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6u0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6u0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6u0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6u0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6u0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6u0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6u0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6u0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6u0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6u0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6u0\_ .icon-shape,#chatgpt-mermaid-\_r_6u0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6u0\_ .icon-shape p,#chatgpt-mermaid-\_r_6u0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6u0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6u0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6u0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6u0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6u0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6u0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6u0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6u0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6u0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6u0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6u0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6u0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6u0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6u0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6u0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6u0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .node rect,#chatgpt-mermaid-\_r_6u0\_ .node circle,#chatgpt-mermaid-\_r_6u0\_ .node ellipse,#chatgpt-mermaid-\_r_6u0\_ .node polygon,#chatgpt-mermaid-\_r_6u0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6u0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6u0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6u0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6u0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6u0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment API requestsRate limiterBounded admission queueDatabase concurrency limiterConnection poolPayment transactionLedger and account tablesOperation receipt and outboxCommitRelease connectionReturn response

The connection pool is one component of a larger admission-control system.

It should not be the only overload-protection mechanism.

### **14.2 Aggregate connection budgeting**

Illustrative database budget:

| Workload                             | Connection allocation |
| ------------------------------------ | --------------------- |
| Payment processing                   | 160                   |
| Account queries                      | 80                    |
| Settlement                           | 40                    |
| Reconciliation                       | 30                    |
| Reporting                            | 40                    |
| Administrative and recovery headroom | 50                    |
| Total                                | 400                   |

Payments

**160**

Account queries

**80**

Settlement

**40**

Reconciliation

**30**

Reporting

**40**

Recovery headroom

**50**

These are illustrative allocations, not validated database capacity recommendations.

If the payment service has eight instances:

\\[ C\_{instance}=\frac{160}{8}=20 \\]

Autoscaling the application to 16 instances without changing the per-instance budget would double its potential connection demand.

### **14.3 Payment API pool exhaustion**

Consider an illustrative incident:

| Metric                       | Normal  | Incident |
| ---------------------------- | ------- | -------- |
| Request rate                 | 2,000/s | 2,000/s  |
| Mean connection holding time | 20 ms   | 200 ms   |
| Offered connection demand    | 40      | 400      |
| Pool capacity                | 100     | 100      |
| Offered utilization          | 40%     | 400%     |

The request rate has not increased.

The downstream resource holding time increased tenfold.

Possible causes include blocking, execution-plan regression, slow result consumption or external calls inside transactions.

Increasing pool capacity without identifying the cause can worsen database contention.

### **14.4 Connection leak patterns**

| Pattern                                    | Consequence                      |
| ------------------------------------------ | -------------------------------- |
| Missing disposal                           | Lease remains occupied           |
| Reader returned without ownership contract | Connection retained unexpectedly |
| Exception before cleanup                   | Resource leakage                 |
| Unfinished transaction                     | Locks and session state retained |
| Slow asynchronous enumeration              | Extended connection occupancy    |
| Background task captures scoped context    | Incorrect resource lifetime      |
| External call inside transaction           | Unnecessary database retention   |

### **14.5 Retry amplification**

If each failed operation is retried up to three additional times:

\\[ Attempts\_{max}=4N \\]

For 5,000 original operations/s:

\\[ Attempts\_{max}=20000/s \\]

Retries can amplify pool waiting and database saturation.

Use bounded retry budgets, backoff, jitter, admission control and financial idempotency.

### **14.6 Failover connection storm**

\#chatgpt-mermaid-\_r_6uk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6uk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6uk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6uk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6uk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6uk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6uk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6uk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6uk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6uk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6uk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6uk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6uk\_ p{margin:0;}#chatgpt-mermaid-\_r_6uk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6uk\_ .label text,#chatgpt-mermaid-\_r_6uk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ .node rect,#chatgpt-mermaid-\_r_6uk\_ .node circle,#chatgpt-mermaid-\_r_6uk\_ .node ellipse,#chatgpt-mermaid-\_r_6uk\_ .node polygon,#chatgpt-mermaid-\_r_6uk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .rough-node .label text,#chatgpt-mermaid-\_r_6uk\_ .node .label text,#chatgpt-mermaid-\_r_6uk\_ .image-shape .label,#chatgpt-mermaid-\_r_6uk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6uk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .rough-node .label,#chatgpt-mermaid-\_r_6uk\_ .node .label,#chatgpt-mermaid-\_r_6uk\_ .image-shape .label,#chatgpt-mermaid-\_r_6uk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6uk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6uk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6uk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6uk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6uk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6uk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6uk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6uk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6uk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6uk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6uk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6uk\_ .icon-shape,#chatgpt-mermaid-\_r_6uk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6uk\_ .icon-shape p,#chatgpt-mermaid-\_r_6uk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6uk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6uk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6uk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6uk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6uk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6uk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6uk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6uk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6uk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6uk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6uk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6uk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .node rect,#chatgpt-mermaid-\_r_6uk\_ .node circle,#chatgpt-mermaid-\_r_6uk\_ .node ellipse,#chatgpt-mermaid-\_r_6uk\_ .node polygon,#chatgpt-mermaid-\_r_6uk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6uk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6uk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6uk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6uk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6uk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database failoverExisting connections failApplication retriesNew connection attemptsAuthentication and TLSdemandDatabase recovery pressureMore timeouts

Controls include gradual traffic recovery, bounded connection creation, retry coordination and explicit resolution of unknown transaction outcomes.

### **14.7 Settlement batch ownership**

A settlement worker should avoid holding one connection while performing unrelated lengthy processing.

A bounded architecture:

\#chatgpt-mermaid-\_r_6ur\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6ur\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ur\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ur\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6ur\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6ur\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6ur\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6ur\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6ur\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6ur\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ur\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ur\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6ur\_ p{margin:0;}#chatgpt-mermaid-\_r_6ur\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6ur\_ .label text,#chatgpt-mermaid-\_r_6ur\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ .node rect,#chatgpt-mermaid-\_r_6ur\_ .node circle,#chatgpt-mermaid-\_r_6ur\_ .node ellipse,#chatgpt-mermaid-\_r_6ur\_ .node polygon,#chatgpt-mermaid-\_r_6ur\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .rough-node .label text,#chatgpt-mermaid-\_r_6ur\_ .node .label text,#chatgpt-mermaid-\_r_6ur\_ .image-shape .label,#chatgpt-mermaid-\_r_6ur\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6ur\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .rough-node .label,#chatgpt-mermaid-\_r_6ur\_ .node .label,#chatgpt-mermaid-\_r_6ur\_ .image-shape .label,#chatgpt-mermaid-\_r_6ur\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6ur\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6ur\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ur\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ur\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6ur\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6ur\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ur\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ur\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6ur\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6ur\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6ur\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6ur\_ .icon-shape,#chatgpt-mermaid-\_r_6ur\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6ur\_ .icon-shape p,#chatgpt-mermaid-\_r_6ur\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6ur\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6ur\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6ur\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6ur\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6ur\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6ur\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ur\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ur\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6ur\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6ur\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6ur\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6ur\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .node rect,#chatgpt-mermaid-\_r_6ur\_ .node circle,#chatgpt-mermaid-\_r_6ur\_ .node ellipse,#chatgpt-mermaid-\_r_6ur\_ .node polygon,#chatgpt-mermaid-\_r_6ur\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6ur\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6ur\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6ur\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6ur\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6ur\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read next checkpointAcquire connectionRead bounded batchRelease connectionValidate and prepare resultsAcquire write connectionBegin transactionPersist effects andcheckpointCommitRelease connectionContinue or reconcile

Separating read and write phases requires an explicit consistency strategy. Data read earlier may become stale before the write transaction begins.

### **14.8 Financial correctness constraints**

Performance optimizations must preserve:

| Invariant                     | Required protection                     |
| ----------------------------- | --------------------------------------- |
| No duplicate payment effects  | Durable operation identity              |
| Debit and credit conservation | Atomic ledger transaction               |
| Currency correctness          | Explicit currency and numeric contracts |
| Nonnegative available balance | Correct conditional updates             |
| Auditability                  | Durable receipts and postings           |
| Unknown commit resolution     | Authoritative operation lookup          |
| Batch restart correctness     | Atomic checkpoint ownership             |

Connection pooling improves resource reuse. It does not provide these business guarantees.

## **15. Production runbooks, engineering decisions and technical debt**

### **15.1 Runbook — connection-pool exhaustion**

| Step | Investigation                                            |
| ---- | -------------------------------------------------------- |
| 1    | Identify affected application instance and pool key      |
| 2    | Measure connection acquisition latency and timeouts      |
| 3    | Measure connection holding-time distribution             |
| 4    | Inspect active transactions and readers                  |
| 5    | Correlate database sessions, waits and blocking          |
| 6    | Inspect SQL execution-plan regressions                   |
| 7    | Inspect thread-pool starvation and application CPU       |
| 8    | Identify retry amplification or connection fragmentation |
| 9    | Apply bounded admission or workload isolation            |
| 10   | Validate recovery and financial correctness              |

### **15.2 Diagnostic decision tree**

\#chatgpt-mermaid-\_r_6us\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6us\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6us\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6us\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6us\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6us\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6us\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6us\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6us\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6us\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6us\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6us\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6us\_ p{margin:0;}#chatgpt-mermaid-\_r_6us\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6us\_ .label text,#chatgpt-mermaid-\_r_6us\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ .node rect,#chatgpt-mermaid-\_r_6us\_ .node circle,#chatgpt-mermaid-\_r_6us\_ .node ellipse,#chatgpt-mermaid-\_r_6us\_ .node polygon,#chatgpt-mermaid-\_r_6us\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .rough-node .label text,#chatgpt-mermaid-\_r_6us\_ .node .label text,#chatgpt-mermaid-\_r_6us\_ .image-shape .label,#chatgpt-mermaid-\_r_6us\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6us\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .rough-node .label,#chatgpt-mermaid-\_r_6us\_ .node .label,#chatgpt-mermaid-\_r_6us\_ .image-shape .label,#chatgpt-mermaid-\_r_6us\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6us\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6us\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6us\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6us\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6us\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6us\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6us\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6us\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6us\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6us\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6us\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6us\_ .icon-shape,#chatgpt-mermaid-\_r_6us\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6us\_ .icon-shape p,#chatgpt-mermaid-\_r_6us\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6us\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6us\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6us\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6us\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6us\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6us\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6us\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6us\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6us\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6us\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6us\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6us\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6us\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6us\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6us\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6us\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .node rect,#chatgpt-mermaid-\_r_6us\_ .node circle,#chatgpt-mermaid-\_r_6us\_ .node ellipse,#chatgpt-mermaid-\_r_6us\_ .node polygon,#chatgpt-mermaid-\_r_6us\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6us\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6us\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6us\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6us\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6us\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}High database acquisitionlatencyPool at capacity?Investigate DNS TCP TLSauthenticationHolding time increased?Database execution slow?Inspect plans waits andblockingInspect readers transactionsand external callsInspect arrival rate andconcurrencyInspect retries and poolfragmentationControlled remediationNoYesYesYesNoNo

### **15.3 Runbook — suspected connection leak**

| Evidence                                          | Investigation                   |
| ------------------------------------------------- | ------------------------------- |
| Active leases rise without corresponding releases | Application ownership           |
| Database sessions remain idle                     | Distinguish idle pool from leak |
| Open transactions accumulate                      | Transaction disposal            |
| Readers remain active                             | Enumeration ownership           |
| Managed heap retains connection objects           | GC root investigation           |
| Failures correlate with cancellation              | Cleanup paths                   |

Avoid clearing pools or restarting applications before preserving sufficient diagnostic evidence, unless immediate mitigation requires it.

### **15.4 Engineering decision matrix**

| Requirement                        | Candidate design                | Trade-off                       |
| ---------------------------------- | ------------------------------- | ------------------------------- |
| Frequent short database operations | Connection pooling              | Session reset and capacity      |
| Large read result                  | Sequential access               | Extended lease duration         |
| Small bounded read result          | DTO buffering                   | Application memory              |
| High-volume writes                 | Batch or bulk operations        | Transaction and recovery design |
| Hot query path                     | Prepared parameterized command  | Session-specific preparation    |
| Overloaded database                | Admission control               | Rejected or delayed requests    |
| Independent concurrent operations  | Separate bounded leases         | More connection demand          |
| Financial transaction              | Explicit transaction ownership  | Longer lease duration           |
| Unknown commit outcome             | Durable receipt lookup          | Additional resolution operation |
| Long-running settlement            | Bounded checkpointed batches    | Snapshot consistency            |
| Failover                           | Controlled retries and recovery | Temporary reduced throughput    |

### **15.5 Architecture decision records**

Continuing from ADR-PERF-141:

| ADR          | Decision                                           |
| ------------ | -------------------------------------------------- |
| ADR-PERF-142 | Extend the actual BankPerf v0.9 archive            |
| ADR-PERF-143 | Preserve all 67 inherited files                    |
| ADR-PERF-144 | Execute inherited baseline before implementation   |
| ADR-PERF-145 | Use a bounded synthetic lease model                |
| ADR-PERF-146 | Represent leases with unique active tokens         |
| ADR-PERF-147 | Reject duplicate and foreign-token release         |
| ADR-PERF-148 | Use condition-variable waiting                     |
| ADR-PERF-149 | Provide exception-safe lease cleanup               |
| ADR-PERF-150 | Record raw acquisition and holding intervals       |
| ADR-PERF-151 | Separate successful goodput from timeouts          |
| ADR-PERF-152 | Reuse the actual inherited relational fixture      |
| ADR-PERF-153 | Validate complete ordered query results            |
| ADR-PERF-154 | Validate transaction rollback and inherited audit  |
| ADR-PERF-155 | Retain the .NET 8 educational target               |
| ADR-PERF-156 | Separate synthetic, embedded and managed evidence  |
| ADR-PERF-157 | Preserve unresolved managed validation limitations |

### **15.6 Risk register**

| Risk                             | Severity | Control                                  |
| -------------------------------- | -------- | ---------------------------------------- |
| Duplicate financial transactions | Critical | Durable idempotency                      |
| Unknown commit outcome           | Critical | Authoritative receipt resolution         |
| Transaction leak                 | Critical | Explicit transaction ownership           |
| Database overload                | High     | Admission and aggregate capacity budgets |
| Pool exhaustion                  | High     | Holding-time reduction                   |
| Connection storm                 | High     | Controlled reconnection                  |
| Retry amplification              | High     | Bounded retry policy                     |
| Session-state leakage            | High     | Provider reset verification              |
| Incorrect parameter types        | High     | Explicit schema-aligned binding          |
| Unverified managed code          | High     | Actual compilation and validation        |
| Misleading synthetic benchmarks  | High     | Explicit evidence boundaries             |

### **15.7 Technical debt**

Continuing from PERF-TD270:

| ID         | Outstanding capability                                  |
| ---------- | ------------------------------------------------------- |
| PERF-TD271 | Resolve inherited managed project compilation           |
| PERF-TD272 | Compile and execute AdoLab                              |
| PERF-TD273 | Independently enumerate targeting packs                 |
| PERF-TD274 | Verify NuGet package restoration                        |
| PERF-TD275 | Implement managed build and execution orchestration     |
| PERF-TD276 | Parse and independently validate managed result records |
| PERF-TD277 | Add actual SQL Server provider integration              |
| PERF-TD278 | Add actual PostgreSQL provider integration              |
| PERF-TD279 | Add actual MySQL provider integration                   |
| PERF-TD280 | Measure physical connection creation                    |
| PERF-TD281 | Measure warm pooled connection acquisition              |
| PERF-TD282 | Measure actual provider pool saturation                 |
| PERF-TD283 | Measure provider connection reset                       |
| PERF-TD284 | Add strict acquisition deadline semantics               |
| PERF-TD285 | Add FIFO or explicit fairness experiments               |
| PERF-TD286 | Add bounded waiter admission                            |
| PERF-TD287 | Add cancellation-during-wait regression                 |
| PERF-TD288 | Add cancellation race-condition tests                   |
| PERF-TD289 | Add independent managed DTO validation                  |
| PERF-TD290 | Add managed command batching experiments                |
| PERF-TD291 | Add managed sequential large-object experiments         |
| PERF-TD292 | Add true bounded-memory streaming comparison            |
| PERF-TD293 | Add managed transaction cancellation                    |
| PERF-TD294 | Add durable commit experiments                          |
| PERF-TD295 | Add unknown commit outcome injection                    |
| PERF-TD296 | Add executor queue-delay accounting                     |
| PERF-TD297 | Add managed provider process-resource metrics           |
| PERF-TD298 | Add actual protocol tracing                             |
| PERF-TD299 | Add warm-up and randomized experiment order             |
| PERF-TD300 | Add statistical performance regression gates            |
| PERF-TD301 | Add upstream provider source inspection                 |

### **15.8 Explicit implementation limitations**

The requested inherited-package extension and complete Python regression testing were achieved. The full managed ADO.NET and remote provider laboratory was not.

| Area                  | Actual limitation                                                           |
| --------------------- | --------------------------------------------------------------------------- |
| .NET environment      | No discoverable dotnet executable                                           |
| Managed compilation   | Six managed projects remain unverified                                      |
| Managed measurements  | None obtained                                                               |
| Managed orchestration | New Python report detects availability but does not build or execute AdoLab |
| Managed project       | Reader, scalar, parameterized insertion and rollback source only            |
| Managed pooling       | Not implemented as an actual provider benchmark                             |
| Remote database       | No remote database connection established                                   |
| Synthetic pool        | Unique tokens rather than physical connections                              |
| Pool fairness         | No FIFO guarantee                                                           |
| Acquisition deadline  | Availability may win after nominal deadline expiry                          |
| Cancellation          | Polled; pre-cancellation tested                                             |
| Waiting queue         | Benchmark submission bounded, but pool itself has no waiter-count limit     |
| Latency               | Excludes executor submission queue                                          |
| SQLite comparison     | Both result-consumption modes retain all rows                               |
| Financial fixture     | Synthetic, not authoritative banking ledger                                 |
| Source investigation  | Representative targets, no inspected upstream commit                        |
| Statistical evidence  | Three trials per configuration                                              |

I selected the pool capacities, worker counts, holding delays, timeouts and SQLite workload sizes for the controlled experiments. These are educational configurations, not production sizing recommendations.

BankPerf v0.10 is therefore a tested synthetic resource-management and embedded relational laboratory with a limited, unverified managed ADO.NET source project.

## **16. References, engineering summary and next milestone**

### **16.1 Technical references**

| Topic                    | Reference                                                                                                                                            |
| ------------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| ADO.NET                  | [Microsoft ADO.NET documentation](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/?utm_source=chatgpt.com)                            |
| SQL Server pooling       | [SQL Server connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling?utm_source=chatgpt.com) |
| SqlClient source         | [dotnet/SqlClient](https://github.com/dotnet/SqlClient?utm_source=chatgpt.com)                                                                       |
| SQL Server protocol      | [MS-TDS specification](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-tds/?utm_source=chatgpt.com)                                 |
| Npgsql                   | [Npgsql documentation](https://www.npgsql.org/doc/?utm_source=chatgpt.com)                                                                           |
| PostgreSQL protocol      | [Frontend/backend protocol](https://www.postgresql.org/docs/current/protocol.html?utm_source=chatgpt.com)                                            |
| MySQL provider           | [MySqlConnector documentation](https://mysqlconnector.net/?utm_source=chatgpt.com)                                                                   |
| SQLite async limitations | [Microsoft.Data.Sqlite asynchronous limitations](https://learn.microsoft.com/en-us/dotnet/standard/data/sqlite/async?utm_source=chatgpt.com)         |
| .NET diagnostics         | [.NET diagnostic tools](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                                           |
| Benchmarking             | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                               |

These references are provided for further investigation and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                         | Implication                     |
| ------------------------------------------------- | ------------------------------- |
| Logical connection is not physical connection     | Understand provider pooling     |
| Pool capacity is not database capacity            | Protect downstream resources    |
| Holding time determines occupancy                 | Release resources promptly      |
| Async does not eliminate resource demand          | Bound outstanding I/O           |
| More workers do not create more database capacity | Avoid oversubscription          |
| Parameterization is not preparation               | Measure separately              |
| Preparation is not batching                       | Understand protocol exchanges   |
| Streaming can retain connections                  | Control reader lifetime         |
| Cancellation does not prove rollback              | Resolve financial outcomes      |
| Pooling is provider-specific                      | Verify implementation contracts |
| SQLite is not a remote database                   | Preserve measurement boundaries |
| Synthetic leases are not ADO.NET connections      | Avoid unsupported conclusions   |

### **16.3 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance Engineering

10 tests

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

**BankPerf v0.9**

Lesson 67 — EF Core Performance Engineering

90 tests

**BankPerf v0.10**

Lesson 68 — ADO.NET & Connection Pooling

100 tests

**BankPerf v0.11 — Next**

Redis Performance Engineering

Python regression coverage. Managed validation remains outstanding for Lessons 63–68. The original v0.1 count is 10 tests, correcting the earlier progression table.

### **16.4 Remaining Phase 05 roadmap**

| Lesson | Topic                              | BankPerf |
| ------ | ---------------------------------- | -------- |
| 69     | Redis Performance Engineering      | v0.11    |
| 70     | Messaging Performance Engineering  | v0.12    |
| 71     | API & Microservices Performance    | v0.13    |
| 72     | Container & Kubernetes Performance | v0.14    |
| 73     | Distributed Tracing & Profiling    | v0.15    |
| 74     | End-to-End Performance Capstone    | v1.0     |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **65.38%**

68 of 104 lessons

Phase 05 coverage

# **62.50%**

10 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

10/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

36 lessons remaining. Curriculum coverage does not represent independently assessed mastery.

# **Next lesson — Lesson 69: Redis Performance Engineering**

Lesson 69 will connect database access, distributed caching, networking, memory management, asynchronous execution and enterprise application performance.

We will revisit the distributed caching architecture from Lesson 56, but focus on Redis implementation internals, performance measurement and production troubleshooting.

### **Proposed BankPerf v0.11 architecture**

\#chatgpt-mermaid-\_r_72h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_72h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_72h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_72h\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_72h\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_72h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_72h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_72h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_72h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_72h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_72h\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_72h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_72h\_ p{margin:0;}#chatgpt-mermaid-\_r_72h\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_72h\_ .label text,#chatgpt-mermaid-\_r_72h\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ .node rect,#chatgpt-mermaid-\_r_72h\_ .node circle,#chatgpt-mermaid-\_r_72h\_ .node ellipse,#chatgpt-mermaid-\_r_72h\_ .node polygon,#chatgpt-mermaid-\_r_72h\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .rough-node .label text,#chatgpt-mermaid-\_r_72h\_ .node .label text,#chatgpt-mermaid-\_r_72h\_ .image-shape .label,#chatgpt-mermaid-\_r_72h\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_72h\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .rough-node .label,#chatgpt-mermaid-\_r_72h\_ .node .label,#chatgpt-mermaid-\_r_72h\_ .image-shape .label,#chatgpt-mermaid-\_r_72h\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_72h\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_72h\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_72h\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_72h\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_72h\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_72h\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_72h\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_72h\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_72h\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_72h\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_72h\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_72h\_ .icon-shape,#chatgpt-mermaid-\_r_72h\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_72h\_ .icon-shape p,#chatgpt-mermaid-\_r_72h\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_72h\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_72h\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_72h\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_72h\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_72h\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_72h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_72h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_72h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_72h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_72h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72h\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_72h\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_72h\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_72h\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_72h\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .node rect,#chatgpt-mermaid-\_r_72h\_ .node circle,#chatgpt-mermaid-\_r_72h\_ .node ellipse,#chatgpt-mermaid-\_r_72h\_ .node polygon,#chatgpt-mermaid-\_r_72h\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_72h\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_72h\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_72h\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_72h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_72h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core applicationRedis clientConnection multiplexerRESP protocolRedis event loopCommand executionData structuresMemory allocatorExpiration and evictionPersistence and replicationLatency and throughputmetrics

### **Complete Lesson 69 prompt**

Start Lesson 69 — Redis Performance Engineering.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Redis architecture, event-loop internals, command execution, I/O multiplexing, networking threads, main-thread execution, RESP2, RESP3, request parsing, response encoding, client buffers, connection management, pipelining, multiplexing, batching, transactions, Lua scripting, Redis Functions and atomic command semantics.

Include Redis internal data structures, SDS strings, dictionaries, incremental rehashing, listpacks, quicklists, intsets, sorted sets, skiplists, streams, probabilistic structures, memory encoding transitions, jemalloc, allocation overhead, fragmentation, active defragmentation, memory amplification, RSS, used_memory, allocator metrics and version-dependent implementation details.

Include expiration, passive and active expiration, TTL, eviction policies, approximate LRU and LFU, maxmemory, cache admission, hot keys, big keys, cache penetration, cache breakdown, cache stampedes, cache avalanche, negative caching, TTL jitter, single-flight loading and stale-data management.

Include RDB snapshots, AOF persistence, AOF rewrite, fsync, fork, copy-on-write memory, replication, replication backlog, partial resynchronization, full resynchronization, Sentinel, Redis Cluster, hash slots, MOVED and ASK redirection, resharding, replica reads, failover and durability limitations.

Include StackExchange.Redis, ConnectionMultiplexer, IDatabase, asynchronous command execution, timeout diagnostics, outstanding operations, head-of-line blocking, connection reuse, serialization, cancellation limitations, client-side queueing and reconnect behavior.

Include mathematical models for command service demand, event-loop utilization, Little's Law, queueing, pipelining throughput, network round trips, cache hit ratio, backend load reduction, memory footprint, fragmentation, expiration rates, eviction rates, replication bandwidth, persistence overhead and tail latency.

Correlate Redis behavior with Lessons 56 and 59–68, including distributed cache correctness, operating-system scheduling, CPU caches, networking, CLR allocation, garbage collection, asynchronous execution, ASP.NET Core, EF Core and database connection-pool protection.

Compare Redis with Memcached, in-process .NET caches, database buffer pools and distributed key-value stores where technically relevant. Distinguish caching from authoritative financial persistence.

Implement BankPerf v0.10 to v0.11 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–68. Detect actual .NET SDK, runtime, targeting packs, Redis server, redis-cli, compatible Redis alternatives, Python Redis clients and diagnostic capabilities.

Where a compatible local Redis server is available, execute bounded actual Redis experiments covering GET, SET, MGET, pipelining, payload-size variation, connection reuse, concurrency, expiration, memory usage and eviction where safe.

Use an isolated disposable Redis instance. Do not run destructive commands or change configuration on an existing production or shared Redis server.

Where feasible, implement an independent bounded RESP client and validate protocol framing, fragmented responses, error responses, integer responses, bulk strings, arrays, null values and pipelined response ordering.

Implement a reproducible C# StackExchange.Redis laboratory covering connection multiplexer reuse, asynchronous operations, pipelining, bounded concurrency, serialization, timeout handling and deterministic result validation.

Where Redis or .NET execution is unavailable, provide reproducible source and explicitly distinguish actual protocol tests, synthetic cache models and unavailable Redis or managed measurements.

Measure validated operations, checksums, elapsed time, throughput, latency percentiles, command counts, payload sizes, connection counts where independently verified, cache hits, misses, expirations, evictions, available Redis INFO metrics, process resources and managed allocation where supported.

Use bounded workloads, deterministic fixtures, independent correctness checks, explicit timeouts, cancellation-safe ownership and structured failure reporting. Do not fabricate Redis server measurements, managed allocation or physical connection statistics.

Implement meaningful regression tests covering protocol framing, fragmented responses, invalid input, bounds, checksum validation, timeout handling, cache correctness, expiration, eviction where supported, unavailable-runtime handling and inherited compatibility.

Execute the complete inherited and new regression suite.

Include representative Redis source-code investigation, event-loop diagrams, command execution diagrams, memory layout diagrams, dictionary rehashing diagrams, persistence and replication sequences, RESP examples, C# implementations, Python implementations, redis-benchmark, redis-cli INFO, SLOWLOG, LATENCY DOCTOR, MEMORY USAGE, MEMORY STATS, client diagnostics and operating-system diagnostics.

Include enterprise banking scenarios for account-summary caching, reference data, payment idempotency, rate limiting, distributed locks and fencing, session caching, fraud-feature caching, hot accounts, cache invalidation, database pool protection, sensitive-data retention, failover and financial correctness.

Include controlled laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankPerf v0.11 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 69 — Redis Performance Engineering&#x20;

**Lesson 68 completed at the curriculum level.** BankPerf v0.10 preserves all 67 inherited files, passes all 100 Python regression tests, records nine synthetic connection-pool trials covering 864 operations and includes six actual SQLite read experiments with transaction rollback validation.

Actual ADO.NET provider pooling, managed execution and remote database performance measurements remain outstanding.
