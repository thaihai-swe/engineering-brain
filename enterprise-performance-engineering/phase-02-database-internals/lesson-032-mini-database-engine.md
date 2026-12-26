# **Lesson 32 — Build a Mini Relational Database Engine**

**Phase 02 — Advanced Database Internals Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Attribute               | Details                                           |
| ----------------------- | ------------------------------------------------- |
| Lesson                  | 32 of 104                                         |
| Phase                   | 02 of 08                                          |
| Phase lesson            | 12 of 12                                          |
| Difficulty              | Principal Engineer / Database Engine Architect    |
| Capstone                | MiniDB v1.0                                       |
| Implementation language | Python, with native C experiments                 |
| Reference engines       | SQL Server, PostgreSQL, MySQL InnoDB              |
| Business domain         | Enterprise banking, ledger and payment processing |

This is the final integration capstone of Phase 02.

Throughout Lessons 21–31, we investigated individual database subsystems. The objective today is to connect those subsystems into a coherent relational database architecture.

The most difficult part of building a database is not implementing a B+ tree, a SQL parser, a hash join or even a transaction manager independently.

It is ensuring that **all these components cooperate without violating transactional correctness, durability, query semantics or resource constraints.**

We will distinguish three levels of completion:

- **Implemented:** executable functionality in the capstone source.
- **Validated:** functionality exercised by actual automated tests.
- **Architectural target:** functionality designed but not yet fully integrated.

MiniDB v1.0 is an educational database engine, not a production-ready replacement for PostgreSQL, SQL Server or MySQL.

# **1. Phase 02 integration review**

## **1.1 Source-code inventory**

I inspected the actual MiniDB v0.11 archive and the available earlier packages before implementing this capstone.

The v0.11 archive contains the optimizer, statistics, transaction manager, lock manager, WAL manager, hardware-aware aggregate and their associated tests.

The original v0.2–v0.5 storage and execution modules were not present among the available source packages. Consequently, I have not claimed to integrate those original implementations into the persistent transaction path.

This is an important distinction between completing the curriculum and completing every component of a database engine.

| Lesson | Subsystem                | Capstone status                                 |
| ------ | ------------------------ | ----------------------------------------------- |
| 21     | Database architecture    | Architecture consolidated                       |
| 22     | Physical rows and pages  | New derived slotted-page export                 |
| 23     | B+ tree                  | Persistent integration pending                  |
| 24     | Buffer pool              | Persistent integration pending                  |
| 25     | Execution engine         | New in-memory physical executor                 |
| 26     | Query optimizer          | Actual implementation reused                    |
| 27     | Cardinality estimation   | Actual implementation reused                    |
| 28     | Transaction manager      | Actual implementation reused                    |
| 29     | Lock manager and latches | Actual implementation reused                    |
| 30     | WAL and recovery         | Actual implementation reused                    |
| 31     | Hardware optimization    | Actual implementation reused                    |
| 32     | End-to-end integration   | Restricted SQL-to-durable-data path implemented |

## **1.2 Capstone deliverables**

**MiniDB v1.0 — Integration milestone**

Python source, native C benchmark, documentation and automated tests

Download complete source-code package

Automated tests passed

# **35 / 35**

New integration tests

# **6**

Inherited regression tests

# **29**

SQL differential comparisons

# **17**

Tests were actually executed. The package is a partial integration milestone, not a complete disk-page-backed database engine.

The most important new capabilities are:

- A restricted SQL parser and semantic binder.
- A persistent schema catalog.
- Typed row insertion and replacement.
- Integration of transaction-visible data with the inherited cost-based optimizer.
- Physical nested-loop, hash and merge join execution.
- Sorting, projection and aggregation.
- Statement-consistent multi-table queries.
- A durable banking transfer API with idempotency checks.
- A checksummed slotted-page snapshot export.
- Differential testing against SQLite.

# **2. Complete relational database architecture**

## **2.1 Target architecture**

Implemented in restricted form

Persistent integration pending

A production relational database normally contains several distinct architectural planes.

| Plane               | Responsibilities                                  |
| ------------------- | ------------------------------------------------- |
| Query processing    | Parsing, binding, optimization and execution      |
| Storage             | Pages, records, indexes and free-space management |
| Transactions        | Atomicity, isolation and visibility               |
| Recovery            | WAL, checkpoints, redo and undo                   |
| Resource management | Memory, CPU, scheduling and I/O                   |
| Metadata            | Catalog, statistics and schema versions           |
| Operations          | Backup, monitoring, security and maintenance      |

These planes cannot be designed independently without defining their interaction contracts.

## **2.2 Actual MiniDB v1.0 architecture**

\#chatgpt-mermaid-\_r_5pl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5pl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5pl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5pl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5pl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5pl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5pl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5pl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5pl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5pl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5pl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5pl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5pl\_ p{margin:0;}#chatgpt-mermaid-\_r_5pl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5pl\_ .label text,#chatgpt-mermaid-\_r_5pl\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ .node rect,#chatgpt-mermaid-\_r_5pl\_ .node circle,#chatgpt-mermaid-\_r_5pl\_ .node ellipse,#chatgpt-mermaid-\_r_5pl\_ .node polygon,#chatgpt-mermaid-\_r_5pl\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .rough-node .label text,#chatgpt-mermaid-\_r_5pl\_ .node .label text,#chatgpt-mermaid-\_r_5pl\_ .image-shape .label,#chatgpt-mermaid-\_r_5pl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5pl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .rough-node .label,#chatgpt-mermaid-\_r_5pl\_ .node .label,#chatgpt-mermaid-\_r_5pl\_ .image-shape .label,#chatgpt-mermaid-\_r_5pl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5pl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5pl\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5pl\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5pl\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5pl\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5pl\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5pl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5pl\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5pl\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5pl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5pl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5pl\_ .icon-shape,#chatgpt-mermaid-\_r_5pl\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5pl\_ .icon-shape p,#chatgpt-mermaid-\_r_5pl\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5pl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5pl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5pl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5pl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5pl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5pl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5pl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5pl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5pl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5pl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5pl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5pl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5pl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5pl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5pl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5pl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .node rect,#chatgpt-mermaid-\_r_5pl\_ .node circle,#chatgpt-mermaid-\_r_5pl\_ .node ellipse,#chatgpt-mermaid-\_r_5pl\_ .node polygon,#chatgpt-mermaid-\_r_5pl\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5pl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5pl\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5pl\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5pl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5pl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL SELECTParserSchema and type validationStatement snapshotVisible relationmaterializationTransient primary-key lookupStatistics collectionv0.6 cost-based optimizerv1.0 physical executorQuery resultTyped write or payment APIv0.9 logical locksv0.8 private transactionwritesv0.10 WAL commitfsyncPublish committed versionsDerived slotted-page export

The authoritative persistent representation remains the WAL.

On restart, MiniDB reconstructs committed in-memory versions by replaying the WAL.

It does not yet retrieve authoritative table records through a persistent heap and buffer pool.

This architecture resembles a small redo-log-backed in-memory database more closely than a conventional disk-oriented relational database.

## **2.3 Integration contracts**

| Component          | Required contract                           |
| ------------------ | ------------------------------------------- |
| Parser             | Reject unsupported or malformed syntax      |
| Binder             | Resolve every referenced column and type    |
| Optimizer          | Preserve relational semantics               |
| Executor           | Honor selected physical operator properties |
| MVCC               | Supply rows visible at the correct snapshot |
| Lock manager       | Protect conflicting logical operations      |
| WAL manager        | Persist commit before acknowledging success |
| Recovery           | Reconstruct committed state consistently    |
| Index manager      | Never hide a visible matching row           |
| Buffer pool        | Never evict pinned pages                    |
| Checkpoint manager | Never discard required recovery history     |

A database engine is correct only when these contracts remain valid across concurrency, failures and recovery.

# **3. SQL parser, binder and schema catalog**

## **3.1 Query compilation pipeline**

Consider:

```sql
SELECT SUM(l.amount)
FROM ledger AS l
JOIN accounts AS a
    ON l.account = a.id
WHERE l.amount >= 100
GROUP BY a.id;
```

The compilation process is:

```plaintext
SQL text
    ↓
Tokens
    ↓
Parsed query representation
    ↓
Bound column references
    ↓
Logical relations and predicates
    ↓
Physical alternatives
    ↓
Selected execution plan
```

The parser identifies syntax.

The binder establishes meaning.

The optimizer determines how to execute that meaning efficiently.

## **3.2 Supported SQL grammar**

The new MiniDB parser implements a deliberately restricted grammar.

```plaintext
query :=
    SELECT projection
    FROM table_reference
    { JOIN table_reference ON column = column }
    [ WHERE predicate { AND predicate } ]
    [ GROUP BY column ]
    [ ORDER BY column { , column } ]

projection :=
      column { , column }
    | SUM ( column )

table_reference :=
    identifier AS identifier

column :=
    identifier . identifier

predicate :=
    column comparison literal

comparison :=
    = | < | <= | > | >=

literal :=
    integer | string | NULL
```

Aggregate queries cannot currently include `ORDER BY`.

The grouped aggregate syntax returns the grouping key automatically through MiniDB's structured result format. This is not a complete implementation of standard SQL projection semantics.

## **3.3 Lexer implementation**

The lexer converts SQL characters into tokens.

The new `engine_v1.py` uses a regular expression recognizing:

```python
TOKEN = re.compile(
    r"\s*(?:(-?\d+)|"
    r"('(?:[^']|'')*')|"
    r"([A-Za-z_][A-Za-z_0-9]*)|"
    r"(<=|>=|[(),.*=<>;]))"
)
```

For example:

```sql
SELECT a.balance
FROM accounts AS a
WHERE a.id = 101;
```

Produces conceptually:

```python
[
    "SELECT", "a", ".", "balance",
    "FROM", "accounts", "AS", "a",
    "WHERE", "a", ".", "id",
    "=", "101"
]
```

