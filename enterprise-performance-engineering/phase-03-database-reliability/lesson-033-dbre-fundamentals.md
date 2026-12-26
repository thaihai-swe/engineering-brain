# **Lesson 33 — Database Reliability Engineering Fundamentals**

**Phase 03 — Database Reliability Engineering (DBRE)**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Attribute         | Details                                          |
| ----------------- | ------------------------------------------------ |
| Lesson            | 33 of 104                                        |
| Phase             | 03 of 08                                         |
| Phase lesson      | 01 of 12                                         |
| Difficulty        | Senior / Principal Engineer                      |
| Reference engines | SQL Server, PostgreSQL, MySQL InnoDB             |
| Cloud platform    | Microsoft Azure                                  |
| Implementation    | SQL, Python, C#/.NET, infrastructure as code     |
| Business domain   | Enterprise banking and payment processing        |
| Capstone          | Enterprise Banking Database Reliability Platform |
| Learning standard | 16-section engineering standard                  |

In Phase 01, we learned how to analyze and optimize database performance.

In Phase 02, we investigated how databases work internally and built MiniDB through multiple implementation milestones.

In Phase 03, we shift our engineering perspective from **building database engines to operating reliable database systems in production**.

A database can have an excellent optimizer, efficient indexes, fast execution plans and sophisticated transaction processing, yet still be unsuitable for enterprise production if it cannot recover from failures, protect committed data or maintain predictable service levels.

The central engineering question of this phase is:

> How do we design, operate, monitor and continuously improve database systems so that they deliver measurable reliability under normal operation, peak workloads, infrastructure failures, human errors and disasters?

## **Phase 03 learning roadmap**

33

Database Reliability Engineering Fundamentals

Current

34

Database High Availability Architecture

35

Backup & Restore Engineering

36

Disaster Recovery Engineering

37

Database Replication Internals

38

Advanced Production Maintenance

39

Database Capacity Planning

40

Database Observability Engineering

41

Database Incident Response

42

Database Chaos Engineering

43

Zero-Downtime Database Migration

44

Enterprise DBRE Capstone

# **1. Fundamental theory of database reliability engineering**

## **1.1 What is Database Reliability Engineering?**

Database Reliability Engineering is an engineering discipline that applies software engineering, systems engineering, database internals, automation and reliability principles to the operation of data platforms.

Its objective is not simply to keep a database server running.

Its objective is to ensure that the database consistently provides the service required by its consumers.

That includes:

- Availability of database operations.
- Durability of acknowledged transactions.
- Transactional and financial correctness.
- Predictable query and transaction latency.
- Recoverability following failures.
- Sufficient capacity for current and future demand.
- Safe deployment and schema evolution.
- Security and operational accountability.
- Reduction of repetitive manual operations.

## **1.2 The database reliability model**

A reliable database must satisfy several properties simultaneously.

| Property        | Fundamental question                                            |
| --------------- | --------------------------------------------------------------- |
| Availability    | Can consumers perform required operations?                      |
| Durability      | Will acknowledged committed data survive the defined failures?  |
| Consistency     | Are database and business invariants preserved?                 |
| Recoverability  | Can we restore a usable and correct state?                      |
| Performance     | Can operations complete within acceptable latency?              |
| Scalability     | Can the system handle increasing demand?                        |
| Maintainability | Can we change the system safely?                                |
| Observability   | Can we understand its operational state?                        |
| Security        | Is data protected against unauthorized access and modification? |

A database that is available but returns incorrect balances is not reliable.

A database that preserves all data but requires three days to recover may also be unsuitable for a critical payment platform.

## **1.3 Reliability versus availability**

Availability describes whether a service is usable when required.

Reliability, in the broader engineering sense, describes its ability to perform the required function correctly under specified conditions.

Consider three banking database incidents.

| Incident                                                    | Available?          | Reliable?                                |
| ----------------------------------------------------------- | ------------------- | ---------------------------------------- |
| Database accepts payments but duplicates ledger entries     | Yes                 | No                                       |
| Database rejects all payments for ten minutes               | No                  | No during incident                       |
| Primary fails, standby takes over, committed data preserved | Briefly interrupted | Potentially meets reliability objectives |

Availability is a dimension of reliability, not a substitute for it.

## **1.4 Reliability versus resilience**

Resilience is the ability to withstand disruption, adapt and recover.

\#chatgpt-mermaid-\_r_6i0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6i0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6i0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6i0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6i0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6i0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6i0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6i0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6i0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6i0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6i0\_ p{margin:0;}#chatgpt-mermaid-\_r_6i0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6i0\_ .label text,#chatgpt-mermaid-\_r_6i0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ .node rect,#chatgpt-mermaid-\_r_6i0\_ .node circle,#chatgpt-mermaid-\_r_6i0\_ .node ellipse,#chatgpt-mermaid-\_r_6i0\_ .node polygon,#chatgpt-mermaid-\_r_6i0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .rough-node .label text,#chatgpt-mermaid-\_r_6i0\_ .node .label text,#chatgpt-mermaid-\_r_6i0\_ .image-shape .label,#chatgpt-mermaid-\_r_6i0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6i0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .rough-node .label,#chatgpt-mermaid-\_r_6i0\_ .node .label,#chatgpt-mermaid-\_r_6i0\_ .image-shape .label,#chatgpt-mermaid-\_r_6i0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6i0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6i0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6i0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6i0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6i0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6i0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6i0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6i0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6i0\_ .icon-shape,#chatgpt-mermaid-\_r_6i0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6i0\_ .icon-shape p,#chatgpt-mermaid-\_r_6i0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6i0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6i0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6i0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6i0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6i0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6i0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6i0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6i0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6i0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6i0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6i0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6i0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6i0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6i0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .node rect,#chatgpt-mermaid-\_r_6i0\_ .node circle,#chatgpt-mermaid-\_r_6i0\_ .node ellipse,#chatgpt-mermaid-\_r_6i0\_ .node polygon,#chatgpt-mermaid-\_r_6i0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6i0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6i0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6i0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6i0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Normal operationFailureDetectionContainmentRecoveryValidationImproved operation

A resilient database architecture assumes failures will occur.

It incorporates failure detection, redundancy, recovery procedures, workload protection and continuous improvement.

## **1.5 DBRE versus DBA versus SRE**

| Responsibility          | Traditional DBA | DBRE                    | SRE              |
| ----------------------- | --------------- | ----------------------- | ---------------- |
| Database administration | Core            | Core or shared          | Sometimes        |
| Query optimization      | Core            | Core                    | Supporting       |
| Backup and recovery     | Core            | Automated and validated | Shared           |
| Database internals      | Important       | Deep expertise          | Varies           |
| Infrastructure as code  | Varies          | Core                    | Core             |
| SLO engineering         | Varies          | Database-focused        | Service-focused  |
| Error budgets           | Varies          | Core                    | Core             |
| Incident response       | Core            | Core                    | Core             |
| Software engineering    | Varies          | Core                    | Core             |
| Capacity forecasting    | Core            | Core                    | Core             |
| Automation              | Important       | Fundamental             | Fundamental      |
| Application reliability | Supporting      | Data-layer focus        | End-to-end focus |

These roles overlap substantially. The distinction is an operating model, not a rigid job-title hierarchy.

A modern DBA can perform DBRE responsibilities, and a DBRE team may be part of a broader SRE or platform engineering organization.

## **1.6 The DBRE engineering loop**

\#chatgpt-mermaid-\_r_6i1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6i1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6i1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6i1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6i1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6i1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6i1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6i1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6i1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6i1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6i1\_ p{margin:0;}#chatgpt-mermaid-\_r_6i1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6i1\_ .label text,#chatgpt-mermaid-\_r_6i1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ .node rect,#chatgpt-mermaid-\_r_6i1\_ .node circle,#chatgpt-mermaid-\_r_6i1\_ .node ellipse,#chatgpt-mermaid-\_r_6i1\_ .node polygon,#chatgpt-mermaid-\_r_6i1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .rough-node .label text,#chatgpt-mermaid-\_r_6i1\_ .node .label text,#chatgpt-mermaid-\_r_6i1\_ .image-shape .label,#chatgpt-mermaid-\_r_6i1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6i1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .rough-node .label,#chatgpt-mermaid-\_r_6i1\_ .node .label,#chatgpt-mermaid-\_r_6i1\_ .image-shape .label,#chatgpt-mermaid-\_r_6i1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6i1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6i1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6i1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6i1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6i1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6i1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6i1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6i1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6i1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6i1\_ .icon-shape,#chatgpt-mermaid-\_r_6i1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6i1\_ .icon-shape p,#chatgpt-mermaid-\_r_6i1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6i1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6i1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6i1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6i1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6i1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6i1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6i1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6i1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6i1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6i1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6i1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .node rect,#chatgpt-mermaid-\_r_6i1\_ .node circle,#chatgpt-mermaid-\_r_6i1\_ .node ellipse,#chatgpt-mermaid-\_r_6i1\_ .node polygon,#chatgpt-mermaid-\_r_6i1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6i1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6i1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6i1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6i1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6i1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define business reliabilityrequirementsEstablish SLIs and SLOsDesign reliability architectureAutomate deployment andoperationsObserve production behaviorDetect and respond toincidentsAnalyze failure mechanismsImplement engineeringimprovements

Reliability is not a one-time architecture deliverable. It is a continuous engineering process.

# **2. Mathematical foundations of reliability**

## **2.1 Availability**

For a time-based availability measurement:

\\[ A=\frac{T\_{\text{available}}}{T\_{\text{observed}}} \\]

Alternatively:

\\[ A=1-\frac{T\_{\text{unavailable}}}{T\_{\text{observed}}} \\]

Suppose a database is observed for 30 days.

\\[ T\_{\text{observed}}=30\times24\times60=43200 \\]

If it is unavailable for 20 minutes:

\\[ A=1-\frac{20}{43200} \\]

\\[ A=99.9537\\% \\]

This meets a 99.9% time-based objective but fails a 99.99% objective.

## **2.2 Availability nines**

| Availability | Downtime per 30 days | Downtime per 365 days |
| ------------ | -------------------- | --------------------- |
| 99%          | 7 h 12 min           | 3 d 15 h 36 min       |
| 99.5%        | 3 h 36 min           | 1 d 19 h 48 min       |
| 99.9%        | 43 min 12 sec        | 8 h 45 min 36 sec     |
| 99.95%       | 21 min 36 sec        | 4 h 22 min 48 sec     |
| 99.99%       | 4 min 19.2 sec       | 52 min 33.6 sec       |
| 99.999%      | 25.92 sec            | 5 min 15.36 sec       |
| 99.9999%     | 2.592 sec            | 31.536 sec            |

Each additional nine reduces the allowable downtime by a factor of ten.

The engineering complexity and cost of achieving it do not necessarily increase linearly.

### **Availability and downtime budget calculator**

Availability objective

99%

99.9%

99.95%

99.99%

99.999%

Measurement period

7 days30 days90 days365 days

Allowed downtime

# **4.32 min**

Unavailability budget

# **0.01000%**

Time-based model assuming continuous service requirements throughout the measurement period.

## **2.3 Mean time between failures — MTBF**

For a repairable system, using operating time between failures:

\\[ MTBF=\frac{\text{Total operating time}}{\text{Number of failures}} \\]

Suppose a database operates for 8,760 hours, excluding downtime, and experiences four failures.

\\[ MTBF=\frac{8760}{4}=2190\text{ hours} \\]

MTBF describes an average, not a guarantee that the next failure will occur after 2,190 hours.

## **2.4 Mean time to recovery — MTTR**

\\[ MTTR= \frac{\sum\_{i=1}^{n}T\_{\text{recovery},i}}{n} \\]

Suppose four incidents require:

| Incident               | Recovery duration |
| ---------------------- | ----------------- |
| Network failure        | 5 min             |
| Primary database crash | 8 min             |
| Deployment regression  | 12 min            |
| Storage failure        | 35 min            |

\\[ MTTR=\frac{5+8+12+35}{4}=15\text{ minutes} \\]

MTTR terminology varies between organizations. It can mean time to repair, restore, recover or resolve. A reliability policy must define its exact start and end boundaries.

## **2.5 Availability from MTBF and MTTR**

Under a simplified alternating uptime/downtime model:

\\[ A=\frac{MTBF}{MTBF+MTTR} \\]

Suppose:

\\[ MTBF=1000\text{ hours} \\]

\\[ MTTR=1\text{ hour} \\]

Then:

\\[ A=\frac{1000}{1001}=99.9001\\% \\]

Reducing MTTR to six minutes:

\\[ A=\frac{1000}{1000+0.1} \\]

\\[ A=99.9900\\% \\]

This illustrates an important principle: reducing recovery time can improve availability dramatically even when failure frequency remains unchanged.

### **MTBF and MTTR reliability model**

Mean operating time between failures**1,000 h**

Mean recovery duration**60 min**

Modeled availability

# **99.90010%**

Expected annual downtime

# **8.75 h**

## **2.6 Incident recovery decomposition**

Total service interruption can be decomposed as:

\\[ T\_{\text{outage}}= T\_{\text{detect}} + T\_{\text{diagnose}} + T\_{\text{decide}} + T\_{\text{mitigate}} + T\_{\text{validate}} \\]

For example:

Detection

2 min

Diagnosis

8 min

Decision

5 min

Mitigation

10 min

Validation

5 min

Total outage **30 minutes**

An automated failover mechanism may reduce mitigation time, but poor monitoring and unclear incident ownership can still dominate the total outage.

## **2.7 Failure rate and reliability function**

Under a constant failure-rate exponential model:

\\[ R(t)=e^{-\lambda t} \\]

Where:

\\[ \lambda=\frac{1}{MTBF} \\]

If MTBF is 1,000 hours:

\\[ R(24)=e^{-24/1000} \approx97.63\\% \\]

This represents the modeled probability of surviving 24 hours without a failure, not the probability that the service is available at a random instant.

0%30%60%90%120%0500100015002000

The exponential model assumes a constant hazard rate. Real infrastructure failures may be correlated, age-dependent, workload-dependent or triggered by operational changes.

## **2.8 Serial dependency reliability**

Suppose a payment request requires four components to be available:

| Component                 | Availability |
| ------------------------- | ------------ |
| API gateway               | 99.99%       |
| Payment service           | 99.99%       |
| Database                  | 99.99%       |
| Required identity service | 99.99%       |

Under an independence assumption:

\\[ A\_{\text{system}}=\prod\_{i=1}^{4}A_i \\]

