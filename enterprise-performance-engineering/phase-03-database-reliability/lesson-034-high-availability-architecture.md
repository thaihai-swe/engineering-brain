# **Lesson 34 — Database High Availability Architecture**

**Phase 03 — Database Reliability Engineering (DBRE)**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Attribute         | Details                              |
| ----------------- | ------------------------------------ |
| Lesson            | 34 of 104                            |
| Phase             | 03 of 08                             |
| Phase lesson      | 02 of 12                             |
| Difficulty        | Senior / Principal Engineer          |
| Database engines  | SQL Server, PostgreSQL, MySQL InnoDB |
| Cloud platform    | Microsoft Azure                      |
| Implementation    | SQL, Python, C#/.NET, YAML           |
| Capstone          | BankDBRE v0.1 → v0.2                 |
| Learning standard | 16-section engineering standard      |

In Lesson 33, we established the mathematical foundations of database reliability, service-level objectives, error budgets, recovery objectives, failure domains and operational ownership.

In Lesson 34, we move from reliability requirements to the actual mechanisms that allow databases to survive infrastructure failures.

The central engineering question is:

> How can a database system transfer write ownership between servers without losing acknowledged transactions, creating divergent financial records or exceeding its recovery objectives?

High availability is not simply a replication problem. It is a combination of distributed coordination, transaction durability, failure detection, resource ownership, application connectivity and recovery engineering.

## **Learning scope**

01

High availability fundamentals

02

Reliability and quorum mathematics

03

Failure detection and distributed coordination

04

Replication and commit acknowledgment

05

Failover state machines and fencing

06

SQL Server high availability

07

PostgreSQL and Patroni architecture

08

MySQL InnoDB Cluster

09

Azure managed database high availability

10

Application connectivity and transaction recovery

11

Failure-domain and capacity engineering

12

BankDBRE v0.2 implementation

13

Enterprise banking scenarios

14

Practical laboratories

15

Production readiness and architecture decisions

16

References and engineering summary

# **1. Fundamental theory of high availability**

## **1.1 What is database high availability?**

Database high availability (HA) is the ability to continue or rapidly restore required database services following specified component failures.

A complete HA architecture must address six distinct responsibilities.

Replication alone cannot guarantee high availability.

For example, two database servers may contain identical data, but without a mechanism to determine which server owns the write role, promoting a standby can introduce split brain.

## **1.2 HA versus disaster recovery versus backup**

| Dimension                | High availability             | Disaster recovery                    | Backup                               |
| ------------------------ | ----------------------------- | ------------------------------------ | ------------------------------------ |
| Primary objective        | Minimize service interruption | Recover from major disruption        | Preserve recoverable historical data |
| Typical mechanism        | Standby and failover          | Remote infrastructure                | Backup and log archives              |
| Failure scope            | Process, host, zone           | Region, site, major incident         | Deletion, corruption, data loss      |
| Recovery speed           | Generally fast                | Architecture-dependent               | Restore-dependent                    |
| Historical recovery      | Limited                       | Limited unless combined with backups | Fundamental                          |
| Automation               | Frequently automatic          | Automatic or controlled manual       | Scheduled and validated              |
| Financial reconciliation | Required where applicable     | Essential                            | Essential                            |

An enterprise database platform generally requires all three capabilities.

## **1.3 Shared-storage versus shared-nothing HA**

**Shared storage**

Example: conventional SQL Server Failover Cluster Instance.

**Shared nothing**

Example: Availability Groups or PostgreSQL streaming replication.

| Property                  | Shared storage                          | Shared nothing                  |
| ------------------------- | --------------------------------------- | ------------------------------- |
| Database copies           | One shared logical copy                 | Independent copies              |
| Failover                  | Transfer instance and storage ownership | Promote replica                 |
| Replication overhead      | Depends on storage architecture         | Database log replication        |
| Storage failure isolation | Depends on shared storage resilience    | Potentially stronger            |
| Readable secondary        | Generally not inherent                  | Often supported                 |
| Data divergence risk      | Concurrent storage ownership            | Divergent replication histories |

Shared-nothing architecture is not automatically independent: both replicas might still depend on the same network, identity service or underlying storage infrastructure.

## **1.4 Active-passive versus active-active**

The terminology must be interpreted carefully.

| Architecture                   | Write ownership                              | Read ownership              |
| ------------------------------ | -------------------------------------------- | --------------------------- |
| Active-passive                 | One primary                                  | Primary, optionally standby |
| Read-scaled primary            | One primary                                  | Multiple replicas           |
| Sharded active-active          | One writer per shard or partition            | Multiple nodes              |
| Multi-primary                  | Multiple concurrent writers                  | Multiple nodes              |
| Distributed consensus database | Coordinated leadership per replication group | Architecture-dependent      |

A database with three readable replicas is not necessarily a multi-writer database.

For financial systems, single-writer ownership is often preferable because it simplifies conflict prevention and transactional correctness.

## **1.5 Safety and liveness**

Distributed HA systems must satisfy two fundamental properties.

**Safety:** Something incorrect never happens.

Examples include preventing two writable primaries, preserving acknowledged transactions within the promised failure scope and preventing incompatible transaction histories.

**Liveness:** Something desirable eventually happens.

Examples include electing a replacement primary, completing failover and restoring application access.

During a network partition, a system may deliberately sacrifice liveness to preserve safety.

For a banking ledger, temporarily rejecting payments can be preferable to accepting conflicting payments on disconnected primaries.

# **2. Mathematical foundations of high availability**

## **2.1 Majority quorum**

For a cluster containing \\(N\\) voting members, a strict majority requires:

\\[ Q=\left\lfloor\frac{N}{2}\right\rfloor+1 \\]

The maximum number of voting-member failures tolerated while retaining a majority is:

\\[ F=N-Q \\]

For odd-sized clusters:

\\[ N=2F+1 \\]

| Voting members | Majority | Failures tolerated |
| -------------- | -------- | ------------------ |
| 1              | 1        | 0                  |
| 2              | 2        | 0                  |
| 3              | 2        | 1                  |
| 4              | 3        | 1                  |
| 5              | 3        | 2                  |
| 6              | 4        | 2                  |
| 7              | 4        | 3                  |

A four-voter cluster does not tolerate more voter failures than a three-voter cluster under static majority voting.

This is one reason three- and five-member coordination clusters are common.

## **2.2 Quorum intersection**

For any two majority quorums \\(Q_1\\) and \\(Q_2\\):

\\[ |Q_1\cap Q_2|\ge 2Q-N \\]

Since:

\\[ 2Q>N \\]

The intersection cannot be empty.

Consider five members:

```plaintext
Cluster: A B C D E

Quorum 1: A B C
Quorum 2:     C D E

Intersection: C
```

The shared member provides a foundation for preventing conflicting decisions, assuming the consensus protocol correctly enforces voting and log rules.

Majority intersection alone is not a complete consensus algorithm.

## **2.3 Network partition visualization**

The majority partition may establish leadership if other protocol and data-safety conditions are satisfied. The minority must not independently create a competing primary.

## **2.4 Quorum availability probability**

Assume each voting member has independent availability \\(p\\).

The probability that at least \\(Q\\) members are available is:

\\[ P\_{\text{quorum}} = \sum\_{k=Q}^{N} \binom{N}{k}p^k(1-p)^{N-k} \\]

For three voters:

\\[ P\_{\text{quorum}}=p^3+3p^2(1-p) \\]

If each voter has 99% availability:

\\[ P\_{\text{quorum}}=0.999702 \\]

\\[ P\_{\text{quorum}}=99.9702\\% \\]

| Voters | Individual availability | Modeled quorum availability |
| ------ | ----------------------- | --------------------------- |
| 1      | 99%                     | 99%                         |
| 3      | 99%                     | 99.9702%                    |
| 5      | 99%                     | 99.99901494%                |
| 7      | 99%                     | 99.99996583%                |

0 min/year1.5K min/year3K min/year4.5K min/year6K min/year1 voter3 voters5 voters7 voters

The model excludes correlated failures, communication failures, election delays, membership changes and data-replica eligibility.

It describes voting availability, not end-to-end database service availability.

## **2.5 Witness architecture**

A witness can provide an additional vote without necessarily storing a complete database copy.

\#chatgpt-mermaid-\_r_7lb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7lb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7lb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7lb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7lb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7lb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7lb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7lb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7lb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7lb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7lb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7lb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7lb\_ p{margin:0;}#chatgpt-mermaid-\_r_7lb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7lb\_ .label text,#chatgpt-mermaid-\_r_7lb\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ .node rect,#chatgpt-mermaid-\_r_7lb\_ .node circle,#chatgpt-mermaid-\_r_7lb\_ .node ellipse,#chatgpt-mermaid-\_r_7lb\_ .node polygon,#chatgpt-mermaid-\_r_7lb\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .rough-node .label text,#chatgpt-mermaid-\_r_7lb\_ .node .label text,#chatgpt-mermaid-\_r_7lb\_ .image-shape .label,#chatgpt-mermaid-\_r_7lb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7lb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .rough-node .label,#chatgpt-mermaid-\_r_7lb\_ .node .label,#chatgpt-mermaid-\_r_7lb\_ .image-shape .label,#chatgpt-mermaid-\_r_7lb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7lb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7lb\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7lb\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7lb\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7lb\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7lb\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7lb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7lb\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7lb\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7lb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7lb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7lb\_ .icon-shape,#chatgpt-mermaid-\_r_7lb\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7lb\_ .icon-shape p,#chatgpt-mermaid-\_r_7lb\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7lb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7lb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7lb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7lb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7lb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7lb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7lb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7lb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7lb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7lb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7lb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7lb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7lb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7lb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7lb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7lb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .node rect,#chatgpt-mermaid-\_r_7lb\_ .node circle,#chatgpt-mermaid-\_r_7lb\_ .node ellipse,#chatgpt-mermaid-\_r_7lb\_ .node polygon,#chatgpt-mermaid-\_r_7lb\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7lb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7lb\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7lb\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7lb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7lb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database node ADatabase node BIndependent witness

For a conventional static three-vote configuration, two votes are sufficient.

However:

- The witness is not automatically a durable data replica.
- A majority of coordination votes does not prove that the latest transaction exists on the surviving database.
- A witness must be placed in an appropriate independent failure domain.
- Actual WSFC quorum behavior may use dynamic voting and dynamic witness rules.

This distinction is essential: **coordination quorum and data durability quorum are separate concepts.**

## **2.6 Quorum read and write mathematics**

In some quorum-based replicated data systems:

\\[ W+R>N \\]

Where \\(W\\) is the write quorum, \\(R\\) is the read quorum and \\(N\\) is the number of replicas.

For example:

\\[ N=5,\quad W=3,\quad R=3 \\]

A read quorum intersects a write quorum.

However, quorum intersection alone does not guarantee linearizable reads. Version selection, concurrency control, failure handling and protocol semantics must also be correct.

SQL Server AGs, PostgreSQL streaming replication and MySQL Group Replication should not be assumed to implement this generic read/write quorum model identically.

## **2.7 Availability improvement through failover**

Suppose a database experiences six primary failures per year.

Without HA, each requires 90 minutes of restoration.

\\[ T\_{\text{down}}=6\times90=540\text{ minutes} \\]

With HA, each requires three minutes:

\\[ T\_{\text{down}}=6\times3=18\text{ minutes} \\]

| Architecture | Annual modeled downtime | Availability |
| ------------ | ----------------------- | ------------ |
| Without HA   | 540 min                 | 99.89726%    |
| With HA      | 18 min                  | 99.99658%    |

The calculation assumes no additional HA-induced failures or outages.

HA primarily improves the recovery-duration component of reliability. It may also introduce new coordination and replication failure modes.

## **2.8 Correlated failures**

Suppose a three-voter cluster has independent conditional voter unavailability \\(q=0.01\\), but a common infrastructure dependency introduces unavailability \\(c=0.001\\).

Independent quorum unavailability:

\\[ Q_i=3q^2(1-q)+q^3=0.000298 \\]

Including the common failure:

\\[ Q\_{\text{total}}=c+(1-c)Q_i \\]

\\[ Q\_{\text{total}}=0.001297702 \\]

\\[ A\_{\text{total}}=99.8702298\\% \\]

The shared dependency can dominate the entire reliability model.

Adding more replicas without removing common failure domains may provide little improvement.

# **3. Failure detection and distributed coordination**

## **3.1 Why failure detection is difficult**

A database server that stops responding might be:

| Condition                 | Actually failed? |
| ------------------------- | ---------------- |
| Process terminated        | Yes              |
| Host powered off          | Yes              |
| Network partition         | Not necessarily  |
| Severe CPU saturation     | Not necessarily  |
| Storage I/O stall         | Not necessarily  |
| Long scheduler pause      | Not necessarily  |
| Firewall misconfiguration | Not necessarily  |

From another node's perspective, these conditions may appear identical.

A timeout is evidence of missing communication, not proof that a remote database has stopped executing transactions.

## **3.2 Heartbeat mechanisms**

StandbyCluster controllerPrimaryStandbyCluster controllerPrimary#chatgpt-mermaid-\_r_7li\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7li\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7li\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7li\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7li\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7li\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7li\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7li\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7li\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7li\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7li\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7li\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7li\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7li\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7li\_ p{margin:0;}#chatgpt-mermaid-\_r_7li\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7li\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7li\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7li\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7li\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7li\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7li\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7li\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7li\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7li\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7li\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7li\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7li\_ .labelText,#chatgpt-mermaid-\_r_7li\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7li\_ .loopText,#chatgpt-mermaid-\_r_7li\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7li\_ .sectionTitle,#chatgpt-mermaid-\_r_7li\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7li\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7li\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7li\_ .noteText,#chatgpt-mermaid-\_r_7li\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7li\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7li\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7li\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7li\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7li\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7li\_ .actor-man circle,#chatgpt-mermaid-\_r_7li\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7li\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7li\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7li\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7li\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Communication interruptedPrimary heartbeat deadline expiresHeartbeatHeartbeatHeartbeatHeartbeatHeartbeatSuspect primary failureEvaluate quorum and failover safety

A heartbeat protocol typically includes:

- Heartbeat interval.
- Failure detection threshold.
- Network timeout.
- Health-check execution deadline.
- State transition policy.
- Recovery and rejoin rules.

If heartbeat interval is \\(h\\) and failure is suspected after \\(k\\) missed heartbeats:

\\[ T\_{\text{detect}}\approx kh \\]

For \\(h=2\\) seconds and \\(k=5\\):

\\[ T\_{\text{detect}}\approx10\text{ seconds} \\]

Actual detection duration depends on scheduling, timeout implementation and when the failure occurs relative to the heartbeat cycle.

## **3.3 False-positive detection**

Under a highly simplified independent heartbeat-loss model, if each heartbeat is lost with probability \\(p\\):

\\[ P\_{\text{consecutive losses}}=p^k \\]

For \\(p=0.01\\):

| Consecutive missed heartbeats | Probability for a specified sequence |
| ----------------------------- | ------------------------------------ |
| 1                             | 0.01                                 |
| 2                             | 0.0001                               |
| 3                             | 0.000001                             |
| 5                             | 0.0000000001                         |

Real network losses are often bursty and correlated. The model must not be used directly to predict production failover frequency.

A more aggressive failure detector reduces detection latency but increases the risk of unnecessary failover.

## **3.4 Phi accrual failure detector**

Rather than using a fixed number of missed heartbeats, an accrual detector can estimate how surprising the current heartbeat delay is.

A common formulation is:

\\[ \phi(t)=-\log\_{10}(1-F(t)) \\]

Where \\(F(t)\\) is the estimated cumulative distribution of heartbeat arrival intervals.

| Phi value | Modeled tail probability |
| --------- | ------------------------ |
| 1         | 10%                      |
| 2         | 1%                       |
| 3         | 0.1%                     |
| 5         | 0.001%                   |
| 8         | 0.000001%                |

The detector reports suspicion rather than establishing definitive failure.

This is a general distributed-systems technique, not a claim that every database HA product uses a phi accrual detector.

## **3.5 Control plane versus data plane**

The control plane decides who may own the primary role.

The data plane executes transactions and stores data.

A healthy control plane does not necessarily imply that a sufficiently current data replica is available.

Similarly, a healthy database process does not imply that it is authorized to accept writes.

## **3.6 Distributed configuration stores**

PostgreSQL HA systems such as Patroni commonly use a distributed configuration store (DCS).

Examples include:

- etcd.
- Consul.
- ZooKeeper.
- Kubernetes-backed coordination mechanisms supported by the deployment.

A DCS may store cluster membership, leader ownership, configuration, synchronization metadata and failover intent.

Consensus mechanisms such as Raft provide replicated agreement on control-plane state.

A simplified Raft leader election:

```plaintext
Follower
    ↓ election timeout
Candidate
    ↓ request votes
Majority received
    ↓
Leader
    ↓ higher term observed or leadership lost
Follower
```

We will study consensus algorithms in greater depth in Lesson 47.

For this lesson, the important distinction is that agreement about the primary role must be connected to actual database write enforcement.

## **3.7 Leadership epochs**

A leadership epoch is a monotonically increasing identifier associated with successive ownership periods.

```plaintext
Epoch 41: Database A is primary
Epoch 42: Database B is primary
Epoch 43: Database C is primary
```

A request from epoch 41 must not retain authority after epoch 42 has been established.

Epochs are useful in fencing protocols, distributed leases, replication timelines and stale-operation detection.

An epoch stored only in a coordinator is insufficient if the resource accepting writes does not enforce it.

## **3.8 Leases**

A lease grants temporary ownership.

Conceptually:

\\[ t\_{\text{expiry}}=t\_{\text{grant}}+TTL \\]

The owner periodically renews its lease.

If renewal fails, ownership must be relinquished according to the protocol's safety rules.

Important hazards include clock drift, delayed packets, process pauses, network partitions and delayed demotion.

A process may pause for longer than its lease, resume execution and incorrectly believe that it still owns the resource.

Production lease designs therefore require appropriate timing assumptions, conservative expiration handling and often fencing.

## **3.9 Fencing tokens**

Protected resourceNew primaryOld primaryCoordinatorProtected resourceNew primaryOld primaryCoordinator#chatgpt-mermaid-\_r_7m2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7m2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7m2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7m2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7m2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7m2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7m2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7m2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7m2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7m2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7m2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7m2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7m2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7m2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7m2\_ p{margin:0;}#chatgpt-mermaid-\_r_7m2\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7m2\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7m2\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7m2\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7m2\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7m2\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7m2\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7m2\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7m2\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7m2\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7m2\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7m2\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7m2\_ .labelText,#chatgpt-mermaid-\_r_7m2\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7m2\_ .loopText,#chatgpt-mermaid-\_r_7m2\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7m2\_ .sectionTitle,#chatgpt-mermaid-\_r_7m2\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7m2\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7m2\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7m2\_ .noteText,#chatgpt-mermaid-\_r_7m2\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7m2\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7m2\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7m2\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7m2\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7m2\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7m2\_ .actor-man circle,#chatgpt-mermaid-\_r_7m2\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7m2\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7m2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7m2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7m2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7m2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7m2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7m2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7m2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Ownership token 41Write with token 41AcceptedOwnership token 42Write with token 42AcceptedDelayed write with token 41Rejected as stale