A parser then consumes these tokens using methods such as:

```python
def eat(self, token):
    if self.peek() == token:
        self.i += 1
        return True
    return False


def need(self, token):
    if not self.eat(token):
        raise ValueError(
            "expected " + token
        )
```

This is a small recursive-descent-style parser with direct construction of query components.

It does not yet implement a general expression AST, operator precedence or nested subqueries.

## **3.4 Parser versus binder**

The following statement is syntactically valid:

```sql
SELECT a.nonexistent
FROM accounts AS a;
```

But it is semantically invalid.

The binder checks:

```python
types = {
    alias + "." + column: datatype
    for alias, schema in schemas.items()
    for column, datatype in schema.items()
}
```

A referenced column must exist in this mapping.

The binder also rejects incompatible join-key types and attempts to apply `SUM` to text columns.

## **3.5 Persistent schema catalog**

The capstone introduces a reserved internal table:

```plaintext
__schema
```

A schema entry is represented as:

```python
{
    "name": "accounts",
    "columns": {
        "id": "INT",
        "balance": "INT",
        "currency": "TEXT"
    }
}
```

Schema records are stored using the existing durable transaction mechanism.

After restart, the catalog is reconstructed from WAL replay alongside ordinary table data.

The schema definition API is:

```python
db.define(
    "accounts",
    {
        "id": "INT",
        "balance": "INT",
        "currency": "TEXT"
    }
)
```

DDL is restricted to an offline administrative operation with no active transactions.

Table creation and catalog publication currently use separate WAL operations. A crash between them can leave an empty table without a catalog entry; retrying the definition can recover that case.

A production engine should make catalog and physical object creation one atomic DDL transaction.

## **3.6 Data type system**

| Type          | Representation | Constraints                |
| ------------- | -------------- | -------------------------- |
| `INT`         | Python integer | Signed 64-bit input        |
| `TEXT`        | Python string  | No collation configuration |
| `NULL`        | Python `None`  | Allowed except primary key |
| Primary key   | `id` field     | Non-null integer           |
| Aggregate sum | Python integer | Arbitrary precision        |

Supported signed integer range:

\\[ -2^{63}\leq x\leq2^{63}-1 \\]

For monetary values represented at scale four:

\\[ \text{monetary amount}=\frac{\text{integer units}}{10000} \\]

For example:

```python
balance_units = 1250050
```

Represents:

```plaintext
125.0050
```

The currency scale remains an application contract, not a native SQL decimal type.

## **3.7 SQL NULL semantics**

SQL uses three-valued logic.

| Expression    | SQL result |
| ------------- | ---------- |
| `10 = 10`     | TRUE       |
| `10 = 20`     | FALSE      |
| `NULL = 10`   | UNKNOWN    |
| `NULL = NULL` | UNKNOWN    |

For a `WHERE` predicate, only TRUE rows survive.

The inherited predicate implementation treats comparisons involving NULL as non-matching, which is appropriate for the restricted conjunction-based filter grammar.

A full expression engine must preserve UNKNOWN explicitly when implementing `NOT`, `OR`, `CASE`, outer joins and more complex expressions.

## **3.8 SQL Server, PostgreSQL and MySQL comparison**

| Component         | SQL Server                    | PostgreSQL                    | MySQL                                                       |
| ----------------- | ----------------------------- | ----------------------------- | ----------------------------------------------------------- |
| Parser            | T-SQL grammar                 | PostgreSQL SQL grammar        | MySQL SQL grammar                                           |
| Semantic analysis | Binding and algebrization     | Parse analysis                | Name resolution and preparation                             |
| Catalog           | System catalogs               | `pg_catalog`                  | Transactional data dictionary                               |
| Type system       | Extensive                     | Extensible                    | Extensive                                                   |
| DDL transactions  | Many operations transactional | Broad transactional DDL       | Atomic DDL for supported operations, often implicit commits |
| MiniDB equivalent | Restricted parser and catalog | Restricted parser and catalog | Restricted parser and catalog                               |

# **4. Persistent storage, slotted pages, B+ trees and buffer pool**

## **4.1 Physical storage target**

The intended page-backed engine follows this structure:

```plaintext
Database
 ├── Catalog
 ├── Heap files
 │    ├── Page 0
 │    ├── Page 1
 │    └── Page N
 ├── Index files
 │    ├── Root page
 │    ├── Internal pages
 │    └── Leaf pages
 ├── Free-space metadata
 └── WAL files
```

The page-storage layer should not need to understand SQL syntax.

It should expose operations such as:

```python
allocate_page()
read_page(page_id)
write_page(page_id, data)
sync()
```

Higher layers interpret page contents as heap records, index nodes or catalog metadata.

## **4.2 Implemented slotted-page export**

The capstone adds `snapshot_pages.py`.

It creates a persistent export of committed rows using checksummed 4096-byte pages.

Slot directory grows downward; record payloads grow upward. Diagram is not to byte scale.

The binary header format is:

```python
PAGE = 4096

HEADER = struct.Struct("<4sIHHI")
SLOT = struct.Struct("<HH")
```

| Field            | Bytes |
| ---------------- | ----- |
| Magic identifier | 4     |
| Page ID          | 4     |
| Record count     | 2     |
| Payload start    | 2     |
| CRC32            | 4     |
| Total header     | 16    |

Each slot occupies four bytes.

## **4.3 Page capacity mathematics**

For fixed-size records of \\(R\\) bytes:

\\[ N\_{\max} = \left\lfloor \frac{P-H}{R+S} \right\rfloor \\]

Where:

- \\(P=4096\\): page size.
- \\(H=16\\): header size.
- \\(S=4\\): slot size.

### **Slotted-page capacity model**

Serialized record size**64 bytes**

Records per page

# **60**

Unused bytes

# **0**

Fixed-width theoretical capacity. The actual export uses variable-length JSON records.

For 64-byte records:

\\[ N\_{\max}=\left\lfloor\frac{4080}{68}\right\rfloor=60 \\]

The new export validates page checksums, slot bounds, page identifiers and overlapping record ranges.

## **4.4 Durable export protocol**

```plaintext
Capture committed state under engine mutex
    ↓
Serialize records into temporary page file
    ↓
Flush and fsync temporary file
    ↓
Atomically replace destination file
    ↓
fsync destination directory
```

Example:

```python
from snapshot_pages import export, scan

csn = export(db, "committed.pages")

for record in scan("committed.pages"):
    print(record)
```

The export excludes uncommitted private transaction writes.

It is a derived representation, not an authoritative heap file.

It cannot currently be used to restore a database or truncate the WAL.

## **4.5 B+ tree integration target**

The earlier B+ tree architecture used leaf entries mapping keys to record identifiers.

A persistent record identifier typically contains:

```python
@dataclass(frozen=True)
class RecordId:
    page_id: int
    slot_id: int
```

For transaction-aware integration, the index must additionally account for record version visibility.

Consider an indexed value updated from 100 to 200.

```plaintext
Old snapshot sees: 100
New snapshot sees: 200
```

Removing the old index entry immediately could make the old snapshot unable to find its visible version.

Possible designs include retaining version-specific entries until vacuum, indexing version chains, or using an undo-based reconstruction architecture.

## **4.6 Actual index implementation in v1.0**

The current query path constructs a transient primary-key lookup over statement-visible rows using the inherited `memory_index()` implementation.

```plaintext
Visible rows
    ↓
Hash mapping: primary key → row references
    ↓
Equality lookup
```

This enables the optimizer to consider index access and index nested-loop alternatives.

However:

- The lookup is rebuilt during query preparation.
- It is not a persistent B+ tree.
- It does not reduce the initial visible-row materialization cost.
- Its construction cost is not included in the inherited optimizer cost model.

Therefore, an `IndexSeek` in MiniDB's plan is not equivalent to a production SQL Server or InnoDB index seek.

## **4.7 Buffer pool target architecture**

\#chatgpt-mermaid-\_r_5tp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5tp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5tp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5tp\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5tp\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5tp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5tp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5tp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5tp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5tp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5tp\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5tp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5tp\_ p{margin:0;}#chatgpt-mermaid-\_r_5tp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5tp\_ .label text,#chatgpt-mermaid-\_r_5tp\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ .node rect,#chatgpt-mermaid-\_r_5tp\_ .node circle,#chatgpt-mermaid-\_r_5tp\_ .node ellipse,#chatgpt-mermaid-\_r_5tp\_ .node polygon,#chatgpt-mermaid-\_r_5tp\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .rough-node .label text,#chatgpt-mermaid-\_r_5tp\_ .node .label text,#chatgpt-mermaid-\_r_5tp\_ .image-shape .label,#chatgpt-mermaid-\_r_5tp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5tp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .rough-node .label,#chatgpt-mermaid-\_r_5tp\_ .node .label,#chatgpt-mermaid-\_r_5tp\_ .image-shape .label,#chatgpt-mermaid-\_r_5tp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5tp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5tp\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5tp\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5tp\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5tp\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5tp\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5tp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5tp\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5tp\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5tp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5tp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5tp\_ .icon-shape,#chatgpt-mermaid-\_r_5tp\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5tp\_ .icon-shape p,#chatgpt-mermaid-\_r_5tp\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5tp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5tp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5tp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5tp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5tp\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5tp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5tp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5tp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5tp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5tp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5tp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5tp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5tp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .node rect,#chatgpt-mermaid-\_r_5tp\_ .node circle,#chatgpt-mermaid-\_r_5tp\_ .node ellipse,#chatgpt-mermaid-\_r_5tp\_ .node polygon,#chatgpt-mermaid-\_r_5tp\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5tp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5tp\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5tp\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5tp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5tp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Heap or index operatorFetch pagePage resident?Pin existing frameSelect unpinned victimDirty victim?Ensure WAL durable thenflushRead requested pageAcquire page latchRead or modifyRelease latchUnpinYesNoYesNo