\\[ A\_{\text{system}}=0.9999^4 \\]

\\[ A\_{\text{system}}\approx99.960006\\% \\]

A collection of four-nines components does not automatically produce a four-nines business service.

## **2.9 Parallel redundancy**

For two independent components, either of which can serve the complete workload:

\\[ A\_{\text{parallel}}= 1-(1-A_1)(1-A_2) \\]

If both have 99.9% availability:

\\[ A\_{\text{parallel}}= 1-(0.001)^2 \\]

\\[ A\_{\text{parallel}}=99.9999\\% \\]

However, this idealized calculation excludes failover delay, shared dependencies, replication correctness, capacity limitations and correlated failures.

For databases, having two servers does not necessarily mean either server can safely accept writes.

## **2.10 Common-cause failures**

Consider two replicas sharing the same storage system.

\#chatgpt-mermaid-\_r_6k3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6k3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6k3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6k3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6k3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6k3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6k3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6k3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6k3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6k3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6k3\_ p{margin:0;}#chatgpt-mermaid-\_r_6k3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6k3\_ .label text,#chatgpt-mermaid-\_r_6k3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ .node rect,#chatgpt-mermaid-\_r_6k3\_ .node circle,#chatgpt-mermaid-\_r_6k3\_ .node ellipse,#chatgpt-mermaid-\_r_6k3\_ .node polygon,#chatgpt-mermaid-\_r_6k3\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .rough-node .label text,#chatgpt-mermaid-\_r_6k3\_ .node .label text,#chatgpt-mermaid-\_r_6k3\_ .image-shape .label,#chatgpt-mermaid-\_r_6k3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6k3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .rough-node .label,#chatgpt-mermaid-\_r_6k3\_ .node .label,#chatgpt-mermaid-\_r_6k3\_ .image-shape .label,#chatgpt-mermaid-\_r_6k3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6k3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6k3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6k3\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6k3\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6k3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6k3\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6k3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6k3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6k3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6k3\_ .icon-shape,#chatgpt-mermaid-\_r_6k3\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6k3\_ .icon-shape p,#chatgpt-mermaid-\_r_6k3\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6k3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6k3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6k3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6k3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6k3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6k3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6k3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6k3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6k3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6k3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6k3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6k3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6k3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6k3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6k3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .node rect,#chatgpt-mermaid-\_r_6k3\_ .node circle,#chatgpt-mermaid-\_r_6k3\_ .node ellipse,#chatgpt-mermaid-\_r_6k3\_ .node polygon,#chatgpt-mermaid-\_r_6k3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6k3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6k3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6k3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6k3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6k3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationDatabase ADatabase BShared storage

If the shared storage fails, both database instances may become unavailable.

Under a simplified model with common-cause unavailability \\(q_c\\) and independent conditional replica unavailability \\(q_i\\):

\\[ Q\_{\text{system}} = q_c+(1-q_c)q_i^2 \\]

Suppose:

\\[ q_c=0.0001 \\]

\\[ q_i=0.001 \\]

Then:

\\[ Q\_{\text{system}}=0.0001009999 \\]

\\[ A\_{\text{system}}\approx99.9899\\% \\]

The common dependency dominates the availability result.

This is why failure-domain independence is fundamental to reliability architecture.

# **3. Service-level engineering: SLI, SLO, SLA and error budgets**

## **3.1 The service-level hierarchy**

## **3.2 Service-level indicator — SLI**

An SLI is a quantitative measurement of service behavior.

A request-based availability SLI is:

\\[ SLI\_{\text{availability}} = \frac{\text{Good eligible requests}} {\text{Total eligible requests}} \\]

A latency SLI is:

\\[ SLI\_{\text{latency}} = \frac{\text{Eligible requests within latency threshold}} {\text{Total eligible requests}} \\]

A database service can expose multiple SLIs.

| SLI                     | Example measurement                                |
| ----------------------- | -------------------------------------------------- |
| Connection availability | Successful connection attempts / eligible attempts |
| Read availability       | Successful reads / eligible reads                  |
| Write availability      | Successful writes / eligible writes                |
| Transaction latency     | Transactions completed within 100 ms               |
| Data freshness          | Reads satisfying maximum permitted staleness       |
| Replication health      | Time within acceptable replication lag             |
| Recovery readiness      | Successful validated recovery exercises            |
| Financial correctness   | Transactions satisfying ledger invariants          |

The strongest SLIs measure behavior experienced by service consumers.

CPU utilization, buffer hit ratio and disk latency are valuable diagnostic metrics, but they are not automatically service-level indicators.

## **3.3 Good-event classification**

Suppose a payment API receives 1,000,000 requests.

| Outcome                              | Count   |
| ------------------------------------ | ------- |
| Successful payments                  | 980,000 |
| Correct insufficient-funds rejection | 19,500  |
| Database timeout                     | 300     |
| Unexpected database exception        | 150     |
| Duplicate posting defect             | 50      |

A valid business rejection is not necessarily a reliability failure.

If correct insufficient-funds responses count as good service behavior:

\\[ N\_{\text{good}}=980000+19500 \\]

\\[ SLI=\frac{999500}{1000000}=99.95\\% \\]

The duplicate posting defect is a bad event even if the API returned HTTP 200.

This demonstrates why HTTP status codes alone are insufficient for measuring financial service reliability.

A financial correctness defect may also require immediate escalation regardless of the remaining availability error budget.

## **3.4 Service-level objective — SLO**

An SLO defines the desired value of an SLI over a measurement window.

Example proposed objectives:

| Service capability  | Illustrative SLO                    | Window          |
| ------------------- | ----------------------------------- | --------------- |
| Payment posting     | 99.99% good operations              | Rolling 30 days |
| Balance inquiry     | 99.95% good operations              | Rolling 30 days |
| Payment latency     | 99% within 150 ms                   | Rolling 30 days |
| Reporting freshness | 99.9% within 60 seconds             | Rolling 30 days |
| Recovery exercises  | 100% meet approved recovery targets | Quarterly       |

These are educational design targets, not actual banking regulatory requirements.

The business, architecture, risk and operations teams must approve production objectives.

## **3.5 Service-level agreement — SLA**

An SLA is a formal agreement defining service commitments, measurement rules, exclusions and consequences.

An internal SLO might be more demanding than an external SLA.

```plaintext
External contractual SLA: 99.9%
Internal engineering SLO: 99.95%
Operational design target: 99.99%
```

The difference creates operational margin.

Cloud-provider database SLAs are also not equivalent to application-level SLOs.

A managed database may satisfy its infrastructure SLA while an application experiences failures caused by inefficient queries, exhausted connection pools, incorrect credentials or transaction contention.

## **3.6 Error budgets**

For an availability SLO \\(S\\):

\\[ B\_{\text{error}}=1-S \\]

For 99.99%:

\\[ B\_{\text{error}}=0.0001 \\]

At 10 million eligible operations:

\\[ N\_{\text{allowed failures}} = 10000000\times0.0001 \\]

\\[ N\_{\text{allowed failures}}=1000 \\]

Suppose 600 bad operations have occurred.

\\[ B\_{\text{consumed}}=\frac{600}{1000}=60\\% \\]

\\[ B\_{\text{remaining}}=40\\% \\]

### **Database service error-budget calculator**

Availability SLO

99.9%99.95%99.99%99.999%

Eligible operations**10,000,000**

Bad operations**600**

Observed SLI

# **99.99400%**

Allowed bad operations

# **1,000**

Budget consumed

# **60.0%**

Remaining budget

# **400**

## **3.7 Error-budget burn rate**

Burn rate measures how quickly the permitted error budget is being consumed.

\\[ BR= \frac{\text{Observed bad-event fraction}} {1-SLO} \\]

For a 99.99% SLO and observed error rate of 0.1%:

\\[ BR=\frac{0.001}{0.0001}=10 \\]

The system is consuming its error budget ten times faster than the sustainable average rate.

Under constant traffic and error rate, a 30-day budget would be exhausted in:

\\[ T\_{\text{exhaustion}}=\frac{30}{10}=3\text{ days} \\]

For request-based SLOs, the actual exhaustion time also depends on traffic volume.

## **3.8 Multi-window burn-rate alerting**

Short windows detect rapid changes but can be noisy. Long windows are stable but may detect serious incidents too slowly.

A multi-window alert requires both a long-window and a short-window threshold to be exceeded.

| Severity | Long window | Short window | Burn rate | Approximate budget consumption over long window |
| -------- | ----------- | ------------ | --------- | ----------------------------------------------- |
| Page     | 1 hour      | 5 minutes    | 14.4×     | 2%                                              |
| Page     | 6 hours     | 30 minutes   | 6×        | 5%                                              |
| Ticket   | 24 hours    | 2 hours      | 3×        | 10%                                             |
| Ticket   | 72 hours    | 6 hours      | 1×        | 10%                                             |

These thresholds are common SRE starting points for a 30-day window, assuming approximately constant request volume.

They should be adapted to workload patterns, operational severity and low-traffic behavior.

## **3.9 Error-budget governance**

| Budget condition              | Example operational policy                              |
| ----------------------------- | ------------------------------------------------------- |
| Healthy                       | Normal approved deployment cadence                      |
| Rapid burn                    | Investigate immediately                                 |
| Near exhaustion               | Restrict high-risk changes                              |
| Exhausted                     | Prioritize reliability remediation                      |
| Financial integrity violation | Contain and escalate regardless of budget               |
| Security incident             | Apply security incident procedures regardless of budget |

An error budget is not permission to lose acknowledged financial transactions.

Availability trade-offs and financial correctness requirements must be governed separately.

# **4. Recoverability, RPO, RTO and data durability**

## **4.1 Recovery point objective — RPO**

RPO specifies the maximum acceptable loss of data, usually expressed as a time interval relative to a disruption.

Suppose a disaster occurs at 10:00 and the latest recoverable state is 09:55.

The actual recovery-point gap is five minutes.

If the approved RPO is one minute, the recovery fails its objective.

## **4.2 Recovery time objective — RTO**

RTO specifies the target duration within which a service must be restored following a defined disruption.

The restoration boundary must be explicit.

For a payment platform, starting a database process is not sufficient. Recovery may require application connectivity, transaction validation, ledger reconciliation and controlled resumption of payment processing.

Illustrative incident timeline, not to scale. The measured outcomes must be compared with approved RPO and RTO targets.

## **4.3 RPO versus RTO**

| Attribute       | RPO                                             | RTO                               |
| --------------- | ----------------------------------------------- | --------------------------------- |
| Primary concern | Data loss                                       | Service interruption              |
| Measurement     | Recoverable data position                       | Recovery duration                 |
| Main mechanisms | Replication, backups, log archiving             | Failover, restore, automation     |
| Zero target     | No acceptable loss within defined failure scope | No acceptable interruption        |
| Validation      | Verify recovered transactions                   | Time complete service restoration |

A database can achieve RPO zero for a single-node failure but still require several minutes to fail over.

Conversely, an asynchronous replica might become writable quickly while missing recently acknowledged transactions.

## **4.4 Recovery objectives by failure scenario**

RPO and RTO should be specified for distinct failure classes.

| Failure scenario                    | Illustrative RPO | Illustrative RTO |
| ----------------------------------- | ---------------- | ---------------- |
| Database process crash              | 0                | 2 min            |
| Primary node loss                   | 0                | 5 min            |
| Availability-zone loss              | 0                | 10 min           |
| Regional disaster                   | 60 sec           | 30 min           |
| Accidental table deletion           | 5 min            | 2 h              |
| Ransomware or widespread corruption | 15 min           | 8 h              |

The targets above are proposed laboratory objectives. Achievability depends on the actual architecture, workload, data volume and recovery procedures.

## **4.5 Durability and acknowledged transactions**

From Lesson 30, recall the WAL invariant:

\\[ \text{Commit acknowledgment} \Rightarrow \text{Required durable log record} \\]

In a replicated architecture, the durability boundary can be extended:

\#chatgpt-mermaid-\_r_6kv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6kv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6kv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6kv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6kv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6kv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6kv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6kv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6kv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6kv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6kv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6kv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6kv\_ p{margin:0;}#chatgpt-mermaid-\_r_6kv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6kv\_ .label text,#chatgpt-mermaid-\_r_6kv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ .node rect,#chatgpt-mermaid-\_r_6kv\_ .node circle,#chatgpt-mermaid-\_r_6kv\_ .node ellipse,#chatgpt-mermaid-\_r_6kv\_ .node polygon,#chatgpt-mermaid-\_r_6kv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .rough-node .label text,#chatgpt-mermaid-\_r_6kv\_ .node .label text,#chatgpt-mermaid-\_r_6kv\_ .image-shape .label,#chatgpt-mermaid-\_r_6kv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6kv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .rough-node .label,#chatgpt-mermaid-\_r_6kv\_ .node .label,#chatgpt-mermaid-\_r_6kv\_ .image-shape .label,#chatgpt-mermaid-\_r_6kv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6kv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6kv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6kv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6kv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6kv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6kv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6kv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6kv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6kv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6kv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6kv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6kv\_ .icon-shape,#chatgpt-mermaid-\_r_6kv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6kv\_ .icon-shape p,#chatgpt-mermaid-\_r_6kv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6kv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6kv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6kv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6kv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6kv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6kv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6kv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6kv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6kv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6kv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6kv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6kv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .node rect,#chatgpt-mermaid-\_r_6kv\_ .node circle,#chatgpt-mermaid-\_r_6kv\_ .node ellipse,#chatgpt-mermaid-\_r_6kv\_ .node polygon,#chatgpt-mermaid-\_r_6kv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6kv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6kv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6kv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6kv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6kv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application COMMITPrimary transaction logPrimary durable flushTransmit log to replicaReplica durable flushAcknowledgment to primaryCommit success toapplication

This is a simplified synchronous remote-flush commit model.

Different database products and replication modes may acknowledge at different stages: receipt, operating-system write, durable flush or replay/application.

The selected acknowledgment semantics determine which failures an acknowledged transaction can survive.

## **4.6 Durability settings across database engines**

| Engine       | Important durability controls                                                        |
| ------------ | ------------------------------------------------------------------------------------ |
| SQL Server   | Transaction log flushing, delayed durability, synchronous availability replicas      |
| PostgreSQL   | `fsync`, `synchronous_commit`, synchronous standby configuration                     |
| MySQL InnoDB | `innodb_flush_log_at_trx_commit`, `sync_binlog`, replication acknowledgment behavior |

For conventional durable local transactions, common configurations include:

```sql
-- PostgreSQL
SHOW fsync;
SHOW synchronous_commit;
SHOW synchronous_standby_names;
```