A fencing token works only when the protected resource validates it.

Database HA products may instead enforce fencing through cluster resource ownership, process demotion, watchdog resets, storage reservations or other product-specific mechanisms.

# **4. Replication internals and commit acknowledgment semantics**

## **4.1 Replication pipeline**

Recall the transaction log and WAL architecture from Phase 02.

A replicated database extends the local commit pipeline across multiple machines.

Conceptual log replication pipeline. Engines differ in transmission timing, persistence stages and acknowledgment semantics.

Define four conceptual positions:

\\[ L_p=\text{primary durable log position} \\]

\\[ L_r=\text{replica received position} \\]

\\[ L_f=\text{replica durable flush position} \\]

\\[ L_a=\text{replica applied position} \\]

On a consistent replication history, the replica generally satisfies:

\\[ L_a\le L_f\le L_r \\]

A primary's durable position need not always be ahead of every replica receive position, because log transmission and local persistence can overlap.

The differences between these positions determine replication backlog, recovery requirements and read freshness.

## **4.2 Asynchronous replication**

StandbyPrimaryApplicationStandbyPrimaryApplication#chatgpt-mermaid-\_r_7ma\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7ma\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ma\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ma\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7ma\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ma\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7ma\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7ma\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7ma\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7ma\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7ma\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7ma\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ma\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ma\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7ma\_ p{margin:0;}#chatgpt-mermaid-\_r_7ma\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7ma\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ma\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ma\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7ma\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ma\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ma\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ma\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ma\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ma\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ma\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ma\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7ma\_ .labelText,#chatgpt-mermaid-\_r_7ma\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ma\_ .loopText,#chatgpt-mermaid-\_r_7ma\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ma\_ .sectionTitle,#chatgpt-mermaid-\_r_7ma\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ma\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7ma\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7ma\_ .noteText,#chatgpt-mermaid-\_r_7ma\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7ma\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7ma\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7ma\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7ma\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7ma\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7ma\_ .actor-man circle,#chatgpt-mermaid-\_r_7ma\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7ma\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7ma\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7ma\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7ma\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ma\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}COMMITDurable local log flushCommit successfulReplicate log recordsDurable flushReplay

The primary acknowledges the transaction without waiting for remote durability.

Advantages include lower commit latency and greater tolerance of slow or disconnected replicas.

The disadvantage is potential loss of recently acknowledged transactions if the primary becomes unrecoverable before replication completes.

## **4.3 Synchronous remote-flush replication**

StandbyPrimaryApplicationStandbyPrimaryApplication#chatgpt-mermaid-\_r_7mh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7mh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7mh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7mh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7mh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7mh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7mh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7mh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7mh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7mh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7mh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7mh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7mh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7mh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7mh\_ p{margin:0;}#chatgpt-mermaid-\_r_7mh\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7mh\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7mh\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7mh\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7mh\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7mh\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7mh\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7mh\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7mh\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7mh\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7mh\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7mh\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7mh\_ .labelText,#chatgpt-mermaid-\_r_7mh\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7mh\_ .loopText,#chatgpt-mermaid-\_r_7mh\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7mh\_ .sectionTitle,#chatgpt-mermaid-\_r_7mh\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7mh\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7mh\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7mh\_ .noteText,#chatgpt-mermaid-\_r_7mh\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7mh\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7mh\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7mh\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7mh\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7mh\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7mh\_ .actor-man circle,#chatgpt-mermaid-\_r_7mh\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7mh\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7mh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7mh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7mh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7mh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}par[Local durability][Remote durability]COMMITFlush transaction logTransmit logFlush replica logDurable acknowledgmentCommit successfulReplay

The application receives acknowledgment only after the required durability conditions have been satisfied.

Remote durability does not necessarily mean remote application of the transaction.

Consequently, a synchronous replica can still return stale results if its replay stage is behind.

## **4.4 Synchronous replication latency mathematics**

A simplified commit-latency model is:

\\[ T\_{\text{commit}} \approx T\_{\text{coordination}} + \max(T\_{\text{local flush}},T\_{\text{remote path}}) \\]

Where:

\\[ T\_{\text{remote path}} = T\_{\text{network RTT}} + T\_{\text{remote flush}} + T\_{\text{queue}} \\]

Suppose:

```plaintext
Local log flush:       0.8 ms
Network RTT:           2.0 ms
Remote log flush:      1.2 ms
Remote queue delay:    0.5 ms
Coordination overhead: 0.2 ms
```

Then:

\\[ T\_{\text{remote path}}=3.7\text{ ms} \\]

\\[ T\_{\text{commit}}\approx3.9\text{ ms} \\]

For a single serial client issuing one transaction at a time, ignoring execution time:

\\[ TPS\_{\text{client}}\le\frac{1000}{3.9} \\]

\\[ TPS\_{\text{client}}\approx256 \\]

This is not the database's total throughput limit. Concurrent transactions, pipelining and group commit can substantially increase aggregate throughput.

## **4.5 Impact of geographic distance**

0 ms25 ms50 ms75 ms100 msLocal onlySame zoneCross-zoneNearby regionDistant region

Hypothetical latency scenarios, not measured Azure network performance or provider guarantees.

Synchronous cross-region replication may provide stronger durability across regional failures, but it can significantly increase transaction latency.

For this reason, a common architecture uses synchronous replication within a region and asynchronous replication to a distant DR region.

## **4.6 Acknowledgment levels**

| Acknowledgment level | Meaning                          | Remaining risk                                   |
| -------------------- | -------------------------------- | ------------------------------------------------ |
| Local memory         | Log exists in process memory     | Process or host failure                          |
| Local durable flush  | Primary log persisted            | Loss of primary storage                          |
| Remote receipt       | Replica received data            | Replica process or host failure                  |
| Remote OS write      | Replica wrote data to OS buffers | Power loss before durable flush                  |
| Remote durable flush | Replica log persisted            | Failures beyond protected scope                  |
| Remote replay        | Replica applied transaction      | Read snapshot and routing semantics still matter |

Different products expose different combinations of these semantics.

The term synchronous must always be qualified by what the acknowledgment actually proves.

## **4.7 Replication quorum latency**

Suppose a primary sends log records to three replicas with acknowledgment times:

```plaintext
Replica A: 2 ms
Replica B: 5 ms
Replica C: 18 ms
```

| Required remote acknowledgments | Earliest possible completion |
| ------------------------------- | ---------------------------- |
| Any one                         | 2 ms                         |
| Any two                         | 5 ms                         |
| All three                       | 18 ms                        |

For a quorum requiring the fastest \\(k\\) responses:

\\[ T\_{\text{remote}}=T\_{(k)} \\]

Where \\(T\_{(k)}\\) is the \\(k\\)-th order statistic.

A slow replica can dominate commit latency when all replicas must acknowledge. A quorum policy can reduce that sensitivity, but it changes the durability and failure-tolerance properties.

## **4.8 Replication lag decomposition**

Suppose the primary and replica report the following conceptual byte positions:

Primary generated**1000 MB**

Replica received**960 MB**

Replica flushed**940 MB**

Replica replayed**880 MB**

Transport backlog **40 MB**

Remote flush backlog **20 MB**

Replay backlog **60 MB**

Total replay gap **120 MB**

Each backlog suggests a different bottleneck.

| Backlog         | Possible mechanism                                     |
| --------------- | ------------------------------------------------------ |
| Send or receive | Network throughput, sender scheduling                  |
| Flush           | Replica storage latency                                |
| Replay          | CPU, storage, replay contention                        |
| Retention       | Slow consumers, replication slots, backup requirements |

A 120 MB replay gap does not automatically imply that 120 MB of acknowledged transactions would be lost.

Some of that data may already be durable on the replica and simply require replay before service resumes.

## **4.9 Recovery catch-up model**

Let:

\\[ B=\text{existing replication backlog} \\]

\\[ g=\text{ongoing log generation rate} \\]

\\[ r=\text{replica processing rate} \\]

Then:

\\[ T\_{\text{catch-up}}=\frac{B}{r-g} \\]

Provided \\(r>g\\).

### **Replication catch-up calculator**

Existing backlog**30 GB**

Log generation rate**100 MB/s**

Replica processing rate**150 MB/s**

Estimated catch-up duration

# **10.00 minutes**

Net backlog reduction: 50 MB/sConstant-rate model using decimal GB and MB. Real recovery throughput varies with workload and resources.

# **5. Failover state machines, split brain and recovery**

## **5.1 Failover is a distributed state transition**

Failover is not simply the execution of a command that promotes a standby.

A safe failover includes a sequence of decisions and validations.

\#chatgpt-mermaid-\_r_7o2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7o2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7o2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7o2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7o2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7o2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7o2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7o2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7o2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7o2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7o2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7o2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7o2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7o2\_ p{margin:0;}#chatgpt-mermaid-\_r_7o2\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7o2\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7o2\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7o2\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7o2\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_7o2\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_7o2\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_7o2\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_7o2\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7o2\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7o2\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_7o2\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_7o2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7o2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7o2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7o2\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_7o2\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7o2\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7o2\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7o2\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7o2\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7o2\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7o2\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7o2\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7o2\_ .cluster-label,#chatgpt-mermaid-\_r_7o2\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7o2\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7o2\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7o2\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7o2\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_7o2\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_7o2\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_7o2\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_7o2\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7o2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7o2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7o2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7o2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7o2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7o2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7o2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7o2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HealthySuspectedFailureEvaluateQuorumUnavailableSelectCandidateFenceOldPrimaryRecoverCandidatePromoteUpdateRoutingValidateServiceDegradedHealth checks failHealth restoredFailure threshold reachedNo safe authorityAuthority establishedNo eligible replicaEligible candidateFencing cannot beestablishedOld writer excludedRequired recoverycompleteValidation successfulValidation incompleteRemediation completeConditions change

This is a vendor-neutral conceptual state machine. Real products may combine or order particular operations differently.

## **5.2 Failover candidate selection**

A standby should not be selected merely because it responds to network requests.

A candidate eligibility policy should consider:

| Criterion                   | Purpose                           |
| --------------------------- | --------------------------------- |
| Replication history         | Exclude divergent histories       |
| Durable log position        | Protect acknowledged transactions |
| Replay progress             | Estimate recovery duration        |
| Database integrity          | Avoid promoting corrupted state   |
| Quorum and ownership        | Establish authority               |
| Capacity                    | Handle production workload        |
| Configuration compatibility | Ensure operational readiness      |
| Location                    | Meet failure-domain requirements  |

For zero-data-loss failover, the candidate must contain the required acknowledged transaction history.

A high-priority standby that is missing required transactions is not necessarily a safe candidate.

## **5.3 Split brain**

Split brain occurs when multiple components independently believe they own an exclusive primary role.

Both nodes locally preserved their balance constraint.

The global financial invariant was nevertheless violated.

Local ACID transactions cannot independently solve conflicting write ownership across partitioned primaries.

## **5.4 Fencing mechanisms**

| Mechanism          | Description                                             |
| ------------------ | ------------------------------------------------------- |
| STONITH            | Force the obsolete node to stop operating               |
| Watchdog           | Reset a node that cannot safely maintain leadership     |
| Storage fencing    | Prevent unauthorized access to shared storage           |
| Database demotion  | Remove the database's writable primary role             |
| Network fencing    | Block defined access paths                              |
| Fencing tokens     | Reject operations carrying obsolete ownership epochs    |
| Quorum enforcement | Prevent minority partitions from establishing authority |

Network fencing alone may be insufficient if the old primary remains accessible through another path.

A database `read_only` setting alone may also be insufficient if privileged sessions or administrative operations can bypass it.

The selected mechanism must be validated against the actual failure model.

## **5.5 Automatic versus manual failover**

| Property                    | Automatic                 | Manual                        |
| --------------------------- | ------------------------- | ----------------------------- |
| Detection-to-action time    | Generally lower           | Operator-dependent            |
| Operational consistency     | Policy-driven             | Runbook-dependent             |
| False-positive risk         | Requires careful tuning   | Human assessment possible     |
| Data-loss decision          | Must be encoded in policy | Can require explicit approval |
| Regional disaster           | Sometimes supported       | Frequently controlled         |
| Unusual corruption scenario | May be inappropriate      | Human investigation valuable  |

Automatic failover is most appropriate when candidate eligibility, fencing and data-loss boundaries are sufficiently well-defined.

A forced failover that may lose data should normally require separate authorization in a critical banking environment.

## **5.6 Planned switchover**

A planned switchover transfers ownership while both primary and standby are healthy.

HA controllerStandbyCurrent primaryApplicationHA controllerStandbyCurrent primaryApplication#chatgpt-mermaid-\_r_7oa\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7oa\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7oa\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7oa\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7oa\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7oa\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7oa\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7oa\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7oa\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7oa\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7oa\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7oa\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7oa\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7oa\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7oa\_ p{margin:0;}#chatgpt-mermaid-\_r_7oa\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7oa\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7oa\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7oa\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7oa\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7oa\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7oa\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7oa\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7oa\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7oa\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7oa\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7oa\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7oa\_ .labelText,#chatgpt-mermaid-\_r_7oa\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7oa\_ .loopText,#chatgpt-mermaid-\_r_7oa\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7oa\_ .sectionTitle,#chatgpt-mermaid-\_r_7oa\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7oa\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7oa\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7oa\_ .noteText,#chatgpt-mermaid-\_r_7oa\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7oa\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7oa\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7oa\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7oa\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7oa\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7oa\_ .actor-man circle,#chatgpt-mermaid-\_r_7oa\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7oa\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7oa\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7oa\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7oa\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7oa\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Drain or pause new writesEstablish safe transition boundaryComplete required synchronizationEligible and caught upDemotePromoteRoute to new primaryValidate and resume operations

Switchover is useful for patching, infrastructure maintenance, planned migrations and recovery exercises.

## **5.7 Failback**

Failback is the controlled restoration of a preferred topology following failover.

It should not be treated as an immediate reversal.

The original primary may contain a divergent history.

```plaintext
Original primary A
    ↓ failure or partition
Standby B promoted
    ↓
New writes committed on B
    ↓
A returns
    ↓
A must be fenced and reconciled
    ↓
A rejoins as standby
    ↓
Optional planned switchover
```

Depending on the engine and divergence, recovery may require rewind, re-seeding, restoring from backup or rebuilding the replica.

## **5.8 Failover duration decomposition**

\\[ T\_{\text{RTO actual}} = T_d+T_q+T_f+T_r+T_p+T_c+T_v \\]

Where:

| Variable  | Stage                                |
| --------- | ------------------------------------ |
| \\(T_d\\) | Failure detection                    |
| \\(T_q\\) | Coordination and candidate selection |
| \\(T_f\\) | Fencing                              |
| \\(T_r\\) | Required database recovery           |
| \\(T_p\\) | Promotion                            |
| \\(T_c\\) | Connection and routing recovery      |
| \\(T_v\\) | Service validation                   |

Detection

10 s

Coordination

3 s

Fencing

5 s

Recovery

20 s

Promotion

4 s

Routing

8 s

Validation

10 s

Illustrative end-to-end recovery **60 seconds**

Some stages can overlap. The formula represents a sequential approximation; actual recovery time follows the critical path through the failover workflow.

# **6. SQL Server high availability architecture**

## **6.1 Always On architecture overview**

SQL Server provides two principal HA mechanisms under the Always On umbrella:

| Feature                      | Availability Group (AG)        | Failover Cluster Instance (FCI) |
| ---------------------------- | ------------------------------ | ------------------------------- |
| Protection scope             | Participating databases        | SQL Server instance             |
| Storage                      | Independent database copies    | Shared or clustered storage     |
| Failover unit                | Availability group             | SQL Server instance             |
| Readable standby             | Supported configurations       | Not inherent                    |
| Instance-level objects       | Require separate consideration | Move with instance resources    |
| Log replication              | Yes                            | Not inherent                    |
| Client endpoint              | AG listener                    | FCI virtual network name        |
| Typical Windows coordination | WSFC                           | WSFC                            |

SQL Server on Linux also supports HA architectures using platform-specific clustering mechanisms such as Pacemaker.

This section focuses primarily on Windows-based SQL Server deployments and conventional WSFC architecture.

## **6.2 Availability Group internals**

\#chatgpt-mermaid-\_r_7pj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7pj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7pj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7pj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7pj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7pj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7pj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7pj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7pj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7pj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7pj\_ p{margin:0;}#chatgpt-mermaid-\_r_7pj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7pj\_ .label text,#chatgpt-mermaid-\_r_7pj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ .node rect,#chatgpt-mermaid-\_r_7pj\_ .node circle,#chatgpt-mermaid-\_r_7pj\_ .node ellipse,#chatgpt-mermaid-\_r_7pj\_ .node polygon,#chatgpt-mermaid-\_r_7pj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .rough-node .label text,#chatgpt-mermaid-\_r_7pj\_ .node .label text,#chatgpt-mermaid-\_r_7pj\_ .image-shape .label,#chatgpt-mermaid-\_r_7pj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7pj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .rough-node .label,#chatgpt-mermaid-\_r_7pj\_ .node .label,#chatgpt-mermaid-\_r_7pj\_ .image-shape .label,#chatgpt-mermaid-\_r_7pj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7pj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7pj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7pj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7pj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7pj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7pj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7pj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7pj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7pj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7pj\_ .icon-shape,#chatgpt-mermaid-\_r_7pj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7pj\_ .icon-shape p,#chatgpt-mermaid-\_r_7pj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7pj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7pj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7pj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7pj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7pj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7pj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7pj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7pj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7pj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7pj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7pj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .node rect,#chatgpt-mermaid-\_r_7pj\_ .node circle,#chatgpt-mermaid-\_r_7pj\_ .node ellipse,#chatgpt-mermaid-\_r_7pj\_ .node polygon,#chatgpt-mermaid-\_r_7pj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7pj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7pj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7pj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7pj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7pj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationAG ListenerPrimary SQL ServerLog capture and sendpipelineSynchronous secondaryAsynchronous secondaryLog hardeningRedo workersLog hardeningRedo workersWSFC coordinationAcknowledgment

An Availability Group maintains database copies through transaction-log transport.

The conceptual pipeline includes log generation, capture, transport, secondary hardening, acknowledgment and redo.

Important characteristics:

- The primary owns the writable database.
- Secondary databases maintain their own data and log files.
- Synchronous commit waits for required synchronous durability acknowledgments while the applicable synchronization conditions hold.
- Secondary redo can lag behind secondary log hardening.
- Automatic failover requires an eligible synchronized replica and an appropriate failover configuration.

## **6.3 Availability modes**

| Mode                       | Commit behavior                                             | Typical purpose                       |
| -------------------------- | ----------------------------------------------------------- | ------------------------------------- |
| Synchronous commit         | Waits for applicable synchronous replica hardening          | Local HA                              |
| Asynchronous commit        | Does not wait for remote hardening                          | Remote DR                             |
| Configuration-only replica | Stores AG configuration metadata in supported architectures | Coordination, not database durability |

A synchronous configuration does not mean the primary always blocks forever if a secondary disappears.

SQL Server can continue processing when a synchronous replica becomes disconnected, subject to its configuration and state.