The key invariant connecting Lessons 24 and 30 is:

\\[ \text{durableLSN}\geq\text{pageLSN} \\]

Before a dirty page is written to persistent storage, the WAL records needed to recover that page must already be durable.

The current MiniDB implementation does not have page LSNs or a page-backed dirty-buffer flushing path. This invariant is a requirement for the next storage integration, not an implemented feature.

# **5. Logical planning, cost-based optimization and cardinality estimation**

## **5.1 Logical relational algebra**

Consider:

```sql
SELECT SUM(l.amount)
FROM ledger AS l
JOIN accounts AS a
    ON l.account = a.id
WHERE l.amount >= 100
GROUP BY a.id;
```

A conceptual relational algebra expression is:

\\[ \gamma\_{a.id;\ SUM(l.amount)} \left( \sigma\_{l.amount\geq100} \left( L\bowtie\_{l.account=a.id}A \right) \right) \\]

Where:

| Symbol        | Meaning                  |
| ------------- | ------------------------ |
| \\(\sigma\\)  | Selection                |
| \\(\pi\\)     | Projection               |
| \\(\bowtie\\) | Join                     |
| \\(\gamma\\)  | Grouping and aggregation |

The optimizer can push the selection into the ledger relation:

\\[ \gamma\_{a.id;\ SUM(l.amount)} \left( \sigma\_{l.amount\geq100}(L) \bowtie\_{l.account=a.id}A \right) \\]

This reduces the number of rows entering the join.

## **5.2 Logical transformation**

**Before pushdown**

**After pushdown**

This transformation is valid for the deterministic local predicates and inner joins supported by MiniDB.

Outer joins require additional transformation rules and correctness conditions.

## **5.3 Actual optimizer integration**

The capstone reuses:

```plaintext
optimizer_v06.py
statistics_v07.py
```

The SQL front end constructs:

```python
Relation(...)
Predicate(...)
Edge(...)
```

These are the existing optimizer's bound relation, filter and join-edge representations.

The integration performs:

```python
relations, edges = prepare(
    relations,
    edges,
    statistics_catalog
)

optimizer = MemoryOptimizer(
    relations,
    edges
)

plan = optimizer.optimize(
    columns=tuple(columns),
    value_key=value_column,
    group_key=group_column,
    order_by=tuple(order_columns)
)
```

`MemoryOptimizer` excludes partitioned hash join alternatives because the new executor does not implement external hash partition spilling.

An optimizer must not select physical operators that its executor cannot run.

## **5.4 Cardinality estimation**

For a base relation containing \\(N\\) rows and predicate selectivity \\(s\\):

\\[ N\_{\text{filtered}}=N\times s \\]

For two independent predicates:

\\[ N\_{\text{filtered}}=N\times s_1\times s_2 \\]

However, independence frequently fails for financial data.

Suppose:

```plaintext
Transactions: 1,000,000
Country = SG: 20%
Currency = SGD: 25%
Both conditions: 18%
```

Independence estimate:

\\[ 1000000\times0.20\times0.25=50000 \\]

Actual cardinality:

\\[ 1000000\times0.18=180000 \\]

Q-error:

\\[ Q=\frac{180000}{50000}=3.6 \\]

The inherited v0.7 statistics adapter uses sampled joint predicate evaluation to improve estimates for correlated predicates.

It also supports most-common-value information, numeric histograms, distinct-value statistics and sampled join-frequency overlap.

## **5.5 Join cardinality**

The conventional uniform equijoin approximation is:

\\[ |R\bowtie S| \approx \frac{|R|\times|S|} {\max(V(R,k),V(S,k))} \\]

The exact equality-join cardinality is:

\\[ |R\bowtie S| = \sum\_{v\neq NULL}f_R(v)f_S(v) \\]

The inherited estimator approximates this frequency overlap using sampled, predicate-conditioned rows.

This is useful for demonstrating skew and correlation, although rare values absent from the sample can produce inaccurate estimates.

## **5.6 An integration defect discovered by testing**

The initial capstone test run exposed a real compatibility issue.

An older transaction snapshot could see an empty ledger table.

The inherited relation adapter correctly reported zero distinct values for its empty columns, but the inherited optimizer rejected NDV statistics below one.

The failing path was:

```plaintext
Empty snapshot-visible relation
    ↓
NDV = 0
    ↓
Optimizer validation
    ↓
ValueError
```

The integration now normalizes NDV values for the optimizer's cost-model interface:

```python
relation.ndv = {
    column: max(1, ndv)
    for column, ndv in relation.ndv.items()
}
```

The true relation cardinality remains zero.

This is a compatibility adjustment for estimation, not a modification of actual data.

The snapshot-join regression test passed after the correction.

This demonstrates why subsystem integration testing is essential: two individually reasonable interfaces can disagree on edge-case semantics.

## **5.7 Memo-based join enumeration**

For three relations:

```plaintext
Accounts
Payments
Ledger
```

The optimizer can consider alternatives such as:

```plaintext
(Accounts JOIN Payments) JOIN Ledger

Accounts JOIN (Payments JOIN Ledger)

(Ledger JOIN Accounts) JOIN Payments
```

Each logical relation subset can have multiple physical implementations.

Illustrative connected join graph. Memo groups retain alternatives according to delivered physical properties.

The inherited optimizer uses bottom-up dynamic programming and retains low-cost plans for relevant ordering properties.

It is not a complete industrial Cascades implementation.

## **5.8 Cost-model limitations**

A simplified physical cost model is:

\\[ C= C\_{\text{page access}} + C\_{\text{tuple processing}} + C\_{\text{comparison}} + C\_{\text{hash}} + C\_{\text{sort}} + C\_{\text{output}} \\]

The current integration omits several important costs:

| Omitted cost                    | Consequence                           |
| ------------------------------- | ------------------------------------- |
| Visible-row materialization     | Scan costs understated                |
| Transient index construction    | Index plans appear artificially cheap |
| Per-query statistics collection | Planning overhead understated         |
| Python object memory            | Memory estimates imprecise            |
| MVCC version traversal          | Old snapshots may cost more           |
| CPU cache behavior              | Hardware locality not modeled         |
| Lock contention                 | Concurrent latency not predicted      |

A production optimizer would maintain statistics and persistent indexes independently rather than rebuild them for every query.

# **6. Physical execution engine**

## **6.1 Execution architecture**

The new executor accepts a selected `Plan` object and evaluates its physical operators.

```python
rows, plan_text = db.query(
    tx,
    sql
)
```

The query returns:

```plaintext
Result rows
+
Human-readable estimated execution plan
```

The plan describes estimated costs and cardinalities. It does not currently include measured per-operator runtime counters.

## **6.2 Implemented physical operators**

| Operator            | Implementation                                                    |
| ------------------- | ----------------------------------------------------------------- |
| TableScan           | Visible materialized relation                                     |
| IndexSeek           | Transient lookup                                                  |
| IndexScan           | Ordered transient access                                          |
| IndexRange          | Inherited access contract; restricted SQL does not expose BETWEEN |
| NestedLoop          | Pairwise join evaluation                                          |
| IndexNestedLoop     | Parameterized lookup                                              |
| HashJoin            | In-memory hash table                                              |
| MergeJoin           | Ordered group merge                                               |
| Sort                | Python sorting                                                    |
| Project             | Column selection                                                  |
| HashAggregate       | In-memory grouping                                                |
| StreamAggregate     | Ordered group aggregation                                         |
| Limit               | Executor support; not exposed by SQL grammar                      |
| PartitionedHashJoin | Excluded from optimization                                        |

The executor materializes intermediate results as Python lists.

This is a correctness-oriented implementation, not the bounded-memory Volcano runtime originally designed in Lesson 25.

## **6.3 Nested-loop join**

\\[ C\_{\text{NL}}\approx O(NM) \\]

Conceptually:

```python
for left_row in left:
    for right_row in right:

        joined = combine(
            left_row,
            right_row
        )

        if match_edges(joined, edges):
            yield joined
```

Advantages include simplicity and support for arbitrary residual join predicates.

The major disadvantage is the potentially quadratic number of comparisons.

## **6.4 Hash join**

The implemented hash join constructs a mapping from right-side join keys to matching rows.

```python
hash_table = defaultdict(list)

for row in right:
    if row[right_key] is not None:
        hash_table[row[right_key]].append(row)
```

Probe:

```python
for row in left:

    key = row[left_key]

    if key is not None:

        for match in hash_table.get(key, ()):
            yield combine(row, match)
```

Residual join conditions are evaluated before output.

Expected complexity under suitable hashing assumptions:

\\[ O(N+M+K) \\]

Where \\(K\\) is the number of output matches.

Duplicate keys can make \\(K\\) very large, even when input sizes are modest.

## **6.5 Merge join**

Merge join processes ordered inputs.

### **Duplicate-aware merge join**

Left

1

2

2

4

7

Right

2

2

3

4

8

Key 2: two left × two right

**4 matches**

Key 4: one left × one right

**1 match**

Total: five output rows. Duplicate groups must produce the full matching cross product.

For already ordered inputs:

\\[ C\_{\text{merge}}\approx O(N+M+K) \\]

If sorting is necessary:

\\[ C\_{\text{total}} \approx O(N\log N+M\log M+K) \\]

The implemented merge join groups equal keys and retains the matching right-side group while processing the left group.

## **6.6 Aggregation**

The aggregate result includes:

```python
{
    "group_key": 101,
    "count_rows": 5,
    "count_values": 4,
    "sum_units": 125000
}
```

This distinguishes:

- Total matching rows.
- Non-NULL aggregate values.
- Exact sum.
- Grouping key.

For an empty scalar aggregate:

```python
{
    "group_key": None,
    "count_rows": 0,
    "count_values": 0,
    "sum_units": None
}
```

An empty grouped aggregate produces no groups.

## **6.7 Physical property correctness**

The optimizer advertises ordering properties.

For example:

```plaintext
MergeJoin
    Delivered order: a.id
```

A stream aggregate can exploit that order.

If an executor fails to preserve an advertised order, a stream aggregate may incorrectly produce multiple groups for the same key.

Therefore, physical properties are correctness contracts, not merely performance annotations.

## **6.8 Row versus batch execution**

The v0.11 packed numeric aggregate remains available through the inherited API:

```python
count, total = db.filtered_sum(
    tx,
    table,
    status="status",
    amount="amount_units"
)
```

The current SQL executor does not automatically translate a SQL aggregate into this packed execution kernel.

A future physical operator could be:

```plaintext
BatchScan
    ↓
VectorFilter
    ↓
VectorAggregate
```

The optimizer would then compare row-oriented and batch-oriented alternatives using a conversion-aware cost model.

# **7. Transaction manager, MVCC and operator visibility**

## **7.1 Transaction lifecycle**

\#chatgpt-mermaid-\_r_61n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_61n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_61n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_61n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_61n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_61n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_61n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_61n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_61n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_61n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_61n\_ p{margin:0;}#chatgpt-mermaid-\_r_61n\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_61n\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_61n\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_61n\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_61n\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_61n\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_61n\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_61n\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_61n\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_61n\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_61n\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_61n\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_61n\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_61n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_61n\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_61n\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_61n\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_61n\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .cluster-label,#chatgpt-mermaid-\_r_61n\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_61n\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_61n\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_61n\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_61n\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_61n\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_61n\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_61n\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_61n\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_61n\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_61n\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_61n\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_61n\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_61n\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_61n\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ACTIVECOMMITTINGABORTEDCOMMITTEDCommitRollback or conflictDurable WAL andpublication

MiniDB retains the actual v0.8 transaction implementation and its extensions.

Each transaction contains:

```python
xid
snapshot
isolation
state
writes
bases
savepoints
statement_csn
commit_csn
```

Private writes are not published until commit.

## **7.2 MVCC visibility**

For a committed version \\(v\\) and snapshot boundary \\(S\\):

\\[ visible(v,S)\iff v.csn\leq S \\]

Among eligible versions, the newest visible version is selected.

A transaction's own private writes take precedence.

### **Version-chain visibility**

## **7.3 Snapshot isolation versus read committed**

| Property                  | Snapshot              | Read committed        |
| ------------------------- | --------------------- | --------------------- |
| Visibility boundary       | Transaction snapshot  | Statement snapshot    |
| Repeated reads            | Stable committed view | May see newer commits |
| Dirty reads               | Prevented             | Prevented             |
| Own writes visible        | Yes                   | Yes                   |
| Write conflict validation | Implemented           | Implemented           |
| Full serializability      | Not guaranteed        | Not guaranteed        |

Snapshot isolation can still permit write skew.

## **7.4 Statement consistency across operators**

This is one of the most important new integrations.

The query path wraps planning and execution in:

```python
with self.statement(tx):

    # Resolve schemas.
    # Materialize visible relations.
    # Collect statistics.
    # Optimize.
    # Execute physical plan.
```

For read committed, the statement boundary is captured once.

Without this mechanism, a multi-table query could observe:

```plaintext
Accounts before payment commit
+
Ledger after payment commit
```

Such a mixed snapshot might report an inconsistent financial state.

With one statement boundary, both relations are read using the same committed visibility horizon.

## **7.5 Actual snapshot-join regression test**

The integration test performs:

```plaintext
T1 begins snapshot transaction.

T2 transfers funds.
T2 commits account and ledger changes.

T1 joins ledger and accounts.
```

Expected result:

```plaintext
SUM(ledger.amount) = NULL
```

T1 began before the ledger entries existed.

The test passed after the zero-NDV compatibility fix described earlier.

## **7.6 First-committer-wins validation**

For each modified key, the transaction remembers its base committed version.

At commit:

\\[ CSN\_{\text{current head}} = CSN\_{\text{original base}} \\]

If the equality does not hold, the transaction has encountered a conflicting committed modification.

The inherited engine aborts the conflicting transaction rather than silently overwriting the newer version.

## **7.7 Write skew remains possible**

Suppose two accounts jointly satisfy a business constraint:

\\[ balance_A+balance_B\geq100 \\]

Two transactions read the same snapshot and independently reduce different balances.

Neither modifies the other's row.

Both can commit under ordinary snapshot isolation, potentially violating the cross-row invariant.

Preventing this requires an appropriate serialization strategy, such as:

- Explicit locking of all rows participating in the invariant.
- A shared constraint record.
- Serializable transaction processing.
- Predicate or range locking where appropriate.

MiniDB does not implement general serializable snapshot isolation or predicate locking.

# **8. Logical locks, latches and deadlock handling**

## **8.1 Locks versus latches**

| Characteristic    | Logical lock               | Physical latch                        |
| ----------------- | -------------------------- | ------------------------------------- |
| Protects          | Transactional resources    | In-memory structures                  |
| Lifetime          | Often transaction duration | Short critical section                |
| Example           | Account row                | B-tree page                           |
| Deadlock handling | Wait-for graph or timeout  | Usually strict acquisition discipline |
| Purpose           | Isolation                  | Structural correctness                |

A transaction may hold a logical account lock for its entire duration while acquiring and releasing page latches many times.

## **8.2 Inherited lock compatibility matrix**

| Held / Requested | IS  | IX  | S   | U   | SIX | X  |
| ---------------- | --- | --- | --- | --- | --- | -- |
| IS               | Yes | Yes | Yes | Yes | Yes | No |
| IX               | Yes | Yes | No  | No  | No  | No |
| S                | Yes | No  | Yes | Yes | No  | No |
| U                | Yes | No  | Yes | No  | No  | No |
| SIX              | Yes | No  | No  | No  | No  | No |
| X                | No  | No  | No  | No  | No  | No |

The inherited implementation uses intention locks at table level and shared, update or exclusive modes at key level.

It includes FIFO waiting, lock conversion, timeouts and cycle detection.

## **8.3 Deadlock detection**

The lock manager constructs a directed wait-for graph.

\\[ G=(V,E) \\]

An edge:

\\[ T_i\rightarrow T_j \\]

Means transaction \\(T_i\\) is waiting for transaction \\(T_j\\), including relevant FIFO queue dependencies.

A cycle indicates deadlock.

The inherited implementation aborts the transaction whose lock acquisition detects the cycle.

## **8.4 Ordered account locking**

The banking transfer API acquires account locks in ascending account-ID order.

```python
for account_id in sorted(
    (source, target)
):
    self.lock_key(
        tx,
        "accounts",
        account_id
    )
```

This prevents the classic two-account lock-order inversion among transfers using the same protocol.

It does not prove that every possible database workload is deadlock-free.

## **8.5 Latch integration status**

The inherited writer-preference `RWLatch` remains in the package and its tests are retained.

However, the new query path uses the inherited transaction mutex and materialized relations rather than concurrent page-level B+ tree traversal.

A future page-backed engine must integrate latches with buffer pins, page splits, page deletion and recovery.

# **9. WAL, checkpoints and crash recovery**

## **9.1 Actual durability model**

The existing v0.10 WAL implementation uses:

```plaintext
Length
CRC32
JSON record payload
```

A commit record contains the complete transaction write set.

Conceptually:

```json
{
  "type": "COMMIT",
  "csn": 42,
  "xid": 101,
  "writes": [
    ["accounts", 1, {"id": 1, "balance": 70}],
    ["accounts", 2, {"id": 2, "balance": 130}]
  ]
}
```

The actual rows also contain their other fields, such as currency.

## **9.2 Commit protocol**

This is a redo-only architecture.

Uncommitted modifications remain in private transaction memory and are not written into authoritative data pages.

Consequently, crash recovery does not need to undo uncommitted page modifications.

## **9.3 Force/no-force and steal/no-steal**

| Policy   | Meaning                                                         |
| -------- | --------------------------------------------------------------- |
| Force    | Commit requires modified data pages to be persisted             |
| No-force | Commit can complete with durable WAL only                       |
| Steal    | Uncommitted dirty pages may reach disk                          |
| No-steal | Uncommitted modifications do not reach authoritative data pages |

MiniDB's private-write architecture resembles a no-steal/no-force design at the conceptual transaction level.

It does not implement a conventional dirty-page buffer pool.

A general steal/no-force page-backed database normally requires both redo and a mechanism to undo or otherwise exclude uncommitted changes.

## **9.4 Recovery behavior**

| Failure point                        | Expected recovery                                        |
| ------------------------------------ | -------------------------------------------------------- |
| Before commit record append          | Transaction absent                                       |
| After append, before fsync           | Outcome potentially uncertain                            |
| After successful fsync               | Commit recovered                                         |
| After publication                    | Commit recovered                                         |
| Incomplete final WAL frame           | Incomplete tail discarded                                |
| Complete frame with invalid checksum | Recovery fails rather than silently accepting corruption |

The inherited tests simulate abrupt process termination at several commit phases using subprocesses.

These tests do not simulate actual electrical power loss, storage-controller failure or dishonest device flush behavior.

## **9.5 Checkpoint architecture target**

A real recovery checkpoint must establish a durable recovery starting point.

For the current redo-only design, one possible future approach is:

```plaintext
1. Capture committed state at CSN C.
2. Record corresponding WAL boundary L.
3. Write complete snapshot with schema metadata.
4. fsync snapshot.
5. Publish checksummed checkpoint manifest.
6. fsync manifest and directory.
7. Recover from snapshot plus WAL records after L.
8. Reclaim old WAL only when safe.
```

The new slotted-page export implements only part of this process.

| Checkpoint capability              | Status      |
| ---------------------------------- | ----------- |
| Capture committed state            | Implemented |
| Checksummed page serialization     | Implemented |
| Durable file replacement           | Implemented |
| Complete checkpoint manifest       | Pending     |
| Recovery from snapshot             | Pending     |
| WAL replay starting at checkpoint  | Pending     |
| Safe WAL reclamation               | Pending     |
| Checkpoint crash-injection testing | Pending     |