```sql
-- MySQL
SHOW VARIABLES LIKE 'innodb_flush_log_at_trx_commit';
SHOW VARIABLES LIKE 'sync_binlog';
```

```sql
-- SQL Server
SELECT
    name,
    delayed_durability_desc,
    recovery_model_desc
FROM sys.databases;
```

Do not weaken durability settings merely to improve benchmark throughput without explicitly accepting the associated data-loss risk.

## **4.7 Backup is not the same as replication**

| Capability                               | Replication                | Backup                       |
| ---------------------------------------- | -------------------------- | ---------------------------- |
| Maintain another copy of current data    | Yes                        | At backup points             |
| Fast failover                            | Potentially                | Usually slower               |
| Protect against primary hardware failure | Yes, depending on topology | Yes                          |
| Recover before accidental deletion       | Not ordinarily             | Yes, with suitable retention |
| Recover before logical corruption        | Not ordinarily             | Potentially                  |
| Historical retention                     | Limited or separate        | Core capability              |
| Isolated recovery copy                   | Not necessarily            | Can be designed              |

A replica can faithfully reproduce an accidental deletion.

Therefore:

**Replication is not a replacement for backups, and backups are not a replacement for high availability.**

# **5. Production database architecture and failure domains**

## **5.1 Failure-domain hierarchy**

Conceptual failure-domain hierarchy. Exact cloud topology and independence guarantees depend on the provider and service.

A failure domain is a boundary within which one event can affect multiple components.

Examples include a database process, operating system, VM, physical host, rack, storage cluster, network segment, availability zone, region, identity tenant or administrative control plane.

Operational failures can cross infrastructure boundaries. A defective deployment or compromised administrative identity may affect replicas in multiple regions.

## **5.2 Reference high-availability architecture**

\#chatgpt-mermaid-\_r_6lm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6lm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lm\_ p{margin:0;}#chatgpt-mermaid-\_r_6lm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6lm\_ .label text,#chatgpt-mermaid-\_r_6lm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ .node rect,#chatgpt-mermaid-\_r_6lm\_ .node circle,#chatgpt-mermaid-\_r_6lm\_ .node ellipse,#chatgpt-mermaid-\_r_6lm\_ .node polygon,#chatgpt-mermaid-\_r_6lm\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .rough-node .label text,#chatgpt-mermaid-\_r_6lm\_ .node .label text,#chatgpt-mermaid-\_r_6lm\_ .image-shape .label,#chatgpt-mermaid-\_r_6lm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6lm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .rough-node .label,#chatgpt-mermaid-\_r_6lm\_ .node .label,#chatgpt-mermaid-\_r_6lm\_ .image-shape .label,#chatgpt-mermaid-\_r_6lm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6lm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6lm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6lm\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6lm\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lm\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6lm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6lm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6lm\_ .icon-shape,#chatgpt-mermaid-\_r_6lm\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6lm\_ .icon-shape p,#chatgpt-mermaid-\_r_6lm\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6lm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6lm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6lm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6lm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6lm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6lm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .node rect,#chatgpt-mermaid-\_r_6lm\_ .node circle,#chatgpt-mermaid-\_r_6lm\_ .node ellipse,#chatgpt-mermaid-\_r_6lm\_ .node polygon,#chatgpt-mermaid-\_r_6lm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6lm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6lm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6lm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6lm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationsDatabase endpointPrimary database - Zone AStandby - Zone BDR replica - Region BQuorum and failover controlBackup and log archiveIsolated recovery storageObservability platformSynchronous replicationAsynchronous replication

The architecture separates several reliability mechanisms.

| Mechanism           | Purpose                                        |
| ------------------- | ---------------------------------------------- |
| Local primary       | Transaction processing                         |
| Synchronous standby | Protect against defined local failures         |
| Remote replica      | Regional disaster recovery                     |
| Quorum and fencing  | Prevent unsafe concurrent primaries            |
| Backup archive      | Historical recovery                            |
| Isolated storage    | Protection from shared administrative failures |
| Monitoring          | Detect degraded or failed operation            |

The diagram is vendor-neutral. Individual products implement these mechanisms differently.

## **5.3 Active-passive architecture**

One primary accepts writes, while another database is prepared to take over.

Advantages include simpler write ownership and conflict avoidance.

Challenges include failover delay, standby capacity, replication lag and application reconnection.

## **5.4 Active-active architecture**

Multiple nodes serve workload simultaneously.

Active-active can mean different things:

| Architecture                   | Write behavior                                |
| ------------------------------ | --------------------------------------------- |
| Primary with readable replicas | One writer, multiple readers                  |
| Sharded databases              | Multiple writers owning different partitions  |
| Multi-primary replication      | Multiple writers with conflict management     |
| Distributed consensus database | Coordinated writes through replication groups |

Calling a system active-active does not establish that arbitrary concurrent writes are safe.

For a banking ledger, write ownership and consistency semantics are more important than the marketing label.

## **5.5 Split brain and fencing**

\#chatgpt-mermaid-\_r_6lt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6lt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lt\_ p{margin:0;}#chatgpt-mermaid-\_r_6lt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6lt\_ .label text,#chatgpt-mermaid-\_r_6lt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ .node rect,#chatgpt-mermaid-\_r_6lt\_ .node circle,#chatgpt-mermaid-\_r_6lt\_ .node ellipse,#chatgpt-mermaid-\_r_6lt\_ .node polygon,#chatgpt-mermaid-\_r_6lt\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .rough-node .label text,#chatgpt-mermaid-\_r_6lt\_ .node .label text,#chatgpt-mermaid-\_r_6lt\_ .image-shape .label,#chatgpt-mermaid-\_r_6lt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6lt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .rough-node .label,#chatgpt-mermaid-\_r_6lt\_ .node .label,#chatgpt-mermaid-\_r_6lt\_ .image-shape .label,#chatgpt-mermaid-\_r_6lt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6lt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6lt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6lt\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6lt\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lt\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6lt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6lt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6lt\_ .icon-shape,#chatgpt-mermaid-\_r_6lt\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6lt\_ .icon-shape p,#chatgpt-mermaid-\_r_6lt\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6lt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6lt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6lt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6lt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6lt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6lt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .node rect,#chatgpt-mermaid-\_r_6lt\_ .node circle,#chatgpt-mermaid-\_r_6lt\_ .node ellipse,#chatgpt-mermaid-\_r_6lt\_ .node polygon,#chatgpt-mermaid-\_r_6lt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6lt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6lt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6lt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6lt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Network partitionNode A believes it is primaryNode B believes it is primaryAccept payment XAccept conflicting payment YDivergent financial state

Fencing prevents an old primary from continuing to accept writes after ownership has transferred.

Potential mechanisms include quorum-controlled leadership, storage fencing, leases with appropriate safety properties and monotonically increasing leadership epochs.

A failover mechanism that cannot establish exclusive write authority can create a more serious incident than the original outage.

## **5.6 Redundancy versus fault tolerance**

Redundancy means additional components exist.

Fault tolerance means the system can continue providing its required function despite specified failures.

For example, two database replicas are redundant. They become a fault-tolerant service only when replication, failure detection, write ownership, failover, connectivity and capacity are designed and validated together.

## **5.7 N+1 capacity**

Suppose three database read replicas each support 4,000 requests per second at an acceptable latency.

Total normal capacity:

\\[ C=3\times4000=12000 \\]

After one replica fails:

\\[ C\_{\text{failure}}=2\times4000=8000 \\]

If production demand is 10,000 requests per second, the system has enough normal capacity but insufficient single-failure capacity.

N+1 capacity planning requires the surviving system to handle the required workload after the loss of one designated component.

# **6. Cross-platform database reliability architecture**

## **6.1 SQL Server**

SQL Server provides several mechanisms addressing different failure scopes.

| Mechanism                     | Main purpose                                                   |
| ----------------------------- | -------------------------------------------------------------- |
| Always On Availability Groups | Database-level replication and failover                        |
| Failover Cluster Instances    | Instance-level failover                                        |
| Log shipping                  | Warm standby and delayed recovery                              |
| Backup and restore            | Historical recovery                                            |
| Transaction log backups       | Point-in-time recovery under appropriate recovery model        |
| Readable secondary replicas   | Read workload distribution                                     |
| Database snapshots            | Limited local point-in-time use cases, not independent backups |

### **Availability Group architecture**

\#chatgpt-mermaid-\_r_6lu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6lu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lu\_ p{margin:0;}#chatgpt-mermaid-\_r_6lu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6lu\_ .label text,#chatgpt-mermaid-\_r_6lu\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ .node rect,#chatgpt-mermaid-\_r_6lu\_ .node circle,#chatgpt-mermaid-\_r_6lu\_ .node ellipse,#chatgpt-mermaid-\_r_6lu\_ .node polygon,#chatgpt-mermaid-\_r_6lu\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .rough-node .label text,#chatgpt-mermaid-\_r_6lu\_ .node .label text,#chatgpt-mermaid-\_r_6lu\_ .image-shape .label,#chatgpt-mermaid-\_r_6lu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6lu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .rough-node .label,#chatgpt-mermaid-\_r_6lu\_ .node .label,#chatgpt-mermaid-\_r_6lu\_ .image-shape .label,#chatgpt-mermaid-\_r_6lu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6lu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6lu\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lu\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lu\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6lu\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6lu\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lu\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6lu\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6lu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6lu\_ .icon-shape,#chatgpt-mermaid-\_r_6lu\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6lu\_ .icon-shape p,#chatgpt-mermaid-\_r_6lu\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6lu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6lu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6lu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6lu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6lu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6lu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6lu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .node rect,#chatgpt-mermaid-\_r_6lu\_ .node circle,#chatgpt-mermaid-\_r_6lu\_ .node ellipse,#chatgpt-mermaid-\_r_6lu\_ .node polygon,#chatgpt-mermaid-\_r_6lu\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6lu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6lu\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6lu\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6lu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationAG ListenerPrimary SQL ServerSynchronous secondaryAsynchronous secondaryCluster / failover controlLog blocksLog blocksHardened log acknowledgment

Important DBRE considerations include synchronization state, log send queues, redo queues, failover mode, quorum, replica health and application connection behavior.

Synchronous commit does not necessarily mean the secondary has already replayed the transaction into its readable data state.

### **SQL Server recovery models**

| Recovery model | Operational implication                                                          |
| -------------- | -------------------------------------------------------------------------------- |
| SIMPLE         | No conventional transaction log backup chain for point-in-time recovery          |
| FULL           | Supports log backups and point-in-time recovery with a valid backup chain        |
| BULK_LOGGED    | Certain operations are minimally logged; point-in-time recovery has restrictions |

FULL recovery alone does not guarantee recoverability. A valid, retained and restorable backup chain is required.

## **6.2 PostgreSQL**

PostgreSQL provides physical streaming replication, WAL archiving, point-in-time recovery and logical replication.

\#chatgpt-mermaid-\_r_6m5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6m5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6m5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6m5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6m5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6m5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6m5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6m5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6m5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6m5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6m5\_ p{margin:0;}#chatgpt-mermaid-\_r_6m5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6m5\_ .label text,#chatgpt-mermaid-\_r_6m5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ .node rect,#chatgpt-mermaid-\_r_6m5\_ .node circle,#chatgpt-mermaid-\_r_6m5\_ .node ellipse,#chatgpt-mermaid-\_r_6m5\_ .node polygon,#chatgpt-mermaid-\_r_6m5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .rough-node .label text,#chatgpt-mermaid-\_r_6m5\_ .node .label text,#chatgpt-mermaid-\_r_6m5\_ .image-shape .label,#chatgpt-mermaid-\_r_6m5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6m5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .rough-node .label,#chatgpt-mermaid-\_r_6m5\_ .node .label,#chatgpt-mermaid-\_r_6m5\_ .image-shape .label,#chatgpt-mermaid-\_r_6m5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6m5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6m5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6m5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6m5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6m5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6m5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6m5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6m5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6m5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6m5\_ .icon-shape,#chatgpt-mermaid-\_r_6m5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6m5\_ .icon-shape p,#chatgpt-mermaid-\_r_6m5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6m5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6m5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6m5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6m5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6m5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6m5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6m5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6m5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6m5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6m5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6m5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .node rect,#chatgpt-mermaid-\_r_6m5\_ .node circle,#chatgpt-mermaid-\_r_6m5\_ .node ellipse,#chatgpt-mermaid-\_r_6m5\_ .node polygon,#chatgpt-mermaid-\_r_6m5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6m5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6m5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6m5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6m5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6m5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary PostgreSQLWAL senderStandby WAL receiverWAL flushRecovery replayWAL archiveBackup repositoryExternal HA controller

Typical ecosystem components:

| Component             | Purpose                          |
| --------------------- | -------------------------------- |
| Streaming replication | Physical standby synchronization |
| WAL archiving         | Historical WAL retention         |
| Replication slots     | Retain required replication data |
| Patroni               | HA orchestration                 |
| pgBackRest            | Backup and recovery management   |
| Barman                | Backup and recovery management   |
| PgBouncer             | Connection pooling               |

PostgreSQL core replication does not by itself provide a complete automatic failover orchestration solution.

External controllers or managed database services commonly supply that functionality.

Replication slots require careful monitoring because a stalled consumer can cause retained WAL to accumulate.

## **6.3 MySQL InnoDB**

MySQL reliability architecture includes InnoDB redo recovery, binary logging, replication and Group Replication.

The InnoDB redo log and MySQL binary log have different purposes.

| Log         | Main responsibility                      |
| ----------- | ---------------------------------------- |
| InnoDB redo | Storage-engine crash recovery            |
| InnoDB undo | Rollback and MVCC reconstruction         |
| Binary log  | Replication and point-in-time recovery   |
| Relay log   | Replica-side received replication events |

MySQL InnoDB Cluster combines Group Replication with management and routing components.

A conventional asynchronous or semisynchronous replica does not have identical guarantees to a consensus-coordinated synchronous replication system.

## **6.4 Comparative reliability matrix**

