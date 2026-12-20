---
status: learning
tags: [databases, database-internals, b-tree, indexing]
updated: 2026-12
---
# **Lesson 23 — Advanced B-Tree Implementation**

**Phase 02 — Advanced Database Internals Engineering**

| Learning information    | Details                                       |
| ----------------------- | --------------------------------------------- |
| Lesson                  | 23                                            |
| Phase progress          | 3 of 12 lessons                               |
| Difficulty              | Advanced / Database Engine Engineering        |
| Database engines        | SQL Server, PostgreSQL, MySQL InnoDB          |
| Implementation language | Python                                        |
| Previous lesson         | Physical Row & Page Internals                 |
| Capstone milestone      | MiniDB v0.3 — Persistent B+ Tree Index Engine |
| Next lesson             | Buffer Pool Implementation                    |

In Lesson 22, we implemented binary row serialization, persistent slotted pages, record identifiers, page compaction, checksums and heap storage.

However, MiniDB still requires a linear search to locate a record by its business key.

In this lesson, we will understand how production database engines solve this problem and implement our own persistent B+ tree index.

# **1. Learning roadmap**

| Module | Topics                                         |
| ------ | ---------------------------------------------- |
| 01     | Index engineering fundamentals                 |
| 02     | Binary search trees and balanced trees         |
| 03     | B-tree versus B+ tree versus B\* tree          |
| 04     | B-tree mathematics and complexity              |
| 05     | Physical index page architecture               |
| 06     | Point lookup and range scan algorithms         |
| 07     | Insertion and page splitting                   |
| 08     | Deletion, redistribution and merging           |
| 09     | Composite keys and binary key encoding         |
| 10     | SQL Server B-tree internals                    |
| 11     | PostgreSQL B-tree internals                    |
| 12     | MySQL InnoDB B-tree internals                  |
| 13     | Covering indexes and secondary indexes         |
| 14     | Concurrent B-tree algorithms                   |
| 15     | Fragmentation, density and write amplification |
| 16     | Execution plan forensics                       |
| 17     | Enterprise banking index engineering           |
| 18     | MiniDB v0.3 implementation                     |
| 19     | Practical laboratories                         |
| 20     | Production engineering guidelines              |

# **2. Why database engines need B-trees**

## **2.1 The fundamental storage problem**

Consider a banking database containing one billion ledger entries.

```
SELECT *
FROM LedgerEntries
WHERE EntryId = 750000000;
```

Without an appropriate index, the engine may need to scan a substantial portion of the table.

Assume:

- One billion records.
- Average physical record size of 200 bytes.
- SQL Server 8 KiB pages.
- 90% usable-space density.
- Two-byte slot entries.

Estimated records per page:

\\[ \left\lfloor\frac{(8192-96)\times0.9}{202}\right\rfloor=36 \\]

Estimated data pages:

\\[ \left\lceil\frac{10^9}{36}\right\rceil =27,777,778 \\]

The leaf data occupies approximately 212 GiB.

A suitable B+ tree can reduce the search from millions of page accesses to a small number of tree-level accesses.

**Without an index — sequential search**

Potentially examine millions of pages.

**With a B+ tree — directed search**

Only the relevant search path needs to be traversed.

## **2.2 Why not simply use a hash table?**

Hash tables are excellent for equality searches, but ordinary hash indexes do not maintain useful key ordering.

| Operation             | Hash index                  | B+ tree                           |
| --------------------- | --------------------------- | --------------------------------- |
| Equality search       | Expected O(1)               | O(log N)                          |
| Range search          | Generally inefficient       | Efficient                         |
| Ordered traversal     | Not inherent                | Supported                         |
| Minimum/maximum       | Generally requires scanning | Efficient                         |
| Prefix search         | Limited                     | Supported for suitable keys       |
| ORDER BY optimization | Limited                     | Supported when ordering matches   |
| Disk-page locality    | Implementation-dependent    | Designed for page-oriented access |

Banking workloads commonly need both point searches and range searches.

```
-- Point lookup
SELECT *
FROM Accounts
WHERE AccountId = 1001;

-- Range lookup
SELECT *
FROM LedgerEntries
WHERE AccountId = 1001
  AND PostingTime >= '2026-01-01'
  AND PostingTime < '2027-01-01'
ORDER BY PostingTime;
```

B+ trees provide an efficient general-purpose structure for both.

# **3. Tree data structure foundations**

## **3.1 Binary search tree**

A binary search tree maintains an ordering invariant:

- Keys smaller than a node belong to its left subtree.
- Keys greater than a node belong to its right subtree.
- Duplicate-key handling depends on the implementation.

Searching for key 60 requires visiting 50, 70 and 60.

A balanced binary tree containing one billion keys requires approximately 30 levels.

\\[ \log_2(10^9)\approx29.9 \\]

Thirty memory accesses may be acceptable. Thirty potentially independent storage-page accesses are much more expensive.

## **3.2 The unbalanced tree problem**

Sequential insertion into an ordinary, unbalanced binary search tree can produce a linked-list-like structure.

**Balanced tree**

Search complexity: O(log N)

**Degenerate tree**

Search complexity: O(N)

AVL trees and red-black trees address balancing, but their small branching factor is not ideal for disk-oriented database storage.

## **3.3 Multiway search trees**

Instead of storing one key per node, a multiway tree stores many separator keys in a single node.

Four separator keys define five child ranges.

If a database page contains hundreds of separator keys, a single page access can eliminate hundreds of potential search ranges.

This is the foundation of B-tree efficiency.

# **4. B-tree versus B+ tree versus B\* tree**

## **4.1 Classical B-tree**

A classical B-tree may store data records or record references in both internal and leaf nodes.

A successful search can terminate at an internal node.

## **4.2 B+ tree**

A B+ tree separates routing information from leaf-level data.

Internal nodes contain separator keys and child pointers. Leaf nodes contain actual records or record references.

Advantages include higher internal-node fan-out, predictable leaf access, efficient range scans and separation of routing from row payloads.

SQL Server rowstore indexes, PostgreSQL B-tree indexes and InnoDB indexes use B-tree-family structures with B+ tree-like characteristics and engine-specific extensions.

## **4.3 B\* tree**

A classical B\* tree improves occupancy by attempting redistribution with neighboring nodes before splitting.

When redistribution is insufficient, two full nodes can be reorganized into three nodes.

This raises the usual minimum occupancy target from approximately one-half to two-thirds, subject to root and implementation exceptions.

| Characteristic            | B-tree    | B+ tree                 | B\* tree          |
| ------------------------- | --------- | ----------------------- | ----------------- |
| Data in internal nodes    | Possible  | No, in classical design | Variant-dependent |
| Data at leaves            | Yes       | Yes                     | Yes               |
| Linked leaves             | Optional  | Common                  | Variant-dependent |
| Range scans               | Supported | Particularly efficient  | Efficient         |
| Typical minimum occupancy | About 50% | About 50%               | About 67%         |
| Implementation complexity | Moderate  | Higher                  | Higher still      |

Production database engines do not necessarily follow textbook split and occupancy rules exactly.

# **5. B+ tree mathematics**

## **5.1 Important variables**

| Symbol  | Meaning                     |
| ------- | --------------------------- |
| \\(P\\) | Page size in bytes          |
| \\(H\\) | Fixed page overhead         |
| \\(K\\) | Average separator-key size  |
| \\(C\\) | Child-pointer size          |
| \\(S\\) | Per-entry metadata overhead |
| \\(F\\) | Internal-node fan-out       |
| \\(L\\) | Leaf record capacity        |
| \\(D\\) | Effective page density      |
| \\(N\\) | Number of indexed records   |
| \\(h\\) | Number of tree levels       |

## **5.2 Internal-node fan-out**

An internal node containing \\(m\\) separator keys requires \\(m+1\\) child pointers.

A simplified capacity constraint is:

\\[ m(K+S)+(m+1)C\leq P-H \\]

Therefore:

\\[ m\_{\max}= \left\lfloor\frac{P-H-C}{K+C+S}\right\rfloor \\]

\\[ F\_{\max}=m\_{\max}+1 \\]

For an illustrative 8 KiB index page:

| Component          | Bytes |
| ------------------ | ----- |
| Page size          | 8,192 |
| Header             | 96    |
| Separator key      | 8     |
| Child pointer      | 6     |
| Per-entry overhead | 4     |

\\[ F\_{\max}= 1+\left\lfloor\frac{8192-96-6}{18}\right\rfloor =450 \\]

This is an educational model, not the exact capacity formula for any particular production index format.

## **5.3 Leaf capacity**

Assume a leaf entry contains a key, a row locator and entry metadata.

\\[ L= \left\lfloor \frac{(P-H)D}{K+R+S} \right\rfloor \\]

For an 8-byte key, 8-byte locator, 4-byte overhead and 90% density:

\\[ L=\left\lfloor \frac{8096\times0.9}{20} \right\rfloor=364 \\]

## **5.4 Tree height**

For an idealized tree with uniform fan-out and leaf capacity:

\\[ N\_{\max}=L\times F^{h-1} \\]

Rearranging:

\\[ h=1+\left\lceil \log_F\left(\max(1,N/L)\right) \right\rceil \\]

Assume 364 leaf records and effective internal fan-out of 400.

| Levels | Approximate record capacity |
| ------ | --------------------------- |
| 1      | 364                         |
| 2      | 145,600                     |
| 3      | 58,240,000                  |
| 4      | 23,296,000,000              |
| 5      | 9,318,400,000,000           |

A four-level tree can theoretically address more than 23 billion records under these assumptions.

This is why B+ trees remain practical even for very large databases.

## **5.5 Interactive B+ tree capacity calculator**

## **B+ tree engineering calculator**

Database page size

4 KiB8 KiB16 KiB

Number of indexed records

Key width

**8 bytes**

Page density

**90%**

Tree levels

# **4**

Effective fan-out

# **405**

Entries per leaf

# **364**

Estimated index size

# **21.01 GiB**

**Estimated page distribution**

Root — 1 pages

Internal — 17 pages

Internal — 6,784 pages

Leaf — 2,747,253 pages

Illustrative fixed-width index model. Assumes 96-byte page overhead, six-byte child pointers, eight-byte row locators and four-byte entry overhead. Actual engines use different formats, compression and occupancy policies.

## **5.6 Why key width matters**

Wider keys reduce both leaf capacity and internal fan-out.

This can increase index storage, cache pressure, tree depth and maintenance costs.

02004006008004 B8 B16 B32 B64 B128 B

The effect is particularly important in SQL Server and InnoDB when clustered keys become part of secondary index row locators.

# **6. Physical index page architecture**

## **6.1 Internal-node representation**

A common conceptual representation is:

```
P0 | K1 | P1 | K2 | P2 | K3 | P3
```

Where `P` represents a child pointer and `K` represents a separator key.

For example:

```
P0 | 100 | P1 | 200 | P2 | 300 | P3
```

Under a lower-bound separator convention:

| Child | Key range     |
| ----- | ------------- |
| P0    | Below 100     |
| P1    | 100–199       |
| P2    | 200–299       |
| P3    | 300 and above |

The separator does not necessarily need to be a complete original key. Some engines use truncated or compressed separator representations.

## **6.2 Leaf-node representation**

A secondary index leaf may contain:

```
Index key → Row locator
```

A clustered index leaf may contain:

```
Clustered key → Complete row
```

**Internal index page**

**Leaf index page**

Conceptual page formats. Production engines commonly use slotted records, additional metadata and variable-length keys.

## **6.3 Logical versus physical ordering**

Leaf pages may be logically ordered as:

```
Page 7 → Page 19 → Page 4 → Page 28
```

Their physical file locations need not be contiguous.

The index maintains logical key order through tree navigation and sibling references.

This distinction is important when interpreting fragmentation and range-scan performance.

# **7. B+ tree search algorithms**

