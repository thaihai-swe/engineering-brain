# **Lesson 67 — EF Core Performance Engineering**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Entity Framework Core sits at the intersection of application performance and database performance. It translates application-level expressions into relational operations, manages entity lifetimes, coordinates database commands and provides abstractions for transaction processing.

In this lesson, we connect our database engineering knowledge from Lessons 01–32 with the application and runtime engineering principles from Lessons 59–66.

The fundamental engineering principle is:

**EF Core performance is not simply the speed of an ORM. It is the combined efficiency of query translation, database execution, network communication, entity materialization, memory management and transaction ownership.**

## **1. EF Core fundamentals and architecture**

### **1.1 Object-relational mapping**

An object-relational mapper bridges two different computational models.

| Object-oriented application | Relational database      |
| --------------------------- | ------------------------ |
| Class                       | Table mapping            |
| Object instance             | Row representation       |
| Property                    | Column mapping           |
| Object reference            | Relationship             |
| Object identity             | Primary key              |
| Object collection           | Related rows             |
| LINQ expression             | Potential SQL expression |
| Object state modification   | INSERT, UPDATE or DELETE |

These are conceptual mappings, not strict one-to-one relationships. An entity can span multiple tables, and a table can participate in multiple entity mappings.

### **1.2 Complete EF Core architecture**

\#chatgpt-mermaid-\_r_54u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_54u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_54u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_54u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_54u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_54u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_54u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_54u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_54u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_54u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_54u\_ p{margin:0;}#chatgpt-mermaid-\_r_54u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_54u\_ .label text,#chatgpt-mermaid-\_r_54u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ .node rect,#chatgpt-mermaid-\_r_54u\_ .node circle,#chatgpt-mermaid-\_r_54u\_ .node ellipse,#chatgpt-mermaid-\_r_54u\_ .node polygon,#chatgpt-mermaid-\_r_54u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .rough-node .label text,#chatgpt-mermaid-\_r_54u\_ .node .label text,#chatgpt-mermaid-\_r_54u\_ .image-shape .label,#chatgpt-mermaid-\_r_54u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_54u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .rough-node .label,#chatgpt-mermaid-\_r_54u\_ .node .label,#chatgpt-mermaid-\_r_54u\_ .image-shape .label,#chatgpt-mermaid-\_r_54u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_54u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_54u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_54u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_54u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_54u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_54u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_54u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_54u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_54u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_54u\_ .icon-shape,#chatgpt-mermaid-\_r_54u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_54u\_ .icon-shape p,#chatgpt-mermaid-\_r_54u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_54u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_54u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_54u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_54u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_54u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_54u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_54u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_54u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_54u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_54u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_54u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_54u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_54u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_54u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .node rect,#chatgpt-mermaid-\_r_54u\_ .node circle,#chatgpt-mermaid-\_r_54u\_ .node ellipse,#chatgpt-mermaid-\_r_54u\_ .node polygon,#chatgpt-mermaid-\_r_54u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_54u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_54u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_54u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_54u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_54u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core endpointApplication serviceDbContextLINQ expression treeQuery compilerProvider-specific translationRelational commandADO.NET providerDatabase execution engineData readerMaterializer / ShaperIdentity resolution andtrackingApplication resultHTTP serialization

Every layer can contribute to performance problems.

A query that executes in 5 ms inside SQL Server may still require 100 ms at the application boundary because of connection acquisition, network transfer, materialization, tracking, serialization or scheduling delays.

### **1.3 EF Core versus a database engine**

EF Core does not replace the database optimizer.

There are two distinct optimization boundaries:

| EF Core                             | Database engine                             |
| ----------------------------------- | ------------------------------------------- |
| Translates LINQ expressions         | Parses and binds SQL                        |
| Builds relational query expressions | Estimates cardinality                       |
| Generates SQL                       | Enumerates physical execution plans         |
| Caches query compilation artifacts  | Caches plans where supported                |
| Materializes application results    | Executes scans, seeks, joins and aggregates |
| Tracks entity changes               | Manages locks, MVCC, WAL and durability     |

An efficient LINQ expression can generate inefficient SQL. Efficient SQL can also receive an inefficient execution plan.

Performance engineering requires examining both boundaries.

### **1.4 Banking domain model**

We will use accounts, transactions and ledger entries as the representative data model.

\#chatgpt-mermaid-\_r_555\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_555\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_555\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_555\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_555\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_555\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_555\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_555\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_555\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_555\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_555\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_555\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_555\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_555\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_555\_ p{margin:0;}#chatgpt-mermaid-\_r_555\_ .entityBox{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_555\_ .relationshipLabelBox{fill:rgb(48, 48, 48);opacity:0.7;background-color:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_555\_ .relationshipLabelBox rect{opacity:0.5;}#chatgpt-mermaid-\_r_555\_ .labelBkg{background-color:rgba(48, 48, 48, 0.5);}#chatgpt-mermaid-\_r_555\_ .edgeLabel{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_555\_ .edgeLabel .label rect{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_555\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_555\_ .edgeLabel .label{fill:rgb(31, 78, 148);font-size:14px;}#chatgpt-mermaid-\_r_555\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_555\_ .edge-pattern-dashed{stroke-dasharray:8,8;}#chatgpt-mermaid-\_r_555\_ .node rect,#chatgpt-mermaid-\_r_555\_ .node circle,#chatgpt-mermaid-\_r_555\_ .node ellipse,#chatgpt-mermaid-\_r_555\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_555\_ .relationshipLine{stroke:rgb(175, 175, 175);stroke-width:1px;fill:none;}#chatgpt-mermaid-\_r_555\_ .marker{fill:none!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_555\_ [data-look=neo].labelBkg{background-color:rgba(48, 48, 48, 0.5);}#chatgpt-mermaid-\_r_555\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_555\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_555\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_555\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_555\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_555\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_555\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_555\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_555\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CUSTOMERlongCustomerIdPKstringNameACCOUNTlongAccountIdPKlongCustomerIdFKstringCurrencylongBalanceMinorTRANSACTIONlongTransactionIdPKlongAccountIdFKlongAmountMinordatetimeCreatedAtLEDGER_ENTRYlongEntryIdPKlongTransactionIdFKlongAccountIdFKlongSignedAmountMinorACCOUNT_ALERTlongAlertIdPKlongAccountIdFKstringAlertTypeownsrecordscontainsreceivesgenerates

The complete conceptual domain is broader than the bounded laboratory fixture.

### **1.5 DbContext**

`DbContext` provides a session-like abstraction for interacting with the database.

```csharp
public sealed class BankingContext : DbContext
{
    public BankingContext(
        DbContextOptions<BankingContext> options)
        : base(options)
    {
    }

    public DbSet<Account> Accounts => Set<Account>();

    public DbSet<BankTransaction> Transactions
        => Set<BankTransaction>();

    public DbSet<LedgerEntry> LedgerEntries
        => Set<LedgerEntry>();
}
```

A context coordinates query execution, entity tracking, change detection, persistence and database connection access.

**DbContext is not thread-safe.** Never execute multiple concurrent database operations using the same context instance.

### **1.6 Dependency injection and context lifetime**

```csharp
builder.Services.AddDbContext<BankingContext>(
    options => options.UseSqlServer(connectionString));
```

The default scoped lifetime is suitable for many HTTP request-oriented applications.

\#chatgpt-mermaid-\_r_562\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_562\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_562\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_562\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_562\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_562\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_562\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_562\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_562\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_562\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_562\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_562\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_562\_ p{margin:0;}#chatgpt-mermaid-\_r_562\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_562\_ .label text,#chatgpt-mermaid-\_r_562\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ .node rect,#chatgpt-mermaid-\_r_562\_ .node circle,#chatgpt-mermaid-\_r_562\_ .node ellipse,#chatgpt-mermaid-\_r_562\_ .node polygon,#chatgpt-mermaid-\_r_562\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .rough-node .label text,#chatgpt-mermaid-\_r_562\_ .node .label text,#chatgpt-mermaid-\_r_562\_ .image-shape .label,#chatgpt-mermaid-\_r_562\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_562\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .rough-node .label,#chatgpt-mermaid-\_r_562\_ .node .label,#chatgpt-mermaid-\_r_562\_ .image-shape .label,#chatgpt-mermaid-\_r_562\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_562\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_562\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_562\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_562\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_562\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_562\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_562\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_562\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_562\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_562\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_562\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_562\_ .icon-shape,#chatgpt-mermaid-\_r_562\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_562\_ .icon-shape p,#chatgpt-mermaid-\_r_562\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_562\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_562\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_562\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_562\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_562\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_562\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_562\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_562\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_562\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_562\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_562\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_562\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_562\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_562\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_562\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_562\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_562\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .node rect,#chatgpt-mermaid-\_r_562\_ .node circle,#chatgpt-mermaid-\_r_562\_ .node ellipse,#chatgpt-mermaid-\_r_562\_ .node polygon,#chatgpt-mermaid-\_r_562\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_562\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_562\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_562\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_562\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_562\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP requestRequest DI scopeDbContextExecute queriesTrack changesSaveChangesAsyncDispose request scope

A context lifetime is not necessarily identical to a database connection lifetime or transaction lifetime.

EF Core normally opens and closes connections as required unless the application explicitly manages an open connection or transaction.

### **1.7 DbContext pooling**

```csharp
builder.Services.AddDbContextPool<BankingContext>(
    options => options.UseSqlServer(connectionString),
    poolSize: 128);
```

Context pooling allows previously used context instances to be reset and reused.

Context pooling and database connection pooling are independent mechanisms.

| Context pooling                            | Connection pooling                        |
| ------------------------------------------ | ----------------------------------------- |
| Reuses ORM context instances               | Reuses physical database connections      |
| Reduces context initialization overhead    | Reduces connection establishment overhead |
| Managed by EF Core                         | Generally managed by the ADO.NET provider |
| Does not limit active database connections | May impose a connection-pool capacity     |

A context pool size is a retention limit, not a database concurrency limiter.

Pooled contexts require special care with tenant-specific state, manually opened connections and custom mutable fields.

### **1.8 Model caching and compiled models**

EF Core builds metadata describing entity types, relationships, keys, property mappings, converters and provider annotations.

Model construction can contribute substantially to cold-start latency in large applications.

Compiled models can reduce model initialization costs:

```bash
dotnet ef dbcontext optimize \
  --context BankingContext \
  --output-dir CompiledModels
```

Compiled models, compiled queries and database execution plans are three different optimization mechanisms.

## **2. Mathematical foundations of ORM performance**

### **2.1 End-to-end data-access latency**

The total latency of an EF Core operation can be decomposed into:

\\[ T\_{EF}=T\_{context}+T\_{compile}+T\_{pool} +T\_{network}+T\_{DB}+T\_{materialize}+T\_{track} \\]

Where:

| Component              | Meaning                                   |
| ---------------------- | ----------------------------------------- |
| \\(T\_{context}\\)     | Context initialization                    |
| \\(T\_{compile}\\)     | Query lookup, compilation and translation |
| \\(T\_{pool}\\)        | Connection acquisition                    |
| \\(T\_{network}\\)     | Command and result transfer               |
| \\(T\_{DB}\\)          | Database execution                        |
| \\(T\_{materialize}\\) | Construction of application results       |
| \\(T\_{track}\\)       | Identity resolution and change tracking   |

These intervals can overlap in streaming implementations, so the equation is a simplified sequential model.

Consider the following illustrative query:

Context initialization

0.5 ms

Query compilation

1.5 ms

Connection acquisition

8 ms

Network communication

4 ms

Database execution

15 ms

Materialization

6 ms

Change tracking

5 ms

Total modeled latency

# **40 ms**

Illustrative latency decomposition, not measured EF Core results.

Optimizing database execution alone would not eliminate the remaining 25 ms.

### **2.2 Query round-trip amplification**

For a parent query followed by one child query per parent:

\\[ Q=1+N \\]

If each parent requires \\(K\\) additional queries:

\\[ Q=1+NK \\]

For 200 accounts, each requiring a transaction-history query and a balance-detail query:

\\[ Q=1+200(2)=401 \\]

With an average database round-trip latency of 2 ms:

\\[ T\_{roundtrip}\approx401\times2=802ms \\]

This excludes database computation, materialization and connection acquisition.

### **2.3 Cartesian explosion**

Suppose an account has:

- 100 transactions.
- 20 alerts.
- 5 associated documents.

Loading all three sibling collections through one joined query can produce:

\\[ R=100\times20\times5=10000 \\]

The logical object graph contains only:

\\[ 1+100+20+5=126 \\]

The result-set amplification relative to logical object count is approximately:

\\[ A=\frac{10000}{126}=79.37 \\]

Identity resolution may eliminate duplicate entity instances, but it cannot undo database execution and network transfer that have already occurred.

### **2.4 Interactive ORM amplification model**

### **ORM query amplification calculator**

Parent entities

**100**

Children per parent

**20**

Sibling collection size

**10**

Database round-trip latency

**2 ms**

Assumed average result-row size

**256 bytes**

N+1 commands, two collections

# **201**

Sequential round-trip overhead

# **402 ms**

Single joined result rows

# **20,000**

Conceptual split-query rows

# **3,100**

Joined query

4.88 MiB

Split query

0.76 MiB

Illustrative model assuming uniform nonempty collections, equal result-row widths and sequential round trips. Actual generated SQL and row widths vary.

### **2.5 Change-tracker memory model**

A simplified memory model is:

\\[ M\_{tracking}=N(M_e+M_s+M_i+M_r) \\]

Where:

- \\(M_e\\): entity object memory.
- \\(M_s\\): state and original-value snapshots.
- \\(M_i\\): identity-map overhead.
- \\(M_r\\): relationship bookkeeping.

For 100,000 entities, assuming 256 bytes of entity memory and 192 bytes of tracking-related overhead:

\\[ M=100000(256+192) \\]

\\[ M\approx42.72\ MiB \\]

This is a model, not an actual EF Core object-size measurement. Actual memory consumption depends on property types, references, collections, runtime architecture and tracking strategy.

### **2.6 Connection occupancy**

Applying Little's Law:

\\[ L=\lambda W \\]