| Capability              | SQL Server                     | PostgreSQL                                | MySQL InnoDB                                         |
| ----------------------- | ------------------------------ | ----------------------------------------- | ---------------------------------------------------- |
| Local crash recovery    | Transaction log                | WAL                                       | Redo and undo                                        |
| Physical replication    | Availability Groups            | Streaming replication                     | Product-specific physical mechanisms                 |
| Logical replication     | Replication and CDC facilities | Logical replication                       | Binary-log replication                               |
| Synchronous replication | AG synchronous commit          | Synchronous standby modes                 | Group Replication and other mode-specific mechanisms |
| Automatic failover      | Supported configurations       | External orchestration or managed service | InnoDB Cluster or external orchestration             |
| Historical recovery     | Backup chain                   | Base backup + WAL                         | Backup + binary logs                                 |
| Replica lag monitoring  | AG DMVs                        | Replication views                         | Performance Schema and replica status                |
| Connection routing      | AG listener                    | Proxy, DNS or managed endpoint            | MySQL Router or proxy                                |

## **6.5 Azure managed database platforms**

| Azure service                                 | Reliability responsibility model                                       |
| --------------------------------------------- | ---------------------------------------------------------------------- |
| Azure SQL Database                            | Managed database infrastructure, backups and service-tier-dependent HA |
| Azure SQL Managed Instance                    | Managed instance infrastructure and SQL Server-compatible capabilities |
| SQL Server on Azure VMs                       | Greater customer responsibility for OS, database and HA design         |
| Azure Database for PostgreSQL Flexible Server | Managed PostgreSQL with configurable HA and recovery capabilities      |
| Azure Database for MySQL Flexible Server      | Managed MySQL with configurable HA and recovery capabilities           |

Availability-zone support, failover behavior, backup retention, regional recovery capabilities and SLA terms vary by service, tier, region and configuration.

### **Shared responsibility**

| Responsibility              | Managed PaaS               | Self-managed database on VM |
| --------------------------- | -------------------------- | --------------------------- |
| Physical infrastructure     | Provider                   | Provider                    |
| Guest OS maintenance        | Generally provider         | Customer                    |
| Database engine patching    | Generally provider-managed | Customer                    |
| HA implementation           | Service-dependent          | Customer-designed           |
| Query performance           | Customer/shared            | Customer                    |
| Schema design               | Customer                   | Customer                    |
| Application retry semantics | Customer                   | Customer                    |
| Recovery objectives         | Customer-defined           | Customer-defined            |
| Recovery validation         | Customer/shared            | Customer                    |
| Business data correctness   | Customer                   | Customer                    |

Managed services reduce operational responsibilities. They do not eliminate database reliability engineering.

# **7. Build from scratch — Enterprise DBRE capstone architecture**

## **7.1 Capstone introduction**

Phase 02 developed MiniDB as an educational database engine.

Phase 03 introduces a new progressive project:

**Enterprise Banking Database Reliability Platform — BankDBRE**

Unlike MiniDB, this project will operate established database engines rather than implement another storage engine.

Its purpose is to develop production-oriented reliability capabilities around a simulated banking data platform.

## **7.2 Proposed technology stack**

| Layer                      | Technology                                            |
| -------------------------- | ----------------------------------------------------- |
| Primary reference database | SQL Server                                            |
| Comparative databases      | PostgreSQL, MySQL InnoDB                              |
| Application                | C# / ASP.NET Core                                     |
| Database access            | EF Core, Dapper, ADO.NET                              |
| Operational automation     | Python                                                |
| Metrics                    | Prometheus, Azure Monitor                             |
| Visualization              | Grafana                                               |
| Distributed tracing        | OpenTelemetry                                         |
| Alert routing              | Alertmanager or Azure Monitor alerts                  |
| Local environment          | Docker Compose                                        |
| Cloud infrastructure       | Azure                                                 |
| Infrastructure as code     | Terraform and Bicep                                   |
| CI/CD                      | GitHub Actions or Azure DevOps                        |
| Recovery tooling           | Engine-specific backup and restore tools              |
| Fault injection            | Controlled container, process and network experiments |

The architecture is a proposed capstone design. No cloud resources are provisioned in this lesson.

## **7.3 Progressive capstone roadmap**

| Lesson | Project milestone | Deliverable                                   |
| ------ | ----------------- | --------------------------------------------- |
| 33     | BankDBRE v0.1     | Service inventory, SLOs, reliability baseline |
| 34     | v0.2              | High-availability architecture                |
| 35     | v0.3              | Automated backup and restore validation       |
| 36     | v0.4              | Disaster recovery orchestration               |
| 37     | v0.5              | Replication monitoring and validation         |
| 38     | v0.6              | Automated maintenance                         |
| 39     | v0.7              | Capacity forecasting                          |
| 40     | v0.8              | Unified observability                         |
| 41     | v0.9              | Incident response automation                  |
| 42     | v0.10             | Fault-injection framework                     |
| 43     | v0.11             | Safe database migration pipeline              |
| 44     | v1.0              | Integrated enterprise DBRE platform           |

## **7.4 Reference project structure**

```plaintext
bank-dbre/
├── README.md
├── architecture/
│   ├── system-context.md
│   ├── failure-domains.md
│   ├── service-dependencies.md
│   └── adr/
├── reliability/
│   ├── service-catalog.yaml
│   ├── slo-policy.yaml
│   ├── recovery-objectives.yaml
│   ├── risk-register.yaml
│   └── error-budget-policy.md
├── application/
│   └── Banking.Api/
├── database/
│   ├── sqlserver/
│   ├── postgresql/
│   └── mysql/
├── infrastructure/
│   ├── docker/
│   ├── terraform/
│   └── bicep/
├── observability/
│   ├── prometheus/
│   ├── grafana/
│   └── alerts/
├── automation/
│   ├── health/
│   ├── backup/
│   ├── recovery/
│   └── maintenance/
├── runbooks/
├── tests/
│   ├── correctness/
│   ├── concurrency/
│   ├── recovery/
│   └── chaos/
└── evidence/
    ├── incidents/
    ├── recovery-tests/
    └── benchmarks/
```

The `evidence` directory is especially important.

Reliability claims should be supported by actual test results, recovery timings, incident records and operational measurements.

## **7.5 Service catalog**

A reliability program begins by identifying what is being operated.

Example `service-catalog.yaml`:

```yaml
services:
  - name: payment-database
    environment: production
    criticality: tier-0

    business_capabilities:
      - payment-posting
      - account-balance-update
      - ledger-journal

    ownership:
      service_owner: payments-engineering
      database_owner: database-reliability
      incident_owner: production-operations

    data:
      classification: restricted
      contains_financial_records: true

    dependencies:
      - private-network
      - database-storage
      - key-management
      - identity-platform

    recovery:
      local_failure:
        rpo_seconds: 0
        rto_seconds: 300

      regional_failure:
        rpo_seconds: 60
        rto_seconds: 1800

    observability:
      metrics: required
      logs: required
      tracing: required

    runbooks:
      - primary-failure
      - replication-lag
      - connection-exhaustion
      - transaction-log-full
      - restore-and-reconcile
```

These are proposed example requirements rather than verified production commitments.

## **7.6 SLO configuration as code**

Example `slo-policy.yaml`:

```yaml
service: payment-posting

measurement:
  window: rolling-30d
  minimum_eligible_events: 1000

availability:
  target: 0.9999

  good_events:
    - committed-payment
    - correct-business-rejection

  bad_events:
    - database-timeout
    - unexpected-database-error
    - incorrect-payment-result

latency:
  target: 0.99
  threshold_ms: 150

correctness:
  acknowledged_payment_loss: forbidden
  duplicate_posting: forbidden
  unbalanced_journal: forbidden

error_budget_policy:
  exhausted:
    restrict_high_risk_changes: true
    prioritize_reliability_work: true
```

Correctness constraints are intentionally separate from the availability target.

## **7.7 Python reliability calculation engine**

Create `reliability.py`:

```python
from dataclasses import dataclass
from math import isfinite


@dataclass(frozen=True)
class ReliabilityReport:
    eligible: int
    good: int
    bad: int
    slo: float
    sli: float
    allowed_bad: float
    remaining_budget: float
    budget_consumed: float
    burn_rate: float

    @property
    def meets_slo(self) -> bool:
        return self.sli >= self.slo


def evaluate_slo(
    eligible: int,
    good: int,
    slo: float,
) -> ReliabilityReport:

    if type(eligible) is not int or eligible <= 0:
        raise ValueError("eligible must be a positive integer")

    if type(good) is not int or not 0 <= good <= eligible:
        raise ValueError("invalid good-event count")

    if not isfinite(slo) or not 0 < slo < 1:
        raise ValueError("SLO must be between zero and one")

    bad = eligible - good

    sli = good / eligible

    allowed_bad = eligible * (1 - slo)

    return ReliabilityReport(
        eligible=eligible,
        good=good,
        bad=bad,
        slo=slo,
        sli=sli,
        allowed_bad=allowed_bad,
        remaining_budget=allowed_bad - bad,
        budget_consumed=bad / allowed_bad,
        burn_rate=(bad / eligible) / (1 - slo),
    )


def availability_from_mtbf(
    mtbf_hours: float,
    mttr_hours: float,
) -> float:

    if not all(map(isfinite, (mtbf_hours, mttr_hours))):
        raise ValueError("inputs must be finite")

    if mtbf_hours <= 0 or mttr_hours < 0:
        raise ValueError("invalid reliability inputs")

    return mtbf_hours / (mtbf_hours + mttr_hours)


def downtime_budget_seconds(
    availability: float,
    window_days: float,
) -> float:

    if not isfinite(availability) or not 0 <= availability <= 1:
        raise ValueError("invalid availability")

    if not isfinite(window_days) or window_days <= 0:
        raise ValueError("invalid measurement window")

    return (
        window_days
        * 86400
        * (1 - availability)
    )


if __name__ == "__main__":

    report = evaluate_slo(
        eligible=10_000_000,
        good=9_999_400,
        slo=0.9999,
    )

    print(f"SLI: {report.sli:.5%}")
    print(f"SLO: {report.slo:.5%}")
    print(f"Bad operations: {report.bad}")
    print(f"Allowed bad: {report.allowed_bad:.2f}")
    print(f"Budget consumed: {report.budget_consumed:.2%}")
    print(f"Burn rate: {report.burn_rate:.2f}x")
    print(f"Meets SLO: {report.meets_slo}")
```

Expected output:

```plaintext
SLI: 99.99400%
SLO: 99.99000%
Bad operations: 600
Allowed bad: 1000.00
Budget consumed: 60.00%
Burn rate: 0.60x
Meets SLO: True
```

This is a simple calculation module. A production implementation would also need time-series windows, event deduplication, missing-data handling, measurement-version tracking and precise boundary arithmetic.

## **7.8 Engineering regression tests**

Create `test_reliability.py`:

```python
import unittest

from reliability import (
    evaluate_slo,
    availability_from_mtbf,
    downtime_budget_seconds,
)


class ReliabilityTests(unittest.TestCase):

    def test_healthy_service(self):

        report = evaluate_slo(
            10_000_000,
            9_999_400,
            0.9999,
        )

        self.assertTrue(report.meets_slo)

        self.assertAlmostEqual(
            report.budget_consumed,
            0.6,
        )

    def test_exhausted_budget(self):

        report = evaluate_slo(
            1_000_000,
            999_800,
            0.9999,
        )

        self.assertFalse(report.meets_slo)

        self.assertAlmostEqual(
            report.burn_rate,
            2.0,
        )

    def test_availability_model(self):

        self.assertAlmostEqual(
            availability_from_mtbf(1000, 1),
            1000 / 1001,
        )

    def test_monthly_budget(self):

        self.assertAlmostEqual(
            downtime_budget_seconds(0.9999, 30),
            259.2,
        )

    def test_no_traffic(self):

        with self.assertRaises(ValueError):
            evaluate_slo(0, 0, 0.9999)

    def test_invalid_event_count(self):

        with self.assertRaises(ValueError):
            evaluate_slo(100, 101, 0.9999)


if __name__ == "__main__":
    unittest.main()
```

These are software correctness tests, not a knowledge assessment.

# **8. Database observability and production diagnostics**

## **8.1 Observability architecture**

Observability allows DBREs to determine why a system behaves as it does rather than merely whether it is running.

## **8.2 Monitoring versus observability**

| Monitoring                           | Observability                                       |
| ------------------------------------ | --------------------------------------------------- |
| Detects known failure conditions     | Supports investigation of unexpected conditions     |
| Threshold-based metrics              | Correlation across metrics, logs and traces         |
| Answers whether a condition occurred | Helps explain why it occurred                       |
| CPU above 90%                        | Which workload caused CPU saturation and why?       |
| Replica lag above threshold          | Is lag caused by network, log generation or replay? |

Both are necessary.

## **8.3 Golden signals**

The four commonly used SRE golden signals are latency, traffic, errors and saturation.

**Latency**

Query, commit, connection and transaction duration.

**Traffic**

Queries, transactions, connections and log bytes per second.

**Errors**

Timeouts, deadlocks, failed commits and correctness violations.

**Saturation**

CPU, memory, I/O, log throughput and connection pressure.

Illustrative signal shapes, not live monitoring data.

## **8.4 Database-specific reliability signals**

| Layer               | Signals                                                    |
| ------------------- | ---------------------------------------------------------- |
| Application         | Request rate, error rate, latency                          |
| Connection          | Pool utilization, connection wait, authentication failures |
| Query engine        | Execution time, rows processed, plan regressions           |
| Transaction manager | Active transactions, transaction age, abort rate           |
| Lock manager        | Blocking duration, deadlocks, lock wait time               |
| Memory              | Buffer pressure, memory grants, cache eviction             |
| Storage             | IOPS, throughput, latency, free capacity                   |
| WAL/log             | Log generation, flush latency, retained bytes              |
| Replication         | Send, receive, flush and replay lag                        |
| Recovery            | Backup age, restore duration, recovery validation          |
| Business            | Ledger imbalance, duplicate payments, missing postings     |

## **8.5 SQL Server diagnostic baseline**

### **Instance identity and restart time**

```sql
SELECT
    SERVERPROPERTY('ServerName') AS server_name,
    SERVERPROPERTY('ProductVersion') AS product_version,
    SERVERPROPERTY('Edition') AS edition;

SELECT
    sqlserver_start_time
FROM sys.dm_os_sys_info;
```

### **Database state**

```sql
SELECT
    name,
    state_desc,
    recovery_model_desc,
    log_reuse_wait_desc,
    delayed_durability_desc
FROM sys.databases
ORDER BY name;
```

`log_reuse_wait_desc` is particularly valuable when investigating transaction log growth.

### **Active requests**

```sql
SELECT
    r.session_id,
    r.status,
    r.command,
    r.cpu_time,
    r.total_elapsed_time,
    r.wait_type,
    r.wait_time,
    r.blocking_session_id,
    r.logical_reads,
    DB_NAME(r.database_id) AS database_name
FROM sys.dm_exec_requests AS r
WHERE r.session_id <> @@SPID
ORDER BY r.total_elapsed_time DESC;
```