## **7.1 Point lookup**

For each internal page:

1. Search its separator keys.
2. Select the appropriate child.
3. Read the child page.
4. Repeat until a leaf is reached.
5. Search the leaf for the target key.
6. Return the associated row or locator.

With sorted separator arrays, binary search can select the child efficiently.

```
from bisect import bisect_rightseparators = [100, 200, 300]children = [10, 20, 30, 40]key = 250position = bisect_right(separators, key)child_page = children[position]print(child_page)  # 30
```

`bisect_right` is appropriate for the lower-bound separator convention used here.

## **7.2 Interactive point lookup**

### **Trace a B+ tree search**

Search key

**65**

Search result

Key not found

Both successful and unsuccessful searches follow the routing rules to the appropriate leaf.

## **7.3 Range scan**

Consider:

```
SELECT *
FROM LedgerEntries
WHERE EntryId BETWEEN 35 AND 75;
```

A B+ tree performs an initial search for the lower bound and then traverses consecutive leaf entries until the upper bound is exceeded.

The approximate complexity is:

\\[ O(\log_F N + Q/L) \\]

in page-access terms for a dense range of \\(Q\\) entries, excluding additional base-table lookups.

The important distinction is that the engine does not need to traverse the entire tree again for every returned row.

# **8. B+ tree insertion and page splitting**

## **8.1 Insertion without splitting**

Assume a leaf can contain four keys.

Initial state:

```
[10, 20, 40]
```

Insert key 30:

```
[10, 20, 30, 40]
```

The engine locates the target leaf, inserts the key in sorted order and updates the page metadata.

No structural change is required.

## **8.2 Leaf page split**

Now insert key 35 into a full leaf.

### **Interactive leaf page splitting**

InitialOverflowSplitPromote

The original leaf is full.

## **8.3 Internal-node split**

Internal-node splitting differs from leaf splitting.

Suppose an internal node temporarily contains:

```
Children: P0   P1   P2   P3   P4   P5
Keys:       10   20   30   40   50
```

Promote separator 30.

In this conventional algorithm, the promoted internal separator is removed from the split child nodes.

Compare the two operations:

| Operation             | Leaf split    | Internal split             |
| --------------------- | ------------- | -------------------------- |
| Separator propagation | Copy up       | Move up                    |
| Actual data entries   | Redistributed | Not stored here            |
| Child pointers        | None          | Redistributed              |
| Leaf sibling links    | Updated       | Not necessarily applicable |
| Parent modification   | Required      | Required                   |

## **8.4 Root split**

A root split increases tree height.

\#chatgpt-mermaid-\_r_2m7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2m7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2m7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2m7\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2m7\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2m7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2m7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2m7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2m7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2m7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2m7\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2m7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2m7\_ p{margin:0;}#chatgpt-mermaid-\_r_2m7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2m7\_ .label text,#chatgpt-mermaid-\_r_2m7\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ .node rect,#chatgpt-mermaid-\_r_2m7\_ .node circle,#chatgpt-mermaid-\_r_2m7\_ .node ellipse,#chatgpt-mermaid-\_r_2m7\_ .node polygon,#chatgpt-mermaid-\_r_2m7\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .rough-node .label text,#chatgpt-mermaid-\_r_2m7\_ .node .label text,#chatgpt-mermaid-\_r_2m7\_ .image-shape .label,#chatgpt-mermaid-\_r_2m7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2m7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .rough-node .label,#chatgpt-mermaid-\_r_2m7\_ .node .label,#chatgpt-mermaid-\_r_2m7\_ .image-shape .label,#chatgpt-mermaid-\_r_2m7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2m7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2m7\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2m7\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2m7\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2m7\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2m7\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2m7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2m7\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2m7\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2m7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2m7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2m7\_ .icon-shape,#chatgpt-mermaid-\_r_2m7\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2m7\_ .icon-shape p,#chatgpt-mermaid-\_r_2m7\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2m7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2m7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2m7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2m7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2m7\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2m7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2m7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2m7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2m7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2m7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2m7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2m7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2m7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2m7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2m7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .node rect,#chatgpt-mermaid-\_r_2m7\_ .node circle,#chatgpt-mermaid-\_r_2m7\_ .node ellipse,#chatgpt-mermaid-\_r_2m7\_ .node polygon,#chatgpt-mermaid-\_r_2m7\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2m7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2m7\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2m7\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2m7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2m7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Insert keyTarget leaf overflowsSplit leafPropagate separator toparentParent overflows?FinishSplit internal nodeWas it the root?Allocate new rootIncrease tree height by oneNoYesNoYes

The tree grows upward rather than adding an extra level beneath an individual leaf. All leaves remain at the same depth.

## **8.5 Insertion complexity**

A normal insertion requires approximately one root-to-leaf traversal.

A worst-case insertion can propagate splits through every level.

\\[ T\_{\text{insert}}=O(\log_F N) \\]

However, asymptotic complexity hides significant physical costs.

A single insert may involve:

- Reading existing index pages.
- Modifying a leaf page.
- Allocating a new page.
- Updating sibling references.
- Modifying parent pages.
- Generating transaction log or WAL records.
- Acquiring and releasing latches.
- Updating every affected secondary index.

The cost of an insert is not simply the cost of searching the tree.

# **9. B+ tree deletion, redistribution and merging**

## **9.1 Logical deletion**

Assume a leaf contains:

```
[10, 20, 30, 40]
```

Delete 20:

```
[10, 30, 40]
```

If occupancy remains acceptable, no structural change is necessary.

Production engines may initially mark an entry as deleted rather than immediately removing its physical bytes.

## **9.2 Underflow and redistribution**

Assume the minimum leaf occupancy is two entries.

Deleting key 20 leaves the left page underfull.

### **Redistribution and merge operations**

BeforeUnderflowBorrowMerge case

Both leaves satisfy the minimum occupancy requirement.

## **9.3 Root contraction**

If an internal root loses its final separator and has only one child, that child can become the new root.

The tree height decreases by one.

## **9.4 Production engines versus textbook deletion**

| Engine     | Relevant behavior                                                               |
| ---------- | ------------------------------------------------------------------------------- |
| SQL Server | Ghost records, asynchronous cleanup and index maintenance                       |
| PostgreSQL | Dead index tuple cleanup, bottom-up deletion, VACUUM and eligible page deletion |
| InnoDB     | Delete marking, purge and page merging based on internal policies               |

Production engines do not necessarily merge or redistribute pages immediately whenever occupancy falls below a textbook threshold.

Immediate merging can create unnecessary structural modifications, especially when deleted space is likely to be reused.

# **10. Composite keys and binary encoding**

## **10.1 Lexicographical ordering**

Consider this index:

```
CREATE INDEX IX_Ledger_Account_Time
ON LedgerEntries
(
    AccountId,
    PostingTime,
    EntryId
);
```

Its keys are ordered lexicographically.

```
(1001, 2026-01-01, 1)
(1001, 2026-01-01, 2)
(1001, 2026-01-02, 3)
(1002, 2026-01-01, 4)
(1002, 2026-01-02, 5)
```

The first component establishes the primary ordering. Subsequent components break ties.

All records for account 1001 occupy one contiguous logical key range.

## **10.2 Leftmost-prefix behavior**

For the index `(AccountId, PostingTime, EntryId)`:

| Predicate                                      | Typical index navigation                            |
| ---------------------------------------------- | --------------------------------------------------- |
| `AccountId = 1001`                             | Efficient leading-key range                         |
| `AccountId = 1001 AND PostingTime = ...`       | More selective range                                |
| `AccountId = 1001 AND PostingTime BETWEEN ...` | Contiguous range                                    |
| `PostingTime = ...`                            | Generally no single narrow leading-key range        |
| `EntryId = 500`                                | Generally no efficient direct seek using this index |
| `AccountId = 1001 AND EntryId = 500`           | Account range with additional filtering possible    |

Some engines and versions support skip-scan or other specialized access strategies. The leftmost-prefix principle should not be interpreted as an absolute prohibition on using nonleading columns.

## **10.3 Equality and range predicates**

Consider:

```
WHERE AccountId = 1001
  AND PostingTime >= @StartTime
  AND PostingTime < @EndTime
  AND EntryId = 500
```

The first two columns can define a contiguous index interval.

The third column may be evaluated within that interval rather than substantially narrowing its boundaries.

The actual distinction between seek conditions and residual predicates must be confirmed in the execution plan.

## **10.4 Order-preserving integer encoding**

A database engine must ensure that encoded key comparisons preserve the intended logical ordering.

Little-endian binary encoding does not generally preserve numeric ordering under lexicographical byte comparison.

```
import structprint(struct.pack("<H", 1).hex())print(struct.pack("<H", 256).hex())
```

Output:

```
0100
0001
```

Lexicographically, `0001` sorts before `0100`, even though 256 is greater than 1.

Unsigned big-endian encoding solves this problem for fixed-width unsigned integers.

```
def encode_uint64(value: int) -> bytes:    return value.to_bytes(8, "big", signed=False)
```

Signed integers can be transformed by shifting their domain.

```
def encode_int64(value: int) -> bytes:    if not -(1 << 63) <= value < (1 << 63):        raise OverflowError("Outside signed int64 range")    shifted = value + (1 << 63)    return shifted.to_bytes(8, "big")
```

| Value | Encoded hexadecimal |
| ----- | ------------------- |
| -2    | `7ffffffffffffffe`  |
| -1    | `7fffffffffffffff`  |
| 0     | `8000000000000000`  |
| 1     | `8000000000000001`  |
| 2     | `8000000000000002`  |

## **10.5 Composite binary keys**

Fixed-width order-preserving components can be concatenated.

```
def encode_ledger_key(    account_id: int,    posting_timestamp: int,    entry_id: int) -> bytes:    return (        encode_int64(account_id)        + encode_int64(posting_timestamp)        + encode_int64(entry_id)    )
```

The result is a 24-byte composite key.

Variable-length strings require additional design decisions involving delimiters, escaping, collations, Unicode normalization, NULL ordering and descending sort directions.

A production engine cannot simply concatenate arbitrary string bytes and assume SQL ordering semantics are preserved.

# **11. SQL Server B-tree internals**

## **11.1 Rowstore index architecture**

SQL Server ordinary rowstore indexes use B+ tree structures built from 8 KiB pages.

\#chatgpt-mermaid-\_r_2ns\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ns\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ns\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ns\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ns\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ns\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ns\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ns\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ns\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ns\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ns\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ns\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ns\_ p{margin:0;}#chatgpt-mermaid-\_r_2ns\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ns\_ .label text,#chatgpt-mermaid-\_r_2ns\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ .node rect,#chatgpt-mermaid-\_r_2ns\_ .node circle,#chatgpt-mermaid-\_r_2ns\_ .node ellipse,#chatgpt-mermaid-\_r_2ns\_ .node polygon,#chatgpt-mermaid-\_r_2ns\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ns\_ .node .label text,#chatgpt-mermaid-\_r_2ns\_ .image-shape .label,#chatgpt-mermaid-\_r_2ns\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ns\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .rough-node .label,#chatgpt-mermaid-\_r_2ns\_ .node .label,#chatgpt-mermaid-\_r_2ns\_ .image-shape .label,#chatgpt-mermaid-\_r_2ns\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ns\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ns\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ns\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ns\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ns\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ns\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ns\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ns\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ns\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ns\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ns\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ns\_ .icon-shape,#chatgpt-mermaid-\_r_2ns\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ns\_ .icon-shape p,#chatgpt-mermaid-\_r_2ns\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ns\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ns\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ns\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ns\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ns\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ns\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ns\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ns\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ns\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ns\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ns\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ns\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ns\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .node rect,#chatgpt-mermaid-\_r_2ns\_ .node circle,#chatgpt-mermaid-\_r_2ns\_ .node ellipse,#chatgpt-mermaid-\_r_2ns\_ .node polygon,#chatgpt-mermaid-\_r_2ns\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ns\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ns\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ns\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ns\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ns\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Root pageIntermediate pageIntermediate pageLeaf pageLeaf pageLeaf pageLeaf page