The current export must not be treated as a recovery checkpoint.

The WAL remains authoritative and is replayed from the beginning.

## **9.6 Comparison with production recovery architectures**

| Engine       | General recovery approach                               |
| ------------ | ------------------------------------------------------- |
| SQL Server   | WAL, page LSNs, checkpoints, redo and undo mechanisms   |
| PostgreSQL   | WAL redo, checkpoints, MVCC transaction status          |
| MySQL InnoDB | Redo logs, undo records, checkpoints and crash recovery |
| MiniDB       | Complete committed write-set replay                     |

MiniDB is not an ARIES implementation, despite using concepts introduced during Lesson 30.

# **10. Hardware-aware execution and resource management**

## **10.1 Current execution path**

MiniDB now has two execution representations.

```plaintext
General SQL execution
    → Dictionary rows
    → In-memory physical operators
```

```plaintext
Specialized numeric execution
    → Packed status vector
    → Packed amount vector
    → Validity vector
    → Exact aggregate
```

The specialized path is inherited from Lesson 31.

The two paths are not yet unified through automatic physical operator selection.

## **10.2 Memory accounting**

For a hash join, a simplified memory model is:

\\[ M\_{\text{build}} = N\_{\text{build}} \times (W\_{\text{key}}+W\_{\text{payload}}+W\_{\text{overhead}}) \\]

Suppose:

```plaintext
Build rows: 5 million
Key width: 8 bytes
Payload: 24 bytes
Hash overhead: 32 bytes
```

Then:

\\[ M\_{\text{build}} = 5000000\times64 = 320\text{ MB} \\]

In Python, actual object overhead can make the memory footprint substantially larger.

The inherited optimizer estimates workspace requirements, but the new executor does not enforce a hard memory budget.

## **10.3 Future resource-aware executor**

A production-oriented design should expose an execution context:

```python
class ExecutionContext:

    def reserve(self, bytes_required):
        ...

    def release(self, bytes_used):
        ...

    def check_cancelled(self):
        ...

    def spill(self, partition):
        ...
```

Operators should reserve memory before allocating large structures.

When a reservation fails, the executor should either spill, choose a supported alternative or fail the query safely.

It must not continue until the process is terminated by the operating system's out-of-memory mechanism.

## **10.4 Query-level performance model**

\\[ T\_{\text{query}} = T\_{\text{parse}} + T\_{\text{bind}} + T\_{\text{visibility}} + T\_{\text{statistics}} + T\_{\text{optimize}} + T\_{\text{execute}} + T\_{\text{materialize}} \\]

The current MiniDB implementation performs significant preparation work on every query.

A future optimization roadmap should prioritize:

| Priority | Improvement                                        |
| -------- | -------------------------------------------------- |
| 1        | Avoid full-table materialization for point queries |
| 2        | Persist and incrementally maintain indexes         |
| 3        | Maintain reusable statistics                       |
| 4        | Introduce bounded-memory execution                 |
| 5        | Add batch execution operators                      |
| 6        | Integrate native kernels                           |
| 7        | Add parallel and NUMA-aware execution              |

Optimizing the final aggregate kernel alone will not eliminate the dominant preparation costs.

# **11. Enterprise banking capstone — Durable ledger and payment engine**

## **11.1 Business architecture**

The capstone implements a simplified internal same-currency account transfer.

\#chatgpt-mermaid-\_r_63u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_63u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63u\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_63u\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_63u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_63u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_63u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_63u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_63u\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63u\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_63u\_ p{margin:0;}#chatgpt-mermaid-\_r_63u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_63u\_ .label text,#chatgpt-mermaid-\_r_63u\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ .node rect,#chatgpt-mermaid-\_r_63u\_ .node circle,#chatgpt-mermaid-\_r_63u\_ .node ellipse,#chatgpt-mermaid-\_r_63u\_ .node polygon,#chatgpt-mermaid-\_r_63u\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .rough-node .label text,#chatgpt-mermaid-\_r_63u\_ .node .label text,#chatgpt-mermaid-\_r_63u\_ .image-shape .label,#chatgpt-mermaid-\_r_63u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_63u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .rough-node .label,#chatgpt-mermaid-\_r_63u\_ .node .label,#chatgpt-mermaid-\_r_63u\_ .image-shape .label,#chatgpt-mermaid-\_r_63u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_63u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_63u\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63u\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63u\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_63u\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_63u\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_63u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_63u\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_63u\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_63u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_63u\_ .icon-shape,#chatgpt-mermaid-\_r_63u\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_63u\_ .icon-shape p,#chatgpt-mermaid-\_r_63u\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_63u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_63u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_63u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_63u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_63u\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_63u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_63u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_63u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_63u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_63u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_63u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_63u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_63u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_63u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .node rect,#chatgpt-mermaid-\_r_63u\_ .node circle,#chatgpt-mermaid-\_r_63u\_ .node ellipse,#chatgpt-mermaid-\_r_63u\_ .node polygon,#chatgpt-mermaid-\_r_63u\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_63u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_63u\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_63u\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_63u\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment requestValidate amount and accountIDsAcquire payment ID lockPayment already exists?Idempotent successRejectLock accounts in sortedorderValidate currency and fundsStage account balancechangesStage payment recordStage two ledger entriesCommit complete write setDurable WALPublish committed stateMatching payloadConflicting payloadNew payment

All account changes, payment metadata and ledger entries belong to the same transaction.

## **11.2 Relational schema**

Conceptual relationships. The current schema does not enforce general foreign-key constraints; payment-to-ledger association uses derived ledger IDs.

Initialize the schema:

```python
from engine_v1 import Engine

db.define(
    "accounts",
    {
        "id": "INT",
        "balance": "INT",
        "currency": "TEXT"
    }
)

db.define(
    "payments",
    {
        "id": "INT",
        "source": "INT",
        "target": "INT",
        "amount": "INT"
    }
)

db.define(
    "ledger",
    {
        "id": "INT",
        "account": "INT",
        "amount": "INT"
    }
)
```

## **11.3 Financial invariants**

For an internal transfer of amount \\(x\\):

\\[ A\_{\text{after}}=A\_{\text{before}}-x \\]

\\[ B\_{\text{after}}=B\_{\text{before}}+x \\]

Conservation:

\\[ A\_{\text{after}}+B\_{\text{after}} = A\_{\text{before}}+B\_{\text{before}} \\]

Ledger balancing:

\\[ \sum\_{i=1}^{n}entry_i.amount=0 \\]

Overdraft prevention:

\\[ A\_{\text{before}}\geq x \\]

Idempotency:

\\[ apply(P,apply(P,S))=apply(P,S) \\]

Where \\(P\\) is the same payment identifier and payload, and \\(S\\) is the committed state.

These are the business correctness properties the transfer API is intended to preserve.

## **11.4 Interactive transfer model**

### **Atomic account transfer simulator**

Illustrative same-currency transfer, SGD

Source opening balance**S$1,000**

Destination opening balance**S$500**

Transfer amount**S$250**

Source after transaction

# **S$750**

−S$250

Destination after transaction

# **S$750**

+S$250

| Source ledger entry      | −S$250  |
| ------------------------ | ------- |
| Destination ledger entry | +S$250  |
| Net ledger amount        | **S$0** |

Combined balance before and after**S$1,500**

This is a mathematical simulator, not a connection to the running MiniDB engine or a real payment service.

## **11.5 Execute a durable payment**

The following example uses the actual capstone API.

```python
from tempfile import TemporaryDirectory
from engine_v1 import Engine

with TemporaryDirectory() as directory:

    with Engine(directory) as db:

        db.define("accounts", {
            "id": "INT",
            "balance": "INT",
            "currency": "TEXT"
        })

        db.define("payments", {
            "id": "INT",
            "source": "INT",
            "target": "INT",
            "amount": "INT"
        })

        db.define("ledger", {
            "id": "INT",
            "account": "INT",
            "amount": "INT"
        })

        tx = db.begin()

        db.put(tx, "accounts", {
            "id": 1,
            "balance": 10000000,
            "currency": "SGD"
        }, insert=True)

        db.put(tx, "accounts", {
            "id": 2,
            "balance": 5000000,
            "currency": "SGD"
        }, insert=True)

        db.commit(tx)

        tx = db.begin()

        db.transfer(
            tx,
            payment_id=1001,
            source=1,
            target=2,
            amount=2500000
        )

        db.commit(tx)

        tx = db.begin()

        rows, plan = db.query(
            tx,
            """
            SELECT a.id, a.balance
            FROM accounts AS a
            ORDER BY a.id
            """
        )

        print(rows)
        print(plan)

        db.rollback(tx)
```

Expected account balances:

| Account | Before    | Change | After     |
| ------- | --------- | ------ | --------- |
| 1       | SGD 1,000 | −250   | SGD 750   |
| 2       | SGD 500   | +250   | SGD 750   |
| Total   | SGD 1,500 | 0      | SGD 1,500 |

The example assumes a four-decimal fixed-point scale.

## **11.6 Ledger reconciliation query**

```sql
SELECT SUM(l.amount)
FROM ledger AS l;
```

Expected result for the transfer:

```python
{
    "group_key": None,
    "count_rows": 2,
    "count_values": 2,
    "sum_units": 0
}
```

Account-level reconciliation:

```sql
SELECT SUM(l.amount)
FROM ledger AS l
JOIN accounts AS a
    ON l.account = a.id
GROUP BY a.id;
```

Expected result:

```python
[
    {
        "group_key": 1,
        "count_rows": 1,
        "count_values": 1,
        "sum_units": -2500000
    },
    {
        "group_key": 2,
        "count_rows": 1,
        "count_values": 1,
        "sum_units": 2500000
    }
]
```

Group output order is not guaranteed without an applicable ordering contract.