Where supported, `REQUIRED_SYNCHRONIZED_SECONDARIES_TO_COMMIT` can impose a minimum synchronized-secondary requirement for commit availability.

This is an important trade-off between preserving write availability and enforcing remote durability.

## **6.4 Synchronization states**

Common database-replica states include:

| State               | Interpretation                                                     |
| ------------------- | ------------------------------------------------------------------ |
| `SYNCHRONIZED`      | Synchronous replication is caught up according to engine semantics |
| `SYNCHRONIZING`     | Replication is progressing but not necessarily failover-ready      |
| `NOT SYNCHRONIZING` | Data movement is not progressing normally                          |
| `REVERTING`         | Database is undergoing recovery-related reversal                   |
| `INITIALIZING`      | Replica initialization or recovery state                           |

Do not confuse synchronization state with replay freshness.

A synchronized secondary may still have a redo queue.

## **6.5 SQL Server AG configuration example**

The following is a representative SQL Server 2022/2025 Enterprise-style Windows AG example.

It assumes that WSFC, Always On enablement, database prerequisites, endpoint security, service-account permissions and replica connectivity have already been configured.

On each SQL Server replica, a database mirroring endpoint may be created using an appropriate authentication configuration:

```sql
CREATE ENDPOINT [Hadr_endpoint]
STATE = STARTED
AS TCP (
    LISTENER_PORT = 5022
)
FOR DATABASE_MIRRORING (
    ROLE = ALL,
    AUTHENTICATION = WINDOWS NEGOTIATE,
    ENCRYPTION = REQUIRED ALGORITHM AES
);
```

Do not create a duplicate endpoint if an appropriate endpoint already exists.

A representative availability group definition:

```sql
CREATE AVAILABILITY GROUP [BankingAG]
WITH (
    AUTOMATED_BACKUP_PREFERENCE = SECONDARY
)
FOR DATABASE [BankingLedger]
REPLICA ON

N'SQLNODE1'
WITH (
    ENDPOINT_URL =
        N'TCP://sqlnode1.example.internal:5022',

    AVAILABILITY_MODE = SYNCHRONOUS_COMMIT,
    FAILOVER_MODE = AUTOMATIC,

    SEEDING_MODE = MANUAL,

    SECONDARY_ROLE (
        ALLOW_CONNECTIONS = READ_ONLY
    )
),

N'SQLNODE2'
WITH (
    ENDPOINT_URL =
        N'TCP://sqlnode2.example.internal:5022',

    AVAILABILITY_MODE = SYNCHRONOUS_COMMIT,
    FAILOVER_MODE = AUTOMATIC,

    SEEDING_MODE = MANUAL,

    SECONDARY_ROLE (
        ALLOW_CONNECTIONS = READ_ONLY
    )
);
```

On the secondary, join the AG:

```sql
ALTER AVAILABILITY GROUP [BankingAG]
JOIN;
```

After restoring the required full and log backups to the secondary with `NORECOVERY`:

```sql
ALTER DATABASE [BankingLedger]
SET HADR AVAILABILITY GROUP = [BankingAG];
```

These statements are illustrative configuration fragments, not a complete deployment script.

Actual AG creation depends on edition, cluster type, instance names, security configuration and database preparation.

## **6.6 AG listener**

An AG listener provides a stable client-facing network identity.

```plaintext
Application connection string
            ↓
banking-ag.example.internal
            ↓
Current primary replica
```

Representative listener definition:

```sql
ALTER AVAILABILITY GROUP [BankingAG]
ADD LISTENER N'BankingListener'
(
    WITH IP (
        (N'10.20.1.50', N'255.255.255.0')
    ),
    PORT = 1433
);
```

This example assumes an appropriate single-subnet WSFC network and an available IP address.

Azure VM deployments may require different listener networking, such as a supported distributed network name or load-balancer configuration.

## **6.7 SQL Server replication diagnostics**

Run on the primary where appropriate:

```sql
SELECT
    ag.name AS availability_group,
    ar.replica_server_name,
    DB_NAME(drs.database_id) AS database_name,

    drs.is_local,
    drs.is_primary_replica,

    drs.synchronization_state_desc,
    drs.synchronization_health_desc,

    drs.log_send_queue_size,
    drs.log_send_rate,

    drs.redo_queue_size,
    drs.redo_rate,

    drs.last_hardened_lsn,
    drs.last_redone_lsn,

    drs.last_commit_time

FROM sys.dm_hadr_database_replica_states AS drs

JOIN sys.availability_replicas AS ar
    ON ar.replica_id = drs.replica_id

JOIN sys.availability_groups AS ag
    ON ag.group_id = ar.group_id

ORDER BY
    ag.name,
    ar.replica_server_name,
    database_name;
```

Queue sizes and rates in these DMVs are conventionally expressed in KB and KB/s.

Remote information may be unavailable or stale depending on the node from which the query is executed.

### **Estimated queue drain time**

```sql
SELECT
    DB_NAME(database_id) AS database_name,

    log_send_queue_size,
    log_send_rate,

    1.0 * log_send_queue_size
        / NULLIF(log_send_rate, 0)
        AS estimated_send_seconds,

    redo_queue_size,
    redo_rate,

    1.0 * redo_queue_size
        / NULLIF(redo_rate, 0)
        AS estimated_redo_seconds

FROM sys.dm_hadr_database_replica_states;
```

These estimates assume the observed processing rates continue and do not account for new incoming work.

They are diagnostic indicators, not guaranteed RTO predictions.

## **6.8 Replica role and health**

```sql
SELECT
    ar.replica_server_name,
    ars.role_desc,
    ars.operational_state_desc,
    ars.connected_state_desc,
    ars.recovery_health_desc,
    ars.synchronization_health_desc

FROM sys.dm_hadr_availability_replica_states AS ars

JOIN sys.availability_replicas AS ar
    ON ar.replica_id = ars.replica_id;
```

Application or operational checks can also verify the local database role:

```sql
SELECT
    sys.fn_hadr_is_primary_replica(
        N'BankingLedger'
    ) AS is_primary;
```

A role check is useful for routing and maintenance safety, but an application-side check is not itself a fencing mechanism.

## **6.9 SQL Server HA-related wait statistics**

| Wait type                     | Possible interpretation                       |
| ----------------------------- | --------------------------------------------- |
| `HADR_SYNC_COMMIT`            | Waiting for synchronous commit acknowledgment |
| `WRITELOG`                    | Local transaction log flush                   |
| `HADR_DATABASE_FLOW_CONTROL`  | Database-level replication flow control       |
| `HADR_TRANSPORT_FLOW_CONTROL` | Transport-level flow control                  |
| `LCK_M_*`                     | Transactional blocking                        |
| `PAGEIOLATCH_*`               | Waiting for data-page I/O                     |
| `SOS_SCHEDULER_YIELD`         | CPU-intensive scheduling activity             |

Suppose an application reports increased commit latency.

```plaintext
WRITELOG remains stable
HADR_SYNC_COMMIT increases
Secondary log storage latency increases
```

This evidence suggests investigation of the synchronous replica's log persistence path rather than immediately optimizing primary query execution plans.

However, the wait alone does not establish the root cause.

## **6.10 Planned AG failover**

On the eligible target secondary:

```sql
ALTER AVAILABILITY GROUP [BankingAG]
FAILOVER;
```

A normal planned failover requires the appropriate synchronized state and supported configuration.

A forced failover allowing data loss is a separate operation with materially different consequences. It must not be used as a routine response to ordinary replication lag.

## **6.11 Failover Cluster Instance architecture**

An FCI transfers SQL Server instance ownership between cluster nodes.

Because the instance accesses the same logical database storage after failover, SQL Server performs the required database startup and crash recovery on the new owner.

An FCI does not inherently create an independent database copy.

Its resilience against storage failure depends on the clustered storage architecture.

## **6.12 Windows Server Failover Clustering**

WSFC manages cluster membership, quorum, resource dependencies, health checks and resource ownership.

Useful read-only PowerShell diagnostics:

```powershell
Get-Cluster

Get-ClusterNode

Get-ClusterGroup

Get-ClusterResource

Get-ClusterQuorum
```

For diagnostic log collection:

```powershell
Get-ClusterLog -TimeSpan 15
```

Appropriate cluster permissions and installed management tools are required.

WSFC quorum configurations may use node votes, disk witnesses, file-share witnesses or cloud witnesses.

Modern WSFC supports dynamic quorum behavior, so actual failure tolerance must be assessed from the current configuration and sequence of failures rather than static majority mathematics alone.

## **6.13 AG versus FCI selection**

| Requirement                                             | Preferred starting point             |
| ------------------------------------------------------- | ------------------------------------ |
| Independent database copies                             | AG                                   |
| Readable secondaries                                    | AG                                   |
| Instance-level failover                                 | FCI                                  |
| Protect participating databases from local storage loss | AG                                   |
| Preserve instance-level configuration through failover  | FCI                                  |
| Remote asynchronous database replica                    | AG                                   |
| Combined instance and database resilience               | Carefully designed FCI + AG topology |

A combined architecture is possible but introduces additional configuration, operational and failover constraints.

# **7. PostgreSQL high availability and Patroni**

## **7.1 PostgreSQL streaming replication internals**

\#chatgpt-mermaid-\_r_7rv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7rv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7rv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7rv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7rv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7rv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7rv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7rv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7rv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7rv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7rv\_ p{margin:0;}#chatgpt-mermaid-\_r_7rv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7rv\_ .label text,#chatgpt-mermaid-\_r_7rv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ .node rect,#chatgpt-mermaid-\_r_7rv\_ .node circle,#chatgpt-mermaid-\_r_7rv\_ .node ellipse,#chatgpt-mermaid-\_r_7rv\_ .node polygon,#chatgpt-mermaid-\_r_7rv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .rough-node .label text,#chatgpt-mermaid-\_r_7rv\_ .node .label text,#chatgpt-mermaid-\_r_7rv\_ .image-shape .label,#chatgpt-mermaid-\_r_7rv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7rv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .rough-node .label,#chatgpt-mermaid-\_r_7rv\_ .node .label,#chatgpt-mermaid-\_r_7rv\_ .image-shape .label,#chatgpt-mermaid-\_r_7rv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7rv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7rv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7rv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7rv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7rv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7rv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7rv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7rv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7rv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7rv\_ .icon-shape,#chatgpt-mermaid-\_r_7rv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7rv\_ .icon-shape p,#chatgpt-mermaid-\_r_7rv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7rv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7rv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7rv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7rv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7rv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7rv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7rv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7rv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7rv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7rv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7rv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .node rect,#chatgpt-mermaid-\_r_7rv\_ .node circle,#chatgpt-mermaid-\_r_7rv\_ .node ellipse,#chatgpt-mermaid-\_r_7rv\_ .node polygon,#chatgpt-mermaid-\_r_7rv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7rv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7rv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7rv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7rv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7rv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary PostgreSQLWAL bufferspg_walWAL senderWAL receiverStandby pg_walStartup / recovery processStandby data pagesHot standby queriesProgress feedback

PostgreSQL physical streaming replication transports WAL records from a primary to a standby.

Important processes include the WAL sender, WAL receiver, startup/recovery process, checkpointer and WAL writer.

Physical replication maintains a compatible database-cluster copy rather than an independently designed logical schema.

## **7.2 PostgreSQL replication configuration**

Illustrative primary configuration:

```ini
wal_level = replica

max_wal_senders = 10

max_replication_slots = 10

hot_standby = on

wal_keep_size = '2GB'
```

For a named synchronous standby:

```ini
synchronous_standby_names = 'FIRST 1 (standby1, standby2)'

synchronous_commit = on
```

For quorum-style synchronous standby selection:

```ini
synchronous_standby_names = 'ANY 1 (standby1, standby2)'
```

`FIRST` uses priority-based selection.

`ANY` allows the required number of eligible named standbys to acknowledge.

These settings require correctly configured replication connections and matching standby application names.

## **7.3 PostgreSQL synchronous commit modes**

| Setting        | Required commit condition                                   |
| -------------- | ----------------------------------------------------------- |
| `off`          | Does not wait for normal local durable WAL flush            |
| `local`        | Local durable WAL flush, no synchronous standby wait        |
| `remote_write` | Local durability and remote OS-level WAL write              |
| `on`           | Local durability and required synchronous standby WAL flush |
| `remote_apply` | Required standby has replayed the transaction               |

When no synchronous standby names are configured, the remote modes do not provide remote durability.

With synchronous standbys configured, losing the required acknowledgment capacity can cause committing transactions to wait.

That behavior differs from configurations that automatically relax synchronous durability to preserve write availability.

## **7.4 Create a physical standby**

On the primary, establish a dedicated replication identity and appropriate `pg_hba.conf` access.

Illustrative authentication rule:

```plaintext
hostssl replication replicator 10.20.2.0/24 scram-sha-256
```

A representative standby bootstrap command:

```bash
pg_basebackup \
  --host=pg-primary.example.internal \
  --username=replicator \
  --pgdata=/var/lib/postgresql/18/standby \
  --wal-method=stream \
  --write-recovery-conf \
  --checkpoint=spread \
  --progress
```

The target directory must be appropriate and empty, and the PostgreSQL version and filesystem permissions must be compatible.

Use approved secret handling rather than embedding credentials in shell commands.

The `--write-recovery-conf` option prepares the standby configuration, including the standby signal mechanism.

Replication slots can be added to retain required WAL, but their retention must be monitored.

## **7.5 PostgreSQL timelines**

When a standby is promoted, PostgreSQL establishes a new WAL timeline.

An LSN is meaningful within its relevant replication history.

Two servers reporting similar WAL positions do not necessarily contain identical transactions if they belong to divergent timelines.

## **7.6 Patroni architecture**

PostgreSQL core replication does not provide a complete general-purpose automatic HA orchestrator.

Patroni coordinates PostgreSQL instances with a distributed configuration store.

\#chatgpt-mermaid-\_r_7ss\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7ss\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ss\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ss\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7ss\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7ss\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7ss\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7ss\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7ss\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7ss\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ss\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ss\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7ss\_ p{margin:0;}#chatgpt-mermaid-\_r_7ss\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7ss\_ .label text,#chatgpt-mermaid-\_r_7ss\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ .node rect,#chatgpt-mermaid-\_r_7ss\_ .node circle,#chatgpt-mermaid-\_r_7ss\_ .node ellipse,#chatgpt-mermaid-\_r_7ss\_ .node polygon,#chatgpt-mermaid-\_r_7ss\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .rough-node .label text,#chatgpt-mermaid-\_r_7ss\_ .node .label text,#chatgpt-mermaid-\_r_7ss\_ .image-shape .label,#chatgpt-mermaid-\_r_7ss\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7ss\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .rough-node .label,#chatgpt-mermaid-\_r_7ss\_ .node .label,#chatgpt-mermaid-\_r_7ss\_ .image-shape .label,#chatgpt-mermaid-\_r_7ss\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7ss\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7ss\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ss\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ss\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7ss\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7ss\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ss\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ss\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7ss\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7ss\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ss\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7ss\_ .icon-shape,#chatgpt-mermaid-\_r_7ss\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7ss\_ .icon-shape p,#chatgpt-mermaid-\_r_7ss\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7ss\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7ss\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ss\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7ss\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7ss\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7ss\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ss\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ss\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7ss\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7ss\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7ss\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7ss\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .node rect,#chatgpt-mermaid-\_r_7ss\_ .node circle,#chatgpt-mermaid-\_r_7ss\_ .node ellipse,#chatgpt-mermaid-\_r_7ss\_ .node polygon,#chatgpt-mermaid-\_r_7ss\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7ss\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7ss\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7ss\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7ss\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ss\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationHAProxy or service endpointPostgreSQL node APostgreSQL node BPostgreSQL node CPatroni agent APatroni agent BPatroni agent Cetcd / supported DCSWAL streamingWAL streaming

Patroni responsibilities include PostgreSQL lifecycle management, leader-lock coordination, candidate evaluation, promotion, demotion and replica reconfiguration.

The DCS provides distributed agreement about cluster coordination state.

## **7.7 Patroni timing parameters**

Important parameters include:

| Parameter                 | Purpose                                                                                 |
| ------------------------- | --------------------------------------------------------------------------------------- |
| `ttl`                     | Leader-lock time-to-live                                                                |
| `loop_wait`               | Interval between HA control loops                                                       |
| `retry_timeout`           | Timeout for selected retry operations                                                   |
| `maximum_lag_on_failover` | Candidate lag eligibility threshold                                                     |
| `synchronous_mode`        | Patroni-managed synchronous replication policy                                          |
| `synchronous_mode_strict` | Prevent automatic relaxation of synchronous replication when no eligible standby exists |
| `synchronous_node_count`  | Desired number of synchronous standbys                                                  |

A commonly used Patroni configuration relationship is:

\\[ loop\\\_wait+2\times retry\\\_timeout\le ttl \\]

For example:

```plaintext
loop_wait = 10 seconds
retry_timeout = 10 seconds
ttl = 30 seconds
```

Meeting this relationship does not by itself prove that a particular failover design is safe.

## **7.8 Representative Patroni configuration**

```yaml
scope: banking-pg
namespace: /service/
name: pg-node-1

restapi:
  listen: 10.20.1.11:8008
  connect_address: 10.20.1.11:8008

etcd3:
  hosts:
    - 10.20.1.21:2379
    - 10.20.2.21:2379
    - 10.20.3.21:2379

bootstrap:
  dcs:
    ttl: 30
    loop_wait: 10
    retry_timeout: 10

    maximum_lag_on_failover: 1048576

    synchronous_mode: true
    synchronous_mode_strict: true
    synchronous_node_count: 1

    postgresql:
      use_pg_rewind: true

      parameters:
        wal_level: replica
        max_wal_senders: 10
        max_replication_slots: 10
        wal_log_hints: "on"
        hot_standby: "on"

postgresql:
  listen: 10.20.1.11:5432
  connect_address: 10.20.1.11:5432

  data_dir: /var/lib/postgresql/data

  authentication:
    replication:
      username: replicator
      password: "<injected-replication-secret>"

    superuser:
      username: postgres
      password: "<injected-admin-secret>"

watchdog:
  mode: required
  device: /dev/watchdog
```

Important limitations:

The configuration is a design example, not a complete secure deployment. TLS, DCS authentication, secret injection, operating-system permissions, watchdog availability, replication authentication and network policies must be implemented separately.

The `bootstrap.dcs` section initializes cluster configuration. Changes to an already initialized cluster generally require modifying its dynamic configuration through supported Patroni mechanisms.

## **7.9 Patroni synchronous-mode trade-offs**

Suppose a cluster has one primary and one synchronous standby.

If the standby becomes unavailable:

| Policy                    | Expected behavior                                                |
| ------------------------- | ---------------------------------------------------------------- |
| Strict synchronous policy | Writes requiring synchronous acknowledgment can block            |
| Non-strict policy         | Patroni may relax synchronization to preserve write availability |
| Asynchronous policy       | Primary can continue without remote acknowledgment               |

Strict synchronous replication improves protection against the loss of the primary while the required replica remains durable.

It can reduce write availability when replication capacity is unavailable.

This trade-off should be explicit in the banking reliability policy.

## **7.10 PostgreSQL replication diagnostics**