At 5,000 database operations/s with a mean connection holding time of 20 ms:

\\[ L=5000\times0.020=100 \\]

If streaming or application processing increases connection holding time to 100 ms:

\\[ L=500 \\]

The database workload may remain logically identical while connection demand increases fivefold.

### **2.7 Batch execution model**

For \\(N\\) modification statements and an effective batch size \\(B\\):

\\[ Q\_{batch}\approx\left\lceil\frac{N}{B}\right\rceil \\]

For 10,000 updates:

| Effective batch size | Modeled command batches |
| -------------------- | ----------------------- |
| 1                    | 10,000                  |
| 10                   | 1,000                   |
| 42                   | 239                     |
| 100                  | 100                     |
| 500                  | 20                      |

Provider capabilities, generated-value retrieval, parameter limits, dependencies and transaction boundaries can change actual batching behavior.

A batch of 42 UPDATE statements is not equivalent to one set-based UPDATE statement.

## **3. LINQ, expression trees and query compilation**

### **3.1 IEnumerable versus IQueryable**

`IEnumerable<T>` represents an enumerable sequence.

`IQueryable<T>` exposes an expression and a query provider that can interpret that expression.

```csharp
IQueryable<Account> query = db.Accounts
    .Where(a => a.BalanceMinor > 100000);
```

At this point, the query has generally not been executed.

```csharp
List<Account> accounts =
    await query.ToListAsync(cancellationToken);
```

Enumeration triggers execution.

### **3.2 Client-side filtering anti-pattern**

```csharp
var accounts = await db.Accounts.ToListAsync(ct);

var result = accounts
    .Where(a => a.BalanceMinor > 100000)
    .ToList();
```

This retrieves all account rows before filtering.

Preferred:

```csharp
var result = await db.Accounts
    .Where(a => a.BalanceMinor > 100000)
    .ToListAsync(ct);
```

Representative SQL:

```sql
SELECT AccountId, Currency, BalanceMinor
FROM Accounts
WHERE BalanceMinor > 100000;
```

The second version allows the database to apply predicates and potentially use appropriate indexes.

### **3.3 Expression-tree representation**

```csharp
Expression<Func<Account, bool>> predicate =
    account => account.BalanceMinor > 100000;
```

Conceptual expression tree:

Unlike an ordinary compiled delegate, an expression tree exposes the structure of the operation.

EF Core can inspect that structure and translate supported expressions into SQL.

### **3.4 Expression visitors**

A simplified expression visitor:

```csharp
using System.Linq.Expressions;

public sealed class InspectionVisitor
    : ExpressionVisitor
{
    protected override Expression VisitBinary(
        BinaryExpression node)
    {
        Console.WriteLine(node.NodeType);

        return base.VisitBinary(node);
    }

    protected override Expression VisitMember(
        MemberExpression node)
    {
        Console.WriteLine(node.Member.Name);

        return base.VisitMember(node);
    }
}
```

This is an educational example of expression traversal, not EF Core's actual translation implementation.

### **3.5 Query compilation pipeline**

\#chatgpt-mermaid-\_r_5ce\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ce\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ce\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ce\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5ce\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ce\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ce\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ce\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ce\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ce\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ce\_ p{margin:0;}#chatgpt-mermaid-\_r_5ce\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5ce\_ .label text,#chatgpt-mermaid-\_r_5ce\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .node rect,#chatgpt-mermaid-\_r_5ce\_ .node circle,#chatgpt-mermaid-\_r_5ce\_ .node ellipse,#chatgpt-mermaid-\_r_5ce\_ .node polygon,#chatgpt-mermaid-\_r_5ce\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .rough-node .label text,#chatgpt-mermaid-\_r_5ce\_ .node .label text,#chatgpt-mermaid-\_r_5ce\_ .image-shape .label,#chatgpt-mermaid-\_r_5ce\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5ce\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .rough-node .label,#chatgpt-mermaid-\_r_5ce\_ .node .label,#chatgpt-mermaid-\_r_5ce\_ .image-shape .label,#chatgpt-mermaid-\_r_5ce\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5ce\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5ce\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ce\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5ce\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5ce\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5ce\_ .icon-shape,#chatgpt-mermaid-\_r_5ce\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5ce\_ .icon-shape p,#chatgpt-mermaid-\_r_5ce\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5ce\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5ce\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ce\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5ce\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5ce\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5ce\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5ce\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5ce\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .node rect,#chatgpt-mermaid-\_r_5ce\_ .node circle,#chatgpt-mermaid-\_r_5ce\_ .node ellipse,#chatgpt-mermaid-\_r_5ce\_ .node polygon,#chatgpt-mermaid-\_r_5ce\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5ce\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5ce\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5ce\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}LINQ expressionParameter extractionCompiled query cache hit?Reuse execution delegateQuery preprocessingQueryable methodtranslationRelational query optimizationShaper and commandgenerationExecute relational commandMaterialize resultYesNo

The exact ordering and component boundaries depend on the EF Core release and provider.

### **3.6 Parameterization**

```csharp
long threshold = request.MinimumBalance;

var accounts = await db.Accounts
    .Where(a => a.BalanceMinor >= threshold)
    .ToListAsync(ct);
```

Representative SQL Server translation:

```sql
SELECT [a].[AccountId],
       [a].[BalanceMinor]
FROM [Accounts] AS [a]
WHERE [a].[BalanceMinor] >= @__threshold_0;
```

Parameterization can improve query-shape reuse and reduce unnecessary database plan-cache fragmentation.

It does not eliminate parameter sensitivity or guarantee a good execution plan.

### **3.7 Dynamic expression-tree anti-pattern**

When dynamically constructing expression trees, embedding a different constant into each expression can produce distinct query shapes.

Conceptual example:

```csharp
Expression.Constant(userSuppliedValue);
```

Prefer parameterized expression shapes when constructing frequently executed dynamic queries.

This connects directly to Lesson 10 — Plan Caching, Parameter Sensitivity and Adaptive Query Processing.

### **3.8 EF Core query cache versus database plan cache**

| Cache                          | Cached artifact                       |
| ------------------------------ | ------------------------------------- |
| EF Core model cache            | Entity and relational metadata        |
| EF Core query cache            | Compiled query execution artifacts    |
| Provider statement preparation | Provider-specific command state       |
| Database plan cache            | Database execution plan               |
| Application cache              | Previously retrieved application data |

These caches operate independently.

### **3.9 Compiled queries**

```csharp
private static readonly
    Func<BankingContext, long, IAsyncEnumerable<AccountDto>>
    AccountLookup =
        EF.CompileAsyncQuery(
            (BankingContext db, long id) =>
                db.Accounts
                    .AsNoTracking()
                    .Where(a => a.AccountId == id)
                    .Select(a => new AccountDto(
                        a.AccountId,
                        a.BalanceMinor)));
```

Usage:

```csharp
await foreach (
    var account in AccountLookup(db, accountId)
        .WithCancellation(ct))
{
    Console.WriteLine(account.BalanceMinor);
}
```

Compiled queries can bypass portions of ordinary query-cache lookup and compilation processing.

They are particularly relevant for frequently executed, stable query shapes.

They do not make the database's SQL execution inherently faster.

### **3.10 Client versus server evaluation**

Modern EF Core generally rejects unsupported translations outside permitted client-side evaluation locations, such as parts of the top-level projection.

Explicitly crossing into client execution is possible:

```csharp
var query = db.Accounts
    .Where(a => a.Currency == "SGD")
    .AsEnumerable()
    .Where(a => CustomBusinessFunction(a));
```

Everything after `AsEnumerable()` uses LINQ-to-Objects semantics.

That boundary must be deliberate because it can move computation and data transfer into the application tier.

## **4. Entity materialization and change-tracker internals**

### **4.1 Materialization pipeline**

\#chatgpt-mermaid-\_r_5dj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5dj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5dj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5dj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5dj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5dj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5dj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5dj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5dj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5dj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5dj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5dj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5dj\_ p{margin:0;}#chatgpt-mermaid-\_r_5dj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5dj\_ .label text,#chatgpt-mermaid-\_r_5dj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ .node rect,#chatgpt-mermaid-\_r_5dj\_ .node circle,#chatgpt-mermaid-\_r_5dj\_ .node ellipse,#chatgpt-mermaid-\_r_5dj\_ .node polygon,#chatgpt-mermaid-\_r_5dj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .rough-node .label text,#chatgpt-mermaid-\_r_5dj\_ .node .label text,#chatgpt-mermaid-\_r_5dj\_ .image-shape .label,#chatgpt-mermaid-\_r_5dj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5dj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .rough-node .label,#chatgpt-mermaid-\_r_5dj\_ .node .label,#chatgpt-mermaid-\_r_5dj\_ .image-shape .label,#chatgpt-mermaid-\_r_5dj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5dj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5dj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5dj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5dj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5dj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5dj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5dj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5dj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5dj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5dj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5dj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5dj\_ .icon-shape,#chatgpt-mermaid-\_r_5dj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5dj\_ .icon-shape p,#chatgpt-mermaid-\_r_5dj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5dj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5dj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5dj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5dj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5dj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5dj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5dj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5dj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5dj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5dj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5dj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5dj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .node rect,#chatgpt-mermaid-\_r_5dj\_ .node circle,#chatgpt-mermaid-\_r_5dj\_ .node ellipse,#chatgpt-mermaid-\_r_5dj\_ .node polygon,#chatgpt-mermaid-\_r_5dj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5dj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5dj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5dj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5dj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5dj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}DbDataReaderRead column valuesConvert provider valuesConstruct entity or DTOTracking behaviorState managerTemporary identity mapReturn resultRelationship fixupTrackingIdentity resolution onlyNo tracking

Materialization may involve type conversion, null handling, constructors, property assignment and identity resolution.

### **4.2 Entity states**

| State     | Persistence behavior     |
| --------- | ------------------------ |
| Detached  | Not tracked              |
| Added     | INSERT                   |
| Unchanged | No modification required |
| Modified  | UPDATE                   |
| Deleted   | DELETE                   |

After successful persistence with normal acceptance behavior, added and modified entities generally become unchanged, while deleted entities become detached.

### **4.3 Identity map**

Suppose the database returns three rows referring to Account 1001.

A tracking query generally resolves the same entity key to the same tracked instance.

**Without identity resolution**

**With identity resolution**

Identity resolution introduces lookup overhead but can avoid repeated object construction.

Consequently, no-tracking queries are not guaranteed to use less memory in every query shape.

### **4.4 Tracking modes**

```csharp
var tracked = await db.Accounts
    .ToListAsync(ct);

var untracked = await db.Accounts
    .AsNoTracking()
    .ToListAsync(ct);

var resolved = await db.Accounts
    .AsNoTrackingWithIdentityResolution()
    .ToListAsync(ct);
```

| Mode                               | Identity resolution | Context change tracking |
| ---------------------------------- | ------------------- | ----------------------- |
| Tracking                           | Yes                 | Yes                     |
| AsNoTracking                       | Normally no         | No                      |
| AsNoTrackingWithIdentityResolution | Yes                 | No                      |

The third mode uses temporary tracking infrastructure for identity resolution without attaching the results to the application's context.

### **4.5 Original-value snapshots**

Consider:

```csharp
var account = await db.Accounts
    .SingleAsync(a => a.AccountId == 1001, ct);

account.BalanceMinor += 5000;
```

Conceptual state:

| Property     | Original value | Current value |
| ------------ | -------------- | ------------- |
| AccountId    | 1001           | 1001          |
| BalanceMinor | 100,000        | 105,000       |
| Currency     | SGD            | SGD           |

EF Core can compare original and current values to identify modifications.

Snapshot tracking is a common strategy, but notification-based tracking and other configurations can alter change-detection behavior.

### **4.6 DetectChanges**

A simplified change-detection cost model is:

\\[ T\_{detect}\propto N\times P \\]

Where \\(N\\) is the number of tracked entities and \\(P\\) represents properties inspected per entity.

Relationship processing and other metadata can introduce additional costs.

Repeatedly invoking operations that trigger full change detection while a context grows can produce substantial cumulative overhead.

For example:

\\[ 1+2+\cdots+N=\frac{N(N+1)}2 \\]

This illustrates how repeated full scans can produce quadratic cumulative work.

It does not mean every EF Core `Add` operation invokes full change detection.

### **4.7 Disabling automatic change detection**

```csharp
bool previous =
    db.ChangeTracker.AutoDetectChangesEnabled;

try
{
    db.ChangeTracker.AutoDetectChangesEnabled = false;

    foreach (var account in accounts)
    {
        account.Status = "Reviewed";
    }

    db.ChangeTracker.DetectChanges();

    await db.SaveChangesAsync(ct);
}
finally
{
    db.ChangeTracker.AutoDetectChangesEnabled = previous;
}
```

Only use this optimization after profiling demonstrates that change detection is a meaningful bottleneck.

Incorrect usage can cause modifications to be missed.

### **4.8 Relationship fixup**

When tracked entities are loaded, EF Core can synchronize navigation properties and foreign-key relationships.

This means that a tracking query's object graph can depend on entities already present in the context.

A filtered Include may therefore contain previously tracked related entities that do not satisfy the new filter.

For isolated read models, a fresh context or no-tracking query is often more predictable.

## **5. Navigation loading, projections and query amplification**

### **5.1 Eager loading**

```csharp
var accounts = await db.Accounts
    .Include(a => a.Transactions)
    .ToListAsync(ct);
```

Representative SQL:

```sql
SELECT a.AccountId,
       a.BalanceMinor,
       t.TransactionId,
       t.AmountMinor
FROM Accounts AS a
LEFT JOIN Transactions AS t
    ON t.AccountId = a.AccountId
ORDER BY a.AccountId;
```

The database returns relational rows, and EF Core reconstructs the object graph.

### **5.2 Explicit loading**

```csharp
var account = await db.Accounts
    .SingleAsync(a => a.AccountId == id, ct);

await db.Entry(account)
    .Collection(a => a.Transactions)
    .LoadAsync(ct);
```

Explicit loading makes the additional database operation visible in application code.

It can still create N+1 behavior when used inside loops.

### **5.3 Lazy loading**