A zero net ledger sum is necessary but not sufficient for full reconciliation. A production system must also reconcile individual account movements, opening balances, payment identities, currencies and external settlement records.

## **11.7 Idempotency and uncertain commit outcomes**

Consider:

```plaintext
Client submits payment 1001.
Database commits payment 1001.
Network fails before client receives response.
Client retries payment 1001.
```

The transfer API checks whether the payment identifier already exists.

If the stored payload matches, it returns without applying the transfer again.

If the payload differs, it rejects the request.

This prevents duplicate application of a committed payment through this API.

A concurrent duplicate request using an older snapshot may encounter a write conflict and need to retry the entire transaction with a fresh snapshot.

## **11.8 Banking production limitations**

| Missing capability                         | Importance                               |
| ------------------------------------------ | ---------------------------------------- |
| General foreign keys and CHECK constraints | Referential and financial integrity      |
| Immutable journal enforcement              | Prevent unauthorized ledger modification |
| Currency-scale metadata                    | Correct multi-currency accounting        |
| General double-entry account model         | Formal debit/credit accounting           |
| Maker-checker authorization                | Segregation of duties                    |
| External payment state machine             | Network and settlement coordination      |
| Transactional outbox                       | Reliable event publication               |
| Fees and FX                                | Real payment processing                  |
| Audit and access control                   | Regulatory accountability                |
| Backup and replication                     | Operational resilience                   |

The low-level inherited write API can bypass the typed and payment-specific validations.

Therefore, the transfer invariants are properties of the tested API and transaction protocol, not universal constraints enforced against every possible database write.

# **12. Testing strategy and actual validation**

## **12.1 Database-engine testing pyramid**

Database engines require testing beyond conventional application unit tests.

A query can return correct results in a single-threaded environment but fail under concurrency.

A transaction can appear committed during normal execution but disappear after recovery.

An index can return correct results for most rows while silently missing records after a structural modification.

Each category requires targeted validation.

## **12.2 Actual test execution**

The final source package was tested with:

```bash
python -m unittest discover -q
```

Observed output:

```plaintext
----------------------------------------------------------------------
Ran 35 tests in 3.376s

OK
```

The inherited optimizer and statistics standalone checks also completed successfully.

The ZIP archive passed its integrity check.

## **12.3 New integration tests**

**Payment restart and idempotency**

Committed transfer recovered; retry does not duplicate ledger entries.

**Randomized SQL differential test**

Seeded input and 17 predicate thresholds compared against SQLite.

**Snapshot page export**

Uncommitted ledger rows excluded; committed rows included.

**Snapshot-consistent join**

Older snapshot does not observe later committed ledger entries.

**Invalid input and insufficient funds**

Unknown columns rejected; invalid transfer aborts.

**Concurrent overdraft prevention**

Two competing transfers; only one succeeds.

## **12.4 Differential testing**

Differential testing executes equivalent operations against two implementations and compares their results.

\#chatgpt-mermaid-\_r_66f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_66f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66f\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_66f\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_66f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_66f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_66f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_66f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_66f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66f\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_66f\_ p{margin:0;}#chatgpt-mermaid-\_r_66f\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_66f\_ .label text,#chatgpt-mermaid-\_r_66f\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ .node rect,#chatgpt-mermaid-\_r_66f\_ .node circle,#chatgpt-mermaid-\_r_66f\_ .node ellipse,#chatgpt-mermaid-\_r_66f\_ .node polygon,#chatgpt-mermaid-\_r_66f\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .rough-node .label text,#chatgpt-mermaid-\_r_66f\_ .node .label text,#chatgpt-mermaid-\_r_66f\_ .image-shape .label,#chatgpt-mermaid-\_r_66f\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_66f\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .rough-node .label,#chatgpt-mermaid-\_r_66f\_ .node .label,#chatgpt-mermaid-\_r_66f\_ .image-shape .label,#chatgpt-mermaid-\_r_66f\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_66f\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_66f\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66f\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66f\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_66f\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_66f\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66f\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66f\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_66f\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_66f\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66f\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_66f\_ .icon-shape,#chatgpt-mermaid-\_r_66f\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_66f\_ .icon-shape p,#chatgpt-mermaid-\_r_66f\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_66f\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_66f\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66f\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_66f\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_66f\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_66f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_66f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_66f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_66f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_66f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66f\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_66f\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_66f\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_66f\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_66f\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .node rect,#chatgpt-mermaid-\_r_66f\_ .node circle,#chatgpt-mermaid-\_r_66f\_ .node ellipse,#chatgpt-mermaid-\_r_66f\_ .node polygon,#chatgpt-mermaid-\_r_66f\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66f\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_66f\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_66f\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_66f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Seeded synthetic datasetMiniDBSQLiteEquivalent SQL queryNormalize resultNormalize resultResults equal?PassInvestigate semanticdifferenceYesNo

The new test uses:

```python
rng = random.Random(42)
```

It generates ledger rows with:

```python
account = rng.choice([1, 2, 3, None])

amount = rng.choice([None, -5, 0, 9])
```

This introduces:

- Duplicate join keys.
- Unmatched foreign references.
- NULL join keys.
- NULL aggregate values.
- Negative amounts.
- Zero amounts.

The test executes seventeen different filter thresholds and compares grouped sums with SQLite.

The results matched.

This is a limited randomized differential test, not exhaustive SQL fuzzing.

## **12.5 Differential testing against enterprise engines**

The next testing layer should use equivalent schemas in SQL Server, PostgreSQL and MySQL.

| Engine     | Python driver option       |
| ---------- | -------------------------- |
| SQL Server | `pyodbc`                   |
| PostgreSQL | `psycopg`                  |
| MySQL      | `mysql-connector-python`   |
| SQLite     | Standard-library `sqlite3` |

A general harness should normalize:

```plaintext
Column names
Numeric representations
NULL values
Result ordering
Duplicate rows
Exception categories
```

For unordered results, compare multisets rather than sets.

```python
from collections import Counter

def normalize(rows):
    return Counter(
        tuple(row)
        for row in rows
    )
```

Using a set would incorrectly discard duplicate rows and could hide join errors.

The SQL Server, PostgreSQL and MySQL differential tests were not executed in this environment. SQLite was the available independent relational reference engine.

## **12.6 Concurrency test**

The actual integration test initializes:

```plaintext
Account A = 100
Account B = 100
```

Two concurrent transactions each attempt:

```plaintext
Transfer 80 from A to B
```

Both cannot succeed without violating the no-overdraft invariant.

One possible scheduling order. Either transaction may be the successful one.

Observed assertion results:

| Property             | Result |
| -------------------- | ------ |
| Successful transfers | 1      |
| Rejected transfers   | 1      |
| Final source balance | 20     |
| Test outcome         | Passed |

The rejection can occur through conflict validation or business validation depending on timing and visibility.

## **12.7 Crash-injection tests**

The inherited WAL test suite includes abrupt process-exit experiments.

| Injected failure               | Verified behavior                           |
| ------------------------------ | ------------------------------------------- |
| Before commit                  | Original balances recovered                 |
| After append                   | Acceptable committed or uncommitted outcome |
| After fsync                    | New balances recovered                      |
| After publication              | New balances recovered                      |
| Partial WAL tail               | Earlier valid state recovered               |
| Checksum corruption            | Recovery rejects corrupted frame            |
| Injected persistence exception | Database becomes poisoned                   |
| Savepoint rollback             | Only retained writes committed              |

These tests were rerun as part of the 35-test suite.

They exercise the inherited durable transaction mechanism, not a new page-backed recovery protocol.

## **12.8 Required future testing**

| Test category                       | Current coverage  |
| ----------------------------------- | ----------------- |
| Parser and binder edge cases        | Limited           |
| Randomized SQL differential testing | Limited, SQLite   |
| Concurrent payment updates          | Implemented       |
| Lock deadlock and timeout tests     | Inherited         |
| Process-crash recovery              | Inherited         |
| Physical page corruption tests      | Not comprehensive |
| B+ tree split crash tests           | Pending           |
| Buffer eviction during recovery     | Pending           |
| Full serializability testing        | Pending           |
| SQL grammar fuzzing                 | Pending           |
| Long-running stress tests           | Pending           |
| Power-loss simulation               | Pending           |

Passing 35 tests provides useful evidence of the tested behaviors. It does not establish production database correctness.

# **13. Reproducible performance benchmarks**

## **13.1 Run the package locally**

Download:

MiniDB v1.0 integration source package

Extract:

```bash
mkdir minidb-v1

unzip minidb_v1_integration.zip \
  -d minidb-v1

cd minidb-v1
```

Run the regression suite:

```bash
python3 -m unittest discover -v
```

Run optimizer and cardinality-estimation checks:

```bash
python3 optimizer_v06.py

python3 statistics_v07.py
```

Run Python hardware benchmarks:

```bash
python3 bench_python.py
```

Run native benchmarks:

```bash
cc -O3 -march=native \
  bench_native.c \
  -o bench_native

./bench_native
```

The Python engine uses POSIX file locking and is intended for Linux and macOS.

## **13.2 Actual Python benchmark results**

The inherited benchmark was rerun during this capstone.

It processed 300,000 synthetic rows.

### **Measured Python execution times**

Dictionary aggregation**26.55 ms**

Packed aggregation**21.61 ms**

Packing conversion**75.89 ms**

Packing + aggregation**97.50 ms**

Actual single-run microbenchmark timings. Lower is better. Conversion cost is reported separately.

Both implementations returned:

```plaintext
Count: 150063
Sum:   750256071
```

Unlike the previous lesson's observed run, the packed aggregation alone was faster this time.

However, including conversion, the packed path remained substantially slower than direct dictionary aggregation.

This variation reinforces the need for repeated controlled measurements.

## **13.3 Actual native benchmark results**

The native C benchmark was compiled and executed again using:

```bash
cc -O3 -march=native
```

It processed two million synthetic rows.