On the primary:

```sql
SELECT
    application_name,
    client_addr,
    state,
    sync_state,
    sync_priority,

    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        sent_lsn
    ) AS unsent_bytes,

    pg_wal_lsn_diff(
        sent_lsn,
        write_lsn
    ) AS transport_or_write_gap_bytes,

    pg_wal_lsn_diff(
        write_lsn,
        flush_lsn
    ) AS flush_gap_bytes,

    pg_wal_lsn_diff(
        flush_lsn,
        replay_lsn
    ) AS replay_gap_bytes,

    write_lag,
    flush_lag,
    replay_lag

FROM pg_stat_replication;
```

The lag intervals are measurements associated with recent WAL processing. They are not necessarily predictions of the time required to catch up.

On a standby:

```sql
SELECT
    pg_is_in_recovery(),

    pg_last_wal_receive_lsn(),

    pg_last_wal_replay_lsn(),

    pg_last_xact_replay_timestamp(),

    now() - pg_last_xact_replay_timestamp()
        AS time_since_last_replayed_commit;
```

The final interval can increase on an idle primary even when the standby is fully caught up.

Use WAL positions, workload activity and replay timestamps together.

## **7.11 Replication slot monitoring**

```sql
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_wal_distance_bytes

FROM pg_replication_slots;
```

A stalled slot may retain significant WAL and threaten primary storage capacity.

Dropping a slot without understanding its consumer can break replication or recovery workflows.

## **7.12 Patroni operational commands**

```bash
patronictl -c patroni.yml list

patronictl -c patroni.yml show-config

patronictl -c patroni.yml history
```

For a controlled planned switchover:

```bash
patronictl -c patroni.yml switchover banking-pg
```

The command is intended for an approved environment after checking synchronization, candidate eligibility and application readiness.

Do not manually invoke `pg_promote()` on a Patroni-managed standby without following the cluster's ownership and orchestration procedures.

## **7.13 PostgreSQL rejoin and rewind**

`pg_rewind` can help rejoin a former primary by reconciling its data directory with the new primary's timeline.

It requires appropriate prerequisites, such as data checksums or `wal_log_hints`, and access to necessary WAL history.

When rewind is not possible, the former primary may require a new base backup.

The returning server must remain excluded from write routing until it is safely rejoined.

## **7.14 Source-code investigation**

For PostgreSQL, useful source areas include:

| Source file                                 | Engineering responsibility           |
| ------------------------------------------- | ------------------------------------ |
| `src/backend/replication/walsender.c`       | WAL transmission                     |
| `src/backend/replication/walreceiver.c`     | WAL reception                        |
| `src/backend/replication/syncrep.c`         | Synchronous replication coordination |
| `src/backend/access/transam/xlog.c`         | WAL infrastructure                   |
| `src/backend/access/transam/xlogrecovery.c` | Recovery and replay                  |
| `src/backend/replication/slot.c`            | Replication slots                    |

For Patroni, investigate the `patroni/ha.py`, `patroni/dcs/` and `patroni/postgresql/` areas of its source repository.

The goal is to connect HA control-plane decisions with PostgreSQL promotion, demotion and replication-state transitions.

# **8. MySQL InnoDB Cluster and Group Replication**

## **8.1 MySQL HA architecture options**

MySQL provides several replication and high-availability architectures.

| Architecture                      | Main characteristics                                                                |
| --------------------------------- | ----------------------------------------------------------------------------------- |
| Asynchronous replication          | Primary commits independently of replicas                                           |
| Semisynchronous replication       | Waits for a configured replica acknowledgment stage                                 |
| Group Replication, single-primary | Group membership and coordinated transaction certification with one writer          |
| Group Replication, multi-primary  | Multiple writers with distributed certification                                     |
| InnoDB Cluster                    | Group Replication, MySQL Shell administration and MySQL Router                      |
| InnoDB ClusterSet                 | Multiple clusters with asynchronous inter-cluster replication for disaster recovery |

For the BankDBRE ledger, single-primary InnoDB Cluster is the preferred starting architecture.

## **8.2 InnoDB Cluster internal architecture**

\#chatgpt-mermaid-\_r_7uk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7uk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7uk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7uk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7uk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7uk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7uk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7uk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7uk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7uk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7uk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7uk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7uk\_ p{margin:0;}#chatgpt-mermaid-\_r_7uk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7uk\_ .label text,#chatgpt-mermaid-\_r_7uk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ .node rect,#chatgpt-mermaid-\_r_7uk\_ .node circle,#chatgpt-mermaid-\_r_7uk\_ .node ellipse,#chatgpt-mermaid-\_r_7uk\_ .node polygon,#chatgpt-mermaid-\_r_7uk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .rough-node .label text,#chatgpt-mermaid-\_r_7uk\_ .node .label text,#chatgpt-mermaid-\_r_7uk\_ .image-shape .label,#chatgpt-mermaid-\_r_7uk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7uk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .rough-node .label,#chatgpt-mermaid-\_r_7uk\_ .node .label,#chatgpt-mermaid-\_r_7uk\_ .image-shape .label,#chatgpt-mermaid-\_r_7uk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7uk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7uk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7uk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7uk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7uk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7uk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7uk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7uk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7uk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7uk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7uk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7uk\_ .icon-shape,#chatgpt-mermaid-\_r_7uk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7uk\_ .icon-shape p,#chatgpt-mermaid-\_r_7uk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7uk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7uk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7uk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7uk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7uk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7uk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7uk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7uk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7uk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7uk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7uk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7uk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7uk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .node rect,#chatgpt-mermaid-\_r_7uk\_ .node circle,#chatgpt-mermaid-\_r_7uk\_ .node ellipse,#chatgpt-mermaid-\_r_7uk\_ .node polygon,#chatgpt-mermaid-\_r_7uk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7uk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7uk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7uk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7uk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7uk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationMySQL RouterMySQL primarySecondary ASecondary BGroup communication andcertificationMySQL Shell AdminAPIRead-write endpointRead-only endpointRead-only endpoint

The components serve different responsibilities.

| Component            | Responsibility                                           |
| -------------------- | -------------------------------------------------------- |
| InnoDB               | Local transaction processing and storage                 |
| Binary log           | Replication transaction representation                   |
| Group Replication    | Group membership, transaction ordering and certification |
| MySQL Shell AdminAPI | Cluster provisioning and administration                  |
| MySQL Router         | Topology-aware connection routing                        |
| GTID                 | Global transaction identity and replication progress     |

MySQL Router does not independently decide which server is entitled to become primary. It routes according to the cluster topology and metadata.

## **8.3 Group Replication transaction certification**

A simplified transaction lifecycle:

SecondaryReplication groupPrimaryApplicationSecondaryReplication groupPrimaryApplication#chatgpt-mermaid-\_r_7ul\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7ul\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ul\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ul\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7ul\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ul\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7ul\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7ul\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7ul\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7ul\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7ul\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7ul\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ul\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ul\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7ul\_ p{margin:0;}#chatgpt-mermaid-\_r_7ul\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7ul\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ul\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ul\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7ul\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ul\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ul\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ul\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ul\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ul\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7ul\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ul\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7ul\_ .labelText,#chatgpt-mermaid-\_r_7ul\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ul\_ .loopText,#chatgpt-mermaid-\_r_7ul\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ul\_ .sectionTitle,#chatgpt-mermaid-\_r_7ul\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7ul\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7ul\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7ul\_ .noteText,#chatgpt-mermaid-\_r_7ul\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7ul\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7ul\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7ul\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7ul\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7ul\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7ul\_ .actor-man circle,#chatgpt-mermaid-\_r_7ul\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7ul\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7ul\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7ul\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ul\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Execute transactionGenerate write setSubmit transaction for orderingOrder and certify transactionCertification resultDeliver ordered transactionComplete local commitCommit resultApply replicated transaction

Group Replication uses transaction write sets and certification to identify conflicting transactions.

The diagram intentionally simplifies the internal message exchange, storage-engine commit coordination and consistency settings.

It must not be interpreted as proof that every secondary has durably flushed and replayed every transaction before the primary returns success.

## **8.4 Single-primary versus multi-primary mode**

| Property                        | Single-primary         | Multi-primary                        |
| ------------------------------- | ---------------------- | ------------------------------------ |
| Writable members                | One                    | Multiple                             |
| Write routing                   | Simpler                | More complex                         |
| Conflict probability            | Generally lower        | Workload-dependent                   |
| Certification conflicts         | Still possible         | Greater concern                      |
| Financial transaction reasoning | Simpler                | More demanding                       |
| Hot-row workload                | Centralized contention | Distributed certification contention |
| Recommended BankDBRE baseline   | Yes                    | No                                   |

Multi-primary does not automatically increase write throughput.

For workloads where many transactions update the same accounts, distributed certification and conflict retries may reduce effective throughput.

## **8.5 Conflict probability model**

Suppose each transaction independently updates one of \\(M\\) equally likely accounts.

For \\(n\\) concurrent transactions, the probability that no two choose the same account is:

\\[ P\_{\text{no conflict}} = \prod\_{i=0}^{n-1}\left(1-\frac{i}{M}\right) \\]

Using a birthday-problem approximation:

\\[ P\_{\text{conflict}} \approx 1-e^{-\frac{n(n-1)}{2M}} \\]

For 100 concurrent transactions and 10,000 equally likely accounts:

\\[ P\_{\text{conflict}} \approx1-e^{-0.495} \\]

\\[ P\_{\text{conflict}}\approx39.04\\% \\]

This is the probability of at least one account collision in the batch, not the percentage of transactions that would abort.

Real banking workloads are often skewed toward settlement accounts, merchant accounts and clearing accounts, making uniform access assumptions optimistic.

## **8.6 Group Replication consistency modes**

MySQL Group Replication provides configurable consistency behavior.

| Mode                         | General purpose                                                                                    |
| ---------------------------- | -------------------------------------------------------------------------------------------------- |
| `EVENTUAL`                   | Avoid additional consistency synchronization guarantees                                            |
| `BEFORE_ON_PRIMARY_FAILOVER` | Wait for outstanding applicable transactions before serving new transactions on a promoted primary |
| `BEFORE`                     | Synchronize before transaction execution                                                           |
| `AFTER`                      | Synchronize read-write transaction effects with other online group members before returning        |
| `BEFORE_AND_AFTER`           | Combine before and after synchronization behavior                                                  |

These modes affect transaction visibility and synchronization latency.

They must be evaluated together with local durability settings, group membership and failure scenarios.

Inspect the configured mode:

```sql
SHOW VARIABLES LIKE 'group_replication_consistency';
```

## **8.7 GTID-based replication identity**

A MySQL global transaction identifier generally identifies a transaction using a source UUID and transaction sequence number.

Conceptually:

```plaintext
source-uuid:transaction-number
```

A server's executed GTID set represents transactions that it has executed.

```sql
SELECT @@GLOBAL.gtid_executed;

SELECT @@GLOBAL.gtid_purged;
```

Suppose:

```plaintext
Primary:   UUID:1-1000
Replica A: UUID:1-1000
Replica B: UUID:1-950
```

Replica B is missing transactions 951 through 1000 from that source.

MySQL provides GTID-set functions:

```sql
SELECT GTID_SUBTRACT(
    'aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee:1-1000',
    'aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee:1-950'
) AS missing_transactions;
```

Expected result:

```plaintext
aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee:951-1000
```

GTID sets can contain multiple source identifiers and disjoint intervals. Comparing only the largest sequence number is insufficient.

## **8.8 Representative MySQL InnoDB Cluster configuration**

A representative set of relevant server parameters:

```ini
[mysqld]

server_id = 101

gtid_mode = ON

enforce_gtid_consistency = ON

log_bin = mysql-bin

binlog_format = ROW

log_replica_updates = ON

innodb_flush_log_at_trx_commit = 1

sync_binlog = 1
```

Each instance requires a unique server identity and appropriate network, TLS, authentication and Group Replication configuration.

MySQL Shell AdminAPI should be used to validate and configure the actual cluster prerequisites.

### **MySQL Shell JavaScript mode**

```javascript
dba.checkInstanceConfiguration(
    'clusteradmin@mysql1.example.internal:3306'
);
```

Configure each instance as required:

```javascript
dba.configureInstance(
    'clusteradmin@mysql1.example.internal:3306'
);
```

Connect to the initial instance and create a cluster:

```javascript
var cluster = dba.createCluster(
    'BankingCluster',
    {
        multiPrimary: false
    }
);
```

Add the other instances:

```javascript
cluster.addInstance(
    'clusteradmin@mysql2.example.internal:3306'
);

cluster.addInstance(
    'clusteradmin@mysql3.example.internal:3306'
);
```

Inspect the topology:

```javascript
cluster.status({extended: 1});
```

These commands are representative provisioning fragments. The actual recovery method, permissions, server configuration and certificate setup must be established for the deployment.

## **8.9 MySQL Router**

MySQL Router provides stable connection endpoints for clients.

```plaintext
Banking API
    |
    +-- Read-write endpoint
    |       |
    |       +-- Current primary
    |
    +-- Read-only endpoint
            |
            +-- Eligible secondary replicas
```

A representative Router bootstrap command:

```bash
mysqlrouter \
  --bootstrap clusteradmin@mysql1.example.internal:3306 \
  --directory /opt/banking-router
```

Typical classic-protocol bootstrap endpoints include:

| Port | Common purpose     |
| ---- | ------------------ |
| 6446 | Read-write routing |
| 6447 | Read-only routing  |

These are common defaults, not mandatory ports.

Router does not transparently preserve an in-flight transaction when its database connection fails. Applications must reconnect and handle uncertain transaction outcomes.

## **8.10 Group Replication diagnostics**

### **Group membership**

```sql
SELECT
    MEMBER_ID,
    MEMBER_HOST,
    MEMBER_PORT,
    MEMBER_STATE,
    MEMBER_ROLE,
    MEMBER_VERSION

FROM performance_schema.replication_group_members;
```

Common member states include `ONLINE`, `RECOVERING`, `OFFLINE`, `ERROR` and `UNREACHABLE`.

### **Group replication statistics**

```sql
SELECT
    MEMBER_ID,

    COUNT_TRANSACTIONS_IN_QUEUE,

    COUNT_TRANSACTIONS_CHECKED,

    COUNT_CONFLICTS_DETECTED,

    COUNT_TRANSACTIONS_ROWS_VALIDATING,

    COUNT_TRANSACTIONS_REMOTE_IN_APPLIER_QUEUE,

    COUNT_TRANSACTIONS_REMOTE_APPLIED,

    COUNT_TRANSACTIONS_LOCAL_PROPOSED,

    COUNT_TRANSACTIONS_LOCAL_ROLLBACK

FROM performance_schema.replication_group_member_stats;
```

Use interval deltas for cumulative counters.

An increasing certification conflict count may indicate workload conflicts, while a growing applier queue suggests that a replica cannot process incoming transactions quickly enough.

### **Replication worker diagnostics**

```sql
SELECT
    CHANNEL_NAME,
    WORKER_ID,
    SERVICE_STATE,
    LAST_ERROR_NUMBER,
    LAST_ERROR_MESSAGE,
    LAST_APPLIED_TRANSACTION,
    APPLYING_TRANSACTION

FROM performance_schema.replication_applier_status_by_worker;
```

## **8.11 Flow control**

Suppose the primary generates 8,000 transactions per second while a secondary can apply only 5,000.

\\[ G\_{\text{backlog}}=8000-5000 \\]

\\[ G\_{\text{backlog}}=3000\text{ transactions/sec} \\]

After one minute:

\\[ B=3000\times60=180000 \\]

Group Replication flow-control mechanisms can throttle transaction production to limit excessive backlog.

This protects replica health but can increase primary transaction latency.

## **8.12 Planned primary change**

Using MySQL Shell:

```javascript
cluster.setPrimaryInstance(
    'mysql2.example.internal:3306'
);
```

Before changing the primary, verify group health, candidate readiness, application routing and transaction-processing requirements.

After the change:

```javascript
cluster.status({extended: 1});
```

Do not routinely force a minority partition to establish a new group. Forced quorum recovery requires special handling because another partition might still be active.

## **8.13 MySQL semisynchronous replication caveat**

Semisynchronous replication is distinct from Group Replication.

A semisynchronous primary waits for an acknowledgment from the required replica count according to the configured protocol and wait point.

Depending on configuration, timeout behavior can cause replication to fall back to asynchronous operation.

Therefore:

```plaintext
Semisynchronous configured
        ≠
Remote durability enforced for every transaction
        ≠
Replica transaction applied
        ≠
Automatic safe failover
```

Monitor actual runtime semisynchronous state, not merely whether its configuration is enabled.

## **8.14 Source-code investigation**

Useful MySQL source areas include:

| Source area                                 | Responsibility                     |
| ------------------------------------------- | ---------------------------------- |
| `plugin/group_replication/`                 | Group Replication implementation   |
| `plugin/group_replication/src/certifier.cc` | Transaction certification          |
| `plugin/group_replication/src/applier.cc`   | Replication apply processing       |
| `sql/rpl_*`                                 | Replication infrastructure         |
| `sql/binlog.cc`                             | Binary log and commit coordination |
| `storage/innobase/log/`                     | InnoDB redo infrastructure         |
| `router/`                                   | MySQL Router implementation        |

Exact source layout can vary by release.

# **9. Azure managed database high availability**

## **9.1 Managed HA operating model**

Azure managed database services provide different levels of built-in infrastructure availability and optional zone resilience.

\#chatgpt-mermaid-\_r_820\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_820\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_820\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_820\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_820\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_820\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_820\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_820\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_820\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_820\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_820\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_820\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_820\_ p{margin:0;}#chatgpt-mermaid-\_r_820\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_820\_ .label text,#chatgpt-mermaid-\_r_820\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ .node rect,#chatgpt-mermaid-\_r_820\_ .node circle,#chatgpt-mermaid-\_r_820\_ .node ellipse,#chatgpt-mermaid-\_r_820\_ .node polygon,#chatgpt-mermaid-\_r_820\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .rough-node .label text,#chatgpt-mermaid-\_r_820\_ .node .label text,#chatgpt-mermaid-\_r_820\_ .image-shape .label,#chatgpt-mermaid-\_r_820\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_820\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .rough-node .label,#chatgpt-mermaid-\_r_820\_ .node .label,#chatgpt-mermaid-\_r_820\_ .image-shape .label,#chatgpt-mermaid-\_r_820\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_820\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_820\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_820\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_820\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_820\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_820\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_820\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_820\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_820\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_820\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_820\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_820\_ .icon-shape,#chatgpt-mermaid-\_r_820\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_820\_ .icon-shape p,#chatgpt-mermaid-\_r_820\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_820\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_820\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_820\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_820\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_820\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_820\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_820\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_820\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_820\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_820\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_820\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_820\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_820\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_820\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_820\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_820\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_820\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .node rect,#chatgpt-mermaid-\_r_820\_ .node circle,#chatgpt-mermaid-\_r_820\_ .node ellipse,#chatgpt-mermaid-\_r_820\_ .node polygon,#chatgpt-mermaid-\_r_820\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_820\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_820\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_820\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_820\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_820\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationManaged database endpointManaged primaryManaged HA mechanismAzure service control planeManaged backup serviceApplication telemetry