Lazy loading retrieves related data when a navigation property is accessed, where configured.

```csharp
foreach (var account in accounts)
{
    Console.WriteLine(account.Transactions.Count);
}
```

This innocent-looking loop can trigger additional SQL commands.

Lazy loading is particularly risky in serialization paths because a serializer may traverse navigation properties.

### **5.4 N+1 execution trace**

DatabaseEF CoreApplicationDatabaseEF CoreApplication#chatgpt-mermaid-\_r_5ev\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ev\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ev\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ev\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5ev\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ev\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ev\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ev\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ev\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ev\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ev\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ev\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ev\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ev\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ev\_ p{margin:0;}#chatgpt-mermaid-\_r_5ev\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_5ev\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5ev\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ev\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5ev\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5ev\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5ev\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5ev\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ev\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5ev\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5ev\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5ev\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_5ev\_ .labelText,#chatgpt-mermaid-\_r_5ev\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5ev\_ .loopText,#chatgpt-mermaid-\_r_5ev\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5ev\_ .sectionTitle,#chatgpt-mermaid-\_r_5ev\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5ev\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_5ev\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5ev\_ .noteText,#chatgpt-mermaid-\_r_5ev\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5ev\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5ev\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5ev\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5ev\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5ev\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5ev\_ .actor-man circle,#chatgpt-mermaid-\_r_5ev\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_5ev\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5ev\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ev\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ev\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ev\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}loop[Each account]Load accountsSELECT Accounts200 accountsLoad transactionsSELECT Transactions WHERE AccountId = ?Related transactions

Total commands: 201.

### **5.5 Projection**

Instead of materializing full entities:

```csharp
var result = await db.Accounts
    .AsNoTracking()
    .Select(a => new AccountSummary(
        a.AccountId,
        a.Currency,
        a.BalanceMinor,
        a.Transactions.Count()))
    .ToListAsync(ct);
```

Representative SQL:

```sql
SELECT a.AccountId,
       a.Currency,
       a.BalanceMinor,
       (
           SELECT COUNT(*)
           FROM Transactions AS t
           WHERE t.AccountId = a.AccountId
       ) AS TransactionCount
FROM Accounts AS a;
```

This avoids transferring complete transaction collections when only counts are required.

The database still needs an efficient strategy for computing those counts.

### **5.6 DTO projection versus entity projection**

```csharp
public sealed record AccountSummary(
    long AccountId,
    string Currency,
    long BalanceMinor,
    int TransactionCount);
```

Pure scalar or DTO projections generally avoid entity tracking when no entity instances are returned.

However:

```csharp
.Select(a => new
{
    Account = a,
    Count = a.Transactions.Count()
})
```

The embedded `Account` entity can still be tracked under the default tracking behavior.

### **5.7 Filtered Include**

```csharp
var accounts = await db.Accounts
    .AsNoTracking()
    .Include(a => a.Transactions
        .OrderByDescending(t => t.TransactionId)
        .Take(10))
    .ToListAsync(ct);
```

Filtered Include can reduce collection size.

Provider translation may use window functions, correlated queries or other relational constructs.

Inspect the generated SQL rather than assuming a particular execution plan.

### **5.8 Single versus split queries**

```csharp
var single = await db.Accounts
    .Include(a => a.Transactions)
    .Include(a => a.Alerts)
    .AsSingleQuery()
    .ToListAsync(ct);
```

```csharp
var split = await db.Accounts
    .Include(a => a.Transactions)
    .Include(a => a.Alerts)
    .AsSplitQuery()
    .ToListAsync(ct);
```

Split queries trade reduced join duplication for additional commands, possible buffering and consistency considerations.

Separate SQL statements may observe different database states unless suitable transaction isolation is used.

### **5.9 Cartesian explosion versus nested relationships**

Sibling collections:

```csharp
.Include(a => a.Transactions)
.Include(a => a.Alerts)
```

Nested relationships:

```csharp
.Include(a => a.Transactions)
.ThenInclude(t => t.LedgerEntries)
```

These produce different relational shapes.

The classic sibling-collection cross product is not the same as ordinary parent-child-grandchild expansion.

## **6. Pagination, streaming and database execution plans**

### **6.1 Offset pagination**

```csharp
var page = await db.Transactions
    .AsNoTracking()
    .OrderBy(t => t.TransactionId)
    .Skip(100000)
    .Take(100)
    .ToListAsync(ct);
```

Representative PostgreSQL or SQLite SQL:

```sql
SELECT *
FROM Transactions
ORDER BY TransactionId
LIMIT 100 OFFSET 100000;
```

The database may need to traverse many preceding rows before returning the requested page.

### **6.2 Keyset pagination**

```csharp
var page = await db.Transactions
    .AsNoTracking()
    .Where(t => t.TransactionId > lastId)
    .OrderBy(t => t.TransactionId)
    .Take(100)
    .ToListAsync(ct);
```

Representative SQL:

```sql
SELECT *
FROM Transactions
WHERE TransactionId > @lastId
ORDER BY TransactionId
LIMIT 100;
```

With an appropriate B-tree index, the conceptual complexity can improve from:

\\[ O(offset+pageSize) \\]

to approximately:

\\[ O(\log N+pageSize) \\]

Actual cost depends on the index, predicates, visibility rules and physical execution plan.

### **6.3 Composite keyset pagination**

For a transaction history ordered by timestamp and transaction ID:

```csharp
var page = await db.Transactions
    .Where(t =>
        t.CreatedAt > lastTimestamp ||
        (t.CreatedAt == lastTimestamp &&
         t.TransactionId > lastId))
    .OrderBy(t => t.CreatedAt)
    .ThenBy(t => t.TransactionId)
    .Take(100)
    .ToListAsync(ct);
```

Recommended candidate index:

```sql
CREATE INDEX IX_Transactions_CreatedAt_Id
ON Transactions(CreatedAt, TransactionId);
```

Ordering must be deterministic and unique.

Keyset pagination does not automatically provide a stable snapshot when concurrent writes modify the underlying data.

### **6.4 Buffering**

```csharp
var transactions = await db.Transactions
    .AsNoTracking()
    .ToListAsync(ct);
```

The application retains the result collection in memory.

For \\(N\\) results of average materialized size \\(M\\):

\\[ Memory\approx NM \\]

### **6.5 Streaming**

```csharp
await foreach (
    var transaction in db.Transactions
        .AsNoTracking()
        .AsAsyncEnumerable()
        .WithCancellation(ct))
{
    await ProcessAsync(transaction, ct);
}
```

Streaming can reduce application-level buffering, but it may hold the data reader and connection for the duration of enumeration.

EF Core and providers can also perform internal buffering under certain query and retry configurations.

### **6.6 Streaming and connection ownership**

DatabaseEF CoreApplicationDatabaseEF CoreApplication#chatgpt-mermaid-\_r_5hr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5hr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5hr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5hr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5hr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5hr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5hr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5hr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5hr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5hr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5hr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5hr\_ p{margin:0;}#chatgpt-mermaid-\_r_5hr\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_5hr\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5hr\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hr\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5hr\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5hr\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5hr\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5hr\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5hr\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5hr\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5hr\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5hr\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_5hr\_ .labelText,#chatgpt-mermaid-\_r_5hr\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5hr\_ .loopText,#chatgpt-mermaid-\_r_5hr\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5hr\_ .sectionTitle,#chatgpt-mermaid-\_r_5hr\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5hr\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_5hr\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5hr\_ .noteText,#chatgpt-mermaid-\_r_5hr\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5hr\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5hr\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5hr\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5hr\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5hr\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5hr\_ .actor-man circle,#chatgpt-mermaid-\_r_5hr\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_5hr\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5hr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5hr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5hr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5hr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5hr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5hr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}loop[Each result]Begin enumerationOpen connection and executeRowMaterialized objectProcess objectDispose enumeratorRelease reader and connection

Performing slow external network calls inside this enumeration can unnecessarily extend connection occupancy.

### **6.7 Execution-plan correlation**

An EF Core query such as:

```csharp
db.Transactions
    .Where(t => t.AccountId == accountId)
    .OrderBy(t => t.TransactionId)
```

can benefit from:

```sql
CREATE INDEX IX_Transactions_AccountId_Id
ON Transactions(AccountId, TransactionId);
```

| Engine     | Representative desirable access |
| ---------- | ------------------------------- |
| SQL Server | Index Seek                      |
| PostgreSQL | Index Scan or Index Only Scan   |
| MySQL      | Indexed ref or range access     |
| SQLite     | SEARCH using index              |

These are potential access paths, not guaranteed outcomes.

The optimizer may choose a scan when selectivity, statistics, table size or other costs favor it.

## **7. SaveChanges, batching and transaction processing**

### **7.1 SaveChanges architecture**

\#chatgpt-mermaid-\_r_5ic\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ic\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ic\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ic\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5ic\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ic\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ic\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ic\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ic\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ic\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ic\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ic\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ic\_ p{margin:0;}#chatgpt-mermaid-\_r_5ic\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5ic\_ .label text,#chatgpt-mermaid-\_r_5ic\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ .node rect,#chatgpt-mermaid-\_r_5ic\_ .node circle,#chatgpt-mermaid-\_r_5ic\_ .node ellipse,#chatgpt-mermaid-\_r_5ic\_ .node polygon,#chatgpt-mermaid-\_r_5ic\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .rough-node .label text,#chatgpt-mermaid-\_r_5ic\_ .node .label text,#chatgpt-mermaid-\_r_5ic\_ .image-shape .label,#chatgpt-mermaid-\_r_5ic\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5ic\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .rough-node .label,#chatgpt-mermaid-\_r_5ic\_ .node .label,#chatgpt-mermaid-\_r_5ic\_ .image-shape .label,#chatgpt-mermaid-\_r_5ic\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5ic\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5ic\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ic\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ic\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5ic\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5ic\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ic\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ic\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5ic\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5ic\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ic\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5ic\_ .icon-shape,#chatgpt-mermaid-\_r_5ic\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5ic\_ .icon-shape p,#chatgpt-mermaid-\_r_5ic\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5ic\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5ic\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ic\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5ic\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5ic\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ic\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ic\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ic\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ic\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ic\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ic\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ic\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5ic\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5ic\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5ic\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5ic\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .node rect,#chatgpt-mermaid-\_r_5ic\_ .node circle,#chatgpt-mermaid-\_r_5ic\_ .node ellipse,#chatgpt-mermaid-\_r_5ic\_ .node polygon,#chatgpt-mermaid-\_r_5ic\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ic\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5ic\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5ic\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5ic\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ic\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Tracked entitiesDetect changesDetermine modified entriesBuild modificationcommandsOrder dependent operationsCreate command batchesExecute in databasetransactionRead generated valuesAccept changes

This is a representative relational-provider execution model.

### **7.2 Tracked updates**

```csharp
var accounts = await db.Accounts
    .Where(a => a.Status == "PendingReview")
    .ToListAsync(ct);

foreach (var account in accounts)
{
    account.Status = "Reviewed";
}

await db.SaveChangesAsync(ct);
```

This requires entity retrieval, materialization, tracking, modification detection and SQL generation.

### **7.3 Set-based updates**

```csharp
int affected = await db.Accounts
    .Where(a => a.Status == "PendingReview")
    .ExecuteUpdateAsync(
        setters => setters.SetProperty(
            a => a.Status,
            "Reviewed"),
        ct);
```

Representative SQL:

```sql
UPDATE Accounts
SET Status = 'Reviewed'
WHERE Status = 'PendingReview';
```

Set-based updates avoid materializing the affected entities.

### **7.4 SaveChanges versus ExecuteUpdate**

| Dimension                      | SaveChanges                       | ExecuteUpdate                      |
| ------------------------------ | --------------------------------- | ---------------------------------- |
| Entity materialization         | Often required                    | Not required                       |
| Change tracker                 | Integrated                        | Bypassed                           |
| Execution                      | Deferred until SaveChanges        | Immediate                          |
| Concurrency tokens             | Integrated when configured        | Must be handled explicitly         |
| Multiple operations            | Can share SaveChanges transaction | Explicit transaction may be needed |
| Tracked object synchronization | Normal tracking behavior          | Existing objects may become stale  |

Do not mix set-based updates with stale tracked entities without carefully controlling state.

### **7.5 Set-based deletion**

```csharp
int removed = await db.AuditStaging
    .Where(x => x.ExpiresAt < cutoff)
    .ExecuteDeleteAsync(ct);
```

This translates to a set-based deletion where supported.

For financial records, retention requirements and audit controls must take precedence over deletion performance.

### **7.6 Batching**

```csharp
options.UseSqlServer(
    connectionString,
    sql => sql.MaxBatchSize(42));
```

Batching reduces the number of database command exchanges.

It does not necessarily reduce the number of individual SQL modification statements executed by the database.

The commonly discussed SQL Server batch-size value of 42 is provider-specific, not a universal optimum.

### **7.7 Transactions**

```csharp
await using var tx =
    await db.Database.BeginTransactionAsync(ct);

try
{
    await ApplyDebitAsync(db, ct);

    await ApplyCreditAsync(db, ct);

    await db.SaveChangesAsync(ct);

    await tx.CommitAsync(ct);
}
catch
{
    // Rollback is best effort; a commit failure
    // may represent an unknown outcome.
    await tx.RollbackAsync(CancellationToken.None);
    throw;
}
```

This illustrates transaction ownership. Production code must preserve the original failure, bound cleanup and distinguish pre-commit failures from uncertain commit outcomes.

A transaction is not a substitute for business invariants.

### **7.8 Savepoints**