A clustered index contains table data at its leaf level. A nonclustered index contains index entries and row locators.

## **11.2 Clustered versus nonclustered indexes**

**Clustered index**

Leaf pages contain complete in-row data records.

**Nonclustered index**

Leaf pages contain index keys, locators and included columns.

## **11.3 Row locators**

| Base table organization   | Nonclustered row locator                    |
| ------------------------- | ------------------------------------------- |
| Heap                      | RID: file, page and slot                    |
| Unique clustered index    | Clustered key                               |
| Nonunique clustered index | Clustered key plus uniquifier when required |

The exact placement of implicitly added clustered-key columns depends on whether the nonclustered index is unique and whether those columns are already present.

## **11.4 Clustered-key amplification**

Assume a table contains 100 million rows and eight nonclustered indexes.

Compare an 8-byte clustered key with a 16-byte clustered key.

A simplified additional leaf payload estimate is:

\\[ 100,000,000\times8\times(16-8) \\]

\\[ =6,400,000,000\text{ bytes} \\]

Approximately 5.96 GiB of additional raw key payload.

This excludes page overhead, density effects, internal pages, compression and existing overlapping key columns.

## **11.5 Included columns**

```
CREATE INDEX IX_Accounts_Customer
ON dbo.Accounts(CustomerId)
INCLUDE (Balance, Status);
```

Included columns are stored at the nonclustered leaf level rather than becoming ordinary routing-key columns.

This allows a query to be covered without unnecessarily increasing separator-key width.

```
SELECT CustomerId, Balance, Status
FROM dbo.Accounts
WHERE CustomerId = 500;
```

The trade-off is wider leaf entries and additional maintenance when included values change.

## **11.6 Inspecting tree depth and density**

```
SELECT
    OBJECT_NAME(p.object_id) AS table_name,
    i.name AS index_name,
    p.index_type_desc,
    p.index_depth,
    p.index_level,
    p.page_count,
    p.record_count,
    p.avg_record_size_in_bytes,
    p.avg_page_space_used_in_percent,
    p.avg_fragmentation_in_percent
FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    OBJECT_ID('dbo.Accounts'),
    NULL,
    NULL,
    'DETAILED'
) AS p
JOIN sys.indexes AS i
    ON p.object_id = i.object_id
    AND p.index_id = i.index_id
ORDER BY
    i.index_id,
    p.index_level DESC;
```

Illustrative output:

| Index       | Level | Pages   | Depth |
| ----------- | ----- | ------- | ----- |
| PK_Accounts | 3     | 1       | 4     |
| PK_Accounts | 2     | 8       | 4     |
| PK_Accounts | 1     | 1,200   | 4     |
| PK_Accounts | 0     | 250,000 | 4     |

Level zero represents the leaf level.

## **11.7 Operational statistics**

```
SELECT
    OBJECT_NAME(s.object_id) AS table_name,
    i.name AS index_name,
    s.leaf_insert_count,
    s.leaf_delete_count,
    s.leaf_update_count,
    s.leaf_allocation_count,
    s.nonleaf_allocation_count,
    s.range_scan_count,
    s.singleton_lookup_count,
    s.page_latch_wait_count,
    s.page_latch_wait_in_ms,
    s.page_io_latch_wait_count,
    s.page_io_latch_wait_in_ms
FROM sys.dm_db_index_operational_stats
(
    DB_ID(),
    OBJECT_ID('dbo.Accounts'),
    NULL,
    NULL
) AS s
JOIN sys.indexes AS i
    ON s.object_id = i.object_id
    AND s.index_id = i.index_id;
```

For B-tree indexes, allocation counters can help investigate split-related activity. They should not automatically be interpreted as counts of harmful mid-page splits.

These counters have a limited lifetime and should be collected as interval deltas.

# **12. PostgreSQL B-tree internals**

## **12.1 Index organization**

PostgreSQL stores ordinary table data in heap relations and B-tree indexes in separate relations.

A B-tree leaf entry generally contains an index key and a heap tuple identifier.

\#chatgpt-mermaid-\_r_2ol\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ol\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ol\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ol\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ol\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ol\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ol\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ol\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ol\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ol\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ol\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ol\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ol\_ p{margin:0;}#chatgpt-mermaid-\_r_2ol\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ol\_ .label text,#chatgpt-mermaid-\_r_2ol\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ .node rect,#chatgpt-mermaid-\_r_2ol\_ .node circle,#chatgpt-mermaid-\_r_2ol\_ .node ellipse,#chatgpt-mermaid-\_r_2ol\_ .node polygon,#chatgpt-mermaid-\_r_2ol\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ol\_ .node .label text,#chatgpt-mermaid-\_r_2ol\_ .image-shape .label,#chatgpt-mermaid-\_r_2ol\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ol\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .rough-node .label,#chatgpt-mermaid-\_r_2ol\_ .node .label,#chatgpt-mermaid-\_r_2ol\_ .image-shape .label,#chatgpt-mermaid-\_r_2ol\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ol\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ol\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ol\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ol\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ol\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ol\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ol\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ol\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ol\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ol\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ol\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ol\_ .icon-shape,#chatgpt-mermaid-\_r_2ol\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ol\_ .icon-shape p,#chatgpt-mermaid-\_r_2ol\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ol\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ol\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ol\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ol\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ol\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ol\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ol\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ol\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ol\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ol\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ol\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ol\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .node rect,#chatgpt-mermaid-\_r_2ol\_ .node circle,#chatgpt-mermaid-\_r_2ol\_ .node ellipse,#chatgpt-mermaid-\_r_2ol\_ .node polygon,#chatgpt-mermaid-\_r_2ol\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ol\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ol\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ol\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ol\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ol\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}B-tree rootInternal pageLeaf index pageIndex key and heap TIDHeap blockTuple versionMVCC visibility check

Unlike InnoDB, an ordinary PostgreSQL secondary index does not use the primary key as its base-table row locator.

## **12.2 Metapage**

A PostgreSQL B-tree has a metapage containing metadata about the index, including root information.

Inspect it using `pageinspect`.

```
CREATE EXTENSION IF NOT EXISTS pageinspect;

SELECT *
FROM bt_metap('accounts_pkey');
```

Representative fields include:

| Field       | Purpose                  |
| ----------- | ------------------------ |
| `magic`     | B-tree format identifier |
| `version`   | Index format version     |
| `root`      | Root block number        |
| `level`     | Root level               |
| `fastroot`  | Optimized root reference |
| `fastlevel` | Optimized root level     |

Additional fields depend on the PostgreSQL version.

## **12.3 High keys and sibling links**

PostgreSQL's B-tree implementation incorporates ideas from the Lehman–Yao concurrent B-tree algorithm.

A page's high key describes its upper key-space boundary. Right-sibling links allow searches to move right when concurrent splits have changed the relevant page range.

Simplified illustration; exact comparisons incorporate PostgreSQL's pivot-tuple and heap-TID ordering rules.

## **12.4 Index tuple deduplication**

Eligible nonunique PostgreSQL B-tree indexes can consolidate repeated key values into posting-list tuples.

Without deduplication:

```
Key 500 → TID (1,1)
Key 500 → TID (1,2)
Key 500 → TID (2,1)
Key 500 → TID (2,2)
```

Conceptually, with deduplication:

```
Key 500 → [(1,1), (1,2), (2,1), (2,2)]
```

**Repeated entries**

500 → (1,1)

500 → (1,2)

500 → (2,1)

500 → (2,2)

**Posting list**

**Key: 500**

(1,1)

(1,2)

(2,1)

(2,2)

Deduplication can reduce storage consumption for repeated values.

It is subject to index eligibility rules, operator-class capabilities and index structure. B-tree indexes with `INCLUDE` columns do not use this deduplication optimization.

## **12.5 Bottom-up index deletion**

PostgreSQL can attempt bottom-up deletion of obsolete index entries when a page split is anticipated due to version churn.

This can reduce unnecessary page growth in update-heavy workloads.

It complements rather than replaces VACUUM.

## **12.6 Inspecting B-tree pages**

```
SELECT *
FROM bt_page_stats('accounts_pkey', 1);
```

```
SELECT *
FROM bt_page_items('accounts_pkey', 1);
```

Block 1 is illustrative. Use valid index block numbers obtained from metadata.

Relevant diagnostic fields may include:

| Field           | Meaning                |
| --------------- | ---------------------- |
| `type`          | Page classification    |
| `live_items`    | Live item count        |
| `dead_items`    | Dead item count        |
| `avg_item_size` | Average item size      |
| `free_size`     | Available space        |
| `btpo_prev`     | Previous sibling block |
| `btpo_next`     | Next sibling block     |
| `btpo_level`    | Tree level             |

## **12.7 Structural verification**

```
CREATE EXTENSION IF NOT EXISTS amcheck;

SELECT bt_index_check(
    'accounts_pkey'::regclass
);
```

For deeper parent-child verification, PostgreSQL also provides `bt_index_parent_check`, with stronger locking implications.

Use integrity-checking functions according to their documented production requirements.

# **13. MySQL InnoDB B-tree internals**

## **13.1 Clustered index organization**

InnoDB stores ordinary table records in the clustered index.

The clustered index is selected using the primary key, a suitable unique non-null index, or an internally generated row identifier.

\#chatgpt-mermaid-\_r_2ps\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ps\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ps\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ps\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ps\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ps\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ps\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ps\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ps\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ps\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ps\_ p{margin:0;}#chatgpt-mermaid-\_r_2ps\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ps\_ .label text,#chatgpt-mermaid-\_r_2ps\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .node rect,#chatgpt-mermaid-\_r_2ps\_ .node circle,#chatgpt-mermaid-\_r_2ps\_ .node ellipse,#chatgpt-mermaid-\_r_2ps\_ .node polygon,#chatgpt-mermaid-\_r_2ps\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ps\_ .node .label text,#chatgpt-mermaid-\_r_2ps\_ .image-shape .label,#chatgpt-mermaid-\_r_2ps\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ps\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .rough-node .label,#chatgpt-mermaid-\_r_2ps\_ .node .label,#chatgpt-mermaid-\_r_2ps\_ .image-shape .label,#chatgpt-mermaid-\_r_2ps\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ps\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ps\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ps\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ps\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ps\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ps\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ps\_ .icon-shape,#chatgpt-mermaid-\_r_2ps\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ps\_ .icon-shape p,#chatgpt-mermaid-\_r_2ps\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ps\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ps\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ps\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ps\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ps\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ps\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ps\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ps\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ps\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ps\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .node rect,#chatgpt-mermaid-\_r_2ps\_ .node circle,#chatgpt-mermaid-\_r_2ps\_ .node ellipse,#chatgpt-mermaid-\_r_2ps\_ .node polygon,#chatgpt-mermaid-\_r_2ps\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ps\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ps\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ps\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ps\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ps\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Secondary index rootSecondary index leafSecondary key and clusteredkeyClustered index rootClustered index internal pageClustered index leafComplete row

A noncovering secondary index lookup may therefore require two tree traversals.

## **13.2 Secondary index structure**

Consider:

```
CREATE TABLE Accounts
(
    AccountId BIGINT PRIMARY KEY,
    CustomerId BIGINT NOT NULL,
    Balance DECIMAL(19,4) NOT NULL,
    Status CHAR(1) NOT NULL,

    INDEX IX_Customer(CustomerId)
) ENGINE = InnoDB;
```

The secondary index logically contains:

```
(CustomerId, AccountId)
```

The clustered index contains the complete row.

A query retrieving only `CustomerId` and `AccountId` may be covered by the secondary index.