The provider manages substantial portions of infrastructure provisioning, health monitoring, maintenance and failover.

The customer remains responsible for business correctness, application connection handling, capacity selection, recovery requirements and validating the resulting service behavior.

## **9.2 Azure SQL Database**

Azure SQL Database uses service-tier-specific HA architectures.

| Architecture family | Conceptual design                                           |
| ------------------- | ----------------------------------------------------------- |
| General Purpose     | Compute separated from resilient remote storage             |
| Business Critical   | Multiple database compute replicas with local storage       |
| Hyperscale          | Separated compute, log service and page-server architecture |

### **General Purpose**

A compute failure can be handled by bringing replacement compute online against resilient database storage.

\#chatgpt-mermaid-\_r_821\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_821\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_821\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_821\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_821\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_821\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_821\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_821\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_821\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_821\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_821\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_821\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_821\_ p{margin:0;}#chatgpt-mermaid-\_r_821\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_821\_ .label text,#chatgpt-mermaid-\_r_821\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ .node rect,#chatgpt-mermaid-\_r_821\_ .node circle,#chatgpt-mermaid-\_r_821\_ .node ellipse,#chatgpt-mermaid-\_r_821\_ .node polygon,#chatgpt-mermaid-\_r_821\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .rough-node .label text,#chatgpt-mermaid-\_r_821\_ .node .label text,#chatgpt-mermaid-\_r_821\_ .image-shape .label,#chatgpt-mermaid-\_r_821\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_821\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .rough-node .label,#chatgpt-mermaid-\_r_821\_ .node .label,#chatgpt-mermaid-\_r_821\_ .image-shape .label,#chatgpt-mermaid-\_r_821\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_821\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_821\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_821\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_821\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_821\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_821\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_821\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_821\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_821\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_821\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_821\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_821\_ .icon-shape,#chatgpt-mermaid-\_r_821\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_821\_ .icon-shape p,#chatgpt-mermaid-\_r_821\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_821\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_821\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_821\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_821\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_821\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_821\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_821\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_821\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_821\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_821\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_821\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_821\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_821\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_821\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_821\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_821\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_821\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .node rect,#chatgpt-mermaid-\_r_821\_ .node circle,#chatgpt-mermaid-\_r_821\_ .node ellipse,#chatgpt-mermaid-\_r_821\_ .node polygon,#chatgpt-mermaid-\_r_821\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_821\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_821\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_821\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_821\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_821\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL endpointActive computeRemote durable storageReplacement computeRecovery

### **Business Critical**

The architecture uses database replicas to provide high availability and potentially readable secondary capacity.

\#chatgpt-mermaid-\_r_822\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_822\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_822\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_822\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_822\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_822\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_822\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_822\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_822\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_822\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_822\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_822\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_822\_ p{margin:0;}#chatgpt-mermaid-\_r_822\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_822\_ .label text,#chatgpt-mermaid-\_r_822\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ .node rect,#chatgpt-mermaid-\_r_822\_ .node circle,#chatgpt-mermaid-\_r_822\_ .node ellipse,#chatgpt-mermaid-\_r_822\_ .node polygon,#chatgpt-mermaid-\_r_822\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .rough-node .label text,#chatgpt-mermaid-\_r_822\_ .node .label text,#chatgpt-mermaid-\_r_822\_ .image-shape .label,#chatgpt-mermaid-\_r_822\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_822\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .rough-node .label,#chatgpt-mermaid-\_r_822\_ .node .label,#chatgpt-mermaid-\_r_822\_ .image-shape .label,#chatgpt-mermaid-\_r_822\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_822\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_822\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_822\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_822\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_822\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_822\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_822\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_822\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_822\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_822\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_822\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_822\_ .icon-shape,#chatgpt-mermaid-\_r_822\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_822\_ .icon-shape p,#chatgpt-mermaid-\_r_822\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_822\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_822\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_822\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_822\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_822\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_822\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_822\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_822\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_822\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_822\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_822\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_822\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_822\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_822\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_822\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_822\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_822\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .node rect,#chatgpt-mermaid-\_r_822\_ .node circle,#chatgpt-mermaid-\_r_822\_ .node ellipse,#chatgpt-mermaid-\_r_822\_ .node polygon,#chatgpt-mermaid-\_r_822\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_822\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_822\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_822\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_822\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_822\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL endpointPrimary compute andstorageSecondary replicaSecondary replicaSecondary replica

This is a conceptual replica arrangement, not a guaranteed replica count for every service configuration.

### **Hyperscale**

Hyperscale separates several responsibilities:

\#chatgpt-mermaid-\_r_823\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_823\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_823\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_823\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_823\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_823\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_823\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_823\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_823\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_823\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_823\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_823\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_823\_ p{margin:0;}#chatgpt-mermaid-\_r_823\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_823\_ .label text,#chatgpt-mermaid-\_r_823\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ .node rect,#chatgpt-mermaid-\_r_823\_ .node circle,#chatgpt-mermaid-\_r_823\_ .node ellipse,#chatgpt-mermaid-\_r_823\_ .node polygon,#chatgpt-mermaid-\_r_823\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .rough-node .label text,#chatgpt-mermaid-\_r_823\_ .node .label text,#chatgpt-mermaid-\_r_823\_ .image-shape .label,#chatgpt-mermaid-\_r_823\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_823\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .rough-node .label,#chatgpt-mermaid-\_r_823\_ .node .label,#chatgpt-mermaid-\_r_823\_ .image-shape .label,#chatgpt-mermaid-\_r_823\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_823\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_823\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_823\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_823\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_823\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_823\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_823\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_823\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_823\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_823\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_823\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_823\_ .icon-shape,#chatgpt-mermaid-\_r_823\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_823\_ .icon-shape p,#chatgpt-mermaid-\_r_823\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_823\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_823\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_823\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_823\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_823\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_823\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_823\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_823\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_823\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_823\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_823\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_823\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_823\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_823\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_823\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_823\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_823\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .node rect,#chatgpt-mermaid-\_r_823\_ .node circle,#chatgpt-mermaid-\_r_823\_ .node ellipse,#chatgpt-mermaid-\_r_823\_ .node polygon,#chatgpt-mermaid-\_r_823\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_823\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_823\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_823\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_823\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_823\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationPrimary computeLog servicePage serversHA compute replicasDurable storage

HA behavior depends in part on configured compute replica capacity and the service's underlying storage and log architecture.

Do not assume that all Azure SQL tiers have identical failover durations or availability guarantees.

## **9.3 Azure SQL Managed Instance**

Managed Instance provides SQL Server-compatible instance capabilities within a managed service.

Its availability architecture also depends on service tier and deployment configuration.

Important design considerations include:

- General Purpose versus Business Critical architecture.
- Zone redundancy where supported.
- Maintenance configuration.
- Instance-level compatibility requirements.
- Failover groups for regional recovery.
- Application reconnection behavior.
- Capacity and storage limits.

Managed Instance HA is not identical to a customer-managed Windows FCI or Availability Group, even when the underlying architecture uses related SQL Server technologies.

## **9.4 Azure Database for PostgreSQL Flexible Server**

Flexible Server supports managed high-availability configurations.

Conceptually:

\#chatgpt-mermaid-\_r_824\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_824\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_824\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_824\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_824\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_824\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_824\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_824\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_824\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_824\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_824\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_824\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_824\_ p{margin:0;}#chatgpt-mermaid-\_r_824\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_824\_ .label text,#chatgpt-mermaid-\_r_824\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ .node rect,#chatgpt-mermaid-\_r_824\_ .node circle,#chatgpt-mermaid-\_r_824\_ .node ellipse,#chatgpt-mermaid-\_r_824\_ .node polygon,#chatgpt-mermaid-\_r_824\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .rough-node .label text,#chatgpt-mermaid-\_r_824\_ .node .label text,#chatgpt-mermaid-\_r_824\_ .image-shape .label,#chatgpt-mermaid-\_r_824\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_824\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .rough-node .label,#chatgpt-mermaid-\_r_824\_ .node .label,#chatgpt-mermaid-\_r_824\_ .image-shape .label,#chatgpt-mermaid-\_r_824\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_824\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_824\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_824\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_824\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_824\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_824\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_824\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_824\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_824\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_824\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_824\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_824\_ .icon-shape,#chatgpt-mermaid-\_r_824\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_824\_ .icon-shape p,#chatgpt-mermaid-\_r_824\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_824\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_824\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_824\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_824\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_824\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_824\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_824\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_824\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_824\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_824\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_824\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_824\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_824\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_824\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_824\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_824\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_824\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .node rect,#chatgpt-mermaid-\_r_824\_ .node circle,#chatgpt-mermaid-\_r_824\_ .node ellipse,#chatgpt-mermaid-\_r_824\_ .node polygon,#chatgpt-mermaid-\_r_824\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_824\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_824\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_824\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_824\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_824\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationStable server endpointPrimary PostgreSQLStandby PostgreSQLAzure HA control planeManaged synchronousreplication

Depending on regional and configuration support, HA may be deployed within the same availability zone or across zones.

The managed HA standby is distinct from a separately provisioned read replica.

Do not assume the HA standby can serve read traffic.

## **9.5 Azure Database for MySQL Flexible Server**

The managed MySQL service similarly supports HA configurations with primary and standby infrastructure.

The provider manages the HA transition and server endpoint behavior.

A managed MySQL HA configuration should not be assumed to expose a customer-administered MySQL InnoDB Cluster.

The customer must still validate transaction durability, failover behavior, application retry handling and workload performance.

## **9.6 Azure platform comparison**

| Service                          | Local HA           | Zone-resilient options   | Regional DR mechanism                       |
| -------------------------------- | ------------------ | ------------------------ | ------------------------------------------- |
| Azure SQL Database               | Built in           | Tier/region-dependent    | Active geo-replication, failover groups     |
| Azure SQL Managed Instance       | Built in           | Tier/region-dependent    | Failover groups                             |
| SQL Server on Azure VM           | Customer-designed  | Customer-designed        | AG, backup, other supported mechanisms      |
| Azure PostgreSQL Flexible Server | Managed HA options | Supported configurations | Read replicas, geo-redundant backup options |
| Azure MySQL Flexible Server      | Managed HA options | Supported configurations | Read replicas, geo-redundant backup options |

Regional recovery mechanisms are not necessarily automatic, synchronous or zero-data-loss.

The actual service capabilities, regional availability, SLA terms and recovery guarantees must be verified against the selected deployment.

## **9.7 Infrastructure as code policy**

A production deployment should explicitly record the requested reliability properties rather than silently accept service defaults.

Example BankDBRE policy:

```yaml
database:
  name: banking-ledger

  platform: azure-sql-database

  environment: production

  reliability:
    local_ha_required: true
    zone_redundancy_required: true

    local_failure:
      rpo_seconds: 0
      rto_seconds: 300

    regional_failure:
      rpo_seconds: 60
      rto_seconds: 1800

    backup:
      independent_recovery_required: true
      restore_validation_required: true

  deployment_validation:
    verify_region_support: true
    verify_tier_support: true
    verify_effective_ha_configuration: true
    verify_failure_mode_capacity: true
```

This is a BankDBRE policy definition, not an Azure Resource Manager resource schema.

A subsequent provisioning pipeline would translate it into supported Bicep or Terraform resource properties and verify the effective deployed configuration.

## **9.8 Managed-service HA anti-patterns**

| Anti-pattern                                    | Consequence                                         |
| ----------------------------------------------- | --------------------------------------------------- |
| Assuming PaaS eliminates all outages            | Applications fail during transient interruptions    |
| Assuming every tier supports zone redundancy    | Deployment may not meet failure-domain requirements |
| Assuming a regional read replica is synchronous | Unexpected recovery-point gaps                      |
| Hardcoding underlying database IP addresses     | Reconnection fails after infrastructure movement    |
| Ignoring maintenance events                     | Avoidable operational disruption                    |
| Using provider SLA as the only business SLO     | Application-level reliability remains unmeasured    |
| Never testing failover                          | Recovery assumptions remain unverified              |

# **10. Connection routing, DNS, pooling and transaction recovery**

## **10.1 The application is part of HA**

A database can complete failover successfully while the application remains unavailable.

\#chatgpt-mermaid-\_r_838\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_838\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_838\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_838\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_838\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_838\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_838\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_838\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_838\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_838\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_838\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_838\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_838\_ p{margin:0;}#chatgpt-mermaid-\_r_838\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_838\_ .label text,#chatgpt-mermaid-\_r_838\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ .node rect,#chatgpt-mermaid-\_r_838\_ .node circle,#chatgpt-mermaid-\_r_838\_ .node ellipse,#chatgpt-mermaid-\_r_838\_ .node polygon,#chatgpt-mermaid-\_r_838\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .rough-node .label text,#chatgpt-mermaid-\_r_838\_ .node .label text,#chatgpt-mermaid-\_r_838\_ .image-shape .label,#chatgpt-mermaid-\_r_838\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_838\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .rough-node .label,#chatgpt-mermaid-\_r_838\_ .node .label,#chatgpt-mermaid-\_r_838\_ .image-shape .label,#chatgpt-mermaid-\_r_838\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_838\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_838\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_838\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_838\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_838\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_838\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_838\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_838\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_838\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_838\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_838\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_838\_ .icon-shape,#chatgpt-mermaid-\_r_838\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_838\_ .icon-shape p,#chatgpt-mermaid-\_r_838\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_838\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_838\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_838\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_838\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_838\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_838\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_838\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_838\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_838\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_838\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_838\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_838\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_838\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_838\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_838\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_838\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_838\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .node rect,#chatgpt-mermaid-\_r_838\_ .node circle,#chatgpt-mermaid-\_r_838\_ .node ellipse,#chatgpt-mermaid-\_r_838\_ .node polygon,#chatgpt-mermaid-\_r_838\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_838\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_838\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_838\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_838\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_838\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database primary failsStandby promotedDatabase endpoint updatedApplication retains staleconnectionsRequests continue failingConnection recoveryTransaction outcomeresolutionBusiness service restored

The actual recovery boundary must include the application.

## **10.2 Connection routing patterns**

| Mechanism                       | Example                             |
| ------------------------------- | ----------------------------------- |
| Virtual network name            | SQL Server FCI                      |
| Availability listener           | SQL Server AG                       |
| Managed DNS endpoint            | Azure database services             |
| Role-aware proxy                | PostgreSQL with HAProxy and Patroni |
| Metadata-aware router           | MySQL Router                        |
| Client multi-host configuration | Supported PostgreSQL drivers        |
| Application service discovery   | Platform-specific routing           |

A routing layer must distinguish database reachability from write-role eligibility.

A healthy standby can answer `SELECT 1` while remaining unsuitable for payment writes.

## **10.3 SQL Server connection string**

For a supported multi-subnet AG deployment using Microsoft.Data.SqlClient:

```plaintext
Server=tcp:banking-ag.example.internal,1433;
Database=BankingLedger;
Integrated Security=True;
Encrypt=True;
TrustServerCertificate=False;
MultiSubnetFailover=True;
Connect Timeout=10;
ApplicationIntent=ReadWrite;
```

`MultiSubnetFailover=True` helps supported clients connect efficiently to the appropriate AG or FCI endpoint.

It does not guarantee successful transaction replay.

For readable-secondary routing, the application may use a separately configured connection with `ApplicationIntent=ReadOnly`.

Read-only routing must be explicitly configured on the server side.

## **10.4 PostgreSQL multi-host connection**

A representative Npgsql connection string:

```plaintext
Host=pg1.example.internal,pg2.example.internal,pg3.example.internal;
Port=5432;
Database=banking;
Username=banking_app;
Target Session Attributes=read-write;
SSL Mode=VerifyFull;
Timeout=10;
Command Timeout=15;
```

Credentials should be provided through an approved secret-management mechanism.

The `read-write` target session attribute helps select a server suitable for write sessions. It is not a substitute for the cluster's fencing guarantees.

## **10.5 MySQL connection routing**

Using a MySQL Router read-write endpoint:

```plaintext
Server=banking-router.example.internal;
Port=6446;
Database=banking;
User ID=banking_app;
SslMode=VerifyFull;
Connection Timeout=10;
```

Exact connection-string options depend on the chosen MySQL .NET provider.

Router itself must also be highly available. A single Router process can become an application connectivity failure domain.

## **10.6 DNS failover mathematics**

Suppose an endpoint changes from an old primary to a new primary.

A simplified connection recovery model is:

\\[ T\_{\text{connection}} = T\_{\text{routing update}} + T\_{\text{DNS/cache}} + T\_{\text{TCP/TLS}} + T\_{\text{authentication}} \\]

If:

```plaintext
Routing update:       2 seconds
Residual DNS caching: 20 seconds
TCP/TLS connection:   1 second
Authentication:       1 second
```

Then:

\\[ T\_{\text{connection}}=24\text{ seconds} \\]

DNS TTL is not a strict upper bound on application reconnection time. Operating-system caches, runtime caches, recursive resolvers and existing pooled connections can alter behavior.

## **10.7 Connection pool recovery**

Connection pools reuse physical database connections.

After failover, some pooled connections may refer to a server that is no longer reachable or writable.

Important engineering behaviors include:

- Detecting broken physical connections.
- Discarding unusable pooled sessions.
- Establishing new connections through the correct endpoint.
- Bounding connection creation concurrency.
- Avoiding synchronized reconnect storms.
- Respecting total operation deadlines.

Do not clear every application connection pool indiscriminately during every transient error. This can amplify a failover into a connection storm.

## **10.8 Connection storm mathematics**

Suppose a banking platform runs:

```plaintext
Application replicas: 40
Maximum pool size:    100
```

The potential physical connection count is:

\\[ N\_{\text{connections}}=40\times100=4000 \\]

If all replicas attempt to establish their pools simultaneously within two seconds:

\\[ R\_{\text{connect}}=\frac{4000}{2}=2000 \\]

Potentially 2,000 connection attempts per second.

The new primary must simultaneously perform recovery, accept authentication requests, allocate session resources and process resumed business traffic.

This can produce a second outage after a technically successful failover.

## **10.9 Transaction retry boundaries**

A database transaction is associated with a particular database session and transaction context.

A failover does not migrate that transaction context to a replacement server.

| Failure stage                            | Correct handling                      |
| ---------------------------------------- | ------------------------------------- |
| Before transaction begins                | Retry if classified as transient      |
| During transaction, confirmed rollback   | Retry complete transaction where safe |
| During commit, response missing          | Resolve uncertain outcome             |
| After commit, response received          | Do not post again                     |
| Permanent constraint or validation error | Do not blindly retry                  |

## **10.10 Durable idempotency**

A payment request should carry a stable operation identifier.

```sql
CREATE TABLE payment_operations (
    operation_id VARCHAR(64) NOT NULL PRIMARY KEY,
    payload_hash CHAR(64) NOT NULL,
    payment_id BIGINT NOT NULL,
    result_code VARCHAR(32) NOT NULL
);
```

The idempotency record, payment, account updates, ledger entries and outbox record should be committed within the same appropriate database transaction.