\#chatgpt-mermaid-\_r_5jh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5jh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5jh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5jh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5jh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5jh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5jh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5jh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5jh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5jh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5jh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5jh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5jh\_ p{margin:0;}#chatgpt-mermaid-\_r_5jh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5jh\_ .label text,#chatgpt-mermaid-\_r_5jh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ .node rect,#chatgpt-mermaid-\_r_5jh\_ .node circle,#chatgpt-mermaid-\_r_5jh\_ .node ellipse,#chatgpt-mermaid-\_r_5jh\_ .node polygon,#chatgpt-mermaid-\_r_5jh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .rough-node .label text,#chatgpt-mermaid-\_r_5jh\_ .node .label text,#chatgpt-mermaid-\_r_5jh\_ .image-shape .label,#chatgpt-mermaid-\_r_5jh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5jh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .rough-node .label,#chatgpt-mermaid-\_r_5jh\_ .node .label,#chatgpt-mermaid-\_r_5jh\_ .image-shape .label,#chatgpt-mermaid-\_r_5jh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5jh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5jh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5jh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5jh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5jh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5jh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5jh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5jh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5jh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5jh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5jh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5jh\_ .icon-shape,#chatgpt-mermaid-\_r_5jh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5jh\_ .icon-shape p,#chatgpt-mermaid-\_r_5jh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5jh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5jh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5jh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5jh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5jh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5jh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5jh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5jh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5jh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5jh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5jh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5jh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5jh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .node rect,#chatgpt-mermaid-\_r_5jh\_ .node circle,#chatgpt-mermaid-\_r_5jh\_ .node ellipse,#chatgpt-mermaid-\_r_5jh\_ .node polygon,#chatgpt-mermaid-\_r_5jh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5jh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5jh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5jh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5jh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5jh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin transactionOperation ASavepointOperation BSuccess?CommitRollback to savepointYesNo

When a transaction is already active, EF Core can create savepoints around SaveChanges where supported.

Provider limitations matter. For example, SQL Server MARS configuration can affect EF Core savepoint behavior.

### **7.9 Optimistic concurrency**

SQL Server entity configuration:

```csharp
public sealed class Account
{
    public long AccountId { get; set; }

    public long BalanceMinor { get; set; }

    [Timestamp]
    public byte[] Version { get; set; } = [];
}
```

Representative SQL:

```sql
UPDATE Accounts
SET BalanceMinor = @newBalance
WHERE AccountId = @id
  AND Version = @originalVersion;
```

If no row matches the original version, EF Core can raise `DbUpdateConcurrencyException`.

SQL Server `rowversion` is not a timestamp and is not a portable database-generated concurrency mechanism.

Other providers require their own supported concurrency-token strategy.

### **7.10 Atomic conditional updates**

For a debit operation, an atomic database predicate can help enforce a nonnegative balance:

```csharp
int affected = await db.Accounts
    .Where(a =>
        a.AccountId == accountId &&
        a.BalanceMinor >= amount)
    .ExecuteUpdateAsync(
        s => s.SetProperty(
            a => a.BalanceMinor,
            a => a.BalanceMinor - amount),
        ct);

if (affected != 1)
{
    throw new InsufficientFundsException();
}
```

Validate that `amount` is positive and within supported arithmetic bounds before execution.

This protects one conditional balance update. A complete transfer still requires corresponding credit, ledger postings, idempotency and atomic transaction ownership.

### **7.11 Retry execution strategies**

```csharp
options.UseSqlServer(
    connectionString,
    sql => sql.EnableRetryOnFailure());
```

Transient-failure retries can improve reliability but may repeat operations.

A transaction controlled by application code may need to be executed as a unit through the provider's execution strategy.

For financial writes, unknown commit outcomes must be resolved using durable operation identifiers rather than blind retries.

## **8. Runtime, allocation and asynchronous performance**

### **8.1 Materialization and CPU caches**

Materializing a large entity graph can create many independently allocated objects.

**Entity object graph**

References, object headers and potentially scattered memory.

**Compact value representation**

Potentially better locality when stored in contiguous value arrays.

This connects to Lesson 61 — CPU & Memory Performance.

A projection into a DTO class still creates managed objects. It does not automatically produce contiguous value storage.

### **8.2 GC pressure**

Suppose each request allocates 80 KiB through entity materialization and tracking.

At 4,000 requests/s:

\\[ A=4000\times80\ KiB =312.5\ MiB/s \\]

If a narrower projection reduces allocation to 20 KiB:

\\[ A=78.125\ MiB/s \\]

The modeled allocation reduction is 75%.

Actual GC pause behavior must be measured rather than inferred directly from allocation rate.

### **8.3 Asynchronous database access**

```csharp
var account = await db.Accounts
    .AsNoTracking()
    .SingleAsync(a => a.AccountId == id, ct);
```

With a provider that implements genuine asynchronous I/O, the runtime can release the executing worker while waiting for database communication.

However, asynchronous APIs do not guarantee that every provider performs nonblocking I/O.

SQLite is an important example: Microsoft.Data.Sqlite asynchronous ADO.NET methods generally execute synchronously because SQLite does not provide asynchronous I/O through that interface.

### **8.4 Incorrect parallel execution**

```csharp
// Incorrect: both operations share one context.

await Task.WhenAll(
    db.Accounts.ToListAsync(ct),
    db.Transactions.ToListAsync(ct));
```

Use independent contexts for genuinely independent concurrent operations:

```csharp
await using var first =
    await factory.CreateDbContextAsync(ct);

await using var second =
    await factory.CreateDbContextAsync(ct);

await Task.WhenAll(
    first.Accounts.ToListAsync(ct),
    second.Transactions.ToListAsync(ct));
```

This requires separate connection and transaction ownership. The two queries do not automatically observe the same transactional snapshot.

### **8.5 Context factory**

```csharp
builder.Services.AddDbContextFactory<BankingContext>(
    options => options.UseSqlServer(connectionString));
```

Factories are useful for background jobs and explicit units of work.

They do not remove the need for bounded concurrency.

### **8.6 ASP.NET Core integration**

\#chatgpt-mermaid-\_r_5l2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5l2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5l2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5l2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5l2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5l2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5l2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5l2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5l2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5l2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5l2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5l2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5l2\_ p{margin:0;}#chatgpt-mermaid-\_r_5l2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5l2\_ .label text,#chatgpt-mermaid-\_r_5l2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ .node rect,#chatgpt-mermaid-\_r_5l2\_ .node circle,#chatgpt-mermaid-\_r_5l2\_ .node ellipse,#chatgpt-mermaid-\_r_5l2\_ .node polygon,#chatgpt-mermaid-\_r_5l2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .rough-node .label text,#chatgpt-mermaid-\_r_5l2\_ .node .label text,#chatgpt-mermaid-\_r_5l2\_ .image-shape .label,#chatgpt-mermaid-\_r_5l2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5l2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .rough-node .label,#chatgpt-mermaid-\_r_5l2\_ .node .label,#chatgpt-mermaid-\_r_5l2\_ .image-shape .label,#chatgpt-mermaid-\_r_5l2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5l2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5l2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5l2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5l2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5l2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5l2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5l2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5l2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5l2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5l2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5l2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5l2\_ .icon-shape,#chatgpt-mermaid-\_r_5l2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5l2\_ .icon-shape p,#chatgpt-mermaid-\_r_5l2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5l2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5l2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5l2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5l2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5l2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5l2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5l2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5l2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5l2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5l2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5l2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .node rect,#chatgpt-mermaid-\_r_5l2\_ .node circle,#chatgpt-mermaid-\_r_5l2\_ .node ellipse,#chatgpt-mermaid-\_r_5l2\_ .node polygon,#chatgpt-mermaid-\_r_5l2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5l2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5l2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5l2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5l2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5l2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP admission limiterRequest scopeDbContextConnection poolDatabase transactionMaterializationDTOJSON serializationResponse

The application's maximum HTTP concurrency should be coordinated with database connection capacity, transaction duration and database execution capacity.

## **9. ORM and database-provider comparison**

### **9.1 EF Core versus alternative data-access approaches**

| Technology      | Query model              | Tracking                  | SQL control                                     |
| --------------- | ------------------------ | ------------------------- | ----------------------------------------------- |
| EF Core         | LINQ and SQL             | Integrated                | High through explicit SQL, otherwise translated |
| Dapper          | SQL                      | No general change tracker | Direct                                          |
| ADO.NET         | Commands and readers     | Manual                    | Direct                                          |
| Hibernate       | ORM query abstractions   | Persistence context       | Generated or explicit                           |
| SQLAlchemy ORM  | Python query expressions | Session identity map      | Generated or explicit                           |
| SQLAlchemy Core | SQL expression system    | No ORM tracking required  | High                                            |

The more important distinction is often the amount of work performed, not the framework name.

An EF Core projection can outperform a poorly designed handwritten SQL query. A carefully implemented data reader may outperform full entity tracking for a specialized read path.

### **9.2 Raw ADO.NET example**

```csharp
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

command.Parameters.Add(
    "@id", SqlDbType.BigInt).Value = accountId;

await using var reader =
    await command.ExecuteReaderAsync(ct);

if (await reader.ReadAsync(ct))
{
    long id = reader.GetInt64(0);
    long balance = reader.GetInt64(1);
}
```

This exposes command execution and result materialization directly.

It also transfers more responsibility for mapping, transactions and resource ownership to the application.

### **9.3 Provider differences**

| Feature             | SQL Server                  | PostgreSQL                   | MySQL                     | SQLite                                   |
| ------------------- | --------------------------- | ---------------------------- | ------------------------- | ---------------------------------------- |
| Common provider     | Microsoft EF provider       | Npgsql                       | Pomelo or Oracle provider | Microsoft EF provider                    |
| Database execution  | Client/server               | Client/server                | Client/server             | Embedded                                 |
| Pagination          | OFFSET/FETCH or other forms | LIMIT/OFFSET                 | LIMIT/OFFSET              | LIMIT/OFFSET                             |
| Concurrency tokens  | rowversion available        | Provider-specific mechanisms | Configured tokens         | Application-managed tokens commonly used |
| Network round trips | Yes                         | Yes                          | Yes                       | No database network round trip           |
| Write concurrency   | Locking and row versioning  | MVCC                         | InnoDB MVCC and locking   | Restricted concurrent writers            |
| SQL translation     | Provider-specific           | Provider-specific            | Provider-specific         | Provider-specific                        |

### **9.4 Decimal and financial data**

SQLite has different native type capabilities from SQL Server and PostgreSQL.

An EF Core SQLite experiment cannot establish identical decimal comparison, precision, aggregation or concurrency behavior across providers.

For our bounded laboratory, integer amounts avoid floating-point financial rounding.

### **9.5 Execution-plan diagnostics**

SQL Server:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT TransactionId, AmountMinor
FROM Transactions
WHERE AccountId = 1001;
```

PostgreSQL:

```sql
EXPLAIN (ANALYZE, BUFFERS)
SELECT transaction_id, amount_minor
FROM transactions
WHERE account_id = 1001;
```

MySQL:

```sql
EXPLAIN ANALYZE
SELECT TransactionId, AmountMinor
FROM Transactions
WHERE AccountId = 1001;
```

SQLite:

```sql
EXPLAIN QUERY PLAN
SELECT id, amount
FROM tx
WHERE account = 10;
```

`EXPLAIN ANALYZE` executes the statement where supported. Exercise particular caution with modifying statements.

## **10. EF Core source-code investigation**

### **10.1 Representative internal components**

The principal repository is [dotnet/efcore](https://github.com/dotnet/efcore?utm_source=chatgpt.com).

| Component                                               | Investigation target                    |
| ------------------------------------------------------- | --------------------------------------- |
| `DbContext`                                             | Unit-of-work lifecycle                  |
| `QueryCompiler`                                         | Query execution and compilation         |
| `CompiledQueryCache`                                    | Compiled-query caching                  |
| `QueryTranslationPreprocessor`                          | Expression normalization                |
| `QueryableMethodTranslatingExpressionVisitor`           | LINQ method translation                 |
| `RelationalQueryableMethodTranslatingExpressionVisitor` | Relational translation                  |
| `SelectExpression`                                      | Relational SELECT representation        |
| `QuerySqlGenerator`                                     | SQL generation                          |
| `ShapedQueryCompilingExpressionVisitor`                 | Result shaping                          |
| `StateManager`                                          | Tracked entity management               |
| `InternalEntityEntry`                                   | Entity state                            |
| `IdentityMap`                                           | Identity resolution                     |
| `ChangeDetector`                                        | Modification detection                  |
| `CommandBatchPreparer`                                  | Modification command preparation        |
| `BatchExecutor`                                         | Relational batch execution              |
| `DbContextPool`                                         | Context reuse                           |
| `RelationalConnection`                                  | Connection and transaction coordination |

Exact implementation details and names can vary by version.

### **10.2 Query translation investigation**

```bash
git clone https://github.com/dotnet/efcore.git

cd efcore

git checkout v8.0.11

git rev-parse HEAD
```

Locate representative components:

```bash
rg -n 'class QueryCompiler' src

rg -n 'class QuerySqlGenerator' src

rg -n 'class StateManager' src

rg -n 'class IdentityMap' src