| Repetition | AoS      | SoA      | Masking  |
| ---------- | -------- | -------- | -------- |
| 1          | 9.294 ms | 1.353 ms | 0.740 ms |
| 2          | 9.779 ms | 0.859 ms | 0.814 ms |
| 3          | 8.944 ms | 0.783 ms | 0.663 ms |
| 4          | 8.532 ms | 0.784 ms | 0.610 ms |
| 5          | 8.399 ms | 0.747 ms | 0.599 ms |
| Median     | 8.944 ms | 0.784 ms | 0.663 ms |

### **Native benchmark — median runtime**

Array of structures**8.944 ms**

Structure of arrays**0.784 ms**

Packed masking**0.663 ms**

SoA median speedup

# **11.41×**

Masking median speedup

# **13.49×**

Observed microbenchmark speedups, not end-to-end database improvements.

All native kernels returned:

```plaintext
4992600888
```

The experiment does not isolate SIMD, branch prediction or cache effects individually.

The kernels differ in data layout, working-set size and source-level control flow. Compiler transformations and fixed execution order also affect the result.

## **13.4 What has not been benchmarked**

The measured results above are inherited hardware microbenchmarks.

They are not measurements of the new SQL front end or banking transaction throughput.

No end-to-end SQL throughput, WAL fsync latency distribution, persistent B+ tree performance or multi-user P99 latency benchmark was executed for this capstone.

## **13.5 End-to-end benchmark laboratory**

A proper next benchmark should collect:

| Workload           | Metrics                               |
| ------------------ | ------------------------------------- |
| Primary-key lookup | Median, P95, P99 latency              |
| Full-table scan    | Rows per second                       |
| Equijoin           | Input rows, output rows, elapsed time |
| Grouped aggregate  | Groups per second                     |
| Payment commit     | TPS, fsync latency                    |
| Concurrent payment | Throughput, conflict rate             |
| Restart recovery   | WAL bytes, replay time                |
| Snapshot export    | Bytes per second, file size           |

Example measurement harness:

```python
from time import perf_counter_ns
from statistics import median

samples = []

for _ in range(100):

    start = perf_counter_ns()

    tx = db.begin()

    rows, plan = db.query(
        tx,
        """
        SELECT a.balance
        FROM accounts AS a
        WHERE a.id = 1
        """
    )

    db.rollback(tx)

    samples.append(
        (perf_counter_ns() - start)
        / 1_000_000
    )

print("Median ms:", median(samples))
```

This measures the complete transaction and query API path.

For deeper profiling, separately instrument parsing, binding, materialization, statistics, optimization and execution.

# **14. Architecture decision records and production engineering**

## **14.1 Consolidated architecture decision register**

The following register consolidates the architectural choices made throughout Phase 02.

| ADR        | Decision                                               | Status                                 |
| ---------- | ------------------------------------------------------ | -------------------------------------- |
| MINIDB-001 | Separate query processing from storage                 | Architecture established               |
| MINIDB-002 | Fixed-size slotted pages and stable record identifiers | Earlier design; new export implemented |
| MINIDB-003 | B+ tree for ordered index access                       | Persistent integration pending         |
| MINIDB-004 | Pin-based buffer pool with replacement policies        | Persistent integration pending         |
| MINIDB-005 | Physical operators and iterator execution              | In-memory integration implemented      |
| MINIDB-006 | Cost-based optimization with memo groups               | Implemented                            |
| MINIDB-007 | Sampled statistics and conditional join estimation     | Implemented                            |
| MINIDB-008 | MVCC with private writes and commit sequence numbers   | Implemented                            |
| MINIDB-009 | Logical locking and wait-for graph detection           | Implemented                            |
| MINIDB-010 | Redo-only persistent transaction WAL                   | Implemented                            |
| MINIDB-011 | Packed numeric representation                          | Implemented through separate API       |
| MINIDB-012 | Restricted SQL-to-durable-data integration             | Implemented with limitations           |

## **14.2 ADR-MINIDB-012 — Integration architecture**

| Field              | Decision                                                                   |
| ------------------ | -------------------------------------------------------------------------- |
| Context            | Existing components have incomplete integration boundaries                 |
| Primary objective  | End-to-end query and transaction correctness                               |
| Source baseline    | Actual MiniDB v0.11 archive                                                |
| Query interface    | Restricted SQL SELECT grammar                                              |
| Schema interface   | Persistent administrative catalog                                          |
| Storage authority  | Existing transaction WAL                                                   |
| Query data source  | Statement-visible materialized relations                                   |
| Index strategy     | Transient primary-key lookups                                              |
| Optimizer          | Reuse v0.6 and v0.7                                                        |
| Executor           | New in-memory physical operator implementation                             |
| Concurrency        | Reuse v0.8 and v0.9                                                        |
| Recovery           | Reuse v0.10                                                                |
| Hardware execution | Retain v0.11 specialized aggregate                                         |
| Page storage       | Derived checksummed export                                                 |
| Validation         | Regression, differential and concurrency tests                             |
| Consequence        | Correctness-oriented integration without full persistent page architecture |

The primary trade-off is intentional: preserve the working transaction and recovery implementation while avoiding an unvalidated rewrite of the storage subsystem.

## **14.3 Technical debt register**

| ID     | Technical debt                                          | Priority                |
| ------ | ------------------------------------------------------- | ----------------------- |
| TD-001 | WAL is the only authoritative persistent representation | Critical                |
| TD-002 | Persistent B+ tree not connected to MVCC                | Critical                |
| TD-003 | Buffer pool not connected to transactional storage      | Critical                |
| TD-004 | No checkpoint-based recovery or WAL reclamation         | Critical                |
| TD-005 | Schema creation not fully atomic                        | High                    |
| TD-006 | No general serializable isolation                       | High                    |
| TD-007 | No general relational integrity constraints             | High                    |
| TD-008 | Unbounded intermediate materialization                  | High                    |
| TD-009 | Low-level write API bypasses schema validation          | High                    |
| TD-010 | Transient index rebuilt per query                       | High                    |
| TD-011 | Statistics rebuilt per query                            | Medium                  |
| TD-012 | Limited SQL grammar                                     | Medium                  |
| TD-013 | No execution cancellation or statement timeout          | High                    |
| TD-014 | Native kernels not integrated into SQL execution        | Medium                  |
| TD-015 | No operator-level runtime profiling                     | Medium                  |
| TD-016 | No authentication or authorization                      | Critical for deployment |
| TD-017 | No backup, replication or HA                            | Critical for deployment |
| TD-018 | No production-grade differential or stress testing      | High                    |

These priorities describe what would be necessary to advance the educational engine toward a more complete implementation. They are not recommendations to deploy MiniDB.

## **14.4 Recommended integration roadmap**

1. **MiniDB v1.0 — SQL integration milestone**

   Current package: typed catalog, restricted SQL, optimizer, physical execution, MVCC and durable payment API.
2. **MiniDB v1.1 — Transactional page storage**

   Recover original storage modules, integrate heap pages, stable RIDs, version storage and buffer pool.
3. **MiniDB v1.2 — Persistent transactional indexes**

   MVCC-aware B+ trees, unique constraints, index maintenance and crash-safe structural changes.
4. **MiniDB v1.3 — Checkpoints and recovery**

   Page LSNs, durable checkpoint manifests, recovery starting points and safe WAL reclamation.
5. **MiniDB v1.4 — Bounded-memory execution**

   Streaming operators, memory accounting, external sorting and partitioned hash joins.
6. **MiniDB v1.5 — Relational correctness**

   Expanded SQL grammar, constraints, richer data types, serializable transaction strategies.
7. **MiniDB v1.6 — Performance engineering**

   Persistent statistics, plan caching, native batch kernels and operator profiling.
8. **MiniDB v2.0 — Database reliability engineering**

   Backup, restore, replication, observability, fault injection and operational recovery experiments.

These are proposed project milestones, not additional mandatory lessons in the established 104-lesson curriculum.

# **15. Phase 02 integration assessment**

## **15.1 Comparison with production relational databases**

| Capability              | MiniDB v1.0          | SQL Server                | PostgreSQL                | MySQL InnoDB                      |
| ----------------------- | -------------------- | ------------------------- | ------------------------- | --------------------------------- |
| SQL parser              | Restricted           | Extensive                 | Extensive                 | Extensive                         |
| Schema catalog          | Basic                | Advanced                  | Advanced                  | Advanced                          |
| Data types              | INT, TEXT            | Extensive                 | Extensive                 | Extensive                         |
| Persistent heap storage | Not integrated       | Yes                       | Yes                       | Clustered table storage           |
| Persistent B+ tree      | Not integrated       | Yes                       | Yes                       | Yes                               |
| Buffer pool             | Not integrated       | Yes                       | Yes                       | Yes                               |
| Cost-based optimizer    | Educational          | Advanced                  | Advanced                  | Advanced                          |
| Cardinality estimation  | Sample-based         | Advanced                  | Advanced                  | Advanced                          |
| Physical joins          | In-memory            | Multiple                  | Multiple                  | Multiple                          |
| External sorting        | Not integrated       | Yes                       | Yes                       | Yes                               |
| Batch execution         | Separate numeric API | Yes                       | Limited core architecture | Limited conventional architecture |
| MVCC                    | Basic                | Row-versioning facilities | Yes                       | Yes                               |
| Logical locks           | Basic                | Advanced                  | Advanced                  | Advanced                          |
| Deadlock detection      | Yes                  | Yes                       | Yes                       | Yes                               |
| WAL / redo              | Basic                | Advanced                  | Advanced                  | Advanced                          |
| Recovery checkpoint     | Pending              | Yes                       | Yes                       | Yes                               |
| Serializable isolation  | No                   | Yes                       | Yes                       | Yes                               |
| Replication             | No                   | Yes                       | Yes                       | Yes                               |
| Backup and restore      | No                   | Yes                       | Yes                       | Yes                               |
| Security                | No                   | Advanced                  | Advanced                  | Advanced                          |