\#chatgpt-mermaid-\_r_848\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_848\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_848\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_848\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_848\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_848\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_848\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_848\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_848\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_848\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_848\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_848\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_848\_ p{margin:0;}#chatgpt-mermaid-\_r_848\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_848\_ .label text,#chatgpt-mermaid-\_r_848\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ .node rect,#chatgpt-mermaid-\_r_848\_ .node circle,#chatgpt-mermaid-\_r_848\_ .node ellipse,#chatgpt-mermaid-\_r_848\_ .node polygon,#chatgpt-mermaid-\_r_848\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .rough-node .label text,#chatgpt-mermaid-\_r_848\_ .node .label text,#chatgpt-mermaid-\_r_848\_ .image-shape .label,#chatgpt-mermaid-\_r_848\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_848\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .rough-node .label,#chatgpt-mermaid-\_r_848\_ .node .label,#chatgpt-mermaid-\_r_848\_ .image-shape .label,#chatgpt-mermaid-\_r_848\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_848\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_848\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_848\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_848\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_848\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_848\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_848\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_848\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_848\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_848\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_848\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_848\_ .icon-shape,#chatgpt-mermaid-\_r_848\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_848\_ .icon-shape p,#chatgpt-mermaid-\_r_848\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_848\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_848\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_848\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_848\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_848\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_848\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_848\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_848\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_848\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_848\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_848\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_848\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_848\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_848\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_848\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_848\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_848\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .node rect,#chatgpt-mermaid-\_r_848\_ .node circle,#chatgpt-mermaid-\_r_848\_ .node ellipse,#chatgpt-mermaid-\_r_848\_ .node polygon,#chatgpt-mermaid-\_r_848\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_848\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_848\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_848\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_848\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_848\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment request withoperation IDBegin transactionOperation already exists?Verify matching payloadReturn existing resultReserve unique operation IDValidate accounts and fundsPost balanced ledger entriesStore operation result andoutboxCommitReturn payment resultYesNo

Concurrent requests for the same operation ID must be coordinated through a unique constraint and transaction-safe conflict handling.

A preliminary `SELECT` without unique enforcement is insufficient.

## **10.11 C# uncertain-commit handling**

Conceptual application implementation:

```csharp
public enum PaymentOutcome
{
    Committed,
    Rejected,
    PendingResolution
}

public sealed record PaymentRequest(
    string OperationId,
    long SourceAccountId,
    long TargetAccountId,
    long AmountUnits
);
```

```csharp
public async Task<PaymentOutcome> SubmitAsync(
    PaymentRequest request,
    CancellationToken cancellationToken)
{
    try
    {
        return await PostAtomicallyAsync(
            request,
            cancellationToken
        );
    }
    catch (CommitOutcomeUnknownException)
    {
        var existing = await FindOperationOnPrimaryAsync(
            request.OperationId,
            cancellationToken
        );

        if (existing is not null)
        {
            VerifyMatchingPayload(existing, request);

            return existing.Outcome;
        }

        return PaymentOutcome.PendingResolution;
    }
}
```

This is application-level pseudocode. The custom exception and database operations require provider-specific implementation.

A missing operation on a newly promoted asynchronous replica does not prove that the original payment never committed.

The transaction may have been acknowledged on the old primary but lost during failover.

That situation requires the approved financial reconciliation and recovery procedure.

## **10.12 Read-your-writes consistency**

Consider:

```plaintext
1. Payment committed on primary.
2. Application returns success.
3. User immediately requests account balance.
4. Read request reaches a lagging secondary.
5. User sees the previous balance.
```

Possible solutions include routing critical post-write reads to the primary, waiting for a verified replication position, using appropriate remote-apply semantics or returning an explicit pending-freshness state.

For core financial operations, replica read scaling should not silently weaken required consistency.

# **11. Failure-domain design, N+1 capacity and cascading failures**

## **11.1 Three-zone reference architecture**

Vendor-neutral reference topology. The data and coordination layers may use different numbers of nodes and different replication policies.

The design distributes application routing, database copies and coordination across independent zones where supported.

However, regional identity, DNS, networking, administrative access and control-plane dependencies may remain common failure domains.

## **11.2 N+1 capacity for scalable read workloads**

For \\(N\\) interchangeable read-serving nodes, each with capacity \\(C\\), target utilization \\(u\\), and tolerance of \\(F\\) node failures:

\\[ C\_{\text{surviving}}=(N-F)Cu \\]

To support peak demand \\(D\\):

\\[ N\ge \left\lceil\frac{D}{Cu}\right\rceil+F \\]

Example:

```plaintext
Peak read demand:       12,000 QPS
Measured node capacity:  6,000 QPS
Target utilization:         75%
Failures tolerated:          1
```

\\[ N= \left\lceil\frac{12000}{6000(0.75)}\right\rceil+1 \\]

\\[ N=4 \\]

Four read-serving nodes are required under the simplified model.

## **11.3 N+1 for single-primary write workloads**

Single-primary write capacity is different.

Adding standby replicas does not necessarily increase write capacity.

Every eligible failover target must independently support the required write workload.

\\[ C\_{\text{candidate}} \ge \frac{D\_{\text{peak}}}{u} \\]

For 8,000 peak TPS and 70% target utilization:

\\[ C\_{\text{candidate}} \ge \frac{8000}{0.7} \\]

\\[ C\_{\text{candidate}}\ge11429\text{ TPS} \\]

A standby sized for only 4,000 TPS may be suitable for some DR policies but is not a full-capacity HA replacement for this workload.

## **11.4 Failover capacity overhead**

The promoted primary may face additional work:

| Workload                    | Reason                                   |
| --------------------------- | ---------------------------------------- |
| Recovery replay             | Apply outstanding log records            |
| Cache warming               | Rebuild useful buffer contents           |
| Connection establishment    | Applications reconnect                   |
| Retry processing            | Previously interrupted operations resume |
| Replication reconfiguration | Establish new topology                   |
| Reconciliation              | Validate transaction outcomes            |
| Background maintenance      | Resume interrupted work                  |

Suppose the normal primary uses 65% CPU at peak.

During failover, additional overhead consumes another 25 percentage points.

\\[ U\_{\text{failover}}=65\\%+25\\%=90\\% \\]

The system may technically have sufficient capacity while experiencing severe queueing and tail-latency degradation.

## **11.5 Cascading failure mechanism**

\#chatgpt-mermaid-\_r_84s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_84s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_84s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_84s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_84s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_84s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_84s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_84s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_84s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_84s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_84s\_ p{margin:0;}#chatgpt-mermaid-\_r_84s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_84s\_ .label text,#chatgpt-mermaid-\_r_84s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ .node rect,#chatgpt-mermaid-\_r_84s\_ .node circle,#chatgpt-mermaid-\_r_84s\_ .node ellipse,#chatgpt-mermaid-\_r_84s\_ .node polygon,#chatgpt-mermaid-\_r_84s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .rough-node .label text,#chatgpt-mermaid-\_r_84s\_ .node .label text,#chatgpt-mermaid-\_r_84s\_ .image-shape .label,#chatgpt-mermaid-\_r_84s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_84s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .rough-node .label,#chatgpt-mermaid-\_r_84s\_ .node .label,#chatgpt-mermaid-\_r_84s\_ .image-shape .label,#chatgpt-mermaid-\_r_84s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_84s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_84s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_84s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_84s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_84s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_84s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_84s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_84s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_84s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_84s\_ .icon-shape,#chatgpt-mermaid-\_r_84s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_84s\_ .icon-shape p,#chatgpt-mermaid-\_r_84s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_84s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_84s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_84s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_84s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_84s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_84s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_84s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_84s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_84s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_84s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_84s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_84s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_84s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_84s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .node rect,#chatgpt-mermaid-\_r_84s\_ .node circle,#chatgpt-mermaid-\_r_84s\_ .node ellipse,#chatgpt-mermaid-\_r_84s\_ .node polygon,#chatgpt-mermaid-\_r_84s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_84s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_84s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_84s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_84s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_84s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary failsStandby promotedCold cache and recoveryworkLatency increasesConnection pools saturateRequest timeoutsRetries increaseCPU and I/O saturation

Controls include admission control, bounded retry budgets, jitter, circuit breakers, prioritized critical workloads, load shedding for nonessential queries and sufficient failover capacity.

## **11.6 Backpressure versus retries**

Retries are useful when a failure is temporary and additional attempts have a reasonable probability of success.

Backpressure is necessary when the database cannot process additional demand.

A simple retry amplification model:

\\[ \lambda\_{\text{effective}} = \lambda\_{\text{original}}(1+\bar r) \\]

For 5,000 original requests per second and an average of 0.6 retries per request:

\\[ \lambda\_{\text{effective}}=8000 \\]

The database sees 60% more attempted workload.

This additional demand may exceed the replacement primary's capacity.

## **11.7 Common failure-domain inventory**

| Dependency              | Potential correlated failure                   | Control                                          |
| ----------------------- | ---------------------------------------------- | ------------------------------------------------ |
| Availability zone       | Multiple colocated nodes lost                  | Zone distribution                                |
| Shared storage          | Multiple instances lose access                 | Independent or resilient storage                 |
| DNS                     | All clients fail to resolve endpoint           | Resilient DNS and tested recovery                |
| Identity                | All database logins fail                       | Resilient identity and approved emergency access |
| Certificate authority   | TLS connectivity failure                       | Managed certificate lifecycle                    |
| DCS                     | Leadership cannot be established               | Independent quorum placement                     |
| Network proxy           | Database inaccessible despite healthy replicas | Redundant routing                                |
| Deployment pipeline     | Defective change affects all replicas          | Staged deployment                                |
| Administrative identity | Broad accidental or malicious modification     | Separation of duties                             |
| Backup repository       | Recovery copies unavailable                    | Independent protected backup storage             |

## **11.8 Failure-mode capacity matrix**

| Scenario                 | Write capacity                            | Read capacity                 | Recovery implication            |
| ------------------------ | ----------------------------------------- | ----------------------------- | ------------------------------- |
| Normal operation         | Primary capacity                          | Primary and eligible replicas | Normal                          |
| One read replica lost    | Usually unchanged                         | Reduced                       | Read workload redistribution    |
| Primary lost             | Replacement capacity                      | Potentially reduced           | Recovery and reconnect overhead |
| Zone lost                | Surviving primary or promotion            | Reduced                       | Shared dependency evaluation    |
| Coordination quorum lost | May stop or degrade according to policy   | Architecture-dependent        | Leadership recovery             |
| Synchronous replica lost | May block or continue according to policy | Reduced                       | Durability trade-off            |
| Regional loss            | DR target capacity                        | DR topology-dependent         | Disaster recovery               |

Every scenario should have an explicit expected behavior and acceptance criteria.

# **12. Build from scratch — BankDBRE v0.2 HA simulation**

## **12.1 Implementation objective**

In Lesson 33, BankDBRE v0.1 established service-level objectives, recovery targets, risk ownership and operational measurement.

In this lesson, v0.2 introduces an executable high-availability policy simulator.

The simulator demonstrates:

- Majority quorum evaluation.
- Single-primary write ownership.
- Leadership epochs.
- Fencing requirements.
- Synchronous acknowledgment requirements.
- Asynchronous acknowledged-transaction loss.
- Failover candidate eligibility.
- Duplicate operation identity handling.
- Quorum availability mathematics.

It is deliberately not another database storage engine. MiniDB remains our Phase 02 database-engine project.

## **12.2 Download the implementation**

**bankdbre_v02.zip**

Python HA policy simulator and eight automated regression tests

&#x20;8 of 8 tests passed

Individual source files: ha_model.py · test_ha_model.py.

## **12.3 Implementation architecture**

\#chatgpt-mermaid-\_r_85e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_85e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_85e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_85e\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_85e\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_85e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_85e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_85e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_85e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_85e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_85e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_85e\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_85e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_85e\_ p{margin:0;}#chatgpt-mermaid-\_r_85e\_ g.classGroup text{fill:rgb(31, 78, 148);stroke:none;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:10px;}#chatgpt-mermaid-\_r_85e\_ g.classGroup text .title{font-weight:bolder;}#chatgpt-mermaid-\_r_85e\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_85e\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_85e\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .nodeLabel,#chatgpt-mermaid-\_r_85e\_ .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .noteLabel .nodeLabel,#chatgpt-mermaid-\_r_85e\_ .noteLabel .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_85e\_ .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .labelBkg{background:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_85e\_ .edgeLabel .label span{background:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_85e\_ .classTitle{font-weight:bolder;}#chatgpt-mermaid-\_r_85e\_ .node rect,#chatgpt-mermaid-\_r_85e\_ .node circle,#chatgpt-mermaid-\_r_85e\_ .node ellipse,#chatgpt-mermaid-\_r_85e\_ .node polygon,#chatgpt-mermaid-\_r_85e\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ .divider{stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ g.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_85e\_ g.classGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_85e\_ g.classGroup line{stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ .classLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_85e\_ .classLabel .label{fill:rgb(31, 78, 148);font-size:10px;}#chatgpt-mermaid-\_r_85e\_ .relation{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_85e\_ .dashed-line{stroke-dasharray:3;}#chatgpt-mermaid-\_r_85e\_ .dotted-line{stroke-dasharray:1 2;}#chatgpt-mermaid-\_r_85e\_ [id$="-compositionStart"],#chatgpt-mermaid-\_r_85e\_ .composition{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-compositionEnd"],#chatgpt-mermaid-\_r_85e\_ .composition{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_85e\_ .dependency{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-dependencyEnd"],#chatgpt-mermaid-\_r_85e\_ .dependency{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-extensionStart"],#chatgpt-mermaid-\_r_85e\_ .extension{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-extensionEnd"],#chatgpt-mermaid-\_r_85e\_ .extension{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-aggregationStart"],#chatgpt-mermaid-\_r_85e\_ .aggregation{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-aggregationEnd"],#chatgpt-mermaid-\_r_85e\_ .aggregation{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-lollipopStart"],#chatgpt-mermaid-\_r_85e\_ .lollipop{fill:rgb(9, 23, 44)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ [id$="-lollipopEnd"],#chatgpt-mermaid-\_r_85e\_ .lollipop{fill:rgb(9, 23, 44)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_85e\_ .edgeTerminals{font-size:11px;line-height:initial;}#chatgpt-mermaid-\_r_85e\_ .classTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_85e\_ .edgeLabel[data-look="neo"]{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_85e\_ .edgeLabel[data-look="neo"] p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_85e\_ .edgeLabel[data-look="neo"] rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_85e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_85e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_85e\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_85e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_85e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_85e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_85e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_85e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_85e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_85e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Clusternodesvotersleaderepochacknowledgedquorum()commit()promote()missing()ReplicanameonlinelogUnavailableRuntimeError13

The simulator maintains an authoritative cluster object containing the current leader, epoch and modeled acknowledged history.

This centralized authority makes it suitable for testing HA policy invariants without implementing a complete consensus protocol.

## **12.4 Core implementation**

`ha_model.py`:

```python
from dataclasses import dataclass, field
from math import comb


class Unavailable(RuntimeError):
    pass


@dataclass
class Replica:
    name: str
    online: bool = True

    log: list[str] = field(
        default_factory=list
    )


class Cluster:

    def __init__(self):

        self.nodes = {
            n: Replica(n)
            for n in ("A", "B", "C")
        }

        self.voters = set(self.nodes)

        self.leader = "A"

        self.epoch = 1

        self.acknowledged = []

    def quorum(self, visible):

        return (
            len(self.voters & set(visible))
            >= len(self.voters) // 2 + 1
        )
```

The quorum method evaluates the caller-supplied set of visible voters.

In a real system, the voting state must be established by a distributed protocol rather than trusted caller input.

## **12.5 Commit implementation**

```python
def commit(
    self,
    node,
    epoch,
    payment,
    visible,
    remote_acks=1,
):

    visible = set(visible)

    if remote_acks not in (0, 1, 2):
        raise ValueError("invalid ack count")

    if (
        node != self.leader
        or epoch != self.epoch
        or not self.quorum(visible)
    ):
        raise Unavailable(
            "write authority absent"
        )

    p = self.nodes[node]

    if not p.online or node not in visible:
        raise Unavailable(
            "primary unavailable"
        )

    if payment in p.log:
        return

    peers = [
        r
        for n, r in self.nodes.items()

        if n != node
        and n in visible
        and r.online
        and r.log == p.log
    ]

    if len(peers) < remote_acks:
        raise Unavailable(
            "durability policy unsatisfied"
        )

    p.log.append(payment)

    for r in peers[:remote_acks]:
        r.log.append(payment)

    self.acknowledged.append(payment)
```

The model separates two commit conditions:

\\[ CommitAllowed = WriteAuthority \land DurabilityPolicySatisfied \\]

The write authority check requires the correct leader, current epoch and visible quorum.

The durability check requires enough eligible, up-to-date replicas.

In this simplified model, appending to a replica's in-memory log represents successful durable persistence. No actual disk flush occurs.

## **12.6 Promotion implementation**

```python
def promote(
    self,
    node,
    visible,
    fenced,
    allow_loss=False,
):

    if (
        not self.quorum(visible)
        or not fenced
        or node not in visible
        or not self.nodes[node].online
    ):
        raise Unavailable(
            "unsafe promotion"
        )

    if (
        not allow_loss
        and self.nodes[node].log
            != self.acknowledged
    ):
        raise Unavailable(
            "acknowledged history missing"
        )

    self.epoch += 1

    self.leader = node
```

Promotion requires:

\\[ PromoteAllowed = Quorum \land CandidateAvailable \land OldPrimaryFenced \land HistoryEligible \\]

The simulator uses an authoritative acknowledged-history list as a test oracle.

A real database cluster cannot assume that such a globally available list exists. It must establish safe history using its replication and coordination protocols.

## **12.7 Quorum probability implementation**

```python
def quorum_availability(n, p):

    if n < 1 or not 0 <= p <= 1:
        raise ValueError("invalid inputs")

    return sum(
        comb(n, k)
        * p**k
        * (1 - p)**(n - k)

        for k in range(
            n // 2 + 1,
            n + 1
        )
    )
```

Example:

```python
print(quorum_availability(3, 0.99))
```

Expected mathematical result:

```plaintext
0.999702
```

## **12.8 Interactive HA policy simulation**

### **BankDBRE HA policy simulator**

Assume A has acknowledged payment P1001. In synchronous mode, B also contains the payment; in asynchronous mode, it has not yet received it.Replication mode

SynchronousAsynchronous

Failure scenario

Primary A fails

Primary A isolated from B and C

Two voting members fail

Standby B fails; A survives

Old primary fencing established

Explicitly authorize potentially lossy promotion

## **Safe promotion permitted**

New primary **B**

New leadership epoch **2**

Missing acknowledged payments **0**

Illustrative policy visualization, not a live database cluster or execution of the downloaded Python module.

## **12.9 Regression tests**

The package includes the following eight deterministic tests.

**Synchronous failover**

Acknowledged payment survives primary loss.

Passed

**Minority write rejection**

A one-voter partition cannot accept a write.

Passed

**Fencing enforcement**

Promotion fails when fencing is absent.

Passed

**Stale epoch rejection**

The former primary cannot write with its old epoch.

Passed

**Asynchronous data loss**

Safe promotion rejects a stale candidate; explicitly lossy promotion exposes the missing payment.