A query retrieving `Balance` generally requires clustered-row access unless another index covers it.

## **13.3 Within-page searching**

InnoDB pages contain:

- FIL header.
- Index-page metadata.
- Infimum and Supremum sentinel records.
- User records linked in logical key order.
- Page directory.
- FIL trailer.

The page directory supports binary search over groups of records, followed by traversal within a candidate group.

## **13.4 Page merging**

InnoDB supports a `MERGE_THRESHOLD` index setting that influences when the engine attempts to merge underfilled index pages.

The default is generally 50%.

Repeated merging and splitting can occur when a workload continually moves pages across the merge threshold.

Lowering the threshold may reduce merge-split oscillation in some workloads, at the cost of retaining more sparsely populated pages.

## **13.5 Adaptive hash index**

InnoDB can maintain an adaptive hash index for frequently accessed B-tree search patterns when that feature is enabled.

It is not a replacement for the underlying persistent B-tree.

| B-tree                                | Adaptive hash index                         |
| ------------------------------------- | ------------------------------------------- |
| Persistent index structure            | In-memory optimization                      |
| Supports range navigation             | Primarily suitable for equality-like access |
| Required for ordinary indexed storage | Optional optimization                       |
| Page-oriented organization            | Hash-based acceleration                     |

Its usefulness depends on workload and contention characteristics.

## **13.6 Inspecting index metadata**

```
SELECT
    t.NAME AS table_name,
    i.NAME AS index_name,
    i.INDEX_ID,
    i.SPACE,
    i.PAGE_NO,
    i.N_FIELDS,
    i.MERGE_THRESHOLD
FROM INFORMATION_SCHEMA.INNODB_INDEXES AS i
JOIN INFORMATION_SCHEMA.INNODB_TABLES AS t
    ON i.TABLE_ID = t.TABLE_ID
WHERE t.NAME = 'storage_lab/accounts';
```

Persistent index statistics:

```
SELECT
    table_name,
    index_name,
    stat_name,
    stat_value
FROM mysql.innodb_index_stats
WHERE database_name = DATABASE()
  AND table_name = 'accounts'
  AND stat_name IN ('size', 'n_leaf_pages');
```

These statistics can be approximate and do not provide the same direct per-level inspection interface as SQL Server physical statistics or PostgreSQL `pageinspect`.

# **14. Cross-engine B-tree comparison**

| Characteristic              | SQL Server                   | PostgreSQL                 | InnoDB                           |
| --------------------------- | ---------------------------- | -------------------------- | -------------------------------- |
| Default page size           | 8 KiB                        | 8 KiB                      | 16 KiB                           |
| Ordinary table organization | Heap or clustered tree       | Heap                       | Clustered tree                   |
| Secondary row locator       | RID or clustered key         | Heap TID                   | Clustered key                    |
| Covering columns            | `INCLUDE`                    | `INCLUDE`                  | Additional indexed columns       |
| Leaf sibling navigation     | Supported                    | Supported                  | Supported                        |
| Duplicate-key optimization  | Format/compression dependent | Posting-list deduplication | Engine-specific representation   |
| MVCC integration            | Version storage              | Heap tuple visibility      | Undo-based reconstruction        |
| Page inspection             | DMVs, diagnostic commands    | `pageinspect`              | Metadata and lower-level tooling |
| Cleanup                     | Ghost cleanup                | VACUUM and index deletion  | Purge                            |
| Integrity verification      | DBCC CHECKDB                 | amcheck                    | Engine checksums and diagnostics |

## **14.1 Noncovering lookup comparison**

**SQL Server — nonclustered index on a clustered table**

**PostgreSQL**

**MySQL InnoDB**

The physical differences explain why an apparently identical SQL query and index definition can have different performance characteristics across engines.

# **15. Concurrent B-tree engineering**

## **15.1 Locks versus latches**

Database engineers must distinguish logical concurrency control from physical structure protection.

| Characteristic       | Lock                       | Latch                               |
| -------------------- | -------------------------- | ----------------------------------- |
| Primary purpose      | Transactional correctness  | Protect in-memory structures        |
| Typical duration     | Statement or transaction   | Short critical section              |
| Protects             | Rows, keys, ranges, tables | Pages and internal structures       |
| Related to isolation | Yes                        | Indirectly                          |
| Rollback semantics   | Transaction-dependent      | No transactional rollback semantics |

A B-tree page latch prevents concurrent threads from modifying a physical page inconsistently.

A key or range lock may prevent a transaction from observing or creating conflicting logical data.

## **15.2 Latch coupling**

Latch coupling, sometimes called crabbing, protects a child before releasing its parent.

For structural modifications, the engine may need to retain ancestor protection until it knows the child is safe from splitting or merging.

Exact latch modes and acquisition protocols vary by engine.

## **15.3 B-link tree concept**

A B-link tree uses sibling links and boundary keys to permit safe navigation during concurrent structural changes.

Consider a split where the parent has not yet received the new separator.

This reduces the need to make every parent and child change visible simultaneously to searching threads.

It still requires carefully designed synchronization and recovery protocols.

## **15.4 Sequential-key insertion contention**

Increasing primary keys tend to direct new inserts to the rightmost leaf.

**Sequential inserts**

High locality but potential last-page contention.

**Distributed inserts**

Distributed contention but potentially poorer locality.

SQL Server provides `OPTIMIZE_FOR_SEQUENTIAL_KEY` for eligible indexes suffering from high-concurrency sequential insertion contention.

```
ALTER INDEX PK_LedgerEntries
ON dbo.LedgerEntries
SET (OPTIMIZE_FOR_SEQUENTIAL_KEY = ON);
```

It should be evaluated against measured latch contention and throughput, not enabled indiscriminately.

# **16. Index density, fragmentation and write amplification**

## **16.1 Density versus fragmentation**

These are separate properties.

A logically fragmented index may still have densely populated pages. An index with physically contiguous pages may still have poor density.

**Dense pages**

**Sparse pages**

The same logical records can require substantially more pages at lower density.

For a fixed amount of index payload, page consumption is approximately inversely proportional to density.

\\[ \frac{Pages\_{60\\%}}{Pages\_{90\\%}} \approx\frac{0.9}{0.6}=1.5 \\]

A reduction from 90% to 60% density can require approximately 50% more pages.

## **16.2 Fill factor trade-offs**

0%55%110%165%220%100%90%80%70%60%50%

Lower fill factors reserve space but increase the initial index size and reduce cache efficiency.

SQL Server fill factor is primarily applied during index creation and rebuilding. PostgreSQL and InnoDB have their own fill-factor and page-management semantics.

## **16.3 Write amplification**

Assume a ledger table has one clustered index and six secondary indexes.

An insert can modify at least seven logical index entries.

If the workload inserts 10,000 rows per second:

\\[ 10,000\times7=70,000 \\]

That represents 70,000 logical index-entry insertions per second before considering page splits, logging, compression, constraints and other maintenance.

This is not equivalent to 70,000 physical disk writes. Buffering, batching and checkpoints substantially affect physical I/O.

## **16.4 Index engineering trade-off**

Every additional index creates a relationship between read improvement and write overhead.

\\[ NetBenefit \approx ReadSavings - WriteCost - StorageCost - MaintenanceCost \\]

This is a conceptual decision model rather than an optimizer cost formula.

An index that dramatically improves a critical reconciliation query may justify substantial maintenance overhead. An index serving a rarely executed administrative query may not.

# **17. Execution plan forensics**

## **17.1 Why an index seek is not automatically efficient**

An index seek has two major cost components:

\\[ Cost \approx NavigationCost + ResultAccessCost \\]

A four-level tree may require four page visits to locate the beginning of a range.

Returning one million records from that range can still require thousands of leaf-page accesses and potentially one million base-row lookups.

## **17.2 SQL Server seek predicates versus residual predicates**

Consider:

```
CREATE INDEX IX_Ledger_Account_Time
ON dbo.LedgerEntries(AccountId, PostingTime);
```

```
SELECT EntryId, Amount
FROM dbo.LedgerEntries
WHERE AccountId = 1001
  AND PostingTime >= '2026-01-01'
  AND PostingTime < '2027-01-01'
  AND Amount > 10000;
```

A representative plan might contain:

```
Filter / residual evaluation
  Nested Loops
    Index Seek
      Seek predicates:
        AccountId = 1001
        PostingTime >= 2026-01-01
        PostingTime < 2027-01-01
    Key Lookup
      Retrieve Amount
```

The index seek navigates the account and time range. The amount condition may require access to additional row data.

Inspect the actual plan for:

| Property                   | Diagnostic significance            |
| -------------------------- | ---------------------------------- |
| Actual Number of Rows      | Rows returned                      |
| Actual Number of Rows Read | Rows examined                      |
| Seek Predicates            | Index navigation boundaries        |
| Predicate                  | Additional filtering               |
| Number of Executions       | Repeated operator activity         |
| Estimated Rows             | Optimizer cardinality assumption   |
| Ordered                    | Whether ordered output is provided |

Suppose the access operator reads 200,000 rows and returns 500 after filtering.

\\[ AccessAmplification= \frac{200,000}{500}=400 \\]

A 400-fold row-access amplification deserves investigation, even if the operator is called an Index Seek.

## **17.3 PostgreSQL Index Scan**

```
EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT entry_id, amount
FROM ledger_entries
WHERE account_id = 1001
  AND posting_time >= TIMESTAMP '2026-01-01'
  AND posting_time < TIMESTAMP '2027-01-01'
  AND amount > 10000;
```

Illustrative output:

```
Index Scan using ix_ledger_account_time
  on ledger_entries
  (actual time=0.080..380.000 rows=500 loops=1)

  Index Cond:
    (account_id = 1001
     AND posting_time >= '2026-01-01'
     AND posting_time < '2027-01-01')

  Filter: (amount > 10000)

  Rows Removed by Filter: 199500

  Buffers: shared hit=150000 read=12000
```

Interpretation:

- The B-tree efficiently identifies the account/time interval.
- The interval itself is large.
- Heap access and residual filtering dominate the work.
- The query returns only a small fraction of examined rows.

For operators executed repeatedly, remember that PostgreSQL reports many actual row and timing fields as per-loop averages.

## **17.4 PostgreSQL Bitmap Index Scan**

A bitmap access strategy can improve locality when many scattered heap tuples are needed.

\#chatgpt-mermaid-\_r_2rj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2rj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2rj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2rj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2rj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2rj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2rj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2rj\_ p{margin:0;}#chatgpt-mermaid-\_r_2rj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2rj\_ .label text,#chatgpt-mermaid-\_r_2rj\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ .node rect,#chatgpt-mermaid-\_r_2rj\_ .node circle,#chatgpt-mermaid-\_r_2rj\_ .node ellipse,#chatgpt-mermaid-\_r_2rj\_ .node polygon,#chatgpt-mermaid-\_r_2rj\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .rough-node .label text,#chatgpt-mermaid-\_r_2rj\_ .node .label text,#chatgpt-mermaid-\_r_2rj\_ .image-shape .label,#chatgpt-mermaid-\_r_2rj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2rj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .rough-node .label,#chatgpt-mermaid-\_r_2rj\_ .node .label,#chatgpt-mermaid-\_r_2rj\_ .image-shape .label,#chatgpt-mermaid-\_r_2rj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2rj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2rj\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rj\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rj\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2rj\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rj\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rj\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2rj\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2rj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2rj\_ .icon-shape,#chatgpt-mermaid-\_r_2rj\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rj\_ .icon-shape p,#chatgpt-mermaid-\_r_2rj\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2rj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2rj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2rj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2rj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2rj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2rj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2rj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2rj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2rj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2rj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2rj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2rj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2rj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .node rect,#chatgpt-mermaid-\_r_2rj\_ .node circle,#chatgpt-mermaid-\_r_2rj\_ .node ellipse,#chatgpt-mermaid-\_r_2rj\_ .node polygon,#chatgpt-mermaid-\_r_2rj\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2rj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2rj\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2rj\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2rj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Bitmap Index ScanBuild tuple/page bitmapBitmap Heap ScanVisit relevant heap pagesRecheck conditions whenrequiredReturn rows