### **Wait statistics**

```sql
SELECT TOP (30)
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms,
    wait_time_ms - signal_wait_time_ms
        AS resource_wait_time_ms
FROM sys.dm_os_wait_stats
ORDER BY wait_time_ms DESC;
```

Wait statistics are cumulative and include waits that may be normal background activity. Use interval deltas, workload correlation and appropriate wait filtering rather than interpreting the largest lifetime wait as the current bottleneck.

### **File I/O statistics**

```sql
SELECT
    DB_NAME(v.database_id) AS database_name,
    m.name AS logical_file_name,
    v.num_of_reads,
    v.num_of_writes,
    v.io_stall_read_ms,
    v.io_stall_write_ms,

    1.0 * v.io_stall_read_ms
        / NULLIF(v.num_of_reads, 0)
        AS avg_read_latency_ms,

    1.0 * v.io_stall_write_ms
        / NULLIF(v.num_of_writes, 0)
        AS avg_write_latency_ms

FROM sys.dm_io_virtual_file_stats(NULL, NULL) AS v

JOIN sys.master_files AS m
    ON m.database_id = v.database_id
    AND m.file_id = v.file_id;
```

These averages are not P95 or P99 storage latency measurements.

## **8.6 PostgreSQL diagnostic baseline**

### **Database identity**

```sql
SELECT
    version(),
    current_database(),
    pg_postmaster_start_time(),
    pg_is_in_recovery();
```

### **Active transactions and waits**

```sql
SELECT
    pid,
    datname,
    usename,
    state,
    wait_event_type,
    wait_event,
    now() - xact_start AS transaction_age,
    now() - query_start AS query_age,
    pg_blocking_pids(pid) AS blockers
FROM pg_stat_activity
WHERE pid <> pg_backend_pid()
ORDER BY xact_start NULLS LAST;
```

### **Database counters**

```sql
SELECT
    datname,
    numbackends,
    xact_commit,
    xact_rollback,
    blks_read,
    blks_hit,
    deadlocks,
    temp_files,
    temp_bytes,
    stats_reset
FROM pg_stat_database;
```

A high buffer hit ratio does not prove that queries are efficient. A query performing millions of unnecessary cached-page accesses can still consume substantial CPU.

### **Replication state**

Run on the primary:

```sql
SELECT
    application_name,
    state,
    sync_state,
    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        replay_lsn
    ) AS replay_gap_bytes

FROM pg_stat_replication;
```

The byte gap measures WAL-position difference. It is not automatically a direct measurement of time-based RPO or application-visible staleness.

## **8.7 MySQL diagnostic baseline**

### **Database identity**

```sql
SELECT
    VERSION(),
    @@hostname,
    @@server_uuid,
    @@read_only,
    @@super_read_only;
```

### **Global status**

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Threads_connected',
    'Threads_running',
    'Connections',
    'Aborted_connects',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_read_requests',
    'Innodb_row_lock_waits',
    'Innodb_row_lock_time',
    'Innodb_deadlocks'
);
```

### **Active statements**

```sql
SELECT
    THREAD_ID,
    EVENT_NAME,
    TIMER_WAIT / 1000000000000
        AS elapsed_seconds,
    ROWS_EXAMINED,
    ROWS_SENT
FROM performance_schema.events_statements_current
WHERE SQL_TEXT IS NOT NULL;
```

### **Replication status**

```sql
SHOW REPLICA STATUS;
```

Important fields include replication receiver/applier state, errors, GTID progress and lag indicators.

`Seconds_Behind_Source` has limitations and should not be the only replication-health signal.

## **8.8 Cross-platform diagnostic mapping**

| Symptom             | SQL Server                    | PostgreSQL                     | MySQL                          |
| ------------------- | ----------------------------- | ------------------------------ | ------------------------------ |
| CPU pressure        | SQLOS scheduler metrics       | OS CPU, active backends        | OS CPU, running threads        |
| Lock contention     | `LCK_M_*` waits               | Lock wait events               | Data lock waits                |
| Log flush pressure  | `WRITELOG`                    | WAL-related wait events        | Redo/log I/O instrumentation   |
| Memory pressure     | Memory grants, buffer metrics | Memory settings, temp activity | Buffer pool, temp activity     |
| Storage latency     | File I/O DMVs                 | I/O statistics and OS metrics  | Performance Schema file waits  |
| Replication backlog | Log send and redo queues      | WAL LSN gaps                   | Receiver/applier progress      |
| Long transactions   | Transaction DMVs              | `pg_stat_activity`             | InnoDB transaction information |

The names and semantics are not perfectly interchangeable across engines.

# **9. SLO instrumentation and reliability alerting**

## **9.1 Measuring service behavior**

Suppose the application exports a Prometheus counter:

```plaintext
bank_payment_operations_total{
    outcome="good"
}
```

And:

```plaintext
bank_payment_operations_total{
    outcome="bad"
}
```

The 30-day availability SLI can be calculated with:

```promql
sum(
  increase(
    bank_payment_operations_total{
      outcome="good"
    }[30d]
  )
)
/
sum(
  increase(
    bank_payment_operations_total[30d]
  )
)
```

The measurement contract must define which requests are eligible and ensure each eligible operation is counted once.

Retries require particular attention. Measuring individual database attempts and measuring final business operations produce different SLIs.

## **9.2 Latency histogram**

An application can expose:

```plaintext
bank_payment_duration_seconds_bucket
bank_payment_duration_seconds_count
bank_payment_duration_seconds_sum
```

For the percentage of operations completed within 150 milliseconds:

```promql
sum(
  rate(
    bank_payment_duration_seconds_bucket{
      le="0.15"
    }[5m]
  )
)
/
sum(
  rate(
    bank_payment_duration_seconds_count[5m]
  )
)
```

The histogram must contain the specified bucket boundary.

For approximate P99 latency:

```promql
histogram_quantile(
  0.99,
  sum by (le) (
    rate(
      bank_payment_duration_seconds_bucket[5m]
    )
  )
)
```

Percentile estimates depend on histogram bucket design.

## **9.3 Why averages are insufficient**

Suppose 10,000 payment operations have the following latency distribution.

| Requests | Latency  |
| -------- | -------- |
| 9,800    | 20 ms    |
| 100      | 100 ms   |
| 90       | 500 ms   |
| 10       | 5,000 ms |

Average latency:

\\[ \bar{x} = \frac{ 9800(20)+100(100)+90(500)+10(5000) }{10000} \\]

\\[ \bar{x}=30.1\text{ ms} \\]

Using nearest-rank percentiles:

| Metric  | Value    |
| ------- | -------- |
| Mean    | 30.1 ms  |
| P50     | 20 ms    |
| P95     | 20 ms    |
| P99     | 100 ms   |
| P99.9   | 500 ms   |
| Maximum | 5,000 ms |

A 30.1 ms average conceals five-second payment requests.

DBREs must measure latency distributions, not merely averages.

## **9.4 Prometheus burn-rate alert**

Illustrative `alerts.yaml`:

```yaml
groups:
  - name: payment-reliability

    rules:
      - alert: PaymentAvailabilityFastBurn

        expr: |
          (
            (
              sum(rate(
                bank_payment_operations_total{
                  outcome="bad"
                }[1h]
              ))
              /
              sum(rate(
                bank_payment_operations_total[1h]
              ))
            ) > 14.4 * 0.0001
          )
          and
          (
            (
              sum(rate(
                bank_payment_operations_total{
                  outcome="bad"
                }[5m]
              ))
              /
              sum(rate(
                bank_payment_operations_total[5m]
              ))
            ) > 14.4 * 0.0001
          )

        for: 2m

        labels:
          severity: critical
          service: payment-posting

        annotations:
          summary: Payment availability budget burning rapidly
          runbook: payment-availability-incident
```

This is a starting configuration, not a complete production alert policy.

Production rules should account for low traffic, absent metrics, scrape failures, counter initialization, deployment boundaries and alert grouping.

## **9.5 Missing telemetry**

No telemetry does not mean no errors.

A monitoring system must distinguish:

| State                          | Interpretation                          |
| ------------------------------ | --------------------------------------- |
| Traffic present, zero failures | Healthy according to measured SLI       |
| Zero eligible traffic          | No request-based availability evidence  |
| Metrics absent                 | Observability failure or service outage |
| Counter reset                  | Restart or instrumentation reset        |
| Partial telemetry              | Measurement potentially incomplete      |

Synthetic probes are especially useful for services with low or intermittent traffic.

## **9.6 Synthetic database health checks**

A layered health probe may verify:

```plaintext
DNS resolution
    ↓
TCP connection
    ↓
TLS negotiation
    ↓
Authentication
    ↓
Read query
    ↓
Write transaction, where appropriate
    ↓
Commit verification
```

A simple `SELECT 1` checks connectivity and basic query execution.

It does not prove that the payment ledger is writable, that replication is healthy or that financial transactions are correct.

Write probes should use a dedicated synthetic schema, bounded retention and safe cleanup procedures rather than modify business records.

# **10. Capacity engineering and reliability mathematics**

## **10.1 Capacity is a reliability concern**

A system can become unavailable without any hardware failure.

This is a positive feedback loop.

Retries intended to improve reliability can instead amplify overload.

## **10.2 Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Where:

- \\(L\\): average number of operations in the system.
- \\(\lambda\\): average throughput.
- \\(W\\): average time spent in the system.

Suppose a payment database processes 5,000 transactions per second with an average database duration of 20 ms.

\\[ L=5000\times0.02=100 \\]

Approximately 100 transactions are in the measured database subsystem on average.

If latency rises to 200 ms at the same throughput:

\\[ L=5000\times0.2=1000 \\]

Concurrency increases tenfold.

This can exhaust connection pools even though incoming traffic has not increased.

Little's Law requires consistent measurement boundaries and a stable long-run system.

## **10.3 Queueing theory**

For an illustrative M/M/1 queue:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

Where \\(\mu\\) is the service rate and \\(\lambda\\) is the arrival rate.

If mean service time is 1 ms:

\\[ \mu=1000\text{ requests/sec} \\]

| Arrival rate | Utilization | Modeled response time |
| ------------ | ----------- | --------------------- |
| 100/s        | 10%         | 1.11 ms               |
| 500/s        | 50%         | 2 ms                  |
| 700/s        | 70%         | 3.33 ms               |
| 900/s        | 90%         | 10 ms                 |
| 950/s        | 95%         | 20 ms                 |
| 990/s        | 99%         | 100 ms                |

0 ms30 ms60 ms90 ms120 ms1035608599

This model illustrates nonlinear queueing behavior. Real databases have multiple resources, workers, variable service times, locks and workload classes, so the curve is not a production latency prediction.

## **10.4 Capacity headroom calculator**

### **Failure-tolerant capacity model**

Peak demand**12,000 TPS**

Measured capacity per node**5,000 TPS**

Target capacity utilization**70%**

Simultaneous node failures to tolerate

012

Required nodes

# **5**

Surviving target capacity

# **14,000**

TPS

Assumes independently scalable, interchangeable serving nodes. Do not apply directly to single-primary write replicas.

## **10.5 Transaction log capacity**

Suppose a database generates 50 MB/s of WAL or transaction log during peak processing.

A replica becomes unavailable for 30 minutes, and the replication mechanism requires the primary to retain that log.

\\[ V\_{\text{retained}}= 50\times30\times60 \\]

\\[ V\_{\text{retained}}=90000\text{ MB} \\]

Approximately 90 GB of additional log retention.

A stalled replica can therefore cause primary storage exhaustion.

## **10.6 Storage exhaustion forecasting**

A simple linear estimate:

\\[ T\_{\text{exhaustion}}= \frac{C\_{\text{free}}}{G\_{\text{net}}} \\]

For 200 GB free capacity and net growth of 10 GB/hour:

\\[ T\_{\text{exhaustion}}=20\text{ hours} \\]

The model must be adjusted for workload bursts, log truncation, maintenance, backups, auto-growth behavior and storage limits.

Alerting on estimated time to exhaustion is often more useful than a static percentage threshold alone.

## **10.7 Recovery capacity**

A standby must have enough capacity not only to accept new workload after failover, but also to catch up on outstanding replication work where applicable.

Suppose:

```plaintext
Log generation: 100 MB/s
Replica replay capacity: 150 MB/s
Existing backlog: 60 GB
```

Net catch-up rate:

\\[ R\_{\text{net}}=150-100=50\text{ MB/s} \\]

Catch-up duration:

\\[ T=\frac{60000}{50}=1200\text{ seconds} \\]

Approximately 20 minutes.

If replay capacity falls below ongoing log generation, the backlog grows instead of shrinking.

This relationship will become central in Lesson 37 — Database Replication Internals.

# **11. Database lifecycle management, change engineering and automation**

## **11.1 Database lifecycle**

A database is a long-lived production asset.

It requires explicit ownership throughout its lifecycle, including after the application that originally created it has been retired.

## **11.2 Production ownership**

A proposed RACI model:

| Activity                    | Application team | DBRE | Platform | Security/Risk |
| --------------------------- | ---------------- | ---- | -------- | ------------- |
| Business data correctness   | A/R              | C    | I        | C             |
| Query optimization          | R                | A/R  | I        | I             |
| Database SLO                | A                | R    | C        | C             |
| Backup operations           | C                | A/R  | R        | C             |
| Restore validation          | R                | A/R  | C        | C             |
| Infrastructure provisioning | C                | R    | A/R      | C             |
| Database access governance  | R                | R    | C        | A             |
| Incident coordination       | R                | A/R  | R        | C             |
| Recovery-objective approval | A                | R    | C        | C             |

R = Responsible, A = Accountable, C = Consulted, I = Informed.

This is an example allocation. Actual accountability must follow organizational governance and business ownership.

## **11.3 Operational risk management**

Database reliability risks should be recorded rather than left as informal knowledge.

| Risk                              | Potential consequence           | Primary control                     |
| --------------------------------- | ------------------------------- | ----------------------------------- |
| Single primary without standby    | Extended outage                 | HA architecture                     |
| Unverified backups                | Unrecoverable database          | Automated restore exercises         |
| Shared administrative credentials | Widespread compromise           | Least privilege and separation      |
| Unbounded replication lag         | Data loss or storage exhaustion | Lag and retention monitoring        |
| Long-running transactions         | Blocking and version retention  | Transaction-age monitoring          |
| Unsafe schema migration           | Outage or data corruption       | Controlled migration pipeline       |
| Connection retry storm            | Cascading failure               | Bounded retries and backpressure    |
| Silent financial inconsistency    | Incorrect balances              | Reconciliation and invariant checks |

A simple qualitative risk model is:

\\[ Risk=Likelihood\times Impact \\]

For quantitative analysis, a simplified expected annual loss model is:

\\[ EAL=\sum_i\lambda_i C_i \\]

Where \\(\lambda_i\\) is expected annual event frequency and \\(C_i\\) is expected impact per event.

This model does not capture every correlated failure, extreme tail loss or regulatory consequence. Financial institutions generally require broader operational risk assessment.

## **11.4 Change management**

Many database reliability incidents originate from changes rather than spontaneous infrastructure failure.

Examples include new indexes, query changes, schema modifications, configuration updates, database upgrades, credential rotation, network policy changes and application releases.

A reliable change pipeline should follow:

## **11.5 Expand-contract schema evolution**

Suppose a payment application needs to replace an existing column.

Unsafe approach:

```sql
ALTER TABLE payments
DROP COLUMN old_reference;
```

If an older application instance still reads the column, the deployment may immediately fail.

A safer conceptual approach:

| Stage    | Operation                                         |
| -------- | ------------------------------------------------- |
| Expand   | Add new compatible schema                         |
| Deploy   | Release application supporting old and new forms  |
| Backfill | Populate existing records in bounded batches      |
| Validate | Verify data equivalence and constraints           |
| Switch   | Move reads and writes to new representation       |
| Observe  | Confirm reliability and correctness               |
| Contract | Remove obsolete schema after compatibility window |

The implementation details, locking behavior and online-DDL support differ across database engines.

Lesson 43 will examine these mechanisms in depth.

## **11.6 Toil**

In SRE terminology, toil is operational work that tends to be manual, repetitive, automatable, reactive, lacking enduring value and scaling with service growth.

Database examples:

| Manual operation                           | Engineering alternative                 |
| ------------------------------------------ | --------------------------------------- |
| Check backup jobs every morning            | Automated backup evidence collection    |
| Manually inspect replica lag               | Continuous metrics and alerts           |
| Repeatedly restart failed jobs             | Bounded automated recovery              |
| Manually provision databases               | Infrastructure as code                  |
| Repeatedly investigate identical incidents | Diagnostic runbooks and permanent fixes |
| Manually collect database inventory        | Automated service catalog               |

Not all operational work is toil. A novel incident investigation or architecture decision can create substantial enduring engineering value.

## **11.7 Toil reduction mathematics**

Suppose a DBRE team operates 80 database instances.

Each instance requires 15 minutes of repetitive manual verification per week.

\\[ T=80\times15=1200\text{ minutes} \\]

\\[ T=20\text{ hours/week} \\]

Annualized:

\\[ 20\times52=1040\text{ hours/year} \\]

Suppose automation requires 80 hours to develop and two hours per week to maintain.

Annualized first-year effort:

\\[ 80+2(52)=184\text{ hours} \\]

Estimated first-year saving:

\\[ 1040-184=856\text{ hours} \\]

This is an illustrative engineering business case. Automation also introduces its own maintenance, security and failure risks.

## **11.8 Safe automation design**

Production automation should be idempotent where practical, bounded in scope, observable, auditable, permission-limited, concurrency-safe and capable of stopping when preconditions fail.

For example:

```python
def execute_maintenance(target, policy):

    verify_target_identity(target)

    verify_environment(target)

    verify_approved_policy(policy)

    verify_backup_evidence(target)

    verify_replication_health(target)

    acquire_maintenance_lease(target)

    try:
        run_bounded_operation(target)

        validate_database_health(target)

        validate_service_indicators(target)

    finally:
        release_maintenance_lease(target)