Passed

**Strict durability**

A commit fails when required replica acknowledgments are unavailable.

Passed

**Operation identity**

A repeated payment identifier does not append a second record.

Passed

**Quorum mathematics**

Three-voter availability calculation matches the expected value.

Passed

Actual execution result:

```plaintext
Ran 8 tests in 0.001s

OK
```

All eight tests were executed successfully in the Python environment used for this lesson.

The elapsed time is a unit-test execution measurement, not a database failover benchmark.

## **12.10 Run locally**

```bash
unzip bankdbre_v02.zip -d bankdbre_v02

cd bankdbre_v02

python3 -m unittest -v
```

No third-party Python dependencies are required.

## **12.11 Example synchronous failover**

```python
from ha_model import Cluster

cluster = Cluster()

cluster.commit(
    node="A",
    epoch=1,
    payment="P1001",
    visible={"A", "B", "C"},
    remote_acks=1,
)

cluster.nodes["A"].online = False

cluster.promote(
    node="B",
    visible={"B", "C"},
    fenced=True,
)

print(cluster.leader)

print(cluster.epoch)

print(cluster.missing())
```

Expected output:

```plaintext
B
2
set()
```

The acknowledged payment remains present on the promoted node.

## **12.12 Example asynchronous data loss**

```python
from ha_model import Cluster, Unavailable

cluster = Cluster()

cluster.commit(
    node="A",
    epoch=1,
    payment="P1001",
    visible={"A", "B", "C"},
    remote_acks=0,
)

cluster.nodes["A"].online = False

try:

    cluster.promote(
        node="B",
        visible={"B", "C"},
        fenced=True,
    )

except Unavailable as exc:

    print(exc)
```

Expected output:

```plaintext
acknowledged history missing
```

The simulator correctly rejects promotion under the default zero-loss policy.

An explicitly lossy promotion demonstrates the alternative:

```python
cluster.promote(
    node="B",
    visible={"B", "C"},
    fenced=True,
    allow_loss=True,
)

print(cluster.missing())
```

Expected output:

```plaintext
{'P1001'}
```

This is a laboratory illustration of data-loss authorization, not a recommended automatic banking failover policy.

## **12.13 Implementation limitations**

The model does not implement actual network communication, persistent WAL, distributed elections, real fencing, clock-based leases, heartbeat scheduling, concurrent transactions, replica catch-up, transaction replay or a financial ledger.

The quorum input and fencing flag are supplied by the caller. The acknowledged-history list acts as an omniscient test oracle. Duplicate identifiers are treated as identical without checking payloads.

After an explicitly lossy promotion, the historical acknowledgment list remains unchanged for loss reporting. The simulator does not implement reconciliation of the divergent histories or a safe return to ordinary operation.

These are intentional simplifications for studying policy behavior, not production HA guarantees.

# **13. Enterprise banking high-availability scenarios**

## **13.1 Scenario A — Core banking primary failure**

Proposed architecture:

\#chatgpt-mermaid-\_r_88v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_88v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_88v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_88v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_88v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_88v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_88v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_88v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_88v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_88v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_88v\_ p{margin:0;}#chatgpt-mermaid-\_r_88v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_88v\_ .label text,#chatgpt-mermaid-\_r_88v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ .node rect,#chatgpt-mermaid-\_r_88v\_ .node circle,#chatgpt-mermaid-\_r_88v\_ .node ellipse,#chatgpt-mermaid-\_r_88v\_ .node polygon,#chatgpt-mermaid-\_r_88v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .rough-node .label text,#chatgpt-mermaid-\_r_88v\_ .node .label text,#chatgpt-mermaid-\_r_88v\_ .image-shape .label,#chatgpt-mermaid-\_r_88v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_88v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .rough-node .label,#chatgpt-mermaid-\_r_88v\_ .node .label,#chatgpt-mermaid-\_r_88v\_ .image-shape .label,#chatgpt-mermaid-\_r_88v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_88v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_88v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_88v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_88v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_88v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_88v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_88v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_88v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_88v\_ .icon-shape,#chatgpt-mermaid-\_r_88v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_88v\_ .icon-shape p,#chatgpt-mermaid-\_r_88v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_88v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_88v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_88v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_88v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_88v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_88v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_88v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_88v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_88v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_88v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_88v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_88v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_88v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_88v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .node rect,#chatgpt-mermaid-\_r_88v\_ .node circle,#chatgpt-mermaid-\_r_88v\_ .node ellipse,#chatgpt-mermaid-\_r_88v\_ .node polygon,#chatgpt-mermaid-\_r_88v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_88v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_88v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_88v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_88v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment APIRedundant routingPrimary ledger - Zone AHA standby - Zone BDR replica - Region BIndependent coordinationProtected backup archiveBusiness SLI monitoringSynchronousAsynchronous

Illustrative requirements inherited from BankDBRE v0.1:

| Requirement                    | Target              |
| ------------------------------ | ------------------- |
| Payment availability           | 99.99% over 30 days |
| Local failure RPO              | 0                   |
| Local failure RTO              | 5 minutes           |
| Regional failure RPO           | 60 seconds          |
| Regional failure RTO           | 30 minutes          |
| Duplicate acknowledged posting | Forbidden           |
| Unbalanced ledger              | Forbidden           |

These are proposed capstone targets, not measured service guarantees.

## **13.2 Incident timeline**

Suppose the primary becomes unavailable at 10:00.

| Relative time | Event                                   |
| ------------- | --------------------------------------- |
| 0 sec         | Primary failure                         |
| 10 sec        | Failure suspected                       |
| 13 sec        | Coordination authority established      |
| 18 sec        | Fencing confirmed                       |
| 38 sec        | Required recovery completed             |
| 42 sec        | New primary available                   |
| 50 sec        | Application routing restored            |
| 60 sec        | Payment and ledger validation completed |

Actual RTO in this hypothetical scenario:

\\[ RTO\_{\text{actual}}=60\text{ seconds} \\]

The five-minute recovery target is satisfied.

RPO cannot be established from the timing alone. Acknowledged payment identities must be reconciled against recovered data.

## **13.3 Error-budget impact**

Suppose the payment service normally processes 2,000 eligible operations per second.

A complete 60-second interruption produces:

\\[ N\_{\text{bad}}=2000\times60=120000 \\]

At constant traffic over 30 days:

\\[ N\_{\text{total}}= 2000\times30\times86400 \\]

\\[ N\_{\text{total}}=5,184,000,000 \\]

For a 99.99% SLO:

\\[ N\_{\text{budget}}=518400 \\]

Budget consumption:

\\[ \frac{120000}{518400}\approx23.15\\% \\]

One minute of complete outage consumes approximately 23% of the monthly error budget under this workload model.

Meeting RTO does not necessarily mean meeting the monthly SLO.

## **13.4 Scenario B — Synchronous standby unavailable**

Consider a two-data-copy architecture where the primary remains healthy but its synchronous standby becomes unavailable.

Two policies are possible.

| Policy                          | Benefit                                        | Risk                                    |
| ------------------------------- | ---------------------------------------------- | --------------------------------------- |
| Continue locally durable writes | Preserve immediate write availability          | Reduced protection against primary loss |
| Require remote durability       | Preserve configured remote durability boundary | Writes may become unavailable           |

For the BankDBRE core ledger, the proposed policy is to require the approved durability level for critical financial writes.

Other services, such as noncritical analytics ingestion, may accept different trade-offs.

The decision should be based on business impact, failure probability, available redundancy and approved risk appetite.

## **13.5 Scenario C — Stale balance read**

Suppose a customer has SGD 1,000.

A payment of SGD 300 commits on the primary.

The secondary is 15 seconds behind.

| Database  | Visible balance |
| --------- | --------------- |
| Primary   | SGD 700         |
| Secondary | SGD 1,000       |

If the application uses the stale secondary balance to authorize a second payment, the authorization decision may be incorrect.

Balance display and payment authorization should have explicitly different consistency contracts where appropriate.

The actual debit transaction must enforce the available-funds constraint against authoritative transactional state.

## **13.6 Scenario D — Regional DR with missing acknowledged payments**

Suppose an asynchronous DR replica contains payment IDs 1 through 999,950.

The original primary acknowledged IDs 1 through 1,000,000.

\\[ N\_{\text{missing}}=1000000-999950 \\]

\\[ N\_{\text{missing}}=50 \\]

If those 50 payments total SGD 2 million, a small time-based RPO gap can still represent significant financial exposure.

Recovery must reconcile against independent evidence such as payment gateway records, settlement instructions, external network acknowledgments and protected operational journals.

A database replication position is not a complete financial recovery report.

## **13.7 Scenario E — Planned maintenance**

A planned switchover can reduce the business impact of database patching.

A proposed maintenance workflow:

\#chatgpt-mermaid-\_r_896\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_896\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_896\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_896\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_896\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_896\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_896\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_896\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_896\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_896\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_896\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_896\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_896\_ p{margin:0;}#chatgpt-mermaid-\_r_896\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_896\_ .label text,#chatgpt-mermaid-\_r_896\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ .node rect,#chatgpt-mermaid-\_r_896\_ .node circle,#chatgpt-mermaid-\_r_896\_ .node ellipse,#chatgpt-mermaid-\_r_896\_ .node polygon,#chatgpt-mermaid-\_r_896\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .rough-node .label text,#chatgpt-mermaid-\_r_896\_ .node .label text,#chatgpt-mermaid-\_r_896\_ .image-shape .label,#chatgpt-mermaid-\_r_896\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_896\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .rough-node .label,#chatgpt-mermaid-\_r_896\_ .node .label,#chatgpt-mermaid-\_r_896\_ .image-shape .label,#chatgpt-mermaid-\_r_896\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_896\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_896\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_896\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_896\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_896\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_896\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_896\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_896\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_896\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_896\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_896\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_896\_ .icon-shape,#chatgpt-mermaid-\_r_896\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_896\_ .icon-shape p,#chatgpt-mermaid-\_r_896\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_896\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_896\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_896\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_896\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_896\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_896\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_896\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_896\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_896\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_896\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_896\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_896\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_896\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_896\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_896\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_896\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_896\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .node rect,#chatgpt-mermaid-\_r_896\_ .node circle,#chatgpt-mermaid-\_r_896\_ .node ellipse,#chatgpt-mermaid-\_r_896\_ .node polygon,#chatgpt-mermaid-\_r_896\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_896\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_896\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_896\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_896\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_896\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Approved maintenancewindowVerify standbysynchronizationValidate capacity and backupevidenceDrain critical transactionsPlanned switchoverValidate payment servicePatch former primaryRejoin as standbyValidate redundancyComplete maintenance

The former primary does not need to become primary again immediately.

Unnecessary failback introduces an additional service transition and additional operational risk.

# **14. Practical engineering laboratories**

The following laboratories are intended for disposable, isolated environments. Do not execute failover, network partition or database shutdown experiments against production banking systems.

The Python tests in Section 12 have been executed. The live database laboratories below are reproducible experimental designs, not completed experiments.

## **Laboratory 01 — Establish the HA baseline**

For each database engine, capture:

| Measurement         | SQL Server        | PostgreSQL                  | MySQL                      |
| ------------------- | ----------------- | --------------------------- | -------------------------- |
| Current primary     | AG role           | Recovery state / Patroni    | Group member role          |
| Replica membership  | AG DMVs           | Patroni / replication views | Group membership           |
| Replication mode    | Availability mode | Sync state                  | Group configuration        |
| Durable progress    | Hardened LSN      | Flush LSN                   | GTID and replication state |
| Replay progress     | Redone LSN        | Replay LSN                  | Applier progress           |
| Coordination health | WSFC quorum       | DCS health                  | Group membership           |
| Routing endpoint    | AG listener       | Proxy / service endpoint    | MySQL Router               |
| Backup readiness    | Backup inventory  | Backup repository           | Backup repository          |

Use the diagnostic queries from Sections 6–8.

Record the engine version, topology, timestamp and effective configuration.

## **Laboratory 02 — Establish a portable HA transaction fixture**

Create a dedicated synthetic table:

```sql
CREATE TABLE ha_probe_transactions (
    operation_id VARCHAR(64) NOT NULL PRIMARY KEY,

    sequence_no BIGINT NOT NULL UNIQUE,

    payload_hash CHAR(64) NOT NULL,

    created_at_utc VARCHAR(40) NOT NULL
);
```

Insert a synthetic transaction:

```sql
INSERT INTO ha_probe_transactions (
    operation_id,
    sequence_no,
    payload_hash,
    created_at_utc
)
VALUES (
    'HA-LAB-000001',
    1,
    'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa',
    '2026-01-01T00:00:00Z'
);
```

The string timestamp is intentional for this portable fixture. A production schema should use appropriate engine-specific temporal data types.

The test harness should independently record successful commit acknowledgments.

## **Laboratory 03 — Planned SQL Server AG failover**

Prerequisites:

- An isolated two-replica or three-replica AG.
- An eligible synchronized target.
- Healthy WSFC coordination.
- An operational AG listener.
- A continuous synthetic transaction workload.

Inspect synchronization:

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    synchronization_state_desc,
    synchronization_health_desc,
    log_send_queue_size,
    redo_queue_size
FROM sys.dm_hadr_database_replica_states;
```

On the eligible target secondary:

```sql
ALTER AVAILABILITY GROUP [BankingAG]
FAILOVER;
```

Observe:

| Measurement                                   | Record actual result |
| --------------------------------------------- | -------------------- |
| Last successful transaction before transition | Timestamp            |
| New primary role established                  | Timestamp            |
| First successful connection                   | Timestamp            |
| First successful transaction                  | Timestamp            |
| Sustained service restoration                 | Timestamp            |
| Missing acknowledged transactions             | Count                |
| Duplicate operations                          | Count                |
| P99 latency during transition                 | Duration             |

Expected behavior for an eligible planned no-data-loss failover is preservation of the required committed history.

Do not report zero RPO until the acknowledgment records have been compared.

## **Laboratory 04 — PostgreSQL Patroni switchover**

Inspect the cluster:

```bash
patronictl -c patroni.yml list
```

Inspect dynamic configuration:

```bash
patronictl -c patroni.yml show-config
```

Execute a controlled switchover:

```bash
patronictl -c patroni.yml switchover banking-pg
```

After completion:

```bash
patronictl -c patroni.yml list

patronictl -c patroni.yml history
```

Verify the database role through the application endpoint:

```sql
SELECT
    pg_is_in_recovery(),
    current_database(),
    inet_server_addr();
```

Expected result for the write endpoint:

```plaintext
pg_is_in_recovery = false
```

Also validate transaction continuity, timeline changes and the former primary's rejoin state.

## **Laboratory 05 — MySQL InnoDB Cluster primary change**

Inspect cluster health:

```javascript
cluster.status({extended: 1});
```

Record current primary:

```sql
SELECT
    MEMBER_HOST,
    MEMBER_ROLE,
    MEMBER_STATE
FROM performance_schema.replication_group_members;
```

Execute the approved planned transition:

```javascript
cluster.setPrimaryInstance(
    'mysql2.example.internal:3306'
);
```

Reconnect through MySQL Router and inspect:

```sql
SELECT
    @@hostname,
    @@server_uuid,
    @@read_only,
    @@super_read_only;
```

Compare the recovered synthetic transaction identities against the independent acknowledgment journal.

## **Laboratory 06 — Controlled network partition**

This laboratory requires isolated database infrastructure and an approved network-fault injection mechanism.

Use a disposable three-member topology.

Observe whether the minority primary stops accepting writes within the architecture's safety requirements.

The acceptance criterion is not simply that B becomes primary.

The acceptance criterion is that B cannot establish conflicting write ownership while A continues accepting unauthorized writes.

| Observation           | Required evidence                                              |
| --------------------- | -------------------------------------------------------------- |
| Old primary role      | Demoted, fenced or otherwise prevented from conflicting writes |
| Majority leadership   | Valid according to the cluster protocol                        |
| New primary history   | Eligible under recovery policy                                 |
| Application routing   | Directed only to the authorized writer                         |
| Partition healing     | No uncontrolled divergent writes                               |
| Former primary rejoin | Correct history reconciliation                                 |

Do not bypass quorum or fencing to make the laboratory appear successful.

## **Laboratory 07 — Synchronous standby failure**

Configure the isolated database according to the desired strict or availability-oriented synchronization policy.

Run a continuous synthetic commit workload.

Interrupt the standby's availability and record:

```plaintext
Commit latency
Commit success rate
Replication state
Remote durability state
Primary availability
Log retention growth
```

Compare observed behavior against the approved policy.

For PostgreSQL, compare strict synchronous mode with a policy that permits relaxation.

For SQL Server, investigate actual synchronous-secondary state and supported minimum synchronized-secondary commit settings.

For MySQL, distinguish Group Replication behavior from semisynchronous timeout fallback.

The goal is to verify effective runtime durability, not simply configuration labels.

## **Laboratory 08 — Measure actual RPO**

Maintain an independent acknowledgment journal:

```json
{
  "operation_id": "HA-LAB-000001",
  "sequence_no": 1,
  "acknowledged_at": "2026-01-01T00:00:00Z",
  "payload_hash": "..."
}
```

Following recovery, query:

```sql
SELECT
    operation_id,
    sequence_no,
    payload_hash
FROM ha_probe_transactions
ORDER BY sequence_no;
```

Use Python to compare identities:

```python
def compare_recovery(
    acknowledged,
    recovered,
):

    ack_ids = set(acknowledged)

    recovered_ids = set(recovered)

    return {
        "acknowledged": len(ack_ids),

        "recovered": len(recovered_ids),

        "missing_acknowledged": sorted(
            ack_ids - recovered_ids
        ),

        "recovered_without_ack": sorted(
            recovered_ids - ack_ids
        ),
    }
```

A transaction recovered without a recorded acknowledgment is not automatically incorrect. The database may have committed successfully while the acknowledgment response was lost.

Such transactions require outcome resolution.

For complete validation, compare payload hashes and transaction effects as well as operation identities.

## **Laboratory 09 — Measure actual RTO**

Use a monotonic clock in the test harness:

```python
from time import monotonic

failure_started = monotonic()

# Execute approved laboratory failure.
# Wait for verified service restoration.

service_validated = monotonic()

actual_rto_seconds = (
    service_validated
    - failure_started
)