Bitmap scans trade some startup cost and memory for more organized heap access.

A bitmap heap scan does not inherently preserve B-tree key ordering.

## **17.5 MySQL EXPLAIN ANALYZE**

```
EXPLAIN ANALYZE
SELECT EntryId, Amount
FROM LedgerEntries
WHERE AccountId = 1001
  AND PostingTime >= '2026-01-01'
  AND PostingTime < '2027-01-01'
  AND Amount > 10000;
```

Illustrative output:

```
-> Filter: (Amount > 10000)
   (actual time=0.10..420 rows=500 loops=1)

    -> Index range scan on LedgerEntries
       using IX_Ledger_Account_Time
       (actual time=0.08..400 rows=200000 loops=1)
```

MySQL can also use Index Condition Pushdown to evaluate eligible conditions using secondary-index entries before fetching complete rows.

ICP is different from a covering index. It can reduce clustered-row retrieval without eliminating it entirely.

## **17.6 Repeated lookup amplification**

### **Noncovering versus covering index cost model**

Returned rows

**100,000**

Page visits per clustered lookup

**4**

Covering entries per leaf page

**200**

Noncovering index + repeated lookups

# **400,338 page visits**

Covering index range scan

# **504 page visits**

Illustrative access amplification

# **794.3×**

This simplified model counts logical page visits, including repeated visits to cached upper levels. It assumes dense matching ranges and independent clustered lookups. It does not predict physical disk reads or measured latency.

# **18. Enterprise banking index engineering**

## **18.1 Scenario: billion-row financial ledger**

Consider the following SQL Server schema:

```
CREATE TABLE dbo.LedgerEntries
(
    EntryId BIGINT NOT NULL,
    TransactionId BIGINT NOT NULL,
    AccountId BIGINT NOT NULL,
    PostingTime DATETIME2(7) NOT NULL,
    Amount DECIMAL(19,4) NOT NULL,
    CurrencyCode CHAR(3) NOT NULL,
    EntryType SMALLINT NOT NULL,
    Status TINYINT NOT NULL,
    ExternalReference VARCHAR(100) NULL,

    CONSTRAINT PK_LedgerEntries
        PRIMARY KEY CLUSTERED (EntryId)
);
```

The workload contains several distinct access patterns.

| Workload                | Access pattern                     |
| ----------------------- | ---------------------------------- |
| Transaction details     | EntryId equality                   |
| Account statement       | AccountId and time range           |
| Reconciliation          | TransactionId equality or grouping |
| Pending settlement      | Status and time range              |
| External payment lookup | ExternalReference                  |
| Regulatory reporting    | Broad historical scans             |

One index cannot efficiently serve all these patterns.

## **18.2 Account statement index**

```
CREATE INDEX IX_Ledger_Account_Statement
ON dbo.LedgerEntries
(
    AccountId,
    PostingTime,
    EntryId
)
INCLUDE
(
    Amount,
    CurrencyCode,
    EntryType,
    Status
);
```

Target query:

```
SELECT
    EntryId,
    PostingTime,
    Amount,
    CurrencyCode,
    EntryType,
    Status
FROM dbo.LedgerEntries
WHERE AccountId = @AccountId
  AND PostingTime >= @StartTime
  AND PostingTime < @EndTime
ORDER BY PostingTime, EntryId;
```

This index is designed to provide leading-key navigation, chronological ordering, deterministic tie-breaking and covering access.

## **18.3 Keyset pagination**

Large-offset pagination can require the engine to traverse and discard many preceding entries.

```
ORDER BY PostingTime, EntryId
OFFSET 1000000 ROWS
FETCH NEXT 100 ROWS ONLY;
```

An alternative is keyset pagination.

```
SELECT TOP (100)
    EntryId,
    PostingTime,
    Amount,
    CurrencyCode
FROM dbo.LedgerEntries
WHERE AccountId = @AccountId
  AND
  (
      PostingTime > @LastPostingTime
      OR
      (
          PostingTime = @LastPostingTime
          AND EntryId > @LastEntryId
      )
  )
ORDER BY PostingTime, EntryId;
```

PostgreSQL and MySQL support row-value comparison syntax for this pattern:

```
WHERE account_id = :account_id
  AND (posting_time, entry_id)
      > (:last_posting_time, :last_entry_id)
ORDER BY posting_time, entry_id
LIMIT 100;
```

Parameter-marker syntax is illustrative and must match the application driver.

The optimizer's ability to transform these predicates into efficient index bounds varies. Verify actual plans.

## **18.4 Pending settlement index**

SQL Server filtered index:

```
CREATE INDEX IX_Ledger_PendingSettlement
ON dbo.LedgerEntries(PostingTime, EntryId)
INCLUDE (AccountId, Amount, CurrencyCode)
WHERE Status = 0;
```

PostgreSQL partial index:

```
CREATE INDEX ix_ledger_pending_settlement
ON ledger_entries(posting_time, entry_id)
INCLUDE (account_id, amount, currency_code)
WHERE status = 0;
```

MySQL InnoDB does not provide an equivalent general-purpose filtered-index predicate.

A common alternative is:

```
CREATE INDEX IX_Ledger_Settlement
ON LedgerEntries
(
    Status,
    PostingTime,
    EntryId
);
```

This alternative indexes all statuses and therefore has different storage and maintenance costs.

## **18.5 Financial correctness requirements**

Index optimization must never compromise:

- Unique payment and transaction references.
- Ledger balancing invariants.
- Transactional atomicity.
- Deterministic statement ordering.
- Currency and decimal precision.
- Reconciliation completeness.
- Auditability and retention.

An index can accelerate the enforcement of a uniqueness constraint, but it cannot replace the complete transactional design of a financial system.

# **19. MiniDB v0.3 — Persistent B+ Tree Index Engine**

We will now extend the persistent heap storage developed in Lesson 22.

## **19.1 Capstone evolution**

v0.1 — Database architecture and SQL processing

v0.2 — Binary records and persistent slotted pages

v0.3 — Persistent B+ tree indexing

Current

v0.4 — Buffer pool and page replacement

v0.5 — Relational query execution

v0.6 — Query optimization

Later — Transactions, MVCC, WAL and recovery

## **19.2 Implementation architecture**

\#chatgpt-mermaid-\_r_2u4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2u4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2u4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2u4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2u4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2u4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2u4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2u4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2u4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2u4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2u4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2u4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2u4\_ p{margin:0;}#chatgpt-mermaid-\_r_2u4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2u4\_ .label text,#chatgpt-mermaid-\_r_2u4\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ .node rect,#chatgpt-mermaid-\_r_2u4\_ .node circle,#chatgpt-mermaid-\_r_2u4\_ .node ellipse,#chatgpt-mermaid-\_r_2u4\_ .node polygon,#chatgpt-mermaid-\_r_2u4\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .rough-node .label text,#chatgpt-mermaid-\_r_2u4\_ .node .label text,#chatgpt-mermaid-\_r_2u4\_ .image-shape .label,#chatgpt-mermaid-\_r_2u4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2u4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .rough-node .label,#chatgpt-mermaid-\_r_2u4\_ .node .label,#chatgpt-mermaid-\_r_2u4\_ .image-shape .label,#chatgpt-mermaid-\_r_2u4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2u4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2u4\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2u4\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2u4\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2u4\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2u4\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2u4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2u4\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2u4\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2u4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2u4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2u4\_ .icon-shape,#chatgpt-mermaid-\_r_2u4\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2u4\_ .icon-shape p,#chatgpt-mermaid-\_r_2u4\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2u4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2u4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2u4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2u4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2u4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2u4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2u4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2u4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2u4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2u4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2u4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2u4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2u4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2u4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2u4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2u4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .node rect,#chatgpt-mermaid-\_r_2u4\_ .node circle,#chatgpt-mermaid-\_r_2u4\_ .node ellipse,#chatgpt-mermaid-\_r_2u4\_ .node polygon,#chatgpt-mermaid-\_r_2u4\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2u4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2u4\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2u4\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2u4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2u4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationIndexedAccountTableBPlusTreeHeapTable v0.2Index Node CodecIndex Page Storeaccounts.idxRow CodecSlotted PageDisk Manageraccounts.dbPoint SearchRange ScanInsertion and Splitting

We retain the Lesson 22 heap implementation and introduce a separate persistent index file.

### **Project structure**

```
minidb/
├── row_codec.py          # Lesson 22
├── slotted_page.py       # Lesson 22
├── disk_manager.py       # Lesson 22
├── heap_table.py         # Lesson 22
├── btree_node.py         # New
├── index_store.py        # New
├── bplus_tree.py         # New
├── indexed_table.py      # New
├── main.py               # Updated
└── tests/
    ├── test_storage.py
    └── test_bplus_tree.py
```

## **19.3 Design decisions**

| Decision         | MiniDB implementation                         |
| ---------------- | --------------------------------------------- |
| Index type       | Persistent B+ tree                            |
| Page size        | 4,096 bytes                                   |
| Key type         | Signed 64-bit integer                         |
| Value type       | Heap record identifier                        |
| Duplicate keys   | Rejected                                      |
| Internal routing | Lower-bound separator keys                    |
| Leaf navigation  | Forward sibling links                         |
| Root metadata    | Dedicated superblock                          |
| Serialization    | Fixed-width binary structures                 |
| Integrity        | CRC32 page checksums                          |
| Insertion        | Recursive split propagation                   |
| Deletion         | Logical removal without immediate merging     |
| Concurrency      | Single writer, no concurrent access guarantee |
| Durability       | Synchronous page writes, no WAL               |

Deletion redistribution and merging were covered theoretically earlier. This implementation deliberately postpones structural deletion and page recycling to keep the persistent insertion engine manageable.

## **19.4 Physical index file format**

Each page occupies exactly 4,096 bytes. Page zero is reserved for metadata.

Physical file offset:

\\[ Offset=PageId\times4096 \\]

### **Node header**

| Field     | Type          | Bytes  |
| --------- | ------------- | ------ |
| Magic     | 4-byte string | 4      |
| Page ID   | uint32        | 4      |
| Is leaf   | uint8         | 1      |
| Key count | uint16        | 2      |
| Next leaf | uint32        | 4      |
| Checksum  | uint32        | 4      |
| **Total** |               | **19** |

Leaf entry:

| Field              | Bytes |
| ------------------ | ----- |
| Signed integer key | 8     |
| Heap page ID       | 4     |
| Heap slot ID       | 2     |
| Total              | 14    |

Maximum physical leaf capacity:

\\[ \left\lfloor\frac{4096-19}{14}\right\rfloor=291 \\]

Internal pages store one initial four-byte child pointer, followed by eight-byte keys and four-byte child pointers.

\\[ \left\lfloor\frac{4096-19-4}{12}\right\rfloor=339 \\]

For simplicity, we will use a common configurable maximum of 128 keys per node by default.

Smaller capacities can be used during tests to trigger splits quickly.

## **19.5 Implement the binary node codec**

Create `btree_node.py`.

```
from dataclasses import dataclass, fieldimport structimport zlibPAGE_SIZE = 4096NODE_MAGIC = b"MBT3"HEADER = struct.Struct("<4sIBHII")LEAF_ENTRY = struct.Struct("<qIH")INTERNAL_ENTRY = struct.Struct("<qI")CHILD_POINTER = struct.Struct("<I")CHECKSUM_OFFSET = 15MAX_PHYSICAL_KEYS = 291class CorruptIndexError(Exception):    pass@dataclassclass BTreeNode:    page_id: int    is_leaf: bool    keys: list[int] = field(default_factory=list)    values: list[tuple[int, int]] = field(
```