```

This is architectural pseudocode.

An actual implementation must handle lease expiration, process crashes, partial completion, uncertain outcomes and recovery of the automation itself.

## **11.9 Infrastructure as code**

IaC makes infrastructure definitions version-controlled, repeatable and reviewable.

For Azure database platforms, a reliability-oriented infrastructure definition should explicitly specify:

```plaintext
Database service and tier
Region and availability-zone strategy
Compute and storage capacity
Network isolation
Identity and access configuration
Backup retention
High-availability configuration
Diagnostic settings
Resource protection
Tags and ownership
```

Illustrative Bicep policy parameters:

```bicep
@description('Approved deployment region')
param location string = resourceGroup().location

@allowed([
  'development'
  'testing'
  'production'
])
param environment string

@description('Business service owner')
param serviceOwner string

@description('Recovery tier')
@allowed([
  'tier-0'
  'tier-1'
  'tier-2'
])
param recoveryTier string

var commonTags = {
  environment: environment
  serviceOwner: serviceOwner
  recoveryTier: recoveryTier
  managedBy: 'infrastructure-as-code'
}

output deploymentTags object = commonTags
```

This snippet establishes metadata conventions; it does not provision a database or enforce HA.

Actual service resource definitions will be introduced in the corresponding capstone milestones.

# **12. Enterprise banking reliability scenarios**

## **12.1 Banking service classification**

Not every banking workload requires identical reliability objectives.

| Workload                | Criticality example | Reliability emphasis                |
| ----------------------- | ------------------- | ----------------------------------- |
| Core ledger             | Tier 0              | Durability, correctness, recovery   |
| Payment authorization   | Tier 0              | Low latency, availability           |
| Account balance inquiry | Tier 1              | Availability and freshness          |
| Fraud detection         | Tier 1              | Timeliness and detection coverage   |
| Settlement processing   | Tier 0/1            | Deadline completion and correctness |
| Regulatory reporting    | Tier 1/2            | Completeness and auditability       |
| Historical analytics    | Tier 2              | Recoverability and throughput       |

These classifications are illustrative and must be established through a business impact analysis.

## **12.2 Reference banking architecture**

A primary ledger database should not be treated as an isolated component.

Its reliability depends on application transaction semantics, network connectivity, identity, messaging, storage, recovery procedures and operational governance.

## **12.3 Case study — Database failure during payment commit**

Consider:

```plaintext
1. Application submits payment P1001.
2. Database durably commits the transaction.
3. Database connection fails.
4. Application does not receive the commit response.
5. Application retries.
```

The application cannot safely conclude that the transaction failed.

The commit outcome is uncertain from the application's perspective.

A correct design uses a durable idempotency key.

```sql
CREATE TABLE payment_requests (
    payment_id VARCHAR(64) NOT NULL PRIMARY KEY,
    source_account_id BIGINT NOT NULL,
    target_account_id BIGINT NOT NULL,
    amount_units BIGINT NOT NULL,
    request_status VARCHAR(20) NOT NULL
);
```

The idempotency record and financial posting must participate in the appropriate atomic transaction.

A repeated identifier with a different payload must be rejected rather than treated as the same operation.

The connection failure is an availability problem. Duplicate posting is a financial correctness problem.

The second must not be introduced while attempting to solve the first.

## **12.4 C# retry classification**

An application should distinguish retryable failures from permanent errors and uncertain transaction outcomes.

```csharp
public enum DatabaseFailureKind
{
    TransientBeforeTransaction,
    RetryableTransactionConflict,
    CommitOutcomeUnknown,
    PermanentFailure
}
```

Conceptual handling:

```csharp
switch (failureKind)
{
    case DatabaseFailureKind.TransientBeforeTransaction:
        // Retry with bounded backoff.
        break;

    case DatabaseFailureKind.RetryableTransactionConflict:
        // Retry the complete transaction,
        // not just the failed statement.
        break;

    case DatabaseFailureKind.CommitOutcomeUnknown:
        // Resolve the durable payment identity.
        // Do not blindly post the payment again.
        break;

    case DatabaseFailureKind.PermanentFailure:
        // Return or escalate the error.
        break;
}
```

Actual error classification must use the database provider's documented exception semantics.

## **12.5 Exponential backoff with jitter**

For retry attempt \\(n\\):

\\[ D_n=\min(D\_{\max},D_0 2^n) \\]

With full jitter:

\\[ J_n\sim U(0,D_n) \\]

Example:

```csharp
static TimeSpan RetryDelay(int attempt)
{
    var boundedAttempt = Math.Clamp(attempt, 0, 10);

    var upperBoundMs = Math.Min(
        5000,
        100 * Math.Pow(2, boundedAttempt)
    );

    return TimeSpan.FromMilliseconds(
        Random.Shared.NextDouble() * upperBoundMs
    );
}
```

Retries must also respect a total request deadline and maximum attempt count.

Retrying at multiple layers can multiply workload.

If three layers each permit three total attempts:

\\[ N\_{\max}=3^3=27 \\]

One business request may generate up to 27 downstream attempts.

## **12.6 Case study — Regional disaster**

Suppose the primary region becomes unavailable.

The DR replica is asynchronous and may be missing recent commits.

The recovery procedure must establish:

| Question                                    | Required evidence                   |
| ------------------------------------------- | ----------------------------------- |
| Is the original primary fenced?             | Exclusive write authority           |
| What is the recovered log position?         | Replica recovery position           |
| Which acknowledged payments may be missing? | Independent transaction evidence    |
| Is the database structurally valid?         | Recovery and integrity checks       |
| Are ledger invariants preserved?            | Reconciliation                      |
| Can applications connect?                   | End-to-end probes                   |
| Is capacity sufficient?                     | Workload validation                 |
| Can payment processing resume safely?       | Approved business recovery decision |

A successful database promotion is only one step in regional business recovery.

## **12.7 Case study — Settlement deadline**

A settlement process must finish by a defined business deadline.

Suppose:

```plaintext
Expected completion duration: 45 minutes
Latest safe start: 01:15
Business deadline: 02:00
```

A 20-minute outage at 01:30 may cause a deadline violation even if the monthly availability SLO remains healthy.

Batch-oriented services need deadline and completion SLIs.

\\[ SLI\_{\text{deadline}} = \frac{\text{Jobs completed correctly before deadline}} {\text{Eligible scheduled jobs}} \\]

For settlement and regulatory reporting, timeliness and completeness can matter more than continuous request availability.

## **12.8 Banking regulatory considerations**

For a Singapore banking environment, relevant governance areas include MAS Technology Risk Management guidance, applicable MAS business continuity requirements, data protection obligations and institution-specific operational resilience policies.

DBRE controls should support recovery evidence, risk ownership, access governance, audit trails, change management, third-party dependency assessment and business continuity exercises.

The numerical objectives in this lesson are engineering examples, not a statement of mandatory MAS recovery limits. Actual regulatory obligations must be verified against the institution's applicable notices, guidelines and current policies.

# **13. Incident management and operational response**

## **13.1 Incident lifecycle**

## **13.2 Incident severity**

Example severity model:

| Severity | Illustrative condition                                                |
| -------- | --------------------------------------------------------------------- |
| SEV-1    | Core banking unavailable, suspected data loss or financial corruption |
| SEV-2    | Significant degradation or reduced resilience with business impact    |
| SEV-3    | Localized issue with limited impact or workaround                     |
| SEV-4    | Minor operational defect without material service impact              |

Severity should be determined by business impact, data integrity risk, affected users, recovery urgency and remaining redundancy.

A database can be technically online and still justify a critical incident if ledger correctness is compromised.

## **13.3 Incident roles**

| Role                         | Responsibility                                       |
| ---------------------------- | ---------------------------------------------------- |
| Incident commander           | Coordinate response and decisions                    |
| DBRE technical lead          | Diagnose database behavior and propose mitigation    |
| Application lead             | Investigate application impact and retry behavior    |
| Communications lead          | Maintain stakeholder updates                         |
| Business owner               | Determine operational impact and recovery acceptance |
| Security/Risk representative | Assess relevant security and operational risk        |
| Scribe                       | Maintain incident timeline and evidence              |

Clear roles reduce conflicting actions during a high-pressure incident.

## **13.4 First-response runbook**

A database incident should initially establish facts rather than immediately restart the service.

Avoid destructive interventions such as deleting WAL files, resetting replication, forcibly promoting a stale replica or restoring over the only surviving data copy without an approved and understood recovery procedure.

## **13.5 Example incident: transaction log saturation**

Symptoms:

```plaintext
Payment write latency increases.
Commit timeouts begin.
Database log volume approaches capacity.
Replica replay lag increases.
```

Investigation sequence:

| Layer       | Investigation                             |
| ----------- | ----------------------------------------- |
| Application | Request rate, retries, recent deployment  |
| Database    | Active transactions, log reuse conditions |
| Replication | Send/replay backlog, replica health       |
| Storage     | Free capacity, log flush latency          |
| Maintenance | Backup jobs, archive status               |
| Recovery    | Available mitigations and data protection |

Potential causes include a failed log backup, stalled replication consumer, long-running transaction, unusually large batch operation or storage throughput degradation.

The appropriate mitigation depends on the identified mechanism.

## **13.6 Post-incident review**

A useful post-incident document includes:

```markdown
# Incident Review

## Summary
Incident identifier, severity and affected services.

## Business impact
Failed operations, delayed processing and data integrity impact.

## Timeline
Detection, declaration, mitigation and recovery.

## Technical mechanism
How the failure propagated through the system.

## Contributing conditions
Architecture, configuration, change or operational factors.

## Recovery evidence
Service restoration and data correctness validation.

## SLO impact
Bad operations and error-budget consumption.

## Remediation
Actions, owners, deadlines and verification criteria.

## Lessons learned
Improvements to architecture, monitoring and procedures.
```

A postmortem should explain why the system allowed the failure to occur or propagate, not merely identify the person who performed the last change.

# **14. Practical engineering laboratories**

All database laboratories should be performed against disposable development instances or approved isolated recovery environments.

The SQL examples are intended for SQL Server, PostgreSQL and MySQL installations with appropriate permissions. They are not instructions to change production systems.

## **Laboratory 01 — Create a reliability baseline**

For each database engine, record the following:

| Attribute                 | SQL Server | PostgreSQL | MySQL   |
| ------------------------- | ---------- | ---------- | ------- |
| Engine version            | Record     | Record     | Record  |
| Server identity           | Record     | Record     | Record  |
| Database size             | Measure    | Measure    | Measure |
| Instance restart time     | Record     | Record     | Record  |
| Current connections       | Measure    | Measure    | Measure |
| Active transactions       | Measure    | Measure    | Measure |
| Replication configuration | Inspect    | Inspect    | Inspect |
| Backup mechanism          | Inspect    | Inspect    | Inspect |
| Recovery objectives       | Define     | Define     | Define  |
| Production owner          | Define     | Define     | Define  |

Use the diagnostic SQL from Section 8.

Capture the measurement timestamp and counter reset boundaries.

## **Laboratory 02 — Establish a portable banking schema**

The following schema is deliberately portable across the three reference engines.

```sql
CREATE TABLE accounts (
    account_id BIGINT NOT NULL PRIMARY KEY,
    currency_code CHAR(3) NOT NULL,
    balance_units BIGINT NOT NULL
);