print(actual_rto_seconds)
```

For cross-machine event correlation, also record synchronized UTC timestamps and their uncertainty.

Do not stop the recovery timer merely because a TCP connection succeeds.

Define restoration as a sustained period of successful business-representative transactions with acceptable latency and verified data correctness.

## **Laboratory 10 — Replication backlog and catch-up**

Generate a controlled write workload.

Measure:

\\[ g=\text{primary log generation rate} \\]

\\[ r=\text{replica processing rate} \\]

\\[ B=\text{replication backlog} \\]

Compare measured catch-up duration with:

\\[ T=\frac{B}{r-g} \\]

Record why actual recovery differs from the model.

Possible reasons include storage contention, transaction size, parallel apply efficiency, checkpoint activity, workload variation and flow control.

## **Laboratory 11 — Connection recovery benchmark**

Run the same synthetic workload under several connection policies.

| Experiment | Connection strategy                           |
| ---------- | --------------------------------------------- |
| A          | Direct connection to original primary         |
| B          | HA endpoint with ordinary reconnect           |
| C          | HA endpoint with bounded exponential backoff  |
| D          | HA endpoint with jitter and admission control |

Measure connection attempts, connection failures, successful transactions, P95/P99 latency, time to sustained recovery and duplicate operation identities.

Expected engineering finding: a stable endpoint and bounded retry policy should improve recovery behavior compared with a hardcoded primary address.

The actual improvement must be measured.

## **Laboratory 12 — Execute BankDBRE v0.2**

Run the supplied package:

```bash
python3 -m unittest -v
```

Extend the simulation with the following future capabilities:

| Extension                           | Purpose                                         |
| ----------------------------------- | ----------------------------------------------- |
| Explicit network connectivity graph | Model asymmetric partitions                     |
| Simulated clock                     | Measure modeled detection and recovery duration |
| Lease expiration                    | Investigate stale leadership                    |
| Durable replica log                 | Separate memory from persistence                |
| Replica catch-up                    | Model send, flush and replay progress           |
| Witness-only nodes                  | Separate voting and data replication            |
| Payload-aware idempotency           | Reject reused identifiers with conflicting data |
| Fault injection                     | Explore failures between protocol stages        |

These are proposed enhancements and are not implemented in the current package.

# **15. Production readiness and architecture decisions**

## **15.1 Cross-platform HA decision matrix**

| Requirement                      | SQL Server                         | PostgreSQL                      | MySQL                               |
| -------------------------------- | ---------------------------------- | ------------------------------- | ----------------------------------- |
| Single-primary HA                | Availability Group                 | Patroni + streaming replication | InnoDB Cluster                      |
| Instance-level shared-storage HA | FCI                                | External architecture           | External architecture               |
| Coordination                     | WSFC or supported platform cluster | DCS + Patroni                   | Group Replication                   |
| Synchronous durability           | AG synchronous commit policy       | Synchronous standby policy      | Group/consistency/durability policy |
| Client routing                   | AG listener                        | Proxy or multi-host driver      | MySQL Router                        |
| Replication progress             | LSN and AG DMVs                    | WAL LSN positions               | GTID sets and applier state         |
| Read scaling                     | Readable secondaries               | Hot standby/read replicas       | Secondary routing                   |
| Regional DR                      | Asynchronous AG                    | Remote streaming standby        | Async replication/ClusterSet        |
| Former-primary recovery          | Resume or re-seed as appropriate   | Rewind or rebuild               | Distributed recovery/rejoin         |
| Managed Azure alternative        | Azure SQL/MI                       | Flexible Server                 | Flexible Server                     |

## **15.2 Architecture selection principles**

The choice of HA architecture should be driven by required failure coverage rather than feature count.

| Requirement                                    | Architectural implication                   |
| ---------------------------------------------- | ------------------------------------------- |
| Zero acknowledged data loss for a host failure | Required remote durability                  |
| Protection against zone failure                | Independent cross-zone data copies          |
| Exclusive financial write ownership            | Quorum and fencing                          |
| Fast application recovery                      | Stable endpoint and tested reconnect        |
| Read-your-writes behavior                      | Primary routing or verified synchronization |
| Regional disaster protection                   | Independent regional recovery architecture  |
| Recovery from accidental deletion              | Independent backups and PITR                |
| Peak-load failover                             | Full-capacity eligible standby              |
| Low operational overhead                       | Consider managed HA                         |
| Deep instance-level compatibility              | Evaluate FCI, AG or Managed Instance        |

## **15.3 HA failure-mode and effects analysis**

| Failure mode             | Potential effect              | Detection                 | Primary control                 |
| ------------------------ | ----------------------------- | ------------------------- | ------------------------------- |
| Primary process crash    | Write interruption            | Health checks             | Automatic eligible failover     |
| Standby storage failure  | Reduced durability            | Replica health            | Independent replacement replica |
| Network partition        | Split brain risk              | Coordination failure      | Quorum and fencing              |
| DCS quorum loss          | Leadership unavailable        | DCS monitoring            | Independent voter placement     |
| Replication lag          | Stale reads or recovery gap   | LSN/GTID monitoring       | Lag policy and capacity         |
| Routing failure          | Database inaccessible         | Synthetic probes          | Redundant routing               |
| Stale connection pools   | Persistent application errors | Connection metrics        | Reconnect policy                |
| Cold standby             | Post-failover overload        | Latency and saturation    | Failure-mode capacity testing   |
| Retry storm              | Cascading failure             | Attempt-rate metrics      | Backpressure and retry budget   |
| Unsafe failback          | Divergent history             | History validation        | Rejoin or rebuild procedure     |
| False-positive detection | Unnecessary failover          | Incident correlation      | Detector tuning                 |
| Correlated zone failure  | Multiple members unavailable  | Infrastructure monitoring | Failure-domain separation       |

## **15.4 Architecture Decision Record**

### **ADR-DBRE-002 — Single-primary, failure-domain-aware high availability**

| Field                | Decision                                                                  |
| -------------------- | ------------------------------------------------------------------------- |
| Status               | Proposed for BankDBRE v0.2                                                |
| Context              | Core financial writes require exclusive ownership and approved durability |
| Write architecture   | Single primary                                                            |
| Local replication    | Synchronous durability where required                                     |
| Coordination         | Supported quorum-based cluster mechanism                                  |
| Fencing              | Mandatory before conflicting write ownership can arise                    |
| Automatic failover   | Eligible candidates within approved loss boundary                         |
| Forced failover      | Explicit authorization and reconciliation                                 |
| Regional replication | Separate DR design                                                        |
| Read scaling         | Only where consistency requirements permit                                |
| Routing              | Stable, redundant, role-aware endpoints                                   |
| Retry semantics      | Bounded, idempotent, outcome-aware                                        |
| Capacity             | Full critical workload on surviving topology                              |
| Failback             | Rejoin first, optional planned switchover later                           |
| Validation           | Measured RPO, RTO and financial invariants                                |

### **Alternatives considered**

| Alternative                     | Reason not selected as default                        |
| ------------------------------- | ----------------------------------------------------- |
| Single database without standby | Extended recovery exposure                            |
| Asynchronous-only local HA      | Potential acknowledged transaction loss               |
| Multi-primary ledger            | More complex conflict and financial consistency model |
| Shared-storage-only HA          | May not provide independent data-copy protection      |
| Automatic lossy promotion       | Uncontrolled financial recovery risk                  |
| Manual-only local failover      | Potentially excessive recovery duration               |

### **Consequences**

The proposed architecture prioritizes financial correctness and controlled write ownership.

It introduces additional infrastructure cost, replication latency, operational complexity and the possibility of intentionally unavailable writes when required safety conditions cannot be satisfied.

## **15.5 Production HA readiness checklist**

**BankDBRE HA readiness**

0 / 25

**Architecture**

Failure domains and common dependencies documented.

Data replicas and coordination voters identified separately.

Every failover target has sufficient critical workload capacity.

Shared infrastructure dependencies evaluated.

**Durability and ownership**

Commit acknowledgment semantics verified.

Synchronous replica loss behavior tested.

Candidate eligibility policy approved.

Fencing mechanism validated.

Forced failover requires appropriate authorization.

**Application integration**

Stable write endpoint configured.

Read-only routing satisfies consistency requirements.

Connection pool recovery tested.

Retries are bounded and jittered.

Uncertain commits use durable operation identities.

**Recovery validation**

Planned switchover tested.

Unplanned primary failure tested.

Network partition behavior validated.

Acknowledged transactions reconciled after recovery.

Actual RPO and RTO recorded.

Former primary rejoin procedure tested.

**Operations**

Replication and quorum monitoring configured.

Failover runbooks and incident ownership established.

Backup and restore capabilities remain independent of HA.

HA configuration is version-controlled.

Recovery exercises produce auditable evidence.

Engineering readiness checklist. It is not a knowledge assessment or a production certification.

## **15.6 BankDBRE v0.2 implementation status**

| Capability                            | Status                           |
| ------------------------------------- | -------------------------------- |
| HA architecture principles            | Documented                       |
| Failure-domain reference design       | Proposed                         |
| Quorum mathematics                    | Implemented and tested           |
| Leadership epoch validation           | Implemented and tested           |
| Fencing policy check                  | Implemented and tested           |
| Synchronous acknowledgment model      | Implemented and tested           |
| Asynchronous data-loss model          | Implemented and tested           |
| Operation identity deduplication      | Simplified implementation tested |
| SQL Server configuration              | Illustrative examples            |
| PostgreSQL Patroni configuration      | Illustrative examples            |
| MySQL InnoDB Cluster configuration    | Illustrative examples            |
| Azure HA deployment                   | Architectural proposal           |
| Actual database failover measurements | Pending                          |
| Distributed consensus implementation  | Not implemented                  |
| Production financial reconciliation   | Not implemented                  |

The downloadable package is a standalone v0.2 HA simulation module. It does not bundle the previous v0.1 project files or provision an actual database cluster.

# **16. References, engineering summary and next lesson**

## **16.1 Official documentation**

### **SQL Server and WSFC**

| Reference                                                                                                                                                                                           | Subject                             |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server?utm_source=chatgpt.com)                  | AG architecture                     |
| [Availability modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups?utm_source=chatgpt.com)                     | Synchronous and asynchronous commit |
| [Failover Cluster Instances](https://learn.microsoft.com/en-us/sql/sql-server/failover-clusters/windows/always-on-failover-cluster-instances-sql-server?utm_source=chatgpt.com)                     | Instance-level HA                   |
| [AG listeners and client connectivity](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/listeners-client-connectivity-application-failover?utm_source=chatgpt.com) | Application reconnection            |
| [Windows Failover Clustering](https://learn.microsoft.com/en-us/windows-server/failover-clustering/?utm_source=chatgpt.com)                                                                         | Cluster architecture                |

### **PostgreSQL and Patroni**

| Reference                                                                                                              | Subject                      |
| ---------------------------------------------------------------------------------------------------------------------- | ---------------------------- |
| [PostgreSQL 18 high availability](https://www.postgresql.org/docs/18/high-availability.html?utm_source=chatgpt.com)    | Replication and HA           |
| [Warm standby and streaming replication](https://www.postgresql.org/docs/18/warm-standby.html?utm_source=chatgpt.com)  | Physical replication         |
| [Replication configuration](https://www.postgresql.org/docs/18/runtime-config-replication.html?utm_source=chatgpt.com) | Synchronous standby settings |
| [pg_rewind](https://www.postgresql.org/docs/18/app-pgrewind.html?utm_source=chatgpt.com)                               | Former-primary recovery      |
| [PostgreSQL source code](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                  | Engine internals             |
| [Patroni documentation](https://patroni.readthedocs.io/en/latest/?utm_source=chatgpt.com)                              | HA orchestration             |
| [Patroni source code](https://github.com/patroni/patroni?utm_source=chatgpt.com)                                       | HA control loop              |
| [etcd documentation](https://etcd.io/docs/?utm_source=chatgpt.com)                                                     | Distributed coordination     |

### **MySQL**

| Reference                                                                                                             | Subject                |
| --------------------------------------------------------------------------------------------------------------------- | ---------------------- |
| [MySQL 8.4 Group Replication](https://dev.mysql.com/doc/refman/8.4/en/group-replication.html?utm_source=chatgpt.com)  | Group coordination     |
| [MySQL InnoDB Cluster](https://dev.mysql.com/doc/mysql-shell/8.4/en/mysql-innodb-cluster.html?utm_source=chatgpt.com) | Cluster administration |
| [MySQL Router](https://dev.mysql.com/doc/mysql-router/8.4/en/?utm_source=chatgpt.com)                                 | Connection routing     |
| [GTID replication](https://dev.mysql.com/doc/refman/8.4/en/replication-gtids.html?utm_source=chatgpt.com)             | Transaction identity   |
| [MySQL source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                     | Replication internals  |

### **Azure**

| Reference                                                                                                                                                             | Subject                     |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- |
| [Azure SQL Database high availability](https://learn.microsoft.com/en-us/azure/azure-sql/database/high-availability-sla-local-zone-redundancy?utm_source=chatgpt.com) | Managed HA                  |
| [Azure SQL Managed Instance documentation](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/?utm_source=chatgpt.com)                                | Managed instance resilience |
| [Azure PostgreSQL Flexible Server](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/?utm_source=chatgpt.com)                                        | Managed PostgreSQL          |
| [Azure MySQL Flexible Server](https://learn.microsoft.com/en-us/azure/mysql/flexible-server/?utm_source=chatgpt.com)                                                  | Managed MySQL               |
| [Azure Well-Architected Reliability](https://learn.microsoft.com/en-us/azure/well-architected/reliability/?utm_source=chatgpt.com)                                    | Reliability architecture    |

## **16.2 Foundational distributed-systems literature**

| Resource                                                                                                                             | Engineering relevance                   |
| ------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------- |
| *Designing Data-Intensive Applications* — Martin Kleppmann                                                                           | Replication, partitions and consistency |
| *Database Reliability Engineering* — Laine Campbell and Charity Majors                                                               | Operational database resilience         |
| [In Search of an Understandable Consensus Algorithm](https://raft.github.io/raft.pdf?utm_source=chatgpt.com) — Ongaro and Ousterhout | Raft consensus                          |
| *Unreliable Failure Detectors for Reliable Distributed Systems* — Chandra and Toueg                                                  | Failure detection theory                |
| *Impossibility of Distributed Consensus with One Faulty Process* — Fischer, Lynch and Paterson                                       | Consensus limitations                   |
| *The Phi Accrual Failure Detector* — Hayashibara et al.                                                                              | Adaptive failure suspicion              |

## **16.3 Essential mathematical formulas**

| Concept                                | Formula                                         |
| -------------------------------------- | ----------------------------------------------- |
| Majority quorum                        | \\(Q=\lfloor N/2\rfloor+1\\)                    |
| Voting failures tolerated              | \\(F=N-Q\\)                                     |
| Minimum quorum intersection            | \\(2Q-N\\)                                      |
| Quorum availability                    | \\(\sum\_{k=Q}^{N}\binom Nk p^k(1-p)^{N-k}\\)   |
| Approximate heartbeat detection        | \\(T_d\approx kh\\)                             |
| Independent consecutive heartbeat loss | \\(p^k\\)                                       |
| Phi suspicion                          | \\(\phi=-\log\_{10}(1-F(t))\\)                  |
| Lease expiration                       | \\(t\_{\text{grant}}+TTL\\)                     |
| Remote quorum latency                  | \\(T\_{(k)}\\)                                  |
| Replication catch-up                   | \\(T=B/(r-g)\\)                                 |
| Surviving read capacity                | \\((N-F)Cu\\)                                   |
| Required interchangeable nodes         | \\(\lceil D/(Cu)\rceil+F\\)                     |
| Retry-amplified demand                 | \\(\lambda(1+\bar r)\\)                         |
| Actual recovery time                   | \\(T\_{\text{validated}}-T\_{\text{failure}}\\) |

These models are useful for engineering reasoning but require validation against real workload behavior and protocol guarantees.

## **16.4 Complete HA mental model**

## **16.5 Critical engineering conclusions**

| Concept               | What to retain                                              |
| --------------------- | ----------------------------------------------------------- |
| Replication           | Maintains additional transaction history                    |
| Quorum                | Establishes distributed coordination authority              |
| Fencing               | Prevents obsolete owners from performing conflicting writes |
| Synchronous commit    | Must be qualified by acknowledgment semantics               |
| Failover              | Controlled transfer of service ownership                    |
| Switchover            | Planned ownership transfer                                  |
| Failback              | Reconciliation and optional return to preferred topology    |
| RPO                   | Verified recoverable transaction history                    |
| RTO                   | End-to-end validated service restoration                    |
| Routing               | Connects clients to the correct database role               |
| Idempotency           | Prevents duplicate effects during safe retries              |
| N+1 capacity          | Maintains workload capacity after specified failures        |
| Failure domains       | Determine correlated failure exposure                       |
| Financial correctness | Must survive infrastructure transitions                     |

The most important principle of this lesson is:

**A database failover is successful only when the replacement primary has safe write authority, the required committed transaction history, sufficient capacity and validated application connectivity.**

Promoting a replica is not, by itself, proof of successful recovery.

## **16.6 Verification and limitations**

The eight Python HA simulator tests were actually executed and passed.

The mathematical scenarios, replication latency charts, failover timelines and banking recovery examples are illustrative rather than production measurements.

I selected a single-primary architecture and strict durability-oriented policy as the proposed BankDBRE baseline. These are engineering design decisions for the educational capstone, not approved requirements from an actual financial institution.

The SQL, Patroni, MySQL Shell and Azure examples have not been deployed or tested against live clusters. The documentation links and version-specific configuration details have not been independently live-verified during this lesson.

# **Learning progress**

Master curriculum coverage

# **34 / 104 lessons**

# **32.7%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

2/12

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

2 phases covered · Phase 03 in progress · 70 lessons remaining. Curriculum coverage does not imply completion of every practical laboratory.

## **Phase 03 — Capstone progression**

| Version | Capability                               | Status  |
| ------- | ---------------------------------------- | ------- |
| v0.1    | Reliability baseline and SLO engineering | Covered |
| v0.2    | HA architecture and policy simulation    | Current |
| v0.3    | Backup and restore automation            | Next    |
| v0.4    | Disaster recovery orchestration          | Pending |
| v0.5    | Replication engineering                  | Pending |
| v0.6    | Production maintenance automation        | Pending |
| v0.7    | Capacity forecasting                     | Pending |
| v0.8    | Unified observability                    | Pending |
| v0.9    | Incident response automation             | Pending |
| v0.10   | Fault injection                          | Pending |
| v0.11   | Zero-downtime migration                  | Pending |
| v1.0    | Integrated enterprise DBRE platform      | Pending |

# **Next lesson — Lesson 35**

## **Backup & Restore Engineering**

High availability protects against specified infrastructure failures. It does not inherently protect against accidental deletion, widespread corruption, ransomware or the need to reconstruct historical database state.

Lesson 35 will establish the independent recovery layer of BankDBRE.

BankDBRE v0.3 — Automated backup and restore validation

### **Reusable lesson prompt**

Start Lesson 35 — Backup & Restore Engineering. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB backup and restore architecture, physical versus logical backups, full, differential, incremental and transaction log backups, backup chains, LSN and WAL continuity, recovery models, point-in-time recovery, crash-consistent versus application-consistent snapshots, online backup internals, copy-on-write snapshots, backup manifests, checksums, compression, encryption, backup throughput, parallel backup and restore, SQL Server BACKUP and RESTORE, tail-log backups, pg_basebackup, pgBackRest, Barman, WAL archiving, pg_verifybackup, MySQL Shell dump utilities, physical backup tooling, binary log recovery, Azure managed database backups, PITR and long-term retention, immutable backups, ransomware resilience, 3-2-1-1-0 backup strategy, retention policies, backup capacity mathematics, RPO and RTO measurement, automated restore validation, financial reconciliation, backup observability, failure scenarios, production runbooks, Python backup orchestration, controlled recovery laboratories, enterprise banking scenarios, architecture decision records and BankDBRE v0.2 to v0.3 implementation. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 35&#x20;