rg -n 'class ChangeDetector' src
```

### **10.3 Conceptual query compiler**

```csharp
public TResult Execute<TResult>(
    Expression expression)
{
    var parameters =
        ExtractParameters(expression);

    var key =
        GenerateQueryCacheKey(expression);

    var compiled =
        cache.GetOrAdd(
            key,
            () => Compile(expression));

    return compiled(parameters);
}
```

This pseudocode illustrates parameter extraction, query-shape caching and compiled execution.

It is not a verbatim extraction of EF Core source.

### **10.4 Conceptual identity map**

```csharp
public sealed class IdentityMap<TKey, TEntity>
    where TKey : notnull
{
    private readonly Dictionary<TKey, TEntity>
        _entities = new();

    public TEntity Resolve(
        TKey key,
        Func<TEntity> materialize)
    {
        if (_entities.TryGetValue(
            key, out var entity))
        {
            return entity;
        }

        entity = materialize();

        _entities.Add(key, entity);

        return entity;
    }
}
```

Real EF Core identity maps support richer key semantics, entity metadata, state entries and relationship processing.

### **10.5 Conceptual change detection**

```csharp
foreach (var entry in trackedEntries)
{
    foreach (var property in entry.Properties)
    {
        if (!property.Comparer.Equals(
                property.OriginalValue,
                property.CurrentValue))
        {
            property.IsModified = true;
        }
    }
}
```

The actual implementation depends on tracking strategy, metadata and entity state.

### **10.6 Source investigation evidence boundary**

No upstream EF Core source checkout was inspected during this lesson.

The component map, diagrams and pseudocode are representative architectural explanations and reproducible investigation instructions, not verified findings from an inspected source commit.

## **11. Build from scratch — BankPerf v0.9**

### **11.1 Actual implementation results**

The actual BankPerf v0.8 archive was extracted and its inherited runtime and HTTP orchestration interfaces inspected.

The complete inherited regression suite was executed before implementing the new relational laboratory.

## **BankPerf v0.9**

EF Core and relational data-access laboratory

Download BankPerf v0.9 source code

Inherited regression

# **81/81**

9.668 seconds

Complete regression

# **90/90**

10.479 seconds

Inherited files preserved

# **59/59**

Byte-for-byte verified

Actual relational experiment runs

# **14**

Python SQLite

67 archive files. ZIP integrity verified. Managed EF Core execution remains unavailable.

### **11.2 Implementation architecture**

\#chatgpt-mermaid-\_r_5n5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5n5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5n5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5n5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5n5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5n5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5n5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5n5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5n5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5n5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5n5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5n5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5n5\_ p{margin:0;}#chatgpt-mermaid-\_r_5n5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5n5\_ .label text,#chatgpt-mermaid-\_r_5n5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ .node rect,#chatgpt-mermaid-\_r_5n5\_ .node circle,#chatgpt-mermaid-\_r_5n5\_ .node ellipse,#chatgpt-mermaid-\_r_5n5\_ .node polygon,#chatgpt-mermaid-\_r_5n5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .rough-node .label text,#chatgpt-mermaid-\_r_5n5\_ .node .label text,#chatgpt-mermaid-\_r_5n5\_ .image-shape .label,#chatgpt-mermaid-\_r_5n5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5n5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .rough-node .label,#chatgpt-mermaid-\_r_5n5\_ .node .label,#chatgpt-mermaid-\_r_5n5\_ .image-shape .label,#chatgpt-mermaid-\_r_5n5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5n5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5n5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5n5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5n5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5n5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5n5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5n5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5n5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5n5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5n5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5n5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5n5\_ .icon-shape,#chatgpt-mermaid-\_r_5n5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5n5\_ .icon-shape p,#chatgpt-mermaid-\_r_5n5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5n5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5n5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5n5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5n5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5n5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5n5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5n5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5n5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5n5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5n5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5n5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5n5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5n5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5n5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .node rect,#chatgpt-mermaid-\_r_5n5\_ .node circle,#chatgpt-mermaid-\_r_5n5\_ .node ellipse,#chatgpt-mermaid-\_r_5n5\_ .node polygon,#chatgpt-mermaid-\_r_5n5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5n5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5n5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5n5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5n5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5n5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Actual BankPerf v0.8BankPerf v0.9Inherited RuntimeLabInherited GcLabInherited AsyncLabInherited HttpLabNew EfLab C# projectPython relational laboratorySQLite fixtureQuery amplificationexperimentsPagination experimentsExecution plansTransactional updatesManaged capability detectionBuild and execution ifsupportedStructured evidence

### **11.3 New implementation files**

| File                 | Responsibility                             |
| -------------------- | ------------------------------------------ |
| `EfLab/EfLab.csproj` | Managed EF Core SQLite project             |
| `EfLab/Program.cs`   | Managed query and modification experiments |
| `ef_lab.py`          | SQL experiments and managed orchestration  |
| `test_ef_lab.py`     | Nine additional regression tests           |
| `ef-benchmarks.json` | Structured experiment evidence             |
| `baseline-v09.txt`   | Inherited regression results               |
| `regression-v09.txt` | Complete regression results                |
| `README-v09.md`      | Reproduction and limitations               |

### **11.4 Actual managed project configuration**

```xml
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
  </PropertyGroup>

  <ItemGroup>
    <PackageReference
      Include="Microsoft.EntityFrameworkCore.Sqlite"
      Version="8.0.11" />
  </ItemGroup>
</Project>
```

The package version is an educational reproducibility pin, not a recommendation to deploy that particular patch release in production.

Package restoration and managed compilation have not been verified.

### **11.5 Actual Python fixture**

The relational fixture contains three tables.

```sql
CREATE TABLE account
(
    id INTEGER PRIMARY KEY,
    balance INTEGER NOT NULL
);

CREATE TABLE tx
(
    id INTEGER PRIMARY KEY,
    account INTEGER REFERENCES account(id),
    amount INTEGER NOT NULL
);

CREATE TABLE ledger
(
    tx INTEGER REFERENCES tx(id),
    side INTEGER,
    amount INTEGER,
    PRIMARY KEY(tx, side)
);

CREATE INDEX ix_tx
ON tx(account, id);
```

Accounts

# **200**

Transactions

# **8,000**

Ledger rows

# **16,000**

Each account has 40 synthetic transactions.

Each transaction has two synthetic ledger entries with equal and opposite amounts.

### **11.6 Deterministic financial values**

For transaction identifier \\(i\\):

\\[ Amount_i=(i\bmod251)+1 \\]

The fixture checksum is:

\\[ Checksum=\sum\_{i=1}^{8000}Amount_i \\]

Actual validated result:

\\[ Checksum=1,004,715 \\]

The signed ledger sum is zero for each transaction.

This is a synthetic conservation invariant. The fixture does not implement an authoritative account ledger, settlement process or reconciliation of account balances against ledger postings.

### **11.7 Actual financial invariant validation**

```python
def audit(c):
    return c.execute("""
        SELECT count(*)
        FROM (
            SELECT t.id
            FROM tx t
            LEFT JOIN ledger l ON l.tx=t.id
            GROUP BY t.id
            HAVING count(l.side)!=2
                OR sum(l.amount)!=0
                OR min(l.amount)!=-t.amount
                OR max(l.amount)!=t.amount
        )
    """).fetchone()[0] == 0
```

This verifies the expected pair count, zero net amount and matching positive and negative amounts.

A regression test removes ledger entries and verifies that the audit detects the discrepancy.

### **11.8 Actual independent query validation**

```python
def measure(c, name, fn, expected_rows):
    statements = []

    c.set_trace_callback(statements.append)

    start = time.perf_counter_ns()

    try:
        rows = fn()
    finally:
        elapsed = time.perf_counter_ns() - start
        c.set_trace_callback(None)

    if rows != expected_rows:
        raise ValueError("result mismatch")

    return dict(
        case=name,
        elapsed_ns=elapsed,
        commands=len(statements),
        rows=len(rows),
        checksum=sum(r[1] for r in rows),
        sql=statements
    )
```

The SQL read experiments compare complete ordered result rows against independently generated expected results.

This is stronger than checking only row counts or aggregate sums.

The statement trace also introduces measurement overhead, which is included in the reported timings.

### **11.9 Actual managed workload modes**

The new C# project contains the following read-query modes.

| Mode          | Implemented operation                    |
| ------------- | ---------------------------------------- |
| `tracking`    | Materialize tracked transaction entities |
| `no_tracking` | Materialize untracked entities           |
| `projection`  | Retrieve scalar amount projection        |
| `n_plus_one`  | Parent query followed by child queries   |
| `include`     | Eager loading                            |
| `split`       | Split-query eager loading                |
| `compiled`    | Explicit compiled query                  |
| `pooled`      | Query through pooled context factory     |

The managed source also contains offset/keyset pagination checks and tracked versus set-based transactional update checks.

These modes remain uncompiled and unexecuted.

### **11.10 Managed command interceptor**

The actual managed project includes:

```csharp
class Counter : DbCommandInterceptor
{
    public List<string> Sql { get; } = new();

    public override InterceptionResult<DbDataReader>
        ReaderExecuting(
            DbCommand command,
            CommandEventData eventData,
            InterceptionResult<DbDataReader> result)
    {
        Sql.Add(command.CommandText);

        return result;
    }
}
```

This records synchronous reader commands.

It does not yet cover every scalar, nonquery or asynchronous command path. It must not be described as a complete production SQL command counter.

### **11.11 Managed allocation measurements**

The C# source uses:

```csharp
long before =
    GC.GetTotalAllocatedBytes(true);

// Execute workload.

long allocated =
    GC.GetTotalAllocatedBytes(true) - before;
```

It also records collection-count deltas.

These are process-wide measurements and include instrumentation and other managed activity during the measured interval.

No managed allocation values were obtained in this environment.

### **11.12 Capability detection**

| Capability                 | Actual status              |
| -------------------------- | -------------------------- |
| Python                     | 3.13.5                     |
| SQLite                     | 3.46.1                     |
| Operating system           | Linux x86-64               |
| .NET executable            | Not found                  |
| .NET SDK                   | Unavailable                |
| ASP.NET Core runtime       | Unavailable for inspection |
| Targeting packs            | Unverified                 |
| EF Core NuGet restore      | Not attempted              |
| EF Core provider execution | Unavailable                |
| dotnet-counters            | Not found                  |
| dotnet-trace               | Not found                  |
| dotnet-dump                | Not found                  |
| perf                       | Not found                  |

The inherited managed-execution limitation from Lessons 63–66 remains unresolved.

## **12. Actual relational performance experiments**

**All results in this section are actual Python SQLite measurements. They are not EF Core, SQL Server, PostgreSQL or MySQL performance measurements.**

### **12.1 Experiment design**

The read experiments were executed against the same deterministic in-memory database.

Four query shapes were tested three times each:

| Experiment          | Repetitions |
| ------------------- | ----------- |
| N+1 query pattern   | 3           |
| Single joined query | 3           |
| Offset pagination   | 3           |
| Keyset pagination   | 3           |

Two additional transactional modification experiments were executed once each.

Total: 14 experiment runs.

Python's SQLite statement cache was disabled in the final experiment configuration to avoid stale cached `EXPLAIN QUERY PLAN` output following index removal.

### **12.2 Actual N+1 implementation**

```python
def many():
    ids = c.execute("""
        SELECT id
        FROM account
        ORDER BY id
    """).fetchall()

    return [
        row
        for (account_id,) in ids
        for row in c.execute("""
            SELECT id, amount
            FROM tx
            WHERE account = ?
            ORDER BY id
        """, (account_id,))
    ]
```

The actual trace recorded:

\\[ 1+200=201 \\]

SQL statements per execution.

### **12.3 Actual single-query implementation**

```sql
SELECT t.id, t.amount
FROM account AS a
JOIN tx AS t
    ON t.account = a.id
ORDER BY t.id;
```

The actual trace recorded one SQL statement.

Both approaches returned exactly 8,000 rows with the same independently validated values.

### **12.4 Actual measured N+1 versus JOIN performance**

| Trial  | N+1        | Single JOIN |
| ------ | ---------- | ----------- |
| 1      | 69.8760 ms | 3.1095 ms   |
| 2      | 4.8120 ms  | 2.6031 ms   |
| 3      | 4.4449 ms  | 2.9270 ms   |
| Median | 4.8120 ms  | 2.9270 ms   |

N+1

Single JOIN

0 ms20 ms40 ms60 ms80 msTrial 1Trial 2Trial 3

The first N+1 trial was substantially slower than subsequent trials.

The experiment did not collect enough profiling evidence to establish whether the difference arose from initialization, scheduling, memory behavior or another environmental factor.

### **12.5 Command amplification versus measured speedup**

SQL statement reduction

# **201 → 1**

99.50% fewer traced statements

Median measured speedup

# **1.64×**

Local in-memory SQLite

Why did a 201-fold reduction in statement count not produce a 201-fold speedup?

Both implementations still retrieve and construct 8,000 result rows.

SQLite is embedded, so there is no database network round-trip cost. The query trace also adds overhead.

A remote relational database could exhibit a much larger N+1 penalty, but that requires separate measurement.

### **12.6 Actual execution-plan investigation**

With the composite index:

```sql
EXPLAIN QUERY PLAN
SELECT id, amount
FROM tx
WHERE account = 10
ORDER BY id;
```

Actual result:

```plaintext
SEARCH tx USING INDEX ix_tx (account=?)
```

After dropping the index:

```sql
DROP INDEX ix_tx;
```

Actual result:

```plaintext
SCAN tx
```

**With index**

Observed SEARCH access path.

**Without index**

Observed SCAN access path.

The diagrams illustrate the access strategies. They do not represent inspected physical SQLite pages.

The experiment established the plan difference, but did not measure a separate indexed-versus-unindexed latency distribution.

### **12.7 Actual pagination comparison**

Offset query:

```sql
SELECT id, amount
FROM tx
ORDER BY id
LIMIT 20 OFFSET 4000;
```

Observed plan:

```plaintext
SCAN tx
```

Keyset query:

```sql
SELECT id, amount
FROM tx
WHERE id > 4000
ORDER BY id
LIMIT 20;
```

Observed plan:

```plaintext
SEARCH tx USING INTEGER PRIMARY KEY (rowid>?)
```

Both queries returned the same 20 rows, with identifiers 4001 through 4020 and an amount checksum of 3,675.

### **12.8 Actual pagination timings**

| Trial  | Offset  | Keyset  |
| ------ | ------- | ------- |
| 1      | 70.4 µs | 20.0 µs |
| 2      | 52.9 µs | 16.5 µs |
| 3      | 65.5 µs | 18.8 µs |
| Median | 65.5 µs | 18.8 µs |

Offset

Keyset

0 µs20 µs40 µs60 µs80 µsTrial 1Trial 2Trial 3

Median observed speedup:

\\[ \frac{65.5}{18.8}\approx3.48 \\]

The observed execution plans are consistent with the expected difference between traversing preceding rows and starting from a primary-key range.

Three short trials are insufficient to establish a reliable production performance distribution.

### **12.9 Actual row-by-row versus set-based update**

Row-by-row:

```python
c.executemany(
    "UPDATE account "
    "SET balance=balance+1 "
    "WHERE id=?",
    ((i,) for i in range(1, n+1))
)
```

Set-based:

```sql
UPDATE account
SET balance = balance + 1;
```

Both experiments execute within a transaction, verify the aggregate balance and roll back.

| Metric                          | Row-by-row | Set-based |
| ------------------------------- | ---------- | --------- |
| Accounts targeted               | 200        | 200       |
| UPDATE statements               | 200        | 1         |
| Total traced statements         | 203        | 4         |
| Validated temporary balance sum | 200        | 200       |
| Balance sum after rollback      | 0          | 0         |
| Measured interval               | 346.5 µs   | 40.9 µs   |

0 µs95 µs190 µs285 µs380 µsRow-by-rowSet-based

Observed speedup:

\\[ \frac{346.5}{40.9}\approx8.47 \\]

The measured intervals include transaction control, aggregate validation, rollback and trace overhead.

These are single-trial measurements, not a durable-commit benchmark.

### **12.10 Actual financial validation summary**

| Invariant                        | Result            |
| -------------------------------- | ----------------- |
| 200 deterministic accounts       | Verified          |
| 8,000 deterministic transactions | Verified          |
| 16,000 paired ledger rows        | Generated         |
| Per-transaction conservation     | Verified          |
| N+1 result correctness           | Verified          |
| JOIN result correctness          | Verified          |
| Offset/keyset result equality    | Verified          |
| Temporary update aggregate       | Verified          |
| Rollback restores aggregate      | Verified          |
| Ledger tampering detection       | Regression passed |

### **12.11 Actual regression results**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 81 tests in 9.668s

OK
```