CREATE TABLE payments (
    payment_id BIGINT NOT NULL PRIMARY KEY,
    source_account_id BIGINT NOT NULL,
    target_account_id BIGINT NOT NULL,
    amount_units BIGINT NOT NULL,

    CONSTRAINT fk_payment_source
        FOREIGN KEY (source_account_id)
        REFERENCES accounts(account_id),

    CONSTRAINT fk_payment_target
        FOREIGN KEY (target_account_id)
        REFERENCES accounts(account_id),

    CONSTRAINT ck_payment_amount
        CHECK (amount_units > 0),

    CONSTRAINT ck_payment_accounts
        CHECK (source_account_id <> target_account_id)
);

CREATE TABLE ledger_entries (
    entry_id BIGINT NOT NULL PRIMARY KEY,
    payment_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    amount_units BIGINT NOT NULL,

    CONSTRAINT fk_ledger_payment
        FOREIGN KEY (payment_id)
        REFERENCES payments(payment_id),

    CONSTRAINT fk_ledger_account
        FOREIGN KEY (account_id)
        REFERENCES accounts(account_id)
);
```

Seed two accounts:

```sql
INSERT INTO accounts (
    account_id,
    currency_code,
    balance_units
)
VALUES
    (1, 'SGD', 10000000),
    (2, 'SGD', 5000000);
```

Using scale four, the combined balance is SGD 1,500.

## **Laboratory 03 — Verify transactional atomicity**

Start a transaction using the appropriate syntax.

| Engine     | Start transaction    |
| ---------- | -------------------- |
| SQL Server | `BEGIN TRANSACTION;` |
| PostgreSQL | `BEGIN;`             |
| MySQL      | `START TRANSACTION;` |

Run the following inside the transaction:

```sql
UPDATE accounts
SET balance_units = balance_units - 2500000
WHERE account_id = 1
  AND balance_units >= 2500000;
```

The caller must verify exactly one row was updated before continuing.

```sql
UPDATE accounts
SET balance_units = balance_units + 2500000
WHERE account_id = 2;

INSERT INTO payments
VALUES (1001, 1, 2, 2500000);

INSERT INTO ledger_entries
VALUES
    (2002, 1001, 1, -2500000),
    (2003, 1001, 2, 2500000);
```

First execute:

```sql
ROLLBACK;
```

Verify:

```sql
SELECT *
FROM accounts
ORDER BY account_id;

SELECT COUNT(*)
FROM payments;

SELECT COUNT(*)
FROM ledger_entries;
```

Expected state:

| Property          | Expected   |
| ----------------- | ---------- |
| Account 1 balance | 10,000,000 |
| Account 2 balance | 5,000,000  |
| Payments          | 0          |
| Ledger entries    | 0          |

Repeat the transaction, this time committing.

Expected state:

| Property          | Expected  |
| ----------------- | --------- |
| Account 1 balance | 7,500,000 |
| Account 2 balance | 7,500,000 |
| Payments          | 1         |
| Ledger entries    | 2         |

This laboratory demonstrates atomicity with known inputs. It is not a complete concurrent payment implementation.

## **Laboratory 04 — Financial invariant monitoring**

Identify payments with missing, unexpected or incorrectly valued ledger entries.

```sql
SELECT
    p.payment_id,

    COUNT(l.entry_id) AS entry_count,

    COALESCE(
        SUM(
            CAST(l.amount_units AS DECIMAL(38,0))
        ),
        0
    ) AS net_amount,

    SUM(
        CASE
            WHEN l.account_id = p.source_account_id
             AND l.amount_units = -p.amount_units
            THEN 1
            ELSE 0
        END
    ) AS valid_source_entries,

    SUM(
        CASE
            WHEN l.account_id = p.target_account_id
             AND l.amount_units = p.amount_units
            THEN 1
            ELSE 0
        END
    ) AS valid_target_entries

FROM payments AS p

LEFT JOIN ledger_entries AS l
    ON l.payment_id = p.payment_id

GROUP BY p.payment_id

HAVING
       COUNT(l.entry_id) <> 2

    OR COALESCE(
        SUM(
            CAST(l.amount_units AS DECIMAL(38,0))
        ),
        0
    ) <> 0

    OR SUM(
        CASE
            WHEN l.account_id = p.source_account_id
             AND l.amount_units = -p.amount_units
            THEN 1
            ELSE 0
        END
    ) <> 1

    OR SUM(
        CASE
            WHEN l.account_id = p.target_account_id
             AND l.amount_units = p.amount_units
            THEN 1
            ELSE 0
        END
    ) <> 1;
```

Expected result for the valid laboratory transfer: zero rows.

This check is stronger than simply verifying that the total ledger sum is zero.

It still does not constitute complete account-level reconciliation or proof that every externally acknowledged payment exists.

## **Laboratory 05 — Observe blocking and reliability degradation**

Session A:

```sql
-- Start transaction using engine-specific syntax.

UPDATE accounts
SET balance_units = balance_units + 1
WHERE account_id = 1;

-- Keep the transaction open temporarily.
```

Session B:

```sql
UPDATE accounts
SET balance_units = balance_units + 1
WHERE account_id = 1;
```

Observe blocking using the diagnostic queries from Section 8.

Record:

| Measurement                  | Observed result |
| ---------------------------- | --------------- |
| Blocking session             | Measure         |
| Blocked session              | Measure         |
| Wait type or event           | Measure         |
| Wait duration                | Measure         |
| Application timeout behavior | Measure         |
| Recovery after lock release  | Measure         |

Roll back Session A, and roll back Session B if it is running inside an explicit transaction.

If Session B runs in autocommit mode, its update may commit after the blocking transaction releases its lock. Reset the disposable fixture before later reconciliation tests.

The important finding is that an available database can fail its latency SLO because of transactional contention.

## **Laboratory 06 — Backup inventory**

### **SQL Server**

```sql
SELECT
    database_name,
    MAX(
        CASE WHEN type = 'D'
        THEN backup_finish_date END
    ) AS last_full_backup,

    MAX(
        CASE WHEN type = 'I'
        THEN backup_finish_date END
    ) AS last_differential_backup,

    MAX(
        CASE WHEN type = 'L'
        THEN backup_finish_date END
    ) AS last_log_backup

FROM msdb.dbo.backupset

GROUP BY database_name;
```

Backup history does not prove that the media still exists or is restorable.

### **PostgreSQL**

```sql
SHOW archive_mode;
SHOW archive_command;

SELECT
    archived_count,
    last_archived_wal,
    last_archived_time,
    failed_count,
    last_failed_wal,
    last_failed_time
FROM pg_stat_archiver;
```

Archive statistics do not prove that a usable base backup exists.

Inspect the actual backup repository separately.

### **MySQL**

```sql
SHOW VARIABLES LIKE 'log_bin';
SHOW VARIABLES LIKE 'binlog_expire_logs_seconds';

SHOW BINARY LOGS;
```

Binary-log availability is not a substitute for a valid base backup.

## **Laboratory 07 — Backup verification and restore validation**

The verification hierarchy is:

Level 1

Backup job reports success

Level 2

Backup artifact exists

Level 3

Checksums or format validation succeed

Level 4

Restore completes in isolated environment

Level 5

Database integrity and business invariants pass

Level 6

End-to-end service meets RPO and RTO

For SQL Server, an initial backup-media check might use:

```sql
RESTORE VERIFYONLY
FROM DISK = N'/approved-backup-path/banking.bak'
WITH CHECKSUM;
```

This does not replace an actual restore.

After restoring to an isolated SQL Server database, structural validation may include:

```sql
DBCC CHECKDB ('BankingRestoreLab')
WITH NO_INFOMSGS, ALL_ERRORMSGS;
```

For PostgreSQL, `pg_verifybackup` can validate a supported physical base backup with a backup manifest.

For MySQL, verification and preparation depend on the chosen physical or logical backup tooling.

All engines require a real restore and application-level correctness checks to establish recovery evidence.

## **Laboratory 08 — Measure recovery objectives**

Use an independent acknowledgment record in the test harness.

For each successfully acknowledged payment, retain:

```plaintext
Payment identifier
Commit acknowledgment timestamp
Expected source account
Expected destination account
Expected amount
```

Following a controlled failure and recovery, compare acknowledged payment identities with recovered payment identities.

\\[ LostPayments=AcknowledgedIDs-RecoveredIDs \\]

Also measure:

\\[ RTO\_{\text{actual}} = T\_{\text{service validated}} - T\_{\text{failure}} \\]

Record both the recovery-point gap and the exact missing acknowledged transactions.

A time-based RPO alone can conceal the business value and number of lost payments.

## **Laboratory 09 — MiniDB durability bridge**

Use the MiniDB v1.0 integration milestone from Lesson 32 as a small experimental recovery system.

The inherited WAL architecture allows investigation of durable commits, incomplete WAL tails, uncertain commit outcomes and recovery correctness.

Suggested experiments:

| Experiment                           | Expected engineering observation              |
| ------------------------------------ | --------------------------------------------- |
| Commit payment and restart           | Committed payment recovered                   |
| Exit before commit                   | Uncommitted payment absent                    |
| Exit after durable WAL flush         | Committed write set recovered                 |
| Repeat payment identifier            | Duplicate application prevented by tested API |
| Corrupt WAL frame in disposable copy | Recovery rejects invalid data                 |

Remember that MiniDB does not yet have integrated persistent heap pages, B+ tree recovery, checkpoint-based restore or WAL reclamation.

Do not use it as evidence of production SQL Server, PostgreSQL or MySQL recovery behavior.

## **Laboratory 10 — Execute the reliability calculation module**

Save the Python implementation from Section 7 as `reliability.py` and its regression tests as `test_reliability.py`.

Run:

```bash
python3 reliability.py