This comparison explains the enormous difference between an educational database engine and a mature enterprise database product.

## **15.2 Engineering maturity**

### **MiniDB subsystem integration maturity**

Qualitative engineering assessment, not measured completion percentages.

Restricted SQL and binding

Implemented

Optimizer and statistics

Integrated

MVCC and logical locking

Integrated

WAL and redo recovery

Integrated

Physical execution

Partial

Hardware-aware execution

Partial

Persistent page storage

Export only

Persistent B+ tree

Pending

Transactional buffer pool

Pending

Recovery checkpoints

Pending

Production reliability

Pending

## **15.3 Production readiness checklist**

**Implementation and readiness checklist**

9 / 20

Restricted SQL parser and semantic validation

Persistent schema metadata

Cost-based query planning

Snapshot-consistent multi-table execution

Durable commit and redo recovery

Logical lock conflict handling

Deadlock detection

Payment API regression tests

SQLite differential tests

Persistent transactional heap

Crash-safe persistent B+ tree

Transactional buffer pool

Recovery checkpoints and WAL reclamation

General relational integrity constraints

Serializable transaction support

Bounded-memory query execution

Authentication and authorization

Backup and restore

Replication and failover

Production workload and fault testing

Checked items indicate restricted educational implementations. They do not constitute production certification. This is an engineering checklist, not a knowledge assessment.

## **15.4 Final Phase 02 engineering conclusions**

Throughout this phase, we have learned that database-engine correctness emerges from the interaction of multiple subsystems.

| Subsystem             | Fundamental responsibility               |
| --------------------- | ---------------------------------------- |
| Parser                | Understand syntax                        |
| Binder                | Establish meaning                        |
| Catalog               | Define relational metadata               |
| Optimizer             | Select efficient execution               |
| Executor              | Produce correct results                  |
| Storage engine        | Represent and retrieve data              |
| Index                 | Accelerate access without losing matches |
| Buffer pool           | Manage memory-resident pages             |
| MVCC                  | Establish visibility                     |
| Lock manager          | Coordinate conflicting operations        |
| WAL                   | Establish durable history                |
| Recovery              | Reconstruct consistent state             |
| Hardware optimization | Reduce physical execution cost           |

The most important cross-component invariants are:

\\[ \text{Optimized result} = \text{Logical query result} \\]

\\[ \text{Visible version CSN} \leq \text{Snapshot CSN} \\]

\\[ \text{Commit acknowledgment} \Rightarrow \text{Durable commit record} \\]

For the future page-backed architecture:

\\[ \text{Flushed page LSN} \leq \text{Durable WAL LSN} \\]

For the banking transfer API:

\\[ \sum \text{ledger entries}=0 \\]

Performance optimization must preserve these invariants.

# **16. References, deliverables and next phase**

## **16.1 Database architecture references**

| Resource                                                                             | Primary subject                           |
| ------------------------------------------------------------------------------------ | ----------------------------------------- |
| Database Internals — Alex Petrov                                                     | Storage engines and distributed databases |
| Database System Concepts — Silberschatz, Korth and Sudarshan                         | Relational database architecture          |
| Designing Data-Intensive Applications                                                | Data-system architecture and trade-offs   |
| *Architecture of a Database System* — Hellerstein, Stonebraker and Hamilton          | Database subsystem integration            |
| *ARIES* — Mohan et al.                                                               | WAL and recovery                          |
| *Access Path Selection in a Relational Database Management System* — Selinger et al. | Cost-based optimization                   |
| *The Volcano Optimizer Generator* — Graefe and McKenna                               | Optimizer architecture                    |
| *The Cascades Framework for Query Optimization* — Graefe                             | Memo-based optimization                   |
| *MonetDB/X100* — Boncz, Zukowski and Nes                                             | Vectorized execution                      |

## **16.2 Official documentation and source-code investigation**

| Engine     | Resource                                                                                                                                                                            |
| ---------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server | [Query processing architecture](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                              |
| SQL Server | [Transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?utm_source=chatgpt.com) |
| SQL Server | [Transaction log architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com)      |
| PostgreSQL | [Database internals](https://www.postgresql.org/docs/18/internals.html?utm_source=chatgpt.com)                                                                                      |
| PostgreSQL | [Source repository](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                                                                                    |
| MySQL      | [InnoDB storage engine](https://dev.mysql.com/doc/refman/8.4/en/innodb-storage-engine.html?utm_source=chatgpt.com)                                                                  |
| MySQL      | [Source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                                                                   |
| SQLite     | [Database architecture](https://www.sqlite.org/arch.html?utm_source=chatgpt.com)                                                                                                    |
| SQLite     | [Testing methodology](https://www.sqlite.org/testing.html?utm_source=chatgpt.com)                                                                                                   |
| SQLite     | [SQL Logic Test](https://www.sqlite.org/sqllogictest/doc/trunk/about.wiki?utm_source=chatgpt.com)                                                                                   |
| DuckDB     | [Source repository](https://github.com/duckdb/duckdb?utm_source=chatgpt.com)                                                                                                        |
| CMU        | [Database Systems courses](https://15445.courses.cs.cmu.edu/?utm_source=chatgpt.com)                                                                                                |

These are technical study references; their current contents and version-specific details were not live-verified during this implementation.

## **16.3 Final source package**

**MiniDB v1.0 Integration Capstone**

Actual inherited source + new SQL integration + tests + benchmarks

Download minidb_v1_integration.zip

Package structure

engine_v1.py

New SQL parser, binder, catalog, executor and payment API

snapshot_pages.py

New checksummed slotted-page export

test_engine_v1.py

New integration and differential tests

optimizer_v06.py

Cost-based optimizer

statistics_v07.py

Cardinality estimation

transactions_v08.py

MVCC transaction manager

locks_v09.py

Logical locks and latches

wal_v10.py

Persistent WAL and recovery

hardware_v11.py

Packed numeric execution

bench_python.py

Python performance benchmark

bench_native.c

Native hardware benchmark

test\_\*.py

Inherited and new automated tests

README.md

Execution instructions and limitations

### **Final implementation disclosure**

The package was built from the actual available MiniDB v0.11 source. The original v0.2–v0.5 source modules were unavailable in the inspected packages, so their persistent storage and execution implementations could not be fully integrated.

I chose to implement a new restricted SQL front end and in-memory physical executor, reuse the existing optimizer and durable transaction stack, and introduce a derived slotted-page export.

All 35 automated tests passed in the final run. The optimizer and statistics checks and native/Python benchmarks also executed successfully.

However, the full persistent heap, B+ tree, buffer pool, checkpoint recovery and bounded-memory execution architecture remains incomplete. The package should therefore be treated as **MiniDB v1.0 integration milestone**, not a finished production relational database engine.

# **Phase 02 — Completed curriculum coverage**

**Advanced Database Internals Engineering**

12 / 12

21

Database Engine Source Code & Architecture

22

Physical Row & Page Internals

23

Advanced B-Tree Implementation

24

Buffer Pool Implementation

25

Query Execution Engine Implementation

26

Query Optimizer Implementation

27

Advanced Cardinality Estimation

28

Transaction Manager Internals

29

Lock Manager & Latch Internals

30

WAL, Redo, Undo & Recovery Implementation

31

Database CPU & Hardware Optimization

32

Build a Mini Relational Database Engine

All Phase 02 lessons have been covered. Practical implementation debt and unexecuted laboratories remain.

## **Overall master curriculum progress**

Lessons covered

# **32 / 104**

# **30.8%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

0/12

04 — Distributed Data Systems & Architecture

0/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

2 of 8 phases covered · 72 lessons remaining

# **Next phase — Database Reliability Engineering (DBRE)**

Phase 01 taught us how to analyze and optimize databases.

Phase 02 taught us how databases work internally.

**Phase 03 teaches us how to operate databases reliably in production.**

The focus shifts from implementing individual engine components to maintaining availability, durability, recoverability, performance and operational correctness under real-world failures.

| Lesson | Topic                                         |
| ------ | --------------------------------------------- |
| 33     | Database Reliability Engineering Fundamentals |
| 34     | Database High Availability Architecture       |
| 35     | Backup & Restore Engineering                  |
| 36     | Disaster Recovery Engineering                 |
| 37     | Database Replication Internals                |
| 38     | Advanced Production Maintenance               |
| 39     | Database Capacity Planning                    |
| 40     | Database Observability Engineering            |
| 41     | Database Incident Response                    |
| 42     | Database Chaos Engineering                    |
| 43     | Zero-Downtime Database Migration              |
| 44     | Enterprise DBRE Capstone                      |

## **Next lesson prompt**

Phase 03 · Lesson 33 of 104

# **Database Reliability Engineering Fundamentals**

Start Lesson 33 — Database Reliability Engineering Fundamentals. Begin Phase 03 Database Reliability Engineering (DBRE) with SQL Server, PostgreSQL and MySQL InnoDB production reliability architecture, database reliability principles, availability, durability, consistency, recoverability, service-level indicators, service-level objectives, SLAs, error budgets, RPO, RTO, MTBF, MTTR, failure domains, reliability mathematics, redundancy, fault tolerance, operational risk, database lifecycle management, production ownership, DBRE versus DBA versus SRE, database observability, capacity engineering, change management, incident management, backup verification, recovery validation, automation, infrastructure as code, toil reduction, Azure database platforms, enterprise banking reliability requirements, practical laboratories, architecture decision records and a progressive DBRE capstone. Follow our established 16-section learning standard. Teach me in full technical detail. No knowledge assessment.

&#x20;Copy promptStart Lesson 33&#x20;

The MiniDB project can remain our experimental database engine for studying recovery, failure injection and operational behavior, while Phase 03 will primarily use SQL Server, PostgreSQL, MySQL and Azure database platforms to develop production-grade reliability engineering knowledge.