Complete regression:

```plaintext
----------------------------------------------------------------------
Ran 90 tests in 10.479s

OK
```

&#x20;Complete Python regression passed

**90/90**

81 inherited tests9 new tests

| New test           | Verified behavior                             |
| ------------------ | --------------------------------------------- |
| `test_bounds`      | Dataset configuration bounds                  |
| `test_fixture`     | Deterministic fixture and financial audit     |
| `test_tamper`      | Detection of missing ledger entries           |
| `test_checksum`    | Rejection of incorrect query results          |
| `test_queries`     | Statement accounting and pagination equality  |
| `test_rollback`    | Transaction rollback                          |
| `test_failure`     | Actual subprocess failure handling            |
| `test_timeout`     | Actual subprocess timeout handling            |
| `test_unavailable` | Explicit unavailable managed-runtime handling |

Evidence files: Structured measurements · Inherited regression · Complete regression · Reproduction instructions.

## **13. Observability, profiling and practical laboratories**

### **13.1 Complete observability architecture**

\#chatgpt-mermaid-\_r_5rm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5rm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5rm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5rm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5rm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5rm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5rm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5rm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5rm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5rm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5rm\_ p{margin:0;}#chatgpt-mermaid-\_r_5rm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5rm\_ .label text,#chatgpt-mermaid-\_r_5rm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ .node rect,#chatgpt-mermaid-\_r_5rm\_ .node circle,#chatgpt-mermaid-\_r_5rm\_ .node ellipse,#chatgpt-mermaid-\_r_5rm\_ .node polygon,#chatgpt-mermaid-\_r_5rm\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .rough-node .label text,#chatgpt-mermaid-\_r_5rm\_ .node .label text,#chatgpt-mermaid-\_r_5rm\_ .image-shape .label,#chatgpt-mermaid-\_r_5rm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5rm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .rough-node .label,#chatgpt-mermaid-\_r_5rm\_ .node .label,#chatgpt-mermaid-\_r_5rm\_ .image-shape .label,#chatgpt-mermaid-\_r_5rm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5rm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5rm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5rm\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5rm\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5rm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5rm\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5rm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5rm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5rm\_ .icon-shape,#chatgpt-mermaid-\_r_5rm\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5rm\_ .icon-shape p,#chatgpt-mermaid-\_r_5rm\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5rm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5rm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5rm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5rm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5rm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5rm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5rm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5rm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5rm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5rm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .node rect,#chatgpt-mermaid-\_r_5rm\_ .node circle,#chatgpt-mermaid-\_r_5rm\_ .node ellipse,#chatgpt-mermaid-\_r_5rm\_ .node polygon,#chatgpt-mermaid-\_r_5rm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5rm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5rm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5rm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5rm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP request telemetryCorrelated diagnosisEF Core query diagnosticsADO.NET connection metricsDatabase execution plansCLR allocation and GCmetricsOS CPU and memory metricsIdentify limiting resourceControlled optimizationRegression and correctnessvalidation

### **13.2 Important metrics**

| Metric                          | Diagnostic value                   |
| ------------------------------- | ---------------------------------- |
| Commands per HTTP request       | Detect N+1 amplification           |
| Rows returned per command       | Detect excessive retrieval         |
| Database execution duration     | Identify expensive SQL             |
| Connection acquisition duration | Detect pool pressure               |
| Connection holding duration     | Understand occupancy               |
| Materialization duration        | Detect ORM overhead                |
| Tracked entity count            | Identify excessive context growth  |
| Allocation per operation        | Detect memory amplification        |
| Query cache hit rate            | Identify unstable query shapes     |
| Transaction duration            | Detect lock and resource retention |
| Concurrency conflicts           | Identify contention                |
| Validated business goodput      | Measure useful processing          |

### **13.3 Generated SQL inspection**

```csharp
var query = db.Transactions
    .AsNoTracking()
    .Where(t => t.AccountId == accountId)
    .OrderByDescending(t => t.TransactionId)
    .Take(100);

Console.WriteLine(query.ToQueryString());
```

`ToQueryString()` is intended for diagnostics.

Its output does not necessarily reproduce every detail of the actual executed command, especially terminal operators and provider-specific behavior.

### **13.4 Query tagging**

```csharp
var transactions = await db.Transactions
    .TagWith("Banking.TransactionHistory")
    .AsNoTracking()
    .Where(t => t.AccountId == accountId)
    .ToListAsync(ct);
```

A stable tag helps correlate application query paths with database diagnostics.

Avoid embedding high-cardinality request identifiers or sensitive customer information in SQL tags.

### **13.5 EF Core logging**

```csharp
options.LogTo(
    Console.WriteLine,
    new[] { DbLoggerCategory.Database.Command.Name },
    LogLevel.Information);
```

Do not enable sensitive-data logging indiscriminately in production.

SQL parameters can contain customer information, financial identifiers and confidential business values.

### **13.6 Production-oriented command interceptor**

```csharp
public sealed class CommandMetricsInterceptor
    : DbCommandInterceptor
{
    public override DbDataReader ReaderExecuted(
        DbCommand command,
        CommandExecutedEventData eventData,
        DbDataReader result)
    {
        RecordDuration(eventData.Duration);

        return result;
    }

    public override ValueTask<DbDataReader>
        ReaderExecutedAsync(
            DbCommand command,
            CommandExecutedEventData eventData,
            DbDataReader result,
            CancellationToken cancellationToken = default)
    {
        RecordDuration(eventData.Duration);

        return ValueTask.FromResult(result);
    }

    private static void RecordDuration(
        TimeSpan duration)
    {
        // Record histogram measurement.
    }
}
```

A complete interceptor should also handle scalar and nonquery commands, failures and cancellations.

Command execution duration may end when a reader becomes available, before all rows have been consumed and materialized.

### **13.7 DiagnosticListener**

```csharp
DiagnosticListener.AllListeners.Subscribe(
    new ListenerObserver());
```

EF Core diagnostic events can expose query and command lifecycle information.

A production observer must manage subscription lifetime, event filtering, thread safety and telemetry overhead.

### **13.8 OpenTelemetry**

Representative configuration using the relevant packages:

```csharp
builder.Services.AddOpenTelemetry()
    .WithTracing(tracing =>
    {
        tracing
            .AddAspNetCoreInstrumentation()
            .AddHttpClientInstrumentation()
            .AddEntityFrameworkCoreInstrumentation()
            .AddOtlpExporter();
    });
```

EF Core instrumentation availability and package maturity should be checked for the selected runtime and package versions.

This example is not part of the executed laboratory.

### **13.9 Lab A — reproduce actual BankPerf v0.9**

```bash
unzip bankperf_v09.zip -d bankperf_v09

cd bankperf_v09

python3 -m unittest -v
```

Run the relational laboratory:

```bash
python3 ef_lab.py > ef-local.json
```

The Python SQL experiments can run without .NET.

### **13.10 Lab B — managed prerequisite validation**

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

Compile inherited projects:

```bash
dotnet build RuntimeLab -c Release

dotnet build GcLab -c Release

dotnet build AsyncLab -c Release

dotnet build HttpLab -c Release
```

Then restore and compile the new project:

```bash
dotnet restore EfLab

dotnet build EfLab -c Release
```

Compilation alone does not establish correct managed execution.

### **13.11 Lab C — managed EF Core experiments**

```bash
dotnet run \
  --project EfLab \
  --configuration Release
```

The managed project is designed to emit JSON records for eight read-query modes.

Each mode is expected to return 8,000 amounts with a checksum of 1,004,715.

Those are source-derived expected values, not observed managed results.

### **13.12 Lab D — query amplification scaling**

```python
from ef_lab import experiments

for accounts in (50, 100, 200, 500):
    result = experiments(accounts, 40)

    for row in result["measurements"]:
        if row["case"] in ("n_plus_one", "join"):
            print(
                accounts,
                row["case"],
                row["commands"],
                row["elapsed_ns"]
            )
```

Investigate how the N+1 pattern scales with parent count.

The supplied experiment function supports bounded fixture sizes, but the execution-plan examples use fixed demonstration predicates and offsets.

This extended scaling matrix was not executed during the lesson.

### **13.13 Lab E — BenchmarkDotNet tracking comparison**

```csharp
using BenchmarkDotNet.Attributes;

[MemoryDiagnoser]
public class TrackingBenchmarks
{
    private IDbContextFactory<BankingContext>
        _factory = null!;

    [Benchmark(Baseline = true)]
    public async Task<int> Tracking()
    {
        await using var db =
            await _factory.CreateDbContextAsync();

        var rows = await db.Transactions
            .Take(1000)
            .ToListAsync();

        return rows.Count;
    }

    [Benchmark]
    public async Task<int> NoTracking()
    {
        await using var db =
            await _factory.CreateDbContextAsync();

        var rows = await db.Transactions
            .AsNoTracking()
            .Take(1000)
            .ToListAsync();

        return rows.Count;
    }
}
```

A complete benchmark requires a `GlobalSetup` that initializes the factory and deterministic database fixture.

Use fresh contexts to avoid accidentally measuring previously tracked entities.

This example is illustrative and unexecuted.

### **13.14 Lab F — diagnose context growth**

```csharp
int tracked =
    db.ChangeTracker.Entries().Count();

Console.WriteLine($"Tracked entities: {tracked}");
```

Be aware that inspecting tracked entries can itself trigger change detection.

For a long-running batch process, compare context lifetime, retained entity count, allocation rate and GC behavior.

### **13.15 Lab G — runtime profiling**

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime,Microsoft.EntityFrameworkCore
```

```bash
dotnet-trace collect \
  --process-id <PID> \
  --duration 00:00:30
```

Investigate query compilation, allocation, CPU consumption and garbage collection.

Exact supported counters and meters depend on installed versions.

No EventPipe, managed profiling or database-native remote diagnostics were executed during this lesson.

## **14. Enterprise banking data-access engineering**

### **14.1 Payment-processing architecture**

\#chatgpt-mermaid-\_r_5uk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5uk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5uk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5uk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5uk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5uk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5uk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5uk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5uk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5uk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5uk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5uk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5uk\_ p{margin:0;}#chatgpt-mermaid-\_r_5uk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5uk\_ .label text,#chatgpt-mermaid-\_r_5uk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ .node rect,#chatgpt-mermaid-\_r_5uk\_ .node circle,#chatgpt-mermaid-\_r_5uk\_ .node ellipse,#chatgpt-mermaid-\_r_5uk\_ .node polygon,#chatgpt-mermaid-\_r_5uk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .rough-node .label text,#chatgpt-mermaid-\_r_5uk\_ .node .label text,#chatgpt-mermaid-\_r_5uk\_ .image-shape .label,#chatgpt-mermaid-\_r_5uk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5uk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .rough-node .label,#chatgpt-mermaid-\_r_5uk\_ .node .label,#chatgpt-mermaid-\_r_5uk\_ .image-shape .label,#chatgpt-mermaid-\_r_5uk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5uk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5uk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5uk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5uk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5uk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5uk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5uk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5uk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5uk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5uk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5uk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5uk\_ .icon-shape,#chatgpt-mermaid-\_r_5uk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5uk\_ .icon-shape p,#chatgpt-mermaid-\_r_5uk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5uk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5uk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5uk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5uk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5uk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5uk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5uk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5uk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5uk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5uk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5uk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5uk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .node rect,#chatgpt-mermaid-\_r_5uk\_ .node circle,#chatgpt-mermaid-\_r_5uk\_ .node ellipse,#chatgpt-mermaid-\_r_5uk\_ .node polygon,#chatgpt-mermaid-\_r_5uk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5uk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5uk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5uk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5uk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5uk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment APIIdempotency verificationBegin database transactionValidate account andcurrencyConditional debitCorresponding creditInsert ledger postingsPersist operation receiptPersist outbox eventCommitReturn authoritative outcome

EF Core can coordinate persistence, but the application and database must enforce the financial protocol.

### **14.2 Transaction history endpoint**

Inefficient design:

```csharp
var account = await db.Accounts
    .Include(a => a.Transactions)
    .ThenInclude(t => t.LedgerEntries)
    .SingleAsync(a => a.AccountId == id, ct);
```

This can retrieve an entire account history and its ledger graph.

A bounded read model:

```csharp
var result = await db.Transactions
    .AsNoTracking()
    .Where(t =>
        t.AccountId == id &&
        t.TransactionId < cursor)
    .OrderByDescending(t => t.TransactionId)
    .Take(100)
    .Select(t => new TransactionDto(
        t.TransactionId,
        t.AmountMinor,
        t.CreatedAt))
    .ToListAsync(ct);
```

Candidate index:

```sql
CREATE INDEX IX_Transaction_Account_Id
ON Transactions(AccountId, TransactionId);
```

The optimized design reduces data retrieval, object construction, tracking and response serialization.

Account-level authorization must still be performed.

### **14.3 Reconciliation**

Rather than loading all ledger entries into application memory:

```csharp
var mismatches = await db.LedgerEntries
    .GroupBy(e => e.TransactionId)
    .Where(g => g.Sum(e => e.SignedAmountMinor) != 0)
    .Select(g => new
    {
        TransactionId = g.Key,
        Difference = g.Sum(e => e.SignedAmountMinor)
    })
    .ToListAsync(ct);