### **Important implementation detail**

The codec stores integer keys using little-endian binary representation.

This is valid because MiniDB decodes them into Python integers before comparing them. It does not compare the serialized key bytes lexicographically.

A byte-oriented comparison engine would require an order-preserving encoding such as the one developed in Section 10.

## **19.6 Implement the persistent index page store**

Create `index_store.py`.

```
import osimport structimport zlibfrom pathlib import Pathfrom btree_node import (    BTreeNode,    PAGE_SIZE,    MAX_PHYSICAL_KEYS,    CorruptIndexError)SUPER_MAGIC = b"MIDX"FORMAT_VERSION = 3SUPER_HEADER = struct.Struct("<4sHIII")SUPER_CHECKSUM_OFFSET = 14class IndexStore:    def __init__(        self,        filename: str,        max_keys: int = 128    ):        if not 3 <= max_keys <= MAX_PHYSICAL_KEYS:            raise ValueError(                "Unsupported node capacity"            )
```

The page store persists the root identifier so the tree can be reopened without reconstructing its complete structure.

However, writing a checksum-protected superblock is not sufficient to make root changes transactionally crash-safe.

That requires WAL, shadow paging or another coordinated recovery protocol.

## **19.7 Implement the B+ tree**

Create `bplus_tree.py`.

```
from bisect import (    bisect_left,    bisect_right)from btree_node import (    BTreeNode,    CorruptIndexError)from index_store import IndexStoreclass DuplicateKeyError(Exception):    passclass BPlusTree:    def __init__(self, store: IndexStore):        self.store = store        self.max_keys = store.max_keys    def _find_leaf(        self,        key: int    ) -> BTreeNode:        node = self.store.read(            self.store.root_id        )        visited = {node.page_id}
```

## **19.8 Understand the recursive insertion algorithm**

The recursive function returns either:

```
None
```

Meaning no split occurred, or:

```
(separator_key, new_right_page_id)
```

Meaning the parent must insert an additional routing entry.

\#chatgpt-mermaid-\_r_3qe\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3qe\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qe\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qe\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3qe\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3qe\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3qe\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3qe\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3qe\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3qe\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qe\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qe\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3qe\_ p{margin:0;}#chatgpt-mermaid-\_r_3qe\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3qe\_ .label text,#chatgpt-mermaid-\_r_3qe\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ .node rect,#chatgpt-mermaid-\_r_3qe\_ .node circle,#chatgpt-mermaid-\_r_3qe\_ .node ellipse,#chatgpt-mermaid-\_r_3qe\_ .node polygon,#chatgpt-mermaid-\_r_3qe\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .rough-node .label text,#chatgpt-mermaid-\_r_3qe\_ .node .label text,#chatgpt-mermaid-\_r_3qe\_ .image-shape .label,#chatgpt-mermaid-\_r_3qe\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3qe\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .rough-node .label,#chatgpt-mermaid-\_r_3qe\_ .node .label,#chatgpt-mermaid-\_r_3qe\_ .image-shape .label,#chatgpt-mermaid-\_r_3qe\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3qe\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3qe\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qe\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qe\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3qe\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3qe\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qe\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qe\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3qe\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3qe\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qe\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3qe\_ .icon-shape,#chatgpt-mermaid-\_r_3qe\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3qe\_ .icon-shape p,#chatgpt-mermaid-\_r_3qe\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3qe\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3qe\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qe\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3qe\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3qe\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3qe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3qe\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3qe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3qe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qe\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3qe\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qe\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3qe\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3qe\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3qe\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3qe\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .node rect,#chatgpt-mermaid-\_r_3qe\_ .node circle,#chatgpt-mermaid-\_r_3qe\_ .node ellipse,#chatgpt-mermaid-\_r_3qe\_ .node polygon,#chatgpt-mermaid-\_r_3qe\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qe\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3qe\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3qe\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3qe\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qe\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Insert into nodeLeaf node?Insert sorted key and RIDOverflow?Persist node and return NoneSplit leafReturn separator and rightpageChoose child with binarysearchRecursively insert into childChild split?Return NoneInsert separator and pointerInternal overflow?Split internal nodeYesNoYesNoNoYesNoYes

This is the core structural algorithm behind MiniDB v0.3.

## **19.9 Deletion implementation limitation**

The current deletion method removes the leaf entry but does not merge empty or underfilled nodes.

Parent separators remain valid lower-bound routing boundaries, even if the first live key of a leaf changes.

This design supports correct ordinary searches and range scans in a structurally valid tree, but it can accumulate empty pages and retain an unnecessarily tall tree.

A future implementation should add:

- Sibling redistribution.
- Leaf merging.
- Internal-node merging.
- Root contraction.
- Free-page recycling.
- Recovery-safe structural modifications.

## **19.10 Implement a structural integrity checker**

A persistent index needs more than successful point searches.

It must validate its structural invariants.

Add the following method inside the `BPlusTree` class.

```
    def validate(self):        visited = set()        leaves = []        leaf_depths = set()        def walk(            page_id,            lower,            upper,            depth        ):            if page_id in visited:                raise CorruptIndexError(                    "Repeated or cyclic child reference"                )            visited.add(page_id)            node = self.store.read(page_id)            for key in node.keys:                if lower is not None and key < lower:                    raise CorruptIndexError(                        "Key below subtree boundary"                    )                if upper is not None and key >= upper:                    raise CorruptIndexError(
```

The checker verifies:

| Invariant                    | Purpose                                  |
| ---------------------------- | ---------------------------------------- |
| Sorted keys                  | Correct binary search                    |
| Valid child counts           | Correct internal navigation              |
| Subtree boundaries           | Correct key routing                      |
| Equal leaf depth             | Balanced tree structure                  |
| No repeated child references | Detect cycles or shared-child corruption |
| Valid sibling chain          | Correct range scans                      |
| Valid page checksums         | Detect damaged pages                     |
| Reachable-page count         | Identify possible orphan pages           |

It does not yet verify consistency between every index entry and its heap record. That is a separate cross-structure integrity problem.

## **19.11 Integrate the index with MiniDB heap storage**

Create `indexed_table.py`.

```
from heap_table import (    HeapTable,    RecordId)from row_codec import Accountfrom bplus_tree import (    BPlusTree,    DuplicateKeyError)class IndexedAccountTable:    def __init__(        self,        heap: HeapTable,        index: BPlusTree    ):        self.heap = heap        self.index = index    def insert(        self,        account: Account    ) -> RecordId:        existing = self.index.search(            account.account_id        )        if existing is not None:
```

### **Critical transactional limitation**

Consider this sequence:

\#chatgpt-mermaid-\_r_3qr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3qr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qr\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3qr\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3qr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3qr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3qr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3qr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3qr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qr\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3qr\_ p{margin:0;}#chatgpt-mermaid-\_r_3qr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3qr\_ .label text,#chatgpt-mermaid-\_r_3qr\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ .node rect,#chatgpt-mermaid-\_r_3qr\_ .node circle,#chatgpt-mermaid-\_r_3qr\_ .node ellipse,#chatgpt-mermaid-\_r_3qr\_ .node polygon,#chatgpt-mermaid-\_r_3qr\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .rough-node .label text,#chatgpt-mermaid-\_r_3qr\_ .node .label text,#chatgpt-mermaid-\_r_3qr\_ .image-shape .label,#chatgpt-mermaid-\_r_3qr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3qr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .rough-node .label,#chatgpt-mermaid-\_r_3qr\_ .node .label,#chatgpt-mermaid-\_r_3qr\_ .image-shape .label,#chatgpt-mermaid-\_r_3qr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3qr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3qr\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qr\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qr\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3qr\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3qr\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qr\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3qr\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3qr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3qr\_ .icon-shape,#chatgpt-mermaid-\_r_3qr\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3qr\_ .icon-shape p,#chatgpt-mermaid-\_r_3qr\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3qr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3qr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3qr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3qr\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3qr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3qr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3qr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3qr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3qr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3qr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .node rect,#chatgpt-mermaid-\_r_3qr\_ .node circle,#chatgpt-mermaid-\_r_3qr\_ .node ellipse,#chatgpt-mermaid-\_r_3qr\_ .node polygon,#chatgpt-mermaid-\_r_3qr\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3qr\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3qr\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3qr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Insert heap recordHeap write persistedProcess crashes?Heap record without indexentryInsert index entryBoth structures updatedYesNo

A crash between the two writes can leave an orphaned heap record.

A crash during an index split can also leave an inconsistent index structure.

This is why production databases coordinate heap and index modifications through transaction logging and recovery mechanisms.

**MiniDB v0.3 must not be used to store real financial transactions.**

## **19.12 Run MiniDB v0.3**

Create `main.py`.

```
from tempfile import TemporaryDirectoryfrom pathlib import Pathfrom disk_manager import DiskManagerfrom heap_table import HeapTablefrom row_codec import Accountfrom index_store import IndexStorefrom bplus_tree import BPlusTreefrom indexed_table import IndexedAccountTablewith TemporaryDirectory() as directory:    base = Path(directory)    heap_path = str(base / "accounts.db")    index_path = str(base / "accounts.idx")    with (        DiskManager(heap_path) as disk,        IndexStore(            index_path,            max_keys=4        ) as store    ):        heap = HeapTable(disk)        index = BPlusTree(store)        table = IndexedAccountTable(            heap,            index        )
```

Expected range-scan output:

```
30
40
50
60
70
80
```

After deletion:

```
None
```

After reopening, account 70 should remain accessible.

These are expected behaviors of the provided implementation, not observed execution results.

# **20. MiniDB implementation testing**

## **20.1 Test strategy**

Database engine testing should verify both logical results and physical invariants.

| Test category        | Responsibility                             |
| -------------------- | ------------------------------------------ |
| Unit testing         | Node encoding and decoding                 |
| Algorithm testing    | Search, insertion and splitting            |
| Structural testing   | Tree invariants                            |
| Persistence testing  | Close and reopen                           |
| Corruption testing   | Checksum validation                        |
| Differential testing | Compare against reference model            |
| Randomized testing   | Exercise unpredictable insertion sequences |
| Performance testing  | Count page reads and writes                |
| Crash testing        | Deferred until recovery subsystem          |

## **20.2 Core automated tests**

Create `tests/test_bplus_tree.py`.

```
import randomimport pytestfrom btree_node import (    BTreeNode,    CorruptIndexError)from index_store import IndexStorefrom bplus_tree import (    BPlusTree,    DuplicateKeyError)def test_node_roundtrip():    node = BTreeNode(        page_id=1,        is_leaf=True,        keys=[10, 20, 30],        values=[            (1, 0),            (1, 1),            (2, 0)        ]    )    restored = BTreeNode.from_bytes(        node.to_bytes()    )    assert restored == node
```

Run:

```
python -m pip install pytest

python -m pytest -v
```

These tests are provided as implementation examples. They have not been executed or independently verified in this lesson.

# **21. MiniDB performance engineering**

## **21.1 Sequential scan versus indexed search**

Our Lesson 22 heap requires scanning records to locate an account by its business key.

MiniDB v0.3 can first locate the heap RID using the B+ tree.

```
def linear_find(heap, account_id):    for rid, account in heap.scan():        if account.account_id == account_id:            return account    return None
```

Indexed lookup:

```
account = table.find(account_id)
```

## **21.2 Measuring page visits**

The index store includes read and write counters.

```
store.reset_counters()result = index.search(50000)print("Index page reads:", store.read_count)
```

For an ordinary successful search, index page reads should equal the tree height in this implementation.

The subsequent heap fetch requires an additional heap-page read.

This relationship assumes the current uncached page store and excludes initialization and validation calls.

## **21.3 Measuring index size**

```
from pathlib import Pathsize = Path("accounts.idx").stat().st_sizeprint("Bytes:", size)print("Pages:", size // 4096)
```