python3 -m unittest test_reliability -v
```

I independently executed five numerical regression checks during this lesson, covering:

| Calculation                      | Result |
| -------------------------------- | ------ |
| Healthy error-budget consumption | Passed |
| Exhausted error-budget burn rate | Passed |
| MTBF/MTTR availability model     | Passed |
| Monthly downtime allowance       | Passed |
| Weighted average latency         | Passed |

The complete example module and database laboratories have not been executed against live database instances.

## **Laboratory 11 — Establish the BankDBRE v0.1 baseline**

Create the project directory structure described in Section 7 and produce the following engineering deliverables.

| Deliverable            | Acceptance criteria                                              |
| ---------------------- | ---------------------------------------------------------------- |
| Service catalog        | Every database has an identified owner and business purpose      |
| Dependency inventory   | Critical upstream and downstream dependencies documented         |
| Failure-domain diagram | Shared infrastructure and administrative dependencies identified |
| SLO policy             | Good events, bad events and measurement windows defined          |
| Recovery objectives    | RPO and RTO defined by failure scenario                          |
| Risk register          | Risks, controls, owners and remediation recorded                 |
| Diagnostic baseline    | Engine-specific metrics captured                                 |
| Financial validation   | Payment and ledger invariants documented                         |
| Recovery evidence      | Backup and restore validation procedure defined                  |
| ADR                    | Reliability architecture decisions recorded                      |

This baseline becomes the foundation for subsequent Phase 03 laboratories.

# **15. Production readiness and engineering decision framework**

## **15.1 Database reliability maturity model**

**1**

**Reactive operations**

Manual monitoring, recovery and incident response.

**2**

**Standardized operations**

Documented ownership, procedures, backups and monitoring.

**3**

**Automated reliability**

Infrastructure as code, automated checks and recovery validation.

**4**

**SLO-driven engineering**

Error budgets, capacity forecasts and controlled deployments.

**5**

**Continuously validated resilience**

Automated recovery exercises, fault injection and continuous improvement.

Proposed qualitative maturity framework for the BankDBRE capstone, not an industry certification standard.

Organizations can have different maturity levels across different capabilities.

For example, a database platform may have excellent infrastructure automation but poor recovery validation.

## **15.2 Reliability architecture decision matrix**

| Requirement                | Preferred mechanism                     | Important limitation                        |
| -------------------------- | --------------------------------------- | ------------------------------------------- |
| Survive process crash      | Durable WAL and crash recovery          | Does not protect against storage loss       |
| Survive host failure       | Independent standby                     | Requires safe failover                      |
| Survive zone failure       | Cross-zone redundancy                   | Shared regional dependencies remain         |
| Survive regional failure   | Cross-region DR                         | Potential replication data loss             |
| Recover deleted records    | Point-in-time recovery                  | May require selective reconciliation        |
| Recover from corruption    | Validated historical backups            | Corruption may propagate to backups         |
| Prevent duplicate payments | Durable idempotency                     | Requires atomic business transaction        |
| Handle workload spikes     | Capacity headroom and admission control | Scaling may not remove contention           |
| Reduce recovery duration   | Automated recovery runbooks             | Automation requires safety validation       |
| Detect silent data errors  | Business invariant monitoring           | Technical metrics alone are insufficient    |
| Reduce configuration drift | Infrastructure as code                  | Drift detection and reconciliation required |
| Reduce operational toil    | Safe automation                         | Automation itself must be maintained        |

## **15.3 Reliability engineering anti-patterns**

| Anti-pattern                                         | Why it is dangerous                                |
| ---------------------------------------------------- | -------------------------------------------------- |
| Treating database uptime as business availability    | Ignores application failures and incorrect results |
| Assuming replication replaces backups                | Logical errors can propagate                       |
| Assuming backup success proves recoverability        | Restore may fail                                   |
| Using average latency as the only performance metric | Hides tail latency                                 |
| Blindly retrying failed commits                      | Can duplicate financial transactions               |
| Running continuously near saturation                 | Removes failure and workload headroom              |
| Automatically promoting any reachable replica        | Risks stale data or split brain                    |
| Ignoring replication retention                       | Can exhaust primary storage                        |
| Sharing all failure domains                          | Redundancy becomes ineffective                     |
| Making unreviewed production changes                 | Introduces uncontrolled operational risk           |
| Alerting on every diagnostic metric                  | Creates alert fatigue                              |
| Disabling durable commits for performance            | Introduces unapproved data-loss exposure           |
| Declaring recovery before reconciliation             | May resume processing against incorrect data       |
| Treating managed databases as responsibility-free    | Application and data-layer risks remain            |

## **15.4 Production readiness checklist**

**Database reliability readiness**

0 / 21

Service ownership

Every production database has an accountable owner.

Business criticality and data classification are documented.

Service dependencies and failure domains are documented.

Service-level engineering

Availability SLIs and SLOs are approved.

Latency and freshness objectives are defined.

Error-budget consumption is measurable.

Financial correctness constraints are monitored separately.

High availability and recovery

RPO and RTO are defined for each material failure scenario.

Failover and fencing procedures are documented.

Backup retention meets business requirements.

Actual restore exercises are performed.

Recovery includes application and financial validation.

Capacity and observability

Normal and failure-mode capacity are validated.

CPU, memory, storage and connection saturation are monitored.

Replication and transaction-log retention are monitored.

Application metrics, database metrics and traces can be correlated.

Operational engineering

Infrastructure and configuration are version-controlled.

Database changes have validation and recovery plans.

Incident roles and runbooks are established.

Operational automation is bounded and auditable.

Post-incident remediation has owners and deadlines.

Operational readiness checklist, not a knowledge assessment or production certification.

## **15.5 Architecture Decision Record**

### **ADR-DBRE-001 — SLO-driven database reliability engineering**

| Field                  | Decision                                                                                     |
| ---------------------- | -------------------------------------------------------------------------------------------- |
| Status                 | Proposed for BankDBRE v0.1                                                                   |
| Context                | Banking services require measurable availability, durability, correctness and recoverability |
| Operating model        | Database Reliability Engineering                                                             |
| Primary measurement    | Consumer-visible service indicators                                                          |
| Availability objective | Workload-specific request-based SLO                                                          |
| Latency objective      | Threshold-based SLI with percentile diagnostics                                              |
| Correctness            | Separate mandatory financial invariants                                                      |
| Recovery               | Scenario-specific RPO and RTO                                                                |
| Local resilience       | Synchronous HA where required and supported                                                  |
| Regional resilience    | Explicit DR architecture                                                                     |
| Historical recovery    | Independent validated backups                                                                |
| Capacity               | Normal and failure-mode headroom                                                             |
| Observability          | Metrics, logs, traces and synthetic probes                                                   |
| Automation             | Version-controlled, bounded and auditable                                                    |
| Governance             | Error-budget policy and risk-based change management                                         |
| Validation             | Recovery exercises and business reconciliation                                               |

### **Alternatives considered**

| Alternative                                       | Limitation                                                             |
| ------------------------------------------------- | ---------------------------------------------------------------------- |
| Traditional reactive database administration      | Reliability may depend excessively on manual intervention              |
| Infrastructure availability monitoring only       | Does not establish business service reliability                        |
| Cloud-provider SLA as the sole reliability target | Excludes many application and data-layer failures                      |
| Maximum redundancy without defined objectives     | Can introduce unnecessary cost and complexity                          |
| SLO-driven DBRE                                   | Requires instrumentation, ownership and ongoing engineering investment |

### **Consequences**

The selected approach makes reliability measurable and connects operational engineering decisions to business outcomes.

It also introduces additional responsibilities: instrumentation maintenance, recovery exercises, risk management, evidence collection and continuous reliability improvement.

## **15.6 Initial BankDBRE risk register**

| ID    | Risk                          | Impact                              | Proposed control                         | Priority |
| ----- | ----------------------------- | ----------------------------------- | ---------------------------------------- | -------- |
| R-001 | Acknowledged payment loss     | Financial loss                      | Durable commit and validated replication | Critical |
| R-002 | Duplicate payment posting     | Financial inconsistency             | Idempotency and atomic posting           | Critical |
| R-003 | Unrecoverable backup          | Permanent data loss                 | Independent restore exercises            | Critical |
| R-004 | Split brain                   | Divergent financial state           | Quorum and fencing                       | Critical |
| R-005 | Regional outage               | Extended service disruption         | Regional DR                              | High     |
| R-006 | Replication backlog           | RPO violation or storage exhaustion | Lag and retention monitoring             | High     |
| R-007 | Unsafe schema migration       | Service interruption                | Controlled migration pipeline            | High     |
| R-008 | Connection exhaustion         | Cascading request failures          | Pooling and backpressure                 | High     |
| R-009 | Insufficient standby capacity | Failed service recovery             | Failure-mode load testing                | High     |
| R-010 | Missing telemetry             | Delayed incident detection          | Independent synthetic monitoring         | High     |
| R-011 | Manual operational errors     | Configuration drift or outage       | IaC and controlled automation            | High     |
| R-012 | Unclear incident ownership    | Increased recovery duration         | Incident roles and runbooks              | Medium   |

These are initial design risks. Their likelihood, residual risk and control effectiveness must be evaluated using actual deployment evidence.

# **16. References, engineering summary and next lesson**

## **16.1 Foundational books**

**Database Reliability Engineering**

Laine Campbell and Charity Majors

Database operations, reliability architecture, automation, infrastructure and operational engineering.

**Site Reliability Engineering**

Betsy Beyer, Chris Jones, Jennifer Petoff and Niall Richard Murphy, editors.

SLIs, SLOs, error budgets, monitoring, incident response and toil reduction.

**The Site Reliability Workbook**

Practical implementation of service-level objectives, burn-rate alerting and reliability operating models.

**Designing Data-Intensive Applications**

Replication, consistency, transactions, distributed failures and data-system architecture.

**Database Internals**

Storage engines, transaction processing, replication and distributed database fundamentals.

## **16.2 Official engineering references**

### **SRE and observability**

| Resource                                                                                     | Subject                   |
| -------------------------------------------------------------------------------------------- | ------------------------- |
| [Google SRE Book](https://sre.google/sre-book/table-of-contents/?utm_source=chatgpt.com)     | Reliability principles    |
| [Google SRE Workbook](https://sre.google/workbook/table-of-contents/?utm_source=chatgpt.com) | Practical SRE             |
| [Implementing SLOs](https://sre.google/workbook/implementing-slos/?utm_source=chatgpt.com)   | Service-level engineering |
| [Alerting on SLOs](https://sre.google/workbook/alerting-on-slos/?utm_source=chatgpt.com)     | Burn-rate alerting        |
| [Prometheus documentation](https://prometheus.io/docs/?utm_source=chatgpt.com)               | Metrics and alerting      |
| [OpenTelemetry documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)         | Distributed telemetry     |

### **SQL Server**

| Resource                                                                                                                                                                           | Subject                  |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------ |
| [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server?utm_source=chatgpt.com) | High availability        |
| [SQL Server backup and restore](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/back-up-and-restore-of-sql-server-databases?utm_source=chatgpt.com)      | Recoverability           |
| [Recovery models](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/recovery-models-sql-server?utm_source=chatgpt.com)                                     | Transaction log recovery |
| [Transaction log architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com)     | WAL and log management   |

### **PostgreSQL**

| Resource                                                                                                              | Subject              |
| --------------------------------------------------------------------------------------------------------------------- | -------------------- |
| [High availability and replication](https://www.postgresql.org/docs/18/high-availability.html?utm_source=chatgpt.com) | HA architecture      |
| [Backup and restore](https://www.postgresql.org/docs/18/backup.html?utm_source=chatgpt.com)                           | Recovery engineering |
| [Monitoring database activity](https://www.postgresql.org/docs/18/monitoring.html?utm_source=chatgpt.com)             | Diagnostics          |
| [WAL configuration](https://www.postgresql.org/docs/18/runtime-config-wal.html?utm_source=chatgpt.com)                | Durability and WAL   |

### **MySQL InnoDB**

| Resource                                                                                                       | Subject                  |
| -------------------------------------------------------------------------------------------------------------- | ------------------------ |
| [MySQL replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)           | Replication architecture |
| [Group Replication](https://dev.mysql.com/doc/refman/8.4/en/group-replication.html?utm_source=chatgpt.com)     | Coordinated replication  |
| [Backup and recovery](https://dev.mysql.com/doc/refman/8.4/en/backup-and-recovery.html?utm_source=chatgpt.com) | Recoverability           |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)   | Observability            |

### **Azure and governance**

| Resource                                                                                                                           | Subject                               |
| ---------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Azure Well-Architected Reliability](https://learn.microsoft.com/en-us/azure/well-architected/reliability/?utm_source=chatgpt.com) | Cloud reliability design              |
| [Azure SQL Database documentation](https://learn.microsoft.com/en-us/azure/azure-sql/database/?utm_source=chatgpt.com)             | Managed SQL reliability               |
| [Azure SQL Managed Instance](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/?utm_source=chatgpt.com)           | Managed instance architecture         |
| [Azure PostgreSQL Flexible Server](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/?utm_source=chatgpt.com)     | Managed PostgreSQL                    |
| [Azure MySQL Flexible Server](https://learn.microsoft.com/en-us/azure/mysql/flexible-server/?utm_source=chatgpt.com)               | Managed MySQL                         |
| [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/?utm_source=chatgpt.com)                                     | Cloud observability                   |
| [MAS Regulation](https://www.mas.gov.sg/regulation?utm_source=chatgpt.com)                                                         | Singapore financial-sector governance |

## **16.3 Complete DBRE mental model**

## **16.4 Essential engineering formulas**

| Concept                         | Formula                                                      |
| ------------------------------- | ------------------------------------------------------------ |
| Time-based availability         | \\(A=1-T\_{\text{down}}/T\_{\text{total}}\\)                 |
| Request-based SLI               | \\(SLI=N\_{\text{good}}/N\_{\text{eligible}}\\)              |
| Steady-state availability       | \\(A=MTBF/(MTBF+MTTR)\\)                                     |
| Failure-free survival           | \\(R(t)=e^{-\lambda t}\\)                                    |
| Independent serial dependencies | \\(A=\prod_i A_i\\)                                          |
| Independent parallel redundancy | \\(A=1-\prod_i(1-A_i)\\)                                     |
| Error budget                    | \\(B=1-SLO\\)                                                |
| Budget consumption              | \\(N\_{\text{bad}}/(N\_{\text{eligible}}B)\\)                |
| Burn rate                       | \\(BR=(1-SLI)/(1-SLO)\\)                                     |
| Little's Law                    | \\(L=\lambda W\\)                                            |
| M/M/1 response time             | \\(W=1/(\mu-\lambda)\\)                                      |
| Log retention growth            | \\(V=r\_{\text{log}}t\\)                                     |
| Replica catch-up time           | \\(T=B\_{\text{lag}}/(r\_{\text{replay}}-r\_{\text{log}})\\) |
| Storage exhaustion time         | \\(T=C\_{\text{free}}/r\_{\text{growth}}\\)                  |

Each mathematical model has assumptions. In particular, independence, constant rates, stable queues and linear growth should not be assumed without supporting evidence.

## **16.5 Key engineering conclusions**

| Principle            | What to retain                                          |
| -------------------- | ------------------------------------------------------- |
| Reliability          | More than database uptime                               |
| Availability         | Consumer-visible ability to use the service             |
| Durability           | Preservation of acknowledged committed data             |
| Correctness          | Preservation of transactional and business invariants   |
| Recoverability       | Demonstrated ability to restore usable data and service |
| SLO                  | Measurable reliability objective                        |
| Error budget         | Permitted service-level shortfall                       |
| RPO                  | Maximum acceptable recovery-point gap                   |
| RTO                  | Target service restoration duration                     |
| Failure domain       | Boundary of correlated failure                          |
| Redundancy           | Additional components                                   |
| Fault tolerance      | Ability to continue under defined failures              |
| Observability        | Evidence for understanding system behavior              |
| Capacity engineering | Prevention of overload-induced failures                 |
| Automation           | Reduction of repetitive operational work                |
| Recovery validation  | Proof of recoverability through actual exercises        |

The fundamental principle of DBRE is:

**Reliability must be designed, measured, tested and continuously improved. It cannot be established solely through architecture diagrams, vendor SLAs or successful backup-job notifications.**

## **16.6 Implementation status and limitations**

For this lesson, I selected BankDBRE as a new progressive capstone, with SQL Server as the primary reference engine and PostgreSQL and MySQL as comparative engines.

The architecture, SLO targets, recovery objectives, risk priorities and operating model are proposed educational designs rather than requirements taken from an existing banking deployment.

Five numerical regression checks were actually executed and passed. The full Python example, SQL laboratories, Prometheus configuration, Bicep example, cloud deployments and recovery procedures have not been independently executed.

The official documentation links are provided as study resources; their current contents, Azure service-tier guarantees and applicable regulatory requirements were not live-verified during this lesson.

# **Learning progress**

Master curriculum coverage

# **33 / 104 lessons**

# **31.7%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

1/12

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

2 phases covered · Phase 03 in progress · 71 lessons remaining. Coverage does not imply completion of every practical laboratory.

# **Next lesson — Lesson 34**

## **Database High Availability Architecture**

Lesson 33 established the principles and mathematics of database reliability. Lesson 34 will investigate the actual architectures that maintain database availability when infrastructure components fail.

We will examine how SQL Server, PostgreSQL and MySQL implement replication-based availability, failure detection, quorum, leadership, fencing, failover and application reconnection.

BankDBRE v0.2 — High-availability architecture milestone

### **Reusable lesson prompt**

Start Lesson 34 — Database High Availability Architecture. Continue Phase 03 Database Reliability Engineering with SQL Server Always On Availability Groups, Failover Cluster Instances, Windows Server Failover Clustering, PostgreSQL streaming replication, Patroni, distributed configuration stores, MySQL InnoDB Cluster, Group Replication, MySQL Router, Azure SQL Database and Azure SQL Managed Instance high availability, Azure PostgreSQL and MySQL Flexible Server HA, active-passive versus active-active architecture, synchronous versus asynchronous replication, quorum mathematics, majority voting, witnesses, failure detectors, heartbeats, network partitions, split brain, fencing, leases, leadership epochs, failover state machines, automatic versus manual failover, planned switchover, failback, replication lag, commit acknowledgment semantics, RPO and RTO measurement, connection routing, DNS, connection pooling, transaction retry and idempotency, failure-domain design, N+1 capacity, cascading failures, correlated failures, detailed mathematics, internal architecture diagrams, engine-specific configuration examples, production diagnostic queries, controlled failover laboratories, Python HA simulation, enterprise banking scenarios, architecture decision records and BankDBRE v0.1 to v0.2 implementation. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples. No knowledge assessment.

&#x20;Copy promptStart Lesson 34&#x20;