```

Representative SQL:

```sql
SELECT TransactionId,
       SUM(SignedAmountMinor) AS Difference
FROM LedgerEntries
GROUP BY TransactionId
HAVING SUM(SignedAmountMinor) <> 0;
```

This detects nonzero signed sums.

A complete reconciliation process must also detect missing transactions, missing postings, duplicates, incorrect currencies, incorrect counterparties and mismatches with authoritative balances.

### **14.4 High-volume settlement**

Assume a settlement job processes 10 million transaction rows.

| Approach                   | Principal concern                        |
| -------------------------- | ---------------------------------------- |
| Full tracking query        | Extremely large context                  |
| No-tracking full buffering | Large result collection                  |
| Streaming                  | Long-lived connection                    |
| Bounded keyset batches     | Checkpoint and consistency management    |
| Set-based SQL aggregation  | Database CPU, memory and I/O             |
| Bulk staging               | Transaction ownership and reconciliation |

A common architecture is bounded batches with durable checkpoints, explicit transaction boundaries and independent reconciliation.

### **14.5 Financial batch ownership**

\#chatgpt-mermaid-\_r_5vk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5vk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5vk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5vk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5vk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5vk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5vk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5vk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5vk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5vk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5vk\_ p{margin:0;}#chatgpt-mermaid-\_r_5vk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5vk\_ .label text,#chatgpt-mermaid-\_r_5vk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ .node rect,#chatgpt-mermaid-\_r_5vk\_ .node circle,#chatgpt-mermaid-\_r_5vk\_ .node ellipse,#chatgpt-mermaid-\_r_5vk\_ .node polygon,#chatgpt-mermaid-\_r_5vk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .rough-node .label text,#chatgpt-mermaid-\_r_5vk\_ .node .label text,#chatgpt-mermaid-\_r_5vk\_ .image-shape .label,#chatgpt-mermaid-\_r_5vk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5vk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .rough-node .label,#chatgpt-mermaid-\_r_5vk\_ .node .label,#chatgpt-mermaid-\_r_5vk\_ .image-shape .label,#chatgpt-mermaid-\_r_5vk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5vk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5vk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5vk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5vk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5vk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5vk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5vk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5vk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5vk\_ .icon-shape,#chatgpt-mermaid-\_r_5vk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5vk\_ .icon-shape p,#chatgpt-mermaid-\_r_5vk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5vk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5vk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5vk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5vk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5vk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5vk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5vk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5vk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5vk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5vk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .node rect,#chatgpt-mermaid-\_r_5vk\_ .node circle,#chatgpt-mermaid-\_r_5vk\_ .node ellipse,#chatgpt-mermaid-\_r_5vk\_ .node polygon,#chatgpt-mermaid-\_r_5vk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5vk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5vk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5vk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5vk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read durable checkpointFetch next bounded batchValidate batchBegin transactionApply financial effectsPersist batch receiptAdvance checkpointCommitMore work?ReconcileYesNo

Checkpoint advancement must be coordinated with the effects it represents.

An application crash must not silently skip or duplicate financial operations.

### **14.6 Connection-pool exhaustion scenario**

Assume:

| Parameter                    | Value   |
| ---------------------------- | ------- |
| Application instances        | 20      |
| Pool capacity per instance   | 100     |
| Incoming requests            | 8,000/s |
| Mean connection holding time | 150 ms  |

Potential connection capacity:

\\[ 20\times100=2000 \\]

Modeled active connection demand:

\\[ 8000\times0.15=1200 \\]

If the database can efficiently support only 500 active connections, the application tier can overload it even before its local connection pools are exhausted.

The correct solution may require shorter transactions, query optimization, admission control or workload isolation rather than larger pools.

### **14.7 ORM amplification incident**

### **Transaction-history API incident**

Illustrative

HTTP request rate

# **500/s**

SQL commands per request

# **201**

Database command demand

# **100,500/s**

Request p99

# **4.8 s**

Modeled command demand after query redesign

Before

100,500/s

After

500/s

Assumes one replacement command per request. Actual database CPU and throughput must be remeasured.

### **14.8 Unknown transaction outcomes**

DatabaseEF CorePayment APIDatabaseEF CorePayment API#chatgpt-mermaid-\_r_600\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_600\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_600\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_600\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_600\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_600\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_600\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_600\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_600\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_600\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_600\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_600\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_600\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_600\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_600\_ p{margin:0;}#chatgpt-mermaid-\_r_600\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_600\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_600\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_600\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_600\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_600\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_600\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_600\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_600\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_600\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_600\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_600\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_600\_ .labelText,#chatgpt-mermaid-\_r_600\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_600\_ .loopText,#chatgpt-mermaid-\_r_600\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_600\_ .sectionTitle,#chatgpt-mermaid-\_r_600\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_600\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_600\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_600\_ .noteText,#chatgpt-mermaid-\_r_600\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_600\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_600\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_600\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_600\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_600\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_600\_ .actor-man circle,#chatgpt-mermaid-\_r_600\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_600\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_600\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_600\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_600\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_600\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_600\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_600\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_600\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_600\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Connection fails before acknowledgementSaveChanges and commitCOMMITPersist transactionExceptionResolve durable operation IDCommitted outcome

A failed commit acknowledgement is not proof that the transaction failed.

The application should resolve the operation using an authoritative receipt and avoid duplicate financial effects.

### **14.9 Optimistic concurrency conflict handling**

For a payment conflict:

1. Resolve whether the operation has already committed.
2. Reload authoritative account state.
3. Revalidate business conditions.
4. Reattempt only when permitted by the operation protocol.
5. Record the resulting authoritative outcome.

Do not simply overwrite the database with stale entity values.

## **15. Production runbooks, architecture decisions and technical debt**

### **15.1 Runbook — slow EF Core endpoint**

| Step | Investigation                                        |
| ---- | ---------------------------------------------------- |
| 1    | Identify endpoint and affected request class         |
| 2    | Capture end-to-end latency and goodput               |
| 3    | Count SQL commands per request                       |
| 4    | Inspect generated SQL                                |
| 5    | Capture actual database execution plans              |
| 6    | Inspect returned rows and payload sizes              |
| 7    | Measure connection acquisition and holding time      |
| 8    | Inspect tracking and materialization                 |
| 9    | Correlate CPU, allocation and GC                     |
| 10   | Apply controlled optimization and verify correctness |

### **15.2 Runbook — excessive tracked memory**

\#chatgpt-mermaid-\_r_601\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_601\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_601\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_601\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_601\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_601\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_601\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_601\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_601\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_601\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_601\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_601\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_601\_ p{margin:0;}#chatgpt-mermaid-\_r_601\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_601\_ .label text,#chatgpt-mermaid-\_r_601\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ .node rect,#chatgpt-mermaid-\_r_601\_ .node circle,#chatgpt-mermaid-\_r_601\_ .node ellipse,#chatgpt-mermaid-\_r_601\_ .node polygon,#chatgpt-mermaid-\_r_601\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .rough-node .label text,#chatgpt-mermaid-\_r_601\_ .node .label text,#chatgpt-mermaid-\_r_601\_ .image-shape .label,#chatgpt-mermaid-\_r_601\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_601\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .rough-node .label,#chatgpt-mermaid-\_r_601\_ .node .label,#chatgpt-mermaid-\_r_601\_ .image-shape .label,#chatgpt-mermaid-\_r_601\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_601\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_601\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_601\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_601\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_601\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_601\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_601\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_601\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_601\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_601\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_601\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_601\_ .icon-shape,#chatgpt-mermaid-\_r_601\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_601\_ .icon-shape p,#chatgpt-mermaid-\_r_601\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_601\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_601\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_601\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_601\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_601\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_601\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_601\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_601\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_601\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_601\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_601\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_601\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_601\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_601\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_601\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_601\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_601\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .node rect,#chatgpt-mermaid-\_r_601\_ .node circle,#chatgpt-mermaid-\_r_601\_ .node ellipse,#chatgpt-mermaid-\_r_601\_ .node polygon,#chatgpt-mermaid-\_r_601\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_601\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_601\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_601\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_601\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_601\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}High managed heap usageInspect retained DbContextinstancesInspect tracked entity countUnexpected growth?Inspect context lifetime andnavigation loadingInspect other allocation andretention sourcesBound unit of workUse appropriate projection ortracking modeMeasure retained heap andGC againYesNo

Do not assume that every high-memory incident is a change-tracker leak.

### **15.3 Runbook — database pool saturation**

| Observation                           | Candidate investigation                |
| ------------------------------------- | -------------------------------------- |
| High connection acquisition latency   | Pool exhaustion                        |
| Long transaction duration             | Blocking or application ownership      |
| Low database CPU, high pool occupancy | Slow clients or external waits         |
| High database CPU                     | Expensive SQL or excessive concurrency |
| Rising SQL command count              | N+1 or retries                         |
| High application allocation           | Materialization or buffering           |
| High conflict rate                    | Concurrent updates to hot entities     |

### **15.4 Engineering decision matrix**

| Requirement                      | Candidate approach               | Important limitation                  |
| -------------------------------- | -------------------------------- | ------------------------------------- |
| Update a small entity graph      | Tracking and SaveChanges         | Context growth                        |
| Read-only account lookup         | No-tracking projection           | Correct authorization                 |
| Frequent stable query            | Compiled query                   | Measure benefit first                 |
| Expensive context initialization | Context pooling                  | Mutable state leakage                 |
| Large sibling collections        | Split queries                    | Additional statements and consistency |
| Deep transaction history         | Keyset pagination                | Stable ordering                       |
| Random page navigation           | Offset pagination                | Deep-page traversal                   |
| Large uniform update             | ExecuteUpdate                    | Tracker synchronization               |
| Specialized low-overhead read    | ADO.NET or Dapper                | Manual ownership                      |
| Financial write retry            | Durable idempotency              | Unknown outcomes                      |
| Large reconciliation             | Database aggregation             | Complete invariants                   |
| Long-running batch               | Bounded contexts and checkpoints | Recovery semantics                    |

### **15.5 Architecture decision records**

Continuing from ADR-PERF-124:

| ADR          | Decision                                                          |
| ------------ | ----------------------------------------------------------------- |
| ADR-PERF-125 | Extend the actual BankPerf v0.8 package                           |
| ADR-PERF-126 | Preserve all 59 inherited files                                   |
| ADR-PERF-127 | Execute the complete inherited baseline                           |
| ADR-PERF-128 | Retain the .NET 8 target                                          |
| ADR-PERF-129 | Pin an EF Core SQLite dependency for reproducibility              |
| ADR-PERF-130 | Use bounded deterministic relational fixtures                     |
| ADR-PERF-131 | Represent synthetic financial amounts as integers                 |
| ADR-PERF-132 | Validate SQL results against independent expected rows            |
| ADR-PERF-133 | Validate synthetic ledger conservation                            |
| ADR-PERF-134 | Record traced SQL statement counts                                |
| ADR-PERF-135 | Compare N+1 and joined retrieval                                  |
| ADR-PERF-136 | Compare offset and keyset pagination                              |
| ADR-PERF-137 | Inspect actual SQLite query plans                                 |
| ADR-PERF-138 | Compare row-by-row and set-based updates                          |
| ADR-PERF-139 | Roll back synthetic modification experiments                      |
| ADR-PERF-140 | Disable Python SQLite statement caching for the final experiments |
| ADR-PERF-141 | Keep SQL and managed ORM measurements explicitly separate         |

### **15.6 Risk register**

| Risk                                 | Severity | Engineering control                          |
| ------------------------------------ | -------- | -------------------------------------------- |
| Duplicate financial effects          | Critical | Durable operation identifiers                |
| Incorrect balance updates            | Critical | Atomic predicates and transaction invariants |
| Incorrect financial precision        | Critical | Explicit numeric representation              |
| Sensitive SQL parameter logging      | Critical | Redaction and access controls                |
| Stale tracked entities               | High     | Controlled context ownership                 |
| N+1 query amplification              | High     | Command-count diagnostics                    |
| Cartesian explosion                  | High     | Projection or split-query evaluation         |
| Pool exhaustion                      | High     | Bounded concurrency                          |
| Excessive tracking                   | High     | Bounded units of work                        |
| Unstable pagination                  | High     | Unique ordering and consistency policy       |
| Unverified managed implementation    | High     | Actual build and execution                   |
| Misleading cross-provider benchmarks | High     | Explicit measurement boundaries              |

### **15.7 Technical debt**

Continuing from PERF-TD237:

| ID         | Outstanding capability                                |
| ---------- | ----------------------------------------------------- |
| PERF-TD238 | Resolve inherited RuntimeLab managed validation       |
| PERF-TD239 | Resolve inherited GcLab managed validation            |
| PERF-TD240 | Resolve inherited AsyncLab managed validation         |
| PERF-TD241 | Resolve inherited HttpLab managed validation          |
| PERF-TD242 | Compile and execute EfLab                             |
| PERF-TD243 | Verify NuGet dependency availability                  |
| PERF-TD244 | Independently enumerate targeting packs               |
| PERF-TD245 | Independently parse managed result records            |
| PERF-TD246 | Validate complete managed result rows                 |
| PERF-TD247 | Validate managed SQL command accounting               |
| PERF-TD248 | Add asynchronous interceptor coverage                 |
| PERF-TD249 | Add scalar and nonquery interceptor coverage          |
| PERF-TD250 | Add managed ledger entity fixture                     |
| PERF-TD251 | Add managed financial invariant audit                 |
| PERF-TD252 | Add managed pagination timing                         |
| PERF-TD253 | Add managed modification timing                       |
| PERF-TD254 | Add managed process-resource measurements             |
| PERF-TD255 | Add managed cancellation experiments                  |
| PERF-TD256 | Add warm-up and repeated managed trials               |
| PERF-TD257 | Measure actual pooled-context reuse                   |
| PERF-TD258 | Add managed database execution-plan capture           |
| PERF-TD259 | Add sibling-collection cartesian explosion experiment |
| PERF-TD260 | Add tracked-memory growth experiment                  |
| PERF-TD261 | Add durable database commit experiments               |
| PERF-TD262 | Add optimistic concurrency conflict tests             |
| PERF-TD263 | Add SQL Server integration                            |
| PERF-TD264 | Add PostgreSQL integration                            |
| PERF-TD265 | Add MySQL integration                                 |
| PERF-TD266 | Add database connection-pool saturation experiments   |
| PERF-TD267 | Add actual HTTP-to-database integration               |
| PERF-TD268 | Add EventPipe and allocation profiling                |
| PERF-TD269 | Add statistical performance regression gates          |
| PERF-TD270 | Add authoritative banking transaction integration     |

### **15.8 Explicit implementation limitations**

The actual implementation satisfies the inherited-package preservation and Python regression requirements, but several parts of the requested managed laboratory remain incomplete or unverified.

| Area                           | Actual limitation                                                                       |
| ------------------------------ | --------------------------------------------------------------------------------------- |
| Managed execution              | No discoverable .NET executable                                                         |
| Managed compilation            | All five managed projects remain unverified                                             |
| EF Core measurements           | None obtained                                                                           |
| Managed result parsing         | Orchestrator retains subprocess output but does not independently parse and validate it |
| Managed fixture                | Accounts and transactions only; no managed ledger entity                                |
| Managed read correctness       | Row counts and aggregate checksum, not complete independent row comparison              |
| Managed pagination and updates | Correctness checks in source, without complete structured timing reports                |
| Context pooling                | Source exercises pooled factory usage, not a controlled repeated-reuse comparison       |
| Managed diagnostics            | Reader interceptor has incomplete command coverage                                      |
| Cancellation                   | Managed cancellation experiments not implemented                                        |
| Process metrics                | Not collected for the new managed workload                                              |
| SQL measurements               | Embedded in-memory SQLite, not a remote database                                        |
| SQL statement counts           | Trace callback statements, not network round trips                                      |
| SQL fixture                    | Synthetic paired ledger amounts, not authoritative banking balances                     |
| Update experiments             | Rolled back, not durable commit benchmarks                                              |
| Statistics                     | Three read trials and one trial per update mode                                         |
| Source investigation           | No actual upstream EF Core source inspection                                            |

The educational dataset sizes, package version, query shapes and SQLite configuration were selected for this implementation.

BankPerf v0.9 is a tested relational experimentation foundation with an unverified and partially implemented managed EF Core laboratory. It should not be represented as a fully validated EF Core benchmark suite.

## **16. References, engineering summary and next milestone**

### **16.1 Official technical references**

| Topic                  | Reference                                                                                                                               |
| ---------------------- | --------------------------------------------------------------------------------------------------------------------------------------- |
| EF Core fundamentals   | [EF Core documentation](https://learn.microsoft.com/en-us/ef/core/?utm_source=chatgpt.com)                                              |
| Efficient querying     | [Efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying?utm_source=chatgpt.com)                   |
| Advanced performance   | [Advanced performance topics](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics?utm_source=chatgpt.com) |
| Tracking               | [Tracking versus no-tracking](https://learn.microsoft.com/en-us/ef/core/querying/tracking?utm_source=chatgpt.com)                       |
| Split queries          | [Single and split queries](https://learn.microsoft.com/en-us/ef/core/querying/single-split-queries?utm_source=chatgpt.com)              |
| Pagination             | [EF Core pagination](https://learn.microsoft.com/en-us/ef/core/querying/pagination?utm_source=chatgpt.com)                              |
| Updates                | [Efficient updating](https://learn.microsoft.com/en-us/ef/core/performance/efficient-updating?utm_source=chatgpt.com)                   |
| Set-based operations   | [ExecuteUpdate and ExecuteDelete](https://learn.microsoft.com/en-us/ef/core/saving/execute-insert-update-delete?utm_source=chatgpt.com) |
| Transactions           | [Using transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions?utm_source=chatgpt.com)                              |
| Concurrency            | [Handling concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/saving/concurrency?utm_source=chatgpt.com)                   |
| Interceptors           | [EF Core interceptors](https://learn.microsoft.com/en-us/ef/core/logging-events-diagnostics/interceptors?utm_source=chatgpt.com)        |
| Source code            | [dotnet/efcore](https://github.com/dotnet/efcore?utm_source=chatgpt.com)                                                                |
| SQLite execution plans | [EXPLAIN QUERY PLAN](https://sqlite.org/eqp.html?utm_source=chatgpt.com)                                                                |
| SQLite optimizer       | [SQLite query optimizer](https://sqlite.org/optoverview.html?utm_source=chatgpt.com)                                                    |
| Benchmarking           | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                  |

These references are supplied for further investigation and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                     | Engineering implication                |
| --------------------------------------------- | -------------------------------------- |
| LINQ is not SQL                               | Inspect generated SQL                  |
| SQL is not an execution plan                  | Inspect database execution             |
| Query compilation is not database execution   | Measure each layer separately          |
| DbContext is not thread-safe                  | Preserve unit-of-work ownership        |
| Context pooling is not connection pooling     | Diagnose them independently            |
| N+1 amplifies commands                        | Count statements per operation         |
| Identity resolution has costs and benefits    | Measure representative graphs          |
| No-tracking is not universally fastest        | Compare actual workloads               |
| Include can amplify result rows               | Evaluate projections and split queries |
| Streaming can retain connections              | Bound resource ownership               |
| Set-based updates bypass tracking             | Manage stale entity state              |
| Async APIs are provider-dependent             | Verify actual I/O behavior             |
| A timeout does not prove rollback             | Resolve authoritative outcomes         |
| ORM correctness is not financial correctness  | Enforce business invariants            |
| SQLite SQL results are not EF Core benchmarks | Preserve evidence boundaries           |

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

**BankPerf v0.9**

Lesson 67 — EF Core Performance Engineering

90 tests

Managed validation remains outstanding for v0.5–v0.9. Test counts represent Python regression coverage.

**BankPerf v0.10 — Next**

ADO.NET & Connection Pooling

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
| 67     | EF Core Performance Engineering        | v0.9     | Managed validation pending |
| 68     | ADO.NET & Connection Pooling           | v0.10    | Next                       |
| 69     | Redis Performance Engineering          | v0.11    | Pending                    |
| 70     | Messaging Performance Engineering      | v0.12    | Pending                    |
| 71     | API & Microservices Performance        | v0.13    | Pending                    |
| 72     | Container & Kubernetes Performance     | v0.14    | Pending                    |
| 73     | Distributed Tracing & Profiling        | v0.15    | Pending                    |
| 74     | End-to-End Performance Capstone        | v1.0     | Pending                    |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **64.42%**

67 of 104 lessons

Phase 05 coverage

# **56.25%**

9 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

9/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

37 lessons remaining. Progress represents curriculum coverage, not independently assessed mastery.

# **Next lesson — Lesson 68: ADO.NET & Connection Pooling**

Lesson 68 moves beneath EF Core into the database-provider layer.

We will investigate physical database connections, logical connection leases, wire protocols, command execution, result readers, transaction ownership and connection-pool internals.

### **Proposed BankPerf v0.10 architecture**

\#chatgpt-mermaid-\_r_63s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_63s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_63s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_63s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_63s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_63s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_63s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_63s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_63s\_ p{margin:0;}#chatgpt-mermaid-\_r_63s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_63s\_ .label text,#chatgpt-mermaid-\_r_63s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ .node rect,#chatgpt-mermaid-\_r_63s\_ .node circle,#chatgpt-mermaid-\_r_63s\_ .node ellipse,#chatgpt-mermaid-\_r_63s\_ .node polygon,#chatgpt-mermaid-\_r_63s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .rough-node .label text,#chatgpt-mermaid-\_r_63s\_ .node .label text,#chatgpt-mermaid-\_r_63s\_ .image-shape .label,#chatgpt-mermaid-\_r_63s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_63s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .rough-node .label,#chatgpt-mermaid-\_r_63s\_ .node .label,#chatgpt-mermaid-\_r_63s\_ .image-shape .label,#chatgpt-mermaid-\_r_63s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_63s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_63s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_63s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_63s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_63s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_63s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_63s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_63s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_63s\_ .icon-shape,#chatgpt-mermaid-\_r_63s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_63s\_ .icon-shape p,#chatgpt-mermaid-\_r_63s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_63s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_63s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_63s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_63s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_63s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_63s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_63s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_63s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_63s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_63s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_63s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_63s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_63s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_63s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .node rect,#chatgpt-mermaid-\_r_63s\_ .node circle,#chatgpt-mermaid-\_r_63s\_ .node ellipse,#chatgpt-mermaid-\_r_63s\_ .node polygon,#chatgpt-mermaid-\_r_63s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_63s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_63s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_63s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_63s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core applicationEF Core / Dapper / ADO.NETDbConnectionConnection poolIdle physical connection?Lease existing connectionCreate or wait for connectionDbCommandDatabase wire protocolDatabase execution engineDbDataReaderResult consumptionDispose logical connectionYesNo

### **Complete Lesson 68 prompt**

Start Lesson 68 — ADO.NET & Connection Pooling.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include ADO.NET architecture, provider factories, DbConnection, DbCommand, DbParameter, DbDataReader, DbTransaction, DataSet, DataTable, connected and disconnected data access, synchronous and asynchronous command execution, prepared commands, parameter binding, type conversion, sequential access, result buffering and streaming.

Include physical versus logical database connections, connection establishment, DNS, TCP, TLS, authentication, database session initialization, connection-string normalization, pool keys, connection reuse, connection reset, minimum and maximum pool sizes, idle connections, leased connections, connection lifetime, connection acquisition, pool waiting, pool exhaustion, pool fragmentation, connection leaks and provider-specific pooling behavior.

Include representative SQL Server TDS, PostgreSQL frontend/backend protocol and MySQL client/server protocol architecture. Explain command framing, parameter transmission, result metadata, row transfer, cancellation, multiplexing, prepared statements and protocol-specific limitations.

Include command timeout versus connection timeout, cancellation tokens, absolute deadlines, transaction ownership, ambient transactions, TransactionScope, enlistment, isolation levels, distributed transaction escalation, savepoints, MARS, multiple readers, connection resiliency, transient errors, unknown commit outcomes and financial idempotency.

Include mathematical models for connection-pool capacity, Little's Law, connection holding time, queueing, utilization, throughput, acquisition latency, timeout probability, connection-establishment overhead, network round trips, result transfer, materialization, memory allocation and database admission control.

Correlate ADO.NET behavior with Lessons 01–32 and 59–67, including database execution plans, locking, MVCC, transaction logs, operating-system scheduling, network latency, CLR internals, GC, async/await, ASP.NET Core request ownership and EF Core context pooling.

Compare Microsoft.Data.SqlClient, Npgsql, MySqlConnector, Microsoft.Data.Sqlite, raw ADO.NET, Dapper and EF Core. Distinguish portable contracts from provider-specific implementation details. Explain why SQLite cannot establish remote database connection-pool or wire-protocol performance.

Implement BankPerf v0.9 to v0.10 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–67. Detect actual .NET SDK, runtime, ASP.NET Core runtime, targeting packs, NuGet packages, database providers, local database services and diagnostic capabilities.

Where compatible execution is available, compile and independently validate inherited RuntimeLab, GcLab, AsyncLab, HttpLab and EfLab projects. Address inherited managed result-validation limitations where feasible without silently changing inherited behavior.

Implement a bounded C# ADO.NET laboratory covering parameterized queries, scalar commands, data readers, DTO materialization, sequential access, transactions, rollback, command batching, connection acquisition, connection reuse, connection ownership, cancellation and pool saturation.

Where actual compatible client/server database services are available, execute controlled connection-pool experiments covering cold connections, warm pooled connections, bounded concurrency, acquisition waits, connection holding time, pool exhaustion and recovery.

Where only SQLite is available, execute actual local relational command and transaction experiments and explicitly distinguish them from remote connection-pool behavior.

Implement an independent bounded Python connection-lease simulator or laboratory covering acquisition, release, queueing, timeout, cancellation, ownership validation, exception-safe cleanup and saturation. Clearly distinguish simulated pool behavior from actual ADO.NET provider behavior.

Measure validated operation counts, checksums, elapsed time, acquisition latency, connection holding time, command execution time, result consumption time, throughput, latency percentiles, failures, timeouts, maximum active leases, allocation and available process metrics.

Use bounded workloads, independent correctness validation, deterministic fixtures, explicit ownership, cancellation-safe cleanup and structured failure reporting. Do not fabricate physical connection counts, provider metrics or managed benchmark results.

If a suitable .NET SDK or database provider is unavailable, provide reproducible managed source code and execute Python orchestration, capability detection, relational experiments, pool-model experiments and regression tests. Explicitly report unavailable measurements.

Implement meaningful regression tests covering configuration bounds, connection ownership, duplicate release, pool capacity, timeout handling, cancellation, exception-safe release, transaction rollback, financial invariants, checksum validation, latency accounting, subprocess failures and inherited compatibility.

Execute the complete inherited and new regression suite.

Include representative ADO.NET provider source-code investigation, connection-pool diagrams, connection lease state machines, database protocol sequence diagrams, C# implementations, BenchmarkDotNet examples, EventPipe, dotnet-counters, dotnet-trace, provider diagnostics and database-native monitoring.

Include enterprise banking scenarios for payment APIs, transaction-history endpoints, connection-pool exhaustion, long-running transactions, slow readers, settlement batches, connection leaks, failover, retry storms, unknown transaction outcomes, financial correctness and database capacity protection.

Include practical laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit limitations.

Provide downloadable BankPerf v0.10 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 68 — ADO.NET & Connection Pooling&#x20;

**Lesson 67 completed at the curriculum level.** BankPerf v0.9 preserves all 59 inherited files, passes all 90 Python regression tests and includes 14 actual relational experiment runs with independently validated SQL read results.

Managed EF Core compilation, execution, allocation measurements and remote database-provider validation remain outstanding and will carry forward into Lesson 68.