## **21.4 Sequential versus random insertion experiment**

```
import randomfrom tempfile import TemporaryDirectoryfrom pathlib import Pathfrom index_store import IndexStorefrom bplus_tree import BPlusTreedef benchmark(keys, filename):    with IndexStore(        filename,        max_keys=128    ) as store:        tree = BPlusTree(store)        store.reset_counters()        for key in keys:            tree.insert(                key,                (                    key // 100,                    key % 100                )            )        reads = store.read_count        writes = store.write_count        stats = tree.validate()
```

An important expected observation is that MiniDB's simple midpoint splitting can produce relatively sparse left-hand pages during sequential insertion.

Production engines may employ asymmetric split policies or special right-edge insertion behavior.

Therefore, do not assume that this educational implementation reproduces the insertion-density behavior of SQL Server, PostgreSQL or InnoDB.

## **21.5 Why MiniDB still needs a buffer pool**

Our page store reads pages from a file for every traversal.

It also synchronously flushes every modified page.

**MiniDB v0.3 — repeated root reads**

**MiniDB v0.4 — cached upper levels**

Frequently accessed root and internal pages should normally remain cached.

This motivates Lesson 24.

# **22. Practical laboratories**

Run these experiments in disposable development databases, not production banking databases.

## **Lab 01 — SQL Server index depth and key width**

Create two tables with different clustered-key widths.

```
CREATE TABLE dbo.NarrowKeyLab
(
    Id BIGINT NOT NULL PRIMARY KEY,
    CustomerId BIGINT NOT NULL,
    Payload VARCHAR(100)
);

CREATE INDEX IX_NarrowKeyLab_Customer
ON dbo.NarrowKeyLab(CustomerId);
```

```
CREATE TABLE dbo.WideKeyLab
(
    Id UNIQUEIDENTIFIER NOT NULL PRIMARY KEY,
    CustomerId BIGINT NOT NULL,
    Payload VARCHAR(100)
);

CREATE INDEX IX_WideKeyLab_Customer
ON dbo.WideKeyLab(CustomerId);
```

Populate the first table:

```
WITH Numbers AS
(
    SELECT TOP (100000)
        ROW_NUMBER() OVER
        (
            ORDER BY (SELECT NULL)
        ) AS n
    FROM sys.all_objects AS a
    CROSS JOIN sys.all_objects AS b
)
INSERT INTO dbo.NarrowKeyLab
(
    Id,
    CustomerId,
    Payload
)
SELECT
    n,
    n % 10000,
    REPLICATE('A', 50)
FROM Numbers;
```

Populate the second:

```
INSERT INTO dbo.WideKeyLab
(
    Id,
    CustomerId,
    Payload
)
SELECT
    NEWID(),
    CustomerId,
    Payload
FROM dbo.NarrowKeyLab;
```

Inspect the indexes:

```
SELECT
    OBJECT_NAME(p.object_id) AS table_name,
    i.name AS index_name,
    p.index_level,
    p.index_depth,
    p.page_count,
    p.avg_record_size_in_bytes,
    p.avg_page_space_used_in_percent
FROM sys.dm_db_index_physical_stats
(
    DB_ID(),
    NULL,
    NULL,
    NULL,
    'DETAILED'
) AS p
JOIN sys.indexes AS i
    ON p.object_id = i.object_id
    AND p.index_id = i.index_id
WHERE p.object_id IN
(
    OBJECT_ID('dbo.NarrowKeyLab'),
    OBJECT_ID('dbo.WideKeyLab')
);
```

Observe secondary index record widths, page counts and density.

This experiment combines key width and insertion-pattern differences. To isolate key width, perform controlled index rebuilds and use comparable insertion distributions.

## **Lab 02 — SQL Server covering index versus Key Lookup**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT Id, CustomerId, Payload
FROM dbo.NarrowKeyLab
WHERE CustomerId = 500;
```

Capture the actual execution plan.

Create a covering index:

```
CREATE INDEX IX_NarrowKeyLab_Covering
ON dbo.NarrowKeyLab(CustomerId)
INCLUDE (Payload);
```

Repeat the query.

```
SELECT Id, CustomerId, Payload
FROM dbo.NarrowKeyLab
WHERE CustomerId = 500;

SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Compare:

| Metric        | Before  | After   |
| ------------- | ------- | ------- |
| Logical reads | Measure | Measure |
| CPU time      | Measure | Measure |
| Elapsed time  | Measure | Measure |
| Key Lookup    | Inspect | Inspect |
| Index size    | Measure | Measure |

The optimizer may choose different access paths based on table size, selectivity and statistics.

## **Lab 03 — PostgreSQL B-tree page inspection**

```
CREATE EXTENSION IF NOT EXISTS pageinspect;

CREATE TABLE btree_lab
(
    id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    payload TEXT
);
```

```
INSERT INTO btree_lab
SELECT
    i,
    i % 10000,
    repeat('A', 50)
FROM generate_series(1, 1000000) AS i;
```

```
CREATE INDEX ix_btree_customer
ON btree_lab(customer_id);
```

Inspect metadata:

```
SELECT *
FROM bt_metap('ix_btree_customer');
```

Inspect the actual root:

```
SELECT s.*
FROM bt_metap('ix_btree_customer') AS m
CROSS JOIN LATERAL bt_page_stats(
    'ix_btree_customer',
    m.root
) AS s;
```

Inspect page entries:

```
SELECT *
FROM bt_page_items(
    'ix_btree_customer',
    1
);
```

Observe the root level, sibling references, item counts, free space and posting-list representations where present.

## **Lab 04 — PostgreSQL deduplication**

Create two equivalent indexes with different deduplication settings.

```
CREATE INDEX ix_customer_dedup
ON btree_lab(customer_id)
WITH (deduplicate_items = on);
```

```
CREATE INDEX ix_customer_no_dedup
ON btree_lab(customer_id)
WITH (deduplicate_items = off);
```

Compare storage:

```
SELECT
    pg_size_pretty(
        pg_relation_size('ix_customer_dedup')
    ) AS deduplicated_size,

    pg_size_pretty(
        pg_relation_size('ix_customer_no_dedup')
    ) AS ordinary_size;
```

Expected observation: repeated customer identifiers may allow the deduplicated index to occupy less storage.

The exact reduction depends on duplicate distribution, index eligibility and page layout.

## **Lab 05 — PostgreSQL index-only scan**

```
CREATE INDEX ix_customer_covering
ON btree_lab(customer_id)
INCLUDE (id);
```

```
VACUUM (ANALYZE) btree_lab;
```

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT customer_id, id
FROM btree_lab
WHERE customer_id BETWEEN 100 AND 110;
```

Update selected rows and repeat the plan.

```
UPDATE btree_lab
SET payload = repeat('B', 100)
WHERE customer_id BETWEEN 100 AND 110;
```

Observe whether the optimizer selects an index-only scan and whether heap fetches increase.

This demonstrates the relationship between index coverage and MVCC visibility.

## **Lab 06 — MySQL clustered-key amplification**

```
CREATE TABLE narrow_key_lab
(
    id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    payload VARCHAR(100),

    INDEX ix_customer(customer_id)
) ENGINE = InnoDB;
```

```
CREATE TABLE wide_key_lab
(
    id BINARY(16) PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    payload VARCHAR(100),

    INDEX ix_customer(customer_id)
) ENGINE = InnoDB;
```

Populate both with comparable datasets.

```
ANALYZE TABLE
    narrow_key_lab,
    wide_key_lab;
```

```
SELECT
    table_name,
    index_name,
    stat_name,
    stat_value
FROM mysql.innodb_index_stats
WHERE database_name = DATABASE()
  AND table_name IN
  (
      'narrow_key_lab',
      'wide_key_lab'
  )
  AND stat_name IN
  (
      'size',
      'n_leaf_pages'
  );
```

Compare the primary and secondary index sizes.

The secondary index should reflect the effect of the wider clustered-key locator, although density and insertion patterns can influence the observed results.

## **Lab 07 — MySQL covering access and ICP**

```
CREATE INDEX ix_customer_payload
ON narrow_key_lab(customer_id, payload);
```

Compare:

```
EXPLAIN ANALYZE
SELECT customer_id, payload
FROM narrow_key_lab
WHERE customer_id = 500;
```

```
EXPLAIN
SELECT *
FROM narrow_key_lab
WHERE customer_id BETWEEN 500 AND 600
  AND payload LIKE '%ABC%';
```

Inspect the selected index, covering behavior and whether Index Condition Pushdown is used.

A leading wildcard prevents a normal prefix range on the string itself, but an eligible condition can sometimes still be evaluated using index entries.

## **Lab 08 — MiniDB tree-height experiment**

Test several node capacities using the same key population.

```
for capacity in [4, 8, 16, 32, 64, 128]:    # Create a fresh index file.    # Insert the same number of keys.    # Record:    # - tree height    # - allocated pages    # - leaf pages    # - page reads per point lookup    # - total page writes
```

Theoretical capacity comparison:

048121648163264128256

The chart assumes leaf capacity equal to the stated fan-out and full occupancy. Actual MiniDB results depend on split behavior and effective occupancy.

# **23. Production index troubleshooting**

## **23.1 Diagnostic decision tree**

\#chatgpt-mermaid-\_r_41c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_41c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_41c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_41c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_41c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_41c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_41c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_41c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_41c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_41c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_41c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_41c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_41c\_ p{margin:0;}#chatgpt-mermaid-\_r_41c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_41c\_ .label text,#chatgpt-mermaid-\_r_41c\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ .node rect,#chatgpt-mermaid-\_r_41c\_ .node circle,#chatgpt-mermaid-\_r_41c\_ .node ellipse,#chatgpt-mermaid-\_r_41c\_ .node polygon,#chatgpt-mermaid-\_r_41c\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .rough-node .label text,#chatgpt-mermaid-\_r_41c\_ .node .label text,#chatgpt-mermaid-\_r_41c\_ .image-shape .label,#chatgpt-mermaid-\_r_41c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_41c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .rough-node .label,#chatgpt-mermaid-\_r_41c\_ .node .label,#chatgpt-mermaid-\_r_41c\_ .image-shape .label,#chatgpt-mermaid-\_r_41c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_41c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_41c\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_41c\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_41c\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_41c\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_41c\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_41c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_41c\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_41c\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_41c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_41c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_41c\_ .icon-shape,#chatgpt-mermaid-\_r_41c\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_41c\_ .icon-shape p,#chatgpt-mermaid-\_r_41c\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_41c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_41c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_41c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_41c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_41c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_41c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_41c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_41c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_41c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_41c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_41c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_41c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_41c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_41c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .node rect,#chatgpt-mermaid-\_r_41c\_ .node circle,#chatgpt-mermaid-\_r_41c\_ .node ellipse,#chatgpt-mermaid-\_r_41c\_ .node polygon,#chatgpt-mermaid-\_r_41c\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_41c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_41c\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_41c\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_41c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_41c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Slow database queryAppropriate index exists?Evaluate workload-specificindexEfficient leading-keypredicates?Review key order andSARGabilityHigh rows read versusreturned?Investigate residualpredicatesRepeated base-row lookups?Evaluate covering indexHigh logical page accesses?Inspect density and keywidthHigh latch contention?Investigate hot index pagesCorrelate CPU, locks, cacheand I/ONoYesNoYesYesNoYesNoYesNoYesNo

## **23.2 Common index anti-patterns**

| Anti-pattern                                        | Consequence                          | Preferred approach                   |
| --------------------------------------------------- | ------------------------------------ | ------------------------------------ |
| Index every column                                  | Excessive write amplification        | Workload-driven indexing             |
| Very wide clustered key                             | Secondary index amplification        | Evaluate narrow stable keys          |
| Random wide keys without measurement                | Potential splits and cache pressure  | Compare realistic insertion patterns |
| Always use sequential keys                          | Potential last-page contention       | Measure concurrent insert throughput |
| Excessively wide covering indexes                   | Larger leaf working set              | Include only useful columns          |
| Redundant overlapping indexes                       | Unnecessary maintenance              | Consolidate where appropriate        |
| Blindly rebuild all indexes                         | Logging, I/O and availability impact | Evidence-based maintenance           |
| Assume seek means fast                              | Hidden access amplification          | Inspect actual rows and reads        |
| Ignore composite-key order                          | Inefficient navigation               | Design for real predicates           |
| Ignore long-running transactions                    | Delayed cleanup and index churn      | Monitor transaction lifetime         |
| Treat index uniqueness as full business correctness | Missing transactional invariants     | Enforce complete domain rules        |
| Force indexes permanently                           | Fragile execution plans              | Resolve underlying cost problems     |

## **23.3 Cross-engine diagnostic matrix**

| Diagnostic area          | SQL Server                  | PostgreSQL                   | MySQL InnoDB                      |
| ------------------------ | --------------------------- | ---------------------------- | --------------------------------- |
| Index size               | Partition and physical DMVs | `pg_relation_size`           | `innodb_index_stats`              |
| Tree depth               | Physical stats DMV          | `bt_metap`                   | Lower-level inspection            |
| Page density             | Physical stats DMV          | `pgstattuple`, `pageinspect` | Index statistics and page tooling |
| Index usage              | `dm_db_index_usage_stats`   | `pg_stat_user_indexes`       | Performance Schema                |
| Page allocation activity | Operational stats DMV       | WAL and workload diagnostics | InnoDB metrics                    |
| Index access path        | Actual execution plan       | EXPLAIN ANALYZE              | EXPLAIN ANALYZE                   |
| Buffer accesses          | STATISTICS IO               | EXPLAIN BUFFERS              | Buffer pool counters              |
| Index integrity          | DBCC CHECKDB                | amcheck                      | Engine integrity diagnostics      |
| Concurrency              | Waits and operational stats | Wait events                  | Performance Schema                |

## **23.4 Production readiness checklist**

### **Index engineering readiness**

0/15

Identify critical query and transaction access patterns

Measure predicate selectivity and data distribution

Validate composite-key ordering

Evaluate clustered-key width and secondary amplification

Compare covering and noncovering execution plans

Measure actual rows read versus returned

Measure logical reads and physical I/O separately

Inspect index depth and page density

Identify redundant and overlapping indexes

Benchmark insert, update and delete throughput

Monitor hot-page latch contention

Evaluate index maintenance logging and availability impact

Validate uniqueness and financial invariants

Test rollback and deployment procedures

Run representative workload regression tests

&#x20;Copy checklist

# **24. Official references and source-code engineering**

## **24.1 SQL Server**

| Topic                              | Official reference                                                                                                                                                                                    |
| ---------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Index architecture                 | [SQL Server Index Design Guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com)                                                      |
| Physical storage                   | [Pages and Extents Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/pages-and-extents-architecture-guide?utm_source=chatgpt.com)                                        |
| Clustered and nonclustered indexes | [Microsoft Learn](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/clustered-and-nonclustered-indexes-described?utm_source=chatgpt.com)                                             |
| Included columns                   | [Create indexes with included columns](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/create-indexes-with-included-columns?utm_source=chatgpt.com)                                |
| Physical index statistics          | [sys.dm_db_index_physical_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-physical-stats-transact-sql?utm_source=chatgpt.com)       |
| Operational statistics             | [sys.dm_db_index_operational_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-operational-stats-transact-sql?utm_source=chatgpt.com) |

SQL Server's core storage-engine source code is proprietary. Study documented architecture, diagnostic interfaces and observable execution behavior rather than assuming its implementation matches PostgreSQL or InnoDB.

## **24.2 PostgreSQL**

| Topic                   | Official reference                                                                                          |
| ----------------------- | ----------------------------------------------------------------------------------------------------------- |
| B-tree implementation   | [B-tree Indexes](https://www.postgresql.org/docs/18/btree.html?utm_source=chatgpt.com)                      |
| Multicolumn indexes     | [Multicolumn Indexes](https://www.postgresql.org/docs/18/indexes-multicolumn.html?utm_source=chatgpt.com)   |
| Index-only scans        | [Index-Only Scans](https://www.postgresql.org/docs/18/indexes-index-only-scans.html?utm_source=chatgpt.com) |
| Page inspection         | [pageinspect](https://www.postgresql.org/docs/18/pageinspect.html?utm_source=chatgpt.com)                   |
| Structural verification | [amcheck](https://www.postgresql.org/docs/18/amcheck.html?utm_source=chatgpt.com)                           |

Recommended source-code reading in the [PostgreSQL repository](https://github.com/postgres/postgres?utm_source=chatgpt.com):

```
src/backend/access/nbtree/README
src/backend/access/nbtree/nbtree.c
src/backend/access/nbtree/nbtsearch.c
src/backend/access/nbtree/nbtinsert.c
src/backend/access/nbtree/nbtpage.c
src/backend/access/nbtree/nbtutils.c
src/backend/access/nbtree/nbtsort.c
src/backend/access/nbtree/nbtdedup.c
src/include/access/nbtree.h
```

Recommended reading order:

| Source        | Study objective                           |
| ------------- | ----------------------------------------- |
| `README`      | Overall design and concurrency invariants |
| `nbtree.c`    | Access-method entry points                |
| `nbtsearch.c` | Tree descent and index scans              |
| `nbtinsert.c` | Insertion and split propagation           |
| `nbtpage.c`   | Page management                           |
| `nbtdedup.c`  | Posting-list deduplication                |
| `nbtsort.c`   | Index building                            |

## **24.3 MySQL InnoDB**

| Topic                           | Official reference                                                                                                                |
| ------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| Clustered and secondary indexes | [MySQL Reference Manual](https://dev.mysql.com/doc/refman/8.4/en/innodb-index-types.html?utm_source=chatgpt.com)                  |
| Physical index structure        | [InnoDB Physical Structure](https://dev.mysql.com/doc/refman/8.4/en/innodb-physical-structure.html?utm_source=chatgpt.com)        |
| Merge threshold                 | [Configuring the Merge Threshold](https://dev.mysql.com/doc/refman/8.4/en/index-page-merge-threshold.html?utm_source=chatgpt.com) |
| Adaptive hash index             | [InnoDB Adaptive Hash Index](https://dev.mysql.com/doc/refman/8.4/en/innodb-adaptive-hash.html?utm_source=chatgpt.com)            |
| Index Condition Pushdown        | [ICP Optimization](https://dev.mysql.com/doc/refman/8.4/en/index-condition-pushdown-optimization.html?utm_source=chatgpt.com)     |

Recommended source-code reading in the [MySQL Server repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com):

```
storage/innobase/btr/btr0btr.cc
storage/innobase/btr/btr0cur.cc
storage/innobase/btr/btr0sea.cc
storage/innobase/page/page0page.cc
storage/innobase/page/page0cur.cc
storage/innobase/row/row0sel.cc
storage/innobase/row/row0ins.cc
storage/innobase/include/btr0btr.h
```

## **24.4 Foundational research papers**

| Research                                                                             | Contribution                            |
| ------------------------------------------------------------------------------------ | --------------------------------------- |
| Bayer and McCreight — *Organization and Maintenance of Large Ordered Indexes* (1972) | Foundational B-tree algorithms          |
| Lehman and Yao — *Efficient Locking for Concurrent Operations on B-Trees* (1981)     | Concurrent B-link tree navigation       |
| Comer — *The Ubiquitous B-Tree* (1979)                                               | B-tree structure and variants           |
| Graefe — *Modern B-Tree Techniques* (2011)                                           | Comprehensive modern B-tree engineering |

The references and source paths are supplied for further study; their current contents have not been independently revalidated during this lesson.

# **25. Lesson conclusion**

## **25.1 The complete B-tree mental model**

The most important engineering principle is:

**An index is not simply a logical SQL object. It is a persistent, page-oriented search structure whose physical representation directly affects query execution, memory consumption, concurrency and write performance.**

## **25.2 MiniDB capability summary**

| Capability               | v0.2    | v0.3          |
| ------------------------ | ------- | ------------- |
| Binary row serialization | Yes     | Yes           |
| Persistent heap pages    | Yes     | Yes           |
| Record identifiers       | Yes     | Yes           |
| Page checksums           | Yes     | Yes           |
| Linear table scan        | Yes     | Yes           |
| Persistent B+ tree       | No      | Yes           |
| Indexed point lookup     | No      | Yes           |
| Indexed range scan       | No      | Yes           |
| Leaf splitting           | No      | Yes           |
| Internal splitting       | No      | Yes           |
| Root splitting           | No      | Yes           |
| Index uniqueness         | No      | Yes           |
| Structural validation    | Limited | Added         |
| Index entry deletion     | No      | Basic         |
| Structural merging       | No      | Deferred      |
| Buffer pool              | No      | Next lesson   |
| Transactional recovery   | No      | Future lesson |

The v0.3 implementation is an educational design using fixed-width integer keys, separate heap and index files, synchronous writes and simplified deletion. It is not a complete production database engine, and its example code has not been executed in this response.

# **26. Master roadmap progress**

## **Phase 02 — Advanced Database Internals Engineering**

Phase 02 lesson position

**3 / 12**

Lesson 21 — Database Engine Source Code & Architecture

Lesson 22 — Physical Row & Page Internals

Lesson 23 — Advanced B-Tree Implementation

Current

Lesson 24 — Buffer Pool Implementation

Next

Lesson 25 — Query Execution Engine Implementation

Lesson 26 — Query Optimizer Implementation

Lesson 27 — Cardinality Estimation Implementation

Lesson 28 — Transaction Management & MVCC Implementation

Lesson 29 — Locks, Latches & Concurrency Internals

Lesson 30 — WAL, Checkpoints & Recovery Implementation

Lesson 31 — CPU & Hardware-Aware Database Engineering

Lesson 32 — Complete Mini Relational Database Engine

# **Next lesson**

## **Lesson 24 — Buffer Pool Implementation**

**MiniDB v0.4 — Database Memory Management and Page Replacement Engine**

In Lesson 24, we will transform MiniDB's synchronous file-oriented storage architecture into a cached, page-oriented memory subsystem.

| Module                     | Planned coverage                                               |
| -------------------------- | -------------------------------------------------------------- |
| Memory architecture        | Virtual memory, physical memory, page frames and OS page cache |
| Buffer pool internals      | Buffer descriptors, page tables and frame allocation           |
| Page lifecycle             | Fetch, pin, unpin, dirty and flush                             |
| Replacement algorithms     | FIFO, LRU, LRU-K, CLOCK, 2Q and ARC                            |
| Scan resistance            | Sequential flooding and cache pollution                        |
| SQL Server internals       | Buffer manager, lazy writer, read-ahead and memory pressure    |
| PostgreSQL internals       | Shared buffers, clock sweep and background writer              |
| InnoDB internals           | Buffer pool instances, young/old LRU regions and flush lists   |
| Concurrency                | Page latches, pin counts and eviction safety                   |
| Dirty-page management      | Write-back caching and flush policies                          |
| Performance mathematics    | Cache-hit ratio, working sets and effective access time        |
| Execution plan correlation | Logical reads, physical reads and I/O waits                    |
| MiniDB implementation      | Persistent page cache with CLOCK and LRU-K replacement         |
| Enterprise banking         | Hot accounts, ledger scans and workload isolation              |
| Practical laboratories     | Cache behavior, eviction and page-access benchmarking          |

The next lesson is particularly important because a B+ tree's theoretical efficiency depends heavily on which index pages remain resident in memory.

Start Lesson 24 — Buffer Pool Implementation&#x20;
