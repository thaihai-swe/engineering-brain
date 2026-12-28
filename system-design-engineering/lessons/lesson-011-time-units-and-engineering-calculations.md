# **Lesson 011 — Time, Units, Data Sizes and Engineering Calculations**

## **Phase 02 — Performance, Mathematics and Measurement Fundamentals**

# **1. Lesson Context and Engineering Motivation**

In Phase 01, we established the foundations of system design, including requirements, system boundaries, architecture diagrams, correctness, state management and engineering trade-offs.

Phase 02 introduces the quantitative engineering foundations necessary to design, measure, optimize and operate large-scale systems.

A system architect must be able to translate business requirements into measurable resource requirements.

For example, suppose a bank processes:

- 10 million financial transactions per day.
- 100 million API requests per day.
- 500 million operational events per day.
- Seven years of financial records.
- Three physical copies of its primary financial data.
- 30% annual transaction growth.

Before selecting SQL Server, PostgreSQL, Redis, Kafka, Azure SQL, Azure Service Bus or Kubernetes, we need to determine the actual resource implications.

\#chatgpt-mermaid-\_r_bkv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bkv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bkv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bkv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bkv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bkv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bkv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bkv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bkv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bkv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bkv\_ p{margin:0;}#chatgpt-mermaid-\_r_bkv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bkv\_ .label text,#chatgpt-mermaid-\_r_bkv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ .node rect,#chatgpt-mermaid-\_r_bkv\_ .node circle,#chatgpt-mermaid-\_r_bkv\_ .node ellipse,#chatgpt-mermaid-\_r_bkv\_ .node polygon,#chatgpt-mermaid-\_r_bkv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .rough-node .label text,#chatgpt-mermaid-\_r_bkv\_ .node .label text,#chatgpt-mermaid-\_r_bkv\_ .image-shape .label,#chatgpt-mermaid-\_r_bkv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bkv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .rough-node .label,#chatgpt-mermaid-\_r_bkv\_ .node .label,#chatgpt-mermaid-\_r_bkv\_ .image-shape .label,#chatgpt-mermaid-\_r_bkv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bkv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bkv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bkv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bkv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bkv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bkv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bkv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bkv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bkv\_ .icon-shape,#chatgpt-mermaid-\_r_bkv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bkv\_ .icon-shape p,#chatgpt-mermaid-\_r_bkv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bkv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bkv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bkv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bkv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bkv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bkv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bkv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bkv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bkv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bkv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bkv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bkv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bkv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bkv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .node rect,#chatgpt-mermaid-\_r_bkv\_ .node circle,#chatgpt-mermaid-\_r_bkv\_ .node ellipse,#chatgpt-mermaid-\_r_bkv\_ .node polygon,#chatgpt-mermaid-\_r_bkv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bkv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bkv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bkv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bkv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business requirementsWorkload estimationEngineering calculationsCompute requirementsMemory requirementsStorage requirementsNetwork requirementsArchitecture alternativesControlled experimentsValidated capacity modelArchitecture refinement

Incorrect calculations can result in:

| Engineering mistake                  | Potential consequence                        |
| ------------------------------------ | -------------------------------------------- |
| Confusing bits with bytes            | Eightfold network sizing error               |
| Confusing GB with GiB                | Incorrect storage provisioning               |
| Using wall clocks for elapsed time   | Invalid latency measurements                 |
| Integer overflow                     | Incorrect capacity or financial calculations |
| Ignoring serialization overhead      | Underestimated network traffic               |
| Ignoring database indexes            | Insufficient database storage                |
| Ignoring replication                 | Underestimated infrastructure costs          |
| Using average instead of peak demand | Production overload                          |
| Ignoring annual growth               | Premature capacity exhaustion                |
| Excessive numerical precision        | False confidence in uncertain estimates      |

**Engineering principle:** Every numerical system design claim should have an explicit unit, measurement boundary, assumption and calculation method.

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisites**

This lesson builds upon Lessons 001–010.

| Previous lesson | Relevant foundation                |
| --------------- | ---------------------------------- |
| 001             | Systems and resource boundaries    |
| 002             | Components and interfaces          |
| 003             | Business workload requirements     |
| 004             | Measurable quality attributes      |
| 005             | Request-response communication     |
| 006             | State and persistence              |
| 007             | Correctness and invariants         |
| 008             | Component abstractions             |
| 009             | Architecture representation        |
| 010             | Trade-offs and capacity estimation |

## **2.2. Learning objectives**

By the end of this lesson, you should understand how to:

- Perform dimensionally correct engineering calculations.
- Convert between SI decimal units and IEC binary units.
- Distinguish network transmission rates from storage capacities.
- Understand CPU cycles, elapsed time and CPU consumption.
- Select appropriate clocks for performance measurements.
- Avoid integer overflow and floating-point precision errors.
- Calculate actual encoded and serialized data sizes.
- Estimate memory, network and database storage requirements.
- Model compression, replication, storage amplification and growth.
- Build reproducible C# and Python engineering experiments.
- Construct a complete quantitative banking capacity model.

# **3. Terminology and Foundational Concepts**

## **3.1. Fundamental engineering quantities**

| Quantity          | Common symbol | Unit                  |
| ----------------- | ------------- | --------------------- |
| Time              | \\(t\\)       | Seconds               |
| Data size         | \\(D\\)       | Bytes                 |
| Frequency         | \\(f\\)       | Hertz                 |
| Bandwidth         | \\(B\\)       | Bits/second           |
| Throughput        | \\(\lambda\\) | Operations/second     |
| Latency           | \\(L\\)       | Seconds/operation     |
| CPU demand        | \\(C\\)       | CPU-seconds/operation |
| Storage capacity  | \\(S\\)       | Bytes                 |
| Concurrency       | \\(N\\)       | In-flight operations  |
| Utilization       | \\(U\\)       | Dimensionless ratio   |
| Growth rate       | \\(g\\)       | Fraction per period   |
| Compression ratio | \\(R_c\\)     | Dimensionless ratio   |

A number without its unit is generally insufficient for engineering analysis.

For example, the statement that a database supports "10,000" has no meaning until we establish whether that means transactions per second, queries per second, connections, IOPS or megabytes per second.

## **3.2. Bits and bytes**

A bit represents a binary digit:

\\[ b\in\\{0,1\\} \\]

One byte contains eight bits:

\\[ 1\ B=8\ b \\]

The number of possible patterns represented by \\(n\\) bits is:

\\[ 2^n \\]

| Bits | Possible patterns          |
| ---- | -------------------------- |
| 1    | 2                          |
| 8    | 256                        |
| 16   | 65,536                     |
| 32   | 4,294,967,296              |
| 64   | 18,446,744,073,709,551,616 |

Case matters:

- `b` represents bits.
- `B` represents bytes.
- `Mb/s` represents megabits per second.
- `MB/s` represents megabytes per second.

Therefore:

\\[ 1000\ Mb/s=125\ MB/s \\]

This is the theoretical conversion before protocol overhead and other limitations.

## **3.3. SI decimal units**

The International System of Units uses powers of ten.

| Unit      | Symbol | Bytes         |
| --------- | ------ | ------------- |
| Byte      | B      | 1             |
| Kilobyte  | kB     | \\(10^3\\)    |
| Megabyte  | MB     | \\(10^6\\)    |
| Gigabyte  | GB     | \\(10^9\\)    |
| Terabyte  | TB     | \\(10^{12}\\) |
| Petabyte  | PB     | \\(10^{15}\\) |
| Exabyte   | EB     | \\(10^{18}\\) |
| Zettabyte | ZB     | \\(10^{21}\\) |
| Yottabyte | YB     | \\(10^{24}\\) |

The formal SI symbol for kilo is lowercase `k`. The spelling `KB` is commonly encountered in software but can be ambiguous.

## **3.4. IEC binary units**

IEC binary prefixes use powers of two.

| Unit     | Symbol | Bytes                     |
| -------- | ------ | ------------------------- |
| Kibibyte | KiB    | 1,024                     |
| Mebibyte | MiB    | 1,048,576                 |
| Gibibyte | GiB    | 1,073,741,824             |
| Tebibyte | TiB    | 1,099,511,627,776         |
| Pebibyte | PiB    | 1,125,899,906,842,624     |
| Exbibyte | EiB    | 1,152,921,504,606,846,976 |

General definitions:

\\[ SI_n=1000^n \\]

\\[ IEC_n=1024^n=2^{10n} \\]

## **3.5. Decimal versus binary divergence**

The relative difference between equivalent binary and decimal prefixes is:

\\[ Difference_n= \left( \frac{1024^n}{1000^n}-1 \right)\times100\\% \\]

| Comparison    | Binary unit is larger by |
| ------------- | ------------------------ |
| KiB versus kB | 2.40%                    |
| MiB versus MB | 4.86%                    |
| GiB versus GB | 7.37%                    |
| TiB versus TB | 9.95%                    |
| PiB versus PB | 12.59%                   |
| EiB versus EB | 15.29%                   |

0%5%10%15%20%KiBMiBGiBTiBPiBEiB

A storage device advertised as 1 TB contains approximately:

\\[ \frac{10^{12}}{2^{30}} =931.32\ GiB \\]

The difference does not represent missing physical storage. It represents different measurement units.

## **3.6. Interactive data-size converter**

Data size

FromTB

ToGiB

Converted data size

# **931.322574615 GiB**

| B   | 1,000,000,000,000 |
| --- | ----------------- |
| MB  | 1,000,000         |
| MiB | 953,674.316406    |
| GB  | 1,000             |
| GiB | 931.322574615     |
| TB  | 1                 |
| TiB | 0.909494701773    |

Uses floating-point arithmetic for engineering estimates, not exact arbitrary-precision accounting.

# **4. Conceptual Mental Models**

## **4.1. Orders of magnitude**

An order of magnitude represents a factor of ten.

\\[ 10^n \\]

| Magnitude     | Numerical value |
| ------------- | --------------- |
| \\(10^{-9}\\) | 0.000000001     |
| \\(10^{-6}\\) | 0.000001        |
| \\(10^{-3}\\) | 0.001           |
| \\(10^0\\)    | 1               |
| \\(10^3\\)    | 1,000           |
| \\(10^6\\)    | 1 million       |
| \\(10^9\\)    | 1 billion       |
| \\(10^{12}\\) | 1 trillion      |
| \\(10^{15}\\) | 1 quadrillion   |

Orders of magnitude allow architects to perform rapid feasibility checks without calculating every digit.

For example:

\\[ 10^7\ requests/day\times10^3\ bytes/request =10^{10}\ bytes/day \\]

Approximately 10 GB of request data per day.

## **4.2. Time scales in computer systems**

These ranges depend heavily on hardware, operating systems, network topology, caching and workload characteristics.

The important insight is that crossing a system boundary can increase latency by several orders of magnitude.

## **4.3. Human-scale analogy**

Suppose we scale one nanosecond to one human second.

| Computer time | Scaled human time     |
| ------------- | --------------------- |
| 1 ns          | 1 second              |
| 10 ns         | 10 seconds            |
| 100 ns        | 100 seconds           |
| 1 µs          | 16 minutes 40 seconds |
| 1 ms          | 11.57 days            |
| 100 ms        | 3.17 years            |
| 1 second      | 31.69 years           |

This explains why reducing unnecessary remote communication, memory access and storage I/O can be more valuable than optimizing a few arithmetic instructions.

## **4.4. The data lifecycle mental model**

One business transaction may have many physical representations.

\#chatgpt-mermaid-\_r_bm1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bm1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bm1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bm1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bm1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bm1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bm1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bm1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bm1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bm1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bm1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bm1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bm1\_ p{margin:0;}#chatgpt-mermaid-\_r_bm1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bm1\_ .label text,#chatgpt-mermaid-\_r_bm1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ .node rect,#chatgpt-mermaid-\_r_bm1\_ .node circle,#chatgpt-mermaid-\_r_bm1\_ .node ellipse,#chatgpt-mermaid-\_r_bm1\_ .node polygon,#chatgpt-mermaid-\_r_bm1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .rough-node .label text,#chatgpt-mermaid-\_r_bm1\_ .node .label text,#chatgpt-mermaid-\_r_bm1\_ .image-shape .label,#chatgpt-mermaid-\_r_bm1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bm1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .rough-node .label,#chatgpt-mermaid-\_r_bm1\_ .node .label,#chatgpt-mermaid-\_r_bm1\_ .image-shape .label,#chatgpt-mermaid-\_r_bm1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bm1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bm1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bm1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bm1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bm1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bm1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bm1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bm1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bm1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bm1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bm1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bm1\_ .icon-shape,#chatgpt-mermaid-\_r_bm1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bm1\_ .icon-shape p,#chatgpt-mermaid-\_r_bm1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bm1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bm1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bm1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bm1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bm1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bm1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bm1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bm1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bm1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bm1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bm1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bm1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bm1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bm1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bm1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bm1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .node rect,#chatgpt-mermaid-\_r_bm1\_ .node circle,#chatgpt-mermaid-\_r_bm1\_ .node ellipse,#chatgpt-mermaid-\_r_bm1\_ .node polygon,#chatgpt-mermaid-\_r_bm1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bm1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bm1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bm1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bm1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bm1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business transactionApplication objectSerialized requestNetwork framesDatabase recordsIndexesTransaction logReplicasBackupsAnalytics

A 200-byte business record does not imply that the system consumes only 200 bytes of storage, memory or network capacity.

Each representation has its own size and overhead.

# **5. Mathematical Foundations and Formal Definitions**

## **5.1. Dimensional analysis**

Dimensional analysis verifies that equations combine compatible physical or engineering quantities.

Consider:

\\[ DataVolume=Throughput\times Duration\times RecordSize \\]

Units:

\\[ \frac{records}{second} \times seconds \times\frac{bytes}{record} =bytes \\]

The intermediate units cancel correctly.

For example:

\\[ 5000\frac{records}{s} \times86400\ s \times250\frac{B}{record} \\]

\\[ =108,000,000,000\ B \\]

\\[ =108\ GB/day \\]

A dimensionally incorrect expression would be:

\\[ Throughput+RecordSize \\]

Adding records per second to bytes per record has no meaningful interpretation.

## **5.2. Time unit conversion**

| Unit                  | Symbol | Seconds        |
| --------------------- | ------ | -------------- |
| Picosecond            | ps     | \\(10^{-12}\\) |
| Nanosecond            | ns     | \\(10^{-9}\\)  |
| Microsecond           | µs     | \\(10^{-6}\\)  |
| Millisecond           | ms     | \\(10^{-3}\\)  |
| Second                | s      | 1              |
| Minute                | min    | 60             |
| Hour                  | h      | 3,600          |
| Day                   | d      | 86,400         |
| Week                  | wk     | 604,800        |
| 365-day planning year | yr     | 31,536,000     |

Calendar months and years are not fixed-duration units. Leap years, time zones and daylight-saving transitions matter for calendar calculations.

For capacity estimation, a 365-day year is often an acceptable explicit approximation.

## **5.3. Frequency and period**

Frequency is the number of cycles per second:

\\[ f=\frac{N}{t} \\]

The period of one cycle is:

\\[ T=\frac{1}{f} \\]

For a CPU operating at 3 GHz:

\\[ f=3\times10^9\ cycles/s \\]

\\[ T=\frac{1}{3\times10^9} \\]

\\[ T\approx0.3333\ ns \\]

## **5.4. CPU execution time**

A simplified CPU performance equation is:

\\[ T\_{CPU}= \frac{InstructionCount\times CPI}{ClockFrequency} \\]

Where CPI represents average cycles per retired instruction.

Suppose:

\\[ InstructionCount=10^9 \\]

\\[ CPI=1.5 \\]

\\[ f=3\times10^9 \\]

Then:

\\[ T\_{CPU}=0.5\ seconds \\]

Modern processors can execute multiple instructions per cycle, stall on memory access, change clock frequency and execute instructions out of order.

Therefore, CPU frequency alone is not a reliable measure of application performance.

## **5.5. Interactive CPU execution model**

CPU frequency

**3.0 GHz**

Instruction count

**1,000 million**

Average cycles per instruction

**1.5**

Clock period

# **0.333 ns**

Modeled CPU time

# **500.00 ms**

Total cycles

## **1.500 billion**

Instructions per cycle

## **0.67**

Single execution stream with constant average frequency and CPI. Excludes scheduling delays and external I/O.

## **5.6. Scientific notation**

Scientific notation represents a value as:

\\[ x=a\times10^n \\]

Where:

\\[ 1\leq |a|<10 \\]

For example:

\\[ 3,600,000,000=3.6\times10^9 \\]

It simplifies multiplication and division:

\\[ (2\times10^6)(4\times10^3) =8\times10^9 \\]

\\[ \frac{8\times10^{12}}{2\times10^6} =4\times10^6 \\]

## **5.7. Significant figures**

Suppose we estimate:

- 2 million transfers per day.
- Approximately 1,100 bytes per transfer.

The resulting estimate is:

\\[ 2.2\times10^9\ bytes/day \\]

Reporting `2,200,000,000.000000 bytes/day` would imply precision that does not exist in the input assumptions.

Use approximately 2.2 GB/day for architectural communication, while preserving sufficient internal precision for subsequent calculations.

## **5.8. Relative and absolute error**

Absolute error:

\\[ E\_{abs}=|x\_{measured}-x\_{reference}| \\]

Relative error:

\\[ E\_{rel}= \frac{|x\_{measured}-x\_{reference}|} {|x\_{reference}|} \\]

Percentage error:

\\[ E\_{\\%}=100E\_{rel} \\]

If estimated storage is 800 GB and actual storage is 1,000 GB:

\\[ E\_{abs}=200\ GB \\]

\\[ E\_{\\%}=20\\% \\]

The denominator must be explicitly defined. Relative error against the estimate would instead be 25%.

# **6. Internal Architecture and Component Mechanisms**

## **6.1. How computers measure time**

Modern systems contain several timing mechanisms.

\#chatgpt-mermaid-\_r_bmj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bmj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bmj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bmj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bmj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bmj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bmj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bmj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bmj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bmj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bmj\_ p{margin:0;}#chatgpt-mermaid-\_r_bmj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bmj\_ .label text,#chatgpt-mermaid-\_r_bmj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ .node rect,#chatgpt-mermaid-\_r_bmj\_ .node circle,#chatgpt-mermaid-\_r_bmj\_ .node ellipse,#chatgpt-mermaid-\_r_bmj\_ .node polygon,#chatgpt-mermaid-\_r_bmj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .rough-node .label text,#chatgpt-mermaid-\_r_bmj\_ .node .label text,#chatgpt-mermaid-\_r_bmj\_ .image-shape .label,#chatgpt-mermaid-\_r_bmj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bmj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .rough-node .label,#chatgpt-mermaid-\_r_bmj\_ .node .label,#chatgpt-mermaid-\_r_bmj\_ .image-shape .label,#chatgpt-mermaid-\_r_bmj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bmj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bmj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bmj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bmj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bmj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bmj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bmj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bmj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bmj\_ .icon-shape,#chatgpt-mermaid-\_r_bmj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bmj\_ .icon-shape p,#chatgpt-mermaid-\_r_bmj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bmj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bmj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bmj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bmj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bmj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bmj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bmj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bmj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bmj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bmj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bmj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bmj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bmj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bmj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .node rect,#chatgpt-mermaid-\_r_bmj\_ .node circle,#chatgpt-mermaid-\_r_bmj\_ .node ellipse,#chatgpt-mermaid-\_r_bmj\_ .node polygon,#chatgpt-mermaid-\_r_bmj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bmj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bmj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bmj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bmj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Hardware oscillatorsCPU and platform countersOperating system clocksourcesRTC and external timesynchronizationWall clockMonotonic clockProcess and thread CPUaccountingDateTimeOffset / time.timeStopwatch / perf_counter_nsProcess CPU time

Depending on the platform, operating systems may use invariant timestamp counters, platform timers and other hardware clock sources.

A hardware timestamp counter is not necessarily equivalent to the number of actual execution cycles consumed by a CPU core.

## **6.2. Wall-clock time**

Wall-clock time answers:

> What time is it?

Typical applications include financial transaction timestamps, audit records, event timestamps, scheduled jobs and human-readable logs.

Wall clocks can be adjusted by administrators, synchronization mechanisms and virtualization behavior.

Time-zone conversion may also change displayed local time.

## **6.3. Monotonic time**

Monotonic clocks answer:

> How much time has elapsed?

A monotonic clock does not move backward under its documented operating conditions.

Its reference point is generally unspecified.

\\[ Elapsed=t\_{end}-t\_{start} \\]

Only differences from the same compatible clock domain are meaningful.

Monotonic does not necessarily mean perfectly accurate, constant-rate or inclusive of system suspension. These properties depend on the underlying clock.

## **6.4. CPU time versus elapsed time**

Consider an API operation that takes 100 ms from start to finish.

The operation consumes 30 ms of CPU time, while the customer experiences 100 ms of latency.

For multithreaded processes, aggregate CPU time may exceed elapsed time.

For example, four threads each consuming one CPU-second concurrently can accumulate four CPU-seconds during approximately one elapsed second.

## **6.5. Timer resolution, precision and accuracy**

These are different properties.

| Property   | Meaning                                                      |
| ---------- | ------------------------------------------------------------ |
| Resolution | Smallest distinguishable increment                           |
| Precision  | Repeatability or numerical granularity, depending on context |
| Accuracy   | Closeness to the true reference value                        |
| Stability  | Consistency of clock behavior over time                      |
| Overhead   | Cost of obtaining a timestamp                                |

A clock API returning nanoseconds does not guarantee nanosecond accuracy.

Likewise, a .NET `DateTime` value has 100 ns tick granularity, but the actual system clock may update less frequently.

## **6.6. Unix timestamps**

Unix time conventionally represents elapsed POSIX seconds since:

```plaintext
1970-01-01T00:00:00Z
```

Common timestamp formats:

| Representation    | Example for 2026-01-01 UTC |
| ----------------- | -------------------------- |
| Unix seconds      | 1,767,225,600              |
| Unix milliseconds | 1,767,225,600,000          |
| Unix microseconds | 1,767,225,600,000,000      |
| Unix nanoseconds  | 1,767,225,600,000,000,000  |

POSIX time does not represent leap seconds as distinct ordinary elapsed seconds.

For distributed banking systems, timestamps should not be treated as sufficient evidence of causal ordering or transaction commit order. We will investigate logical clocks in Phase 10.

# **7. Detailed Algorithms and Execution Flows**

## **7.1. General unit conversion algorithm**

Convert the input into a canonical base unit, then convert to the destination unit.

\\[ Value\_{target} = Value\_{source} \times \frac{Factor\_{source}}{Factor\_{target}} \\]

For example:

\\[ 5\ GiB\rightarrow MB \\]

\\[ 5\times\frac{2^{30}}{10^6} =5368.70912\ MB \\]

\#chatgpt-mermaid-\_r_bmu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bmu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bmu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bmu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bmu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bmu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bmu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bmu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bmu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bmu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bmu\_ p{margin:0;}#chatgpt-mermaid-\_r_bmu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bmu\_ .label text,#chatgpt-mermaid-\_r_bmu\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ .node rect,#chatgpt-mermaid-\_r_bmu\_ .node circle,#chatgpt-mermaid-\_r_bmu\_ .node ellipse,#chatgpt-mermaid-\_r_bmu\_ .node polygon,#chatgpt-mermaid-\_r_bmu\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .rough-node .label text,#chatgpt-mermaid-\_r_bmu\_ .node .label text,#chatgpt-mermaid-\_r_bmu\_ .image-shape .label,#chatgpt-mermaid-\_r_bmu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bmu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .rough-node .label,#chatgpt-mermaid-\_r_bmu\_ .node .label,#chatgpt-mermaid-\_r_bmu\_ .image-shape .label,#chatgpt-mermaid-\_r_bmu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bmu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bmu\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmu\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmu\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bmu\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bmu\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bmu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bmu\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bmu\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bmu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bmu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bmu\_ .icon-shape,#chatgpt-mermaid-\_r_bmu\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bmu\_ .icon-shape p,#chatgpt-mermaid-\_r_bmu\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bmu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bmu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bmu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bmu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bmu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bmu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bmu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bmu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bmu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bmu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bmu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bmu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bmu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bmu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bmu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .node rect,#chatgpt-mermaid-\_r_bmu\_ .node circle,#chatgpt-mermaid-\_r_bmu\_ .node ellipse,#chatgpt-mermaid-\_r_bmu\_ .node polygon,#chatgpt-mermaid-\_r_bmu\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bmu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bmu\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bmu\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bmu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bmu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Input value and unitValidate quantity anddimensionConvert to canonical unitConvert to target unitApply output rounding policy

A robust converter must reject incompatible dimensions, such as converting milliseconds directly into gigabytes.

## **7.2. Measuring elapsed time**

Correct measurement procedure:

```plaintext
Prepare workload
Perform warm-up where appropriate

Read monotonic start timestamp
Execute workload
Read monotonic end timestamp

Calculate elapsed duration
Validate workload result
Record environmental conditions
Repeat experiment
```

Do not include unrelated initialization, logging or result formatting unless these are intentionally part of the measured workload.

## **7.3. Measuring extremely short operations**

Suppose an operation takes approximately 20 ns, but obtaining timestamps has comparable overhead.

Measuring a single operation may produce a misleading result.

Instead, execute a batch:

\\[ T\_{average}= \frac{T\_{batch}}{N} \\]

If one million operations take 30 ms:

\\[ T\_{average}= \frac{0.03}{10^6} =30\ ns \\]

This estimates amortized execution time, not the full latency distribution of individual operations.

The loop itself, compiler optimization and runtime behavior must also be considered.

## **7.4. Safe capacity calculation algorithm**

```plaintext
1. Define business event count.
2. Define measurement period.
3. Measure or estimate encoded record size.
4. Calculate logical data volume.
5. Add index and structural overhead.
6. Apply compression assumptions.
7. Apply replication requirements.
8. Estimate backup retention separately.
9. Apply growth model.
10. Add operational capacity headroom.
11. Validate assumptions experimentally.
```

The order matters because some overhead factors apply to different subsets of data.

For example, a backup policy may retain compressed snapshots of a database without retaining an equivalent copy of every replica.

# **8. Internal Diagrams — Data Representation, Encoding and Memory Layout**

## **8.1. Logical data versus physical representation**

Consider a banking transfer containing six fields.

| Field                 | Example                   |
| --------------------- | ------------------------- |
| Transfer ID           | 123456                    |
| Source account        | A001                      |
| Destination account   | A002                      |
| Amount in minor units | 10000                     |
| Currency              | SGD                       |
| Timestamp             | UTC transaction timestamp |

The same information can be represented as a C# object, Python dictionary, JSON document, binary message, relational database row or analytical columnar record.

Each representation has different physical characteristics.

## **8.2. Unicode terminology**

| Concept          | Meaning                                                  |
| ---------------- | -------------------------------------------------------- |
| Character        | Abstract textual element                                 |
| Code point       | Numeric identifier in Unicode                            |
| Code unit        | Basic storage unit of an encoding                        |
| Grapheme cluster | User-perceived character                                 |
| Encoding         | Mapping from text to code units or bytes                 |
| UTF-8            | Variable-length Unicode encoding using 8-bit code units  |
| UTF-16           | Variable-length Unicode encoding using 16-bit code units |
| UTF-32           | Encoding using 32-bit code units                         |

These concepts are not interchangeable.

A user-perceived character can consist of multiple Unicode code points. A Unicode code point can require multiple bytes.

## **8.3. UTF-8 internal representation**

UTF-8 uses between one and four bytes to represent a Unicode scalar value.

The leading bits indicate the encoded sequence length. Continuation bytes begin with the bit pattern `10`.

| Unicode scalar range                | UTF-8 bytes |
| ----------------------------------- | ----------- |
| U+0000–U+007F                       | 1           |
| U+0080–U+07FF                       | 2           |
| U+0800–U+FFFF, excluding surrogates | 3           |
| U+10000–U+10FFFF                    | 4           |

## **8.4. Actual Unicode encoding measurements**

The following values were measured using Python during this lesson.

| Text              | Code points | UTF-8 bytes | UTF-16LE bytes |
| ----------------- | ----------- | ----------- | -------------- |
| `BANK`            | 4           | 4           | 8              |
| `银行`              | 2           | 6           | 4              |
| `🏦`              | 1           | 4           | 4              |
| `é` — decomposed | 2           | 3           | 4              |
| `é` — composed    | 1           | 2           | 2              |

The two representations of `é` can appear identical to a user while having different code-point sequences and encoded lengths.

This has implications for database column limits, customer-name validation, search, normalization, message size limits and request fingerprints.

Normalization should be an explicit domain policy. Do not blindly normalize passwords, cryptographic material or opaque identifiers.

## **8.5. Memory alignment and padding**

Processors and runtimes often align fields to particular memory boundaries.

Consider this illustrative structure:

```csharp
struct Example
{
    public byte A;
    public long B;
    public byte C;
}
```

Its fields contain:

\\[ 1+8+1=10\ bytes \\]

Under a conventional sequential layout with eight-byte alignment, its total size can be 24 bytes.

The alignment function is:

\\[ AlignUp(x,a)=a\left\lceil\frac{x}{a}\right\rceil \\]

For power-of-two alignment, integer implementations can use:

```csharp
aligned = (size + alignment - 1)
          & ~(alignment - 1);
```

This requires valid positive power-of-two alignment and overflow-safe arithmetic.

Actual layout depends on the runtime, architecture, field types and layout configuration.

# **9. Worked Engineering Calculations**

## **9.1. Network bandwidth versus data transfer rate**

Suppose a server has a 10 Gbit/s network interface.

The theoretical byte rate is:

\\[ \frac{10\times10^9}{8} =1.25\times10^9\ B/s \\]

Therefore:

\\[ 10\ Gbit/s=1.25\ GB/s \\]

In binary units:

\\[ \frac{1.25\times10^9}{2^{20}} =1192.09\ MiB/s \\]

This is nominal line-rate conversion, not measured application goodput.

## **9.2. Transfer-time estimation**

The ideal transfer duration is:

\\[ T=\frac{8D}{B} \\]

Where:

- \\(D\\): data size in bytes.
- \\(B\\): network bandwidth in bits per second.

For a 100 GB database backup over a 1 Gbit/s connection:

\\[ T=\frac{8\times100\times10^9}{10^9} \\]

\\[ T=800\ seconds \\]

Approximately 13 minutes 20 seconds.

If effective utilization is 70%:

\\[ T=\frac{8D}{B\eta} \\]

\\[ T=\frac{800}{0.7} =1142.86\ seconds \\]

Approximately 19 minutes 3 seconds.

## **9.3. Interactive transfer-time calculator**

Data size

**100 GB**

Network bandwidth

**1,000 Mbit/s**

Effective bandwidth utilization

**70%**

Estimated transfer duration

# **0h 19m 2s**

Effective throughput

## **87.50 MB/s**

Ideal transfer duration

## **13.33 min**

Decimal data units. Assumes constant effective bandwidth and no additional startup or recovery delays.

## **9.4. Bandwidth-delay product — BDP**

The bandwidth-delay product estimates the amount of data that must be in flight to fully utilize a network path.

\\[ BDP=Bandwidth\times RTT \\]

For a 1 Gbit/s connection with 80 ms round-trip time:

\\[ BDP=10^9\times0.08 \\]

\\[ BDP=80,000,000\ bits \\]

\\[ BDP=10\ MB \\]

If a single connection can maintain only 1 MiB of unacknowledged data:

\\[ B\_{window}\approx \frac{8\times1048576}{0.08} \\]

\\[ B\_{window}\approx104.86\ Mbit/s \\]

A nominal 1 Gbit/s network path could therefore remain underutilized.

A simplified upper bound is:

\\[ B\_{effective}\leq \min\left(B\_{link},\frac{8W}{RTT}\right) \\]

TCP congestion control, receiver flow control, loss, protocol overhead and application behavior introduce additional constraints.

## **9.5. Daily and annual data volume**

Suppose a financial event stream generates:

- 5,000 events per second.
- 300 bytes per event.
- Continuous operation.

Daily volume:

\\[ 5000\times300\times86400 =129.6\ GB \\]

Annual volume:

\\[ 129.6\times365 =47,304\ GB \\]

\\[ =47.304\ TB/year \\]

Three retained physical copies require:

\\[ 47.304\times3 =141.912\ TB/year \\]

This excludes compression, indexes, filesystem overhead and backup copies.

## **9.6. Compression ratios**

Define compression ratio as:

\\[ R_c= \frac{UncompressedSize}{CompressedSize} \\]

Therefore:

\\[ CompressedSize= \frac{UncompressedSize}{R_c} \\]

A 4:1 compression ratio means:

\\[ CompressedSize=25\\%\times OriginalSize \\]

Space savings:

\\[ Savings= \left(1-\frac{1}{R_c}\right)\times100\\% \\]

| Compression ratio | Remaining size | Space savings |
| ----------------- | -------------- | ------------- |
| 1:1               | 100%           | 0%            |
| 1.5:1             | 66.67%         | 33.33%        |
| 2:1               | 50%            | 50%           |
| 4:1               | 25%            | 75%           |
| 10:1              | 10%            | 90%           |

Compression effectiveness depends on data entropy, repetition, encoding, algorithm, compression level and block size.

Encrypted or already compressed data often offers little additional compression.

## **9.7. Storage amplification**

Storage amplification describes physical storage relative to a defined logical dataset.

\\[ A_s= \frac{PhysicalStorage}{LogicalDataSize} \\]

Suppose:

| Component                 | Size   |
| ------------------------- | ------ |
| Logical table data        | 1 TB   |
| Indexes                   | 0.4 TB |
| Structural overhead       | 0.2 TB |
| Retained transaction logs | 0.1 TB |
| Total                     | 1.7 TB |

Then:

\\[ A_s=1.7 \\]

If three equivalent physical copies are retained:

\\[ PhysicalStorage=1.7\times3=5.1\ TB \\]

Storage amplification must be distinguished from write amplification, which measures physical bytes written relative to logical bytes written.

# **10. Architectural Alternatives and Engineering Trade-offs**

## **10.1. Serialization format comparison**

| Format             | Typical characteristics         | Trade-off                                       |
| ------------------ | ------------------------------- | ----------------------------------------------- |
| JSON               | Text-based, field names, UTF-8  | Readability versus size                         |
| XML                | Text-based, markup and metadata | Expressiveness versus verbosity                 |
| Protocol Buffers   | Schema-based binary encoding    | Compactness versus schema management            |
| MessagePack        | Binary representation           | Smaller payloads versus readability             |
| Avro               | Schema-oriented serialization   | Schema evolution and ecosystem requirements     |
| Parquet            | Columnar analytical storage     | Scan efficiency versus point-update suitability |
| Fixed-width binary | Predictable field layout        | Compactness versus flexibility                  |

There is no universally optimal representation.

JSON may be suitable for public APIs, Protocol Buffers for internal RPC, and Parquet for analytical storage.

## **10.2. Actual serialized banking record comparison**

I measured the following record using Python:

```json
{
  "id": 123456,
  "from": "A001",
  "to": "A002",
  "amountMinor": 10000,
  "currency": "SGD"
}
```

Default Python JSON

**85 bytes**

Compact JSON

**76 bytes**

Custom fixed-width binary

**27 bytes**

The fixed-width representation contains:

| Field                | Bytes |
| -------------------- | ----- |
| Unsigned 64-bit ID   | 8     |
| Source account       | 4     |
| Destination account  | 4     |
| Signed 64-bit amount | 8     |
| Currency             | 3     |
| Total                | 27    |

Relative reduction compared with compact JSON:

\\[ 1-\frac{27}{76} =64.47\\% \\]

The binary format achieves this by assuming fixed-length account identifiers, fixed-length currency codes and a predefined field layout.

It does not include schema identifiers, framing, checksums, version information or variable-length fields.

## **10.3. Compression versus CPU consumption**

Compression can reduce network and storage requirements while increasing CPU demand.

A simplified serial execution model is:

\\[ T\_{compressed}= T\_{compress}+ \frac{D}{R_cB}+ T\_{decompress} \\]

Here, \\(B\\) is expressed in bytes per second.

Compression improves end-to-end transfer time when:

\\[ T\_{compress}+T\_{decompress} < \frac{D}{B}\left(1-\frac{1}{R_c}\right) \\]

This is the compression break-even condition for a non-overlapping execution model.

For a 100 MB payload over a 100 MB/s link:

- Uncompressed transfer time: 1 second.
- Compression ratio: 4:1.
- Compressed transfer time: 250 ms.
- Maximum combined compression and decompression time for a net improvement: 750 ms.

Streaming pipelines may overlap compression and transmission, requiring a different model.

## **10.4. Resource optimization trade-offs**

| Optimization                 | Benefit                     | Potential cost                     |
| ---------------------------- | --------------------------- | ---------------------------------- |
| Compact serialization        | Reduced bandwidth           | Schema and tooling complexity      |
| Compression                  | Reduced storage and traffic | CPU and latency                    |
| Memory packing               | Reduced memory footprint    | Alignment or access penalties      |
| Batching                     | Lower per-record overhead   | Batch-fill latency                 |
| Replication                  | Availability and recovery   | Storage and network overhead       |
| Indexing                     | Faster queries              | Additional writes and storage      |
| High-precision timestamps    | Fine numerical granularity  | Larger representations or overflow |
| Arbitrary-precision integers | Large exact values          | Allocation and computational cost  |

# **11. Performance, Scalability and Capacity Modeling**

## **11.1. General resource demand model**

A workload consumes multiple resources simultaneously.

For operation type \\(i\\), define its resource demand vector:

\\[ D_i= \begin{bmatrix} CPUSeconds_i\\\ MemoryBytes_i\\\ DiskReadBytes_i\\\ DiskWriteBytes_i\\\ NetworkBytes_i \end{bmatrix} \\]

Given operation arrival rates \\(\lambda_i\\), the aggregate rate-based resource demand is:

\\[ R_j=\sum\_{i=1}^{n}\lambda_iD\_{ij} \\]

This applies to consumable resource demands such as CPU time, disk traffic and network traffic. Memory occupancy additionally depends on object lifetime, concurrency and retained state.

## **11.2. CPU capacity estimation**

Suppose the banking platform processes two operation types.

| Operation          | Peak rate | CPU demand per operation |
| ------------------ | --------- | ------------------------ |
| Balance inquiry    | 2,300 RPS | 0.5 ms                   |
| Financial transfer | 250 TPS   | 4 ms                     |

Balance inquiry CPU demand:

\\[ 2300\times0.0005=1.15 \\]

Transfer CPU demand:

\\[ 250\times0.004=1.0 \\]

Combined demand:

\\[ D\_{CPU}=2.15\ CPUSeconds/second \\]

At a target utilization of 70%:

\\[ Cores= \left\lceil\frac{2.15}{0.7}\right\rceil =4 \\]

This estimates four equivalent CPU cores under the assumed service demands.

It excludes runtime overhead, background processing, CPU quotas, contention, hardware differences and redundancy requirements.

## **11.3. Memory capacity estimation**

Memory requirements should be decomposed into retained and transient components.

\\[ M\_{total}= M\_{runtime}+ M\_{cache}+ M\_{connections}+ M\_{inflight}+ M\_{buffers}+ M\_{other} \\]

For in-flight operations:

\\[ M\_{inflight}=N\times M\_{request} \\]

Using Little's Law:

\\[ N=\lambda W \\]

Therefore:

\\[ M\_{inflight}=\lambda W M\_{request} \\]

Suppose:

- 10,000 requests per second.
- Average response time of 100 ms.
- Average retained memory per in-flight request of 64 KiB.

Then:

\\[ N=10000\times0.1=1000 \\]

\\[ M\_{inflight}=1000\times65536 \\]

\\[ M\_{inflight}=62.5\ MiB \\]

This excludes long-lived objects and memory retained by the allocator or garbage collector.

## **11.4. Capacity headroom**

Capacity headroom is the difference between provisioned capacity and expected resource consumption.

\\[ Headroom=Capacity-Demand \\]

\\[ HeadroomRatio= 1-\frac{Demand}{Capacity} \\]

If the desired maximum utilization is \\(u\\):

\\[ RequiredCapacity=\frac{Demand}{u} \\]

For 10 TB of occupied storage at a target utilization of 70%:

\\[ RequiredCapacity= \frac{10}{0.7} =14.286\ TB \\]

A common mistake is to multiply demand by 1.3:

\\[ 10\times1.3=13\ TB \\]

That provides 30% additional capacity relative to demand, but only 23.08% free capacity relative to the provisioned total.

The two definitions are different.

## **11.5. Exponential growth**

For constant annual growth:

\\[ V_t=V_0(1+g)^t \\]

For cumulative retained data across \\(n\\) years:

\\[ S_n=\sum\_{t=0}^{n-1}V_0(1+g)^t \\]

Using the geometric series:

\\[ S_n= V_0\frac{(1+g)^n-1}{g} \\]

For \\(g=0\\):

\\[ S_n=nV_0 \\]

Suppose the initial annual data generation is 1 TB and annual growth is 30%.

| Year | Annual generation | Cumulative generation |
| ---- | ----------------- | --------------------- |
| 1    | 1.000 TB          | 1.000 TB              |
| 2    | 1.300 TB          | 2.300 TB              |
| 3    | 1.690 TB          | 3.990 TB              |
| 4    | 2.197 TB          | 6.187 TB              |
| 5    | 2.856 TB          | 9.043 TB              |
| 6    | 3.713 TB          | 12.756 TB             |
| 7    | 4.827 TB          | 17.583 TB             |

Annual generationCumulative retained data

0 TB5 TB10 TB15 TB20 TB1234567

This model assumes stepwise annual growth, constant record size and no deletion within the modeled retention window.

## **11.6. Interactive long-term storage capacity planner**

**Database storage capacity model**

Initial daily records

**2,000,000**

Logical bytes per record

**1,100 B**

Annual growth

**30%**

Retention horizon

**7 years**

Index and structural overhead

**50%**

Compression ratio

**2.0:1**

Total physical copies

**3**

Target storage utilization

**70%**

Total modeled provisioned capacity

# **45.38 TB**

41.28 TiB

Retained logical data

**14.12 TB**

Compressed primary database

**10.59 TB**

Occupied replicated storage

**31.77 TB**

Provisioned storage with headroom

**45.38 TB**

Illustrative model applying uniform compression to data and indexes. Excludes separately retained backups, transaction logs and analytical copies.

# **12. Correctness, Numerical Precision and Engineering Invariants**

Numerical correctness is especially important in banking systems because rounding, overflow and unit errors can become financial correctness defects.

## **12.1. Integer representation**

An unsigned \\(n\\)-bit integer has the range:

\\[ 0\leq x\leq2^n-1 \\]

A signed two's-complement \\(n\\)-bit integer has the range:

\\[ -2^{n-1}\leq x\leq2^{n-1}-1 \\]

| C# type | Bits | Maximum value              |
| ------- | ---- | -------------------------- |
| `byte`  | 8    | 255                        |
| `short` | 16   | 32,767                     |
| `int`   | 32   | 2,147,483,647              |
| `uint`  | 32   | 4,294,967,295              |
| `long`  | 64   | 9,223,372,036,854,775,807  |
| `ulong` | 64   | 18,446,744,073,709,551,615 |

## **12.2. Integer overflow**

Consider a storage calculation:

```csharp
int records = 2_000_000;
int bytesPerRecord = 1_100;

int total = unchecked(records * bytesPerRecord);
```

The mathematically correct result is:

\\[ 2,200,000,000 \\]

However, this exceeds `int.MaxValue`.

Under unchecked 32-bit arithmetic:

\\[ 2,200,000,000-2^{32} =-2,094,967,296 \\]

The result becomes negative.

### **Incorrect widening**

```csharp
long total = records * bytesPerRecord;
```

This is still unsafe because the multiplication occurs using 32-bit operands before the result is widened.

### **Correct widening**

```csharp
long total = checked(
    (long)records * bytesPerRecord
);
```

### **Checked arithmetic**

```csharp
try
{
    int total = checked(
        records * bytesPerRecord
    );
}
catch (OverflowException)
{
    Console.WriteLine("Capacity overflow");
}
```

`checked` detects overflow for applicable integral arithmetic and conversions. It does not make binary floating-point arithmetic exact.

## **12.3. Arbitrary-precision integers**

C# provides `System.Numerics.BigInteger`.

```csharp
using System.Numerics;

BigInteger records =
    BigInteger.Pow(10, 15);

BigInteger bytesPerRecord = 100_000;

BigInteger total =
    records * bytesPerRecord;

Console.WriteLine(total);
```

Result:

```plaintext
100000000000000000000
```

Python integers support arbitrary precision by default, subject to available resources.

```python
records = 10**15
bytes_per_record = 100_000

total = records * bytes_per_record

print(total)
```

Arbitrary precision prevents fixed-width overflow, but not incorrect units, excessive memory consumption or invalid business values.

## **12.4. IEEE 754 floating-point representation**

A typical IEEE 754 binary64 value contains:

For normal finite values:

\\[ x=(-1)^s \times \left(1+\frac{F}{2^{52}}\right) \times2^{E-1023} \\]

Subnormal numbers, infinities and NaNs have special encodings.

The effective significand precision for normal values is 53 binary bits.

## **12.5. Why 0.1 is not exact in binary floating point**

A rational number has a terminating binary expansion only when its reduced denominator is a power of two.

\\[ 0.1=\frac{1}{10} \\]

Because 10 contains a factor of 5, its binary expansion repeats.

```python
print(0.1 + 0.2)
```

Expected result:

```plaintext
0.30000000000000004
```

This is a representation limitation, not a Python arithmetic defect.

## **12.6. Floating-point precision and timestamp magnitudes**

Binary64 represents every integer exactly up to:

\\[ 2^{53}=9,007,199,254,740,992 \\]

Beyond this boundary, adjacent integers cannot always be distinguished.

Current-era Unix nanosecond timestamps are approximately:

\\[ 1.8\times10^{18} \\]

At this magnitude, binary64 spacing is approximately 256 ns.

Consequently, storing Unix nanoseconds in a `double` can discard lower-order timestamp information.

Use integer timestamps where exact nanosecond values are required.

## **12.7. Interactive floating-point precision demonstration**

Binary exponent

**53**

Base value: 2^53

# **9,007,199,254,740,992**

| Representable spacing above base | 2 |
| -------------------------------- | - |
| Base + 1                         |   |
| Base + 2                         |   |
| Base + 3                         |   |
| Base + 4                         |   |
| Base + 8                         |   |
| Base + 16                        |   |
| Base + 128                       |   |
| Base + 256                       |   |

Uses JavaScript binary64 arithmetic, illustrating the same fundamental precision boundary as C# double and Python float.

## **12.8. Decimal arithmetic in financial systems**

C# `decimal` uses a decimal-scaled representation with a 96-bit integer coefficient.

Conceptually:

\\[ Value=(-1)^s\times Coefficient\times10^{-scale} \\]

The scale ranges from 0 to 28.

```csharp
decimal a = 0.1m;
decimal b = 0.2m;

Console.WriteLine(a + b);
```

Expected output:

```plaintext
0.3
```

Python provides the `decimal` module.

```python
from decimal import Decimal

a = Decimal("0.1")
b = Decimal("0.2")

print(a + b)
```

Construct decimal values from exact decimal strings or integers rather than from previously rounded binary floats.

## **12.9. Rounding policies**

| Policy                   | Description                      |
| ------------------------ | -------------------------------- |
| Toward zero              | Truncate fractional magnitude    |
| Toward positive infinity | Ceiling                          |
| Toward negative infinity | Floor                            |
| Half away from zero      | Midpoints increase magnitude     |
| Half to even             | Midpoints select the even result |

For example:

```csharp
decimal amount = 2.345m;

decimal even = Math.Round(
    amount,
    2,
    MidpointRounding.ToEven
);

decimal away = Math.Round(
    amount,
    2,
    MidpointRounding.AwayFromZero
);
```

Results:

```plaintext
ToEven: 2.34
AwayFromZero: 2.35
```

Financial rounding rules must be defined by the relevant product, currency and accounting policy.

## **12.10. Numerical engineering invariants**

| Invariant | Requirement                                                                    |
| --------- | ------------------------------------------------------------------------------ |
| INV01     | Data sizes cannot be negative                                                  |
| INV02     | Duration measurements cannot be negative within a valid monotonic clock domain |
| INV03     | Unit conversions preserve dimensions                                           |
| INV04     | Financial amounts use an approved exact representation                         |
| INV05     | Capacity calculations detect overflow                                          |
| INV06     | Compression ratios use a consistent definition                                 |
| INV07     | Provisioned capacity is not below modeled demand                               |
| INV08     | Timestamp precision is not silently discarded                                  |
| INV09     | Rounding follows an explicit policy                                            |
| INV10     | Estimated values are not represented as measured guarantees                    |

# **13. Failure Scenarios, Reliability and Security**

## **13.1. The signed 32-bit Unix timestamp problem**

The maximum signed 32-bit Unix timestamp is:

\\[ 2^{31}-1=2147483647 \\]

This corresponds to:

```plaintext
2038-01-19T03:14:07Z
```

Systems using signed 32-bit seconds can overflow after this point.

This is commonly known as the Year 2038 problem.

Use appropriately supported 64-bit timestamp representations and verify database, API and serialization compatibility.

## **13.2. Signed 64-bit nanosecond timestamp limits**

A signed 64-bit nanosecond timestamp can represent approximately:

\\[ \frac{2^{63}-1}{10^9} \approx9.22\times10^9\ seconds \\]

Approximately 292 years after the Unix epoch.

The upper boundary occurs in April 2262.

Increasing timestamp precision reduces the representable time range when the integer width remains fixed.

## **13.3. Timestamp unit mismatch**

Consider:

```plaintext
1767225600000
```

This is a Unix millisecond timestamp for January 1, 2026 UTC.

Interpreting it as seconds produces a radically different date or a range error.

Recommended interface contracts use explicit field names:

```json
{
  "createdAtUnixMs": 1767225600000
}
```

Or an unambiguous timestamp representation:

```json
{
  "createdAt": "2026-01-01T00:00:00Z"
}
```

## **13.4. Clock correction and distributed ordering**

Suppose two banking servers generate transaction timestamps.

Server BServer AServer BServer A#chatgpt-mermaid-\_r_bst\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bst\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bst\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bst\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bst\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bst\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bst\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bst\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bst\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bst\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bst\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bst\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bst\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bst\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bst\_ p{margin:0;}#chatgpt-mermaid-\_r_bst\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_bst\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bst\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bst\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_bst\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bst\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bst\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bst\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bst\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bst\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bst\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bst\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_bst\_ .labelText,#chatgpt-mermaid-\_r_bst\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bst\_ .loopText,#chatgpt-mermaid-\_r_bst\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bst\_ .sectionTitle,#chatgpt-mermaid-\_r_bst\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bst\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_bst\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bst\_ .noteText,#chatgpt-mermaid-\_r_bst\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_bst\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bst\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bst\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bst\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_bst\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_bst\_ .actor-man circle,#chatgpt-mermaid-\_r_bst\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_bst\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bst\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bst\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bst\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bst\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bst\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bst\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bst\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Local clock 12:00:00.100Local clock 11:59:59.950Transfer eventProcess received event

The receiver can record an earlier wall-clock timestamp than the sender because of clock skew.

This does not mean that the receive operation happened before the send operation.

Distributed correctness may require transaction sequence numbers, database commit positions, logical clocks or consensus-backed ordering.

## **13.5. Resource exhaustion caused by numerical errors**

| Failure                 | Example                                  | Mitigation                         |
| ----------------------- | ---------------------------------------- | ---------------------------------- |
| Integer overflow        | Negative allocation size                 | Checked arithmetic                 |
| Unit mismatch           | Milliseconds treated as seconds          | Explicit duration types            |
| Unbounded payload       | Excessive request body                   | Size limits                        |
| Decompression bomb      | Small compressed input expands massively | Bound decompressed output          |
| Incorrect length prefix | Excessive buffer allocation              | Validate framing before allocation |
| Clock adjustment        | Incorrect timeout calculation            | Monotonic elapsed timing           |
| Excessive precision     | Timestamp loses integer information      | Exact integer representation       |
| Rounding inconsistency  | Reconciliation mismatch                  | Shared rounding policy             |
| Storage underestimation | Disk exhaustion                          | Capacity monitoring and headroom   |

## **13.6. Security and numerical validation**

Treat externally supplied sizes, counts, offsets and durations as untrusted.

```csharp
static int ValidatePayloadSize(long size)
{
    const int MaxPayload = 1_048_576;

    if (size < 0 || size > MaxPayload)
    {
        throw new ArgumentOutOfRangeException(
            nameof(size)
        );
    }

    return checked((int)size);
}
```

Validate before allocating memory, decompressing content or multiplying externally supplied counts.

# **14. Technology Comparison and Implementation Investigation**

## **14.1. C# and Python timing APIs**

| Purpose                  | C#/.NET                      | Python                       |
| ------------------------ | ---------------------------- | ---------------------------- |
| UTC wall-clock timestamp | `DateTime.UtcNow`            | `datetime.now(timezone.utc)` |
| Offset-aware timestamp   | `DateTimeOffset.UtcNow`      | Timezone-aware `datetime`    |
| Elapsed duration         | `Stopwatch`                  | `time.perf_counter_ns()`     |
| Monotonic timeout        | `Stopwatch` / `TimeProvider` | `time.monotonic_ns()`        |
| Process CPU time         | `Process.TotalProcessorTime` | `time.process_time_ns()`     |
| Thread CPU time          | Platform/runtime APIs        | `time.thread_time_ns()`      |
| Duration representation  | `TimeSpan`                   | `datetime.timedelta`         |
| Unix timestamp           | `ToUnixTimeMilliseconds()`   | `time.time_ns()`             |

## **14.2. .NET DateTime**

`DateTime` represents a date and time with 100 ns tick granularity.

\\[ 1\ second=10,000,000\ DateTimeTicks \\]

Its `Kind` property distinguishes:

- UTC.
- Local.
- Unspecified.

```csharp
DateTime utc = DateTime.UtcNow;

Console.WriteLine(utc.ToString("O"));
Console.WriteLine(utc.Ticks);
Console.WriteLine(utc.Kind);
```

A `DateTime` tick is a representation unit. It is not a CPU cycle or a guarantee of clock accuracy.

## **14.3. DateTimeOffset**

`DateTimeOffset` combines a date and time with a UTC offset.

```csharp
var timestamp = new DateTimeOffset(
    2026, 1, 1,
    8, 0, 0,
    TimeSpan.FromHours(8)
);

Console.WriteLine(timestamp.UtcDateTime);
Console.WriteLine(
    timestamp.ToUnixTimeMilliseconds()
);
```

The represented instant is midnight UTC.

A UTC offset is not a complete time-zone identifier. It does not contain historical or future daylight-saving rules.

## **14.4. TimeSpan**

`TimeSpan` represents a duration.

```csharp
TimeSpan duration =
    TimeSpan.FromMilliseconds(1500);

Console.WriteLine(duration.Milliseconds);
Console.WriteLine(duration.TotalMilliseconds);
Console.WriteLine(duration.TotalSeconds);
```

Expected results:

```plaintext
500
1500
1.5
```

`Milliseconds` is the millisecond component of the duration. `TotalMilliseconds` represents the complete duration in milliseconds.

Confusing these properties can produce serious performance measurement errors.

## **14.5. Stopwatch**

`Stopwatch` provides elapsed-time measurement using the platform's supported performance counter.

```csharp
long start = Stopwatch.GetTimestamp();

// Execute operation.

TimeSpan elapsed =
    Stopwatch.GetElapsedTime(start);
```

The counter conversion is:

\\[ ElapsedSeconds= \frac{EndTicks-StartTicks}{Stopwatch.Frequency} \\]

`Stopwatch` ticks are not necessarily 100 ns ticks.

```csharp
Console.WriteLine(Stopwatch.Frequency);
Console.WriteLine(Stopwatch.IsHighResolution);
```

## **14.6. Python clock APIs**

```python
import time

print(time.get_clock_info("time"))
print(time.get_clock_info("monotonic"))
print(time.get_clock_info("perf_counter"))
print(time.get_clock_info("process_time"))
```

Actual environment observed in this lesson:

| Property                           | Measured environment             |
| ---------------------------------- | -------------------------------- |
| Python version                     | 3.13.5                           |
| Architecture                       | x86-64                           |
| Performance counter implementation | `clock_gettime(CLOCK_MONOTONIC)` |
| Monotonic                          | True                             |
| Adjustable                         | False                            |
| Reported resolution                | 1 ns                             |

The reported resolution does not establish actual timing accuracy or the minimum observable difference between successive measurements.

## **14.7. Memory measurement APIs**

| API                                         | What it measures                                                 |
| ------------------------------------------- | ---------------------------------------------------------------- |
| C# `Unsafe.SizeOf<T>()`                     | Size of the represented type; reference size for reference types |
| C# `Marshal.SizeOf<T>()`                    | Unmanaged marshaled representation size                          |
| C# `GC.GetTotalMemory()`                    | Approximate managed heap allocation                              |
| C# `GC.GetAllocatedBytesForCurrentThread()` | Managed allocation counter for current thread                    |
| Python `sys.getsizeof()`                    | Shallow object size                                              |
| Python `tracemalloc`                        | Traced Python memory allocations                                 |
| Operating-system RSS                        | Resident process memory                                          |

These measurements answer different questions.

The size of an object reference does not represent the complete memory occupied by the referenced object graph.

## **14.8. Actual Python object-size observations**

| Python object    | Shallow size |
| ---------------- | ------------ |
| Integer `0`      | 28 B         |
| Integer `2**60`  | 36 B         |
| String `"BANK"`  | 45 B         |
| Bytes `b"BANK"`  | 37 B         |
| Empty list       | 56 B         |
| List `[1, 2, 3]` | 88 B         |
| Empty dictionary | 64 B         |

These are actual `sys.getsizeof()` observations from the available CPython environment.

They are not universal Python object sizes, nor do they include every referenced object or allocator overhead.

# **15. Practical Standalone C#/.NET and Python Implementations**

## **15.1. C# engineering calculation laboratory**

Create a standalone console application using .NET 8 or later.

```bash
dotnet new console -n EngineeringUnitsLab
cd EngineeringUnitsLab
```

Replace `Program.cs` with:

```csharp

using System;
using System.Diagnostics;
using System.Numerics;
using System.Text;

public static class EngineeringMath
{
    public const long SecondsPerDay = 86_400;
    public const int DaysPerYear = 365;

    public static BigInteger DataVolume(
        BigInteger records,
        BigInteger bytesPerRecord)
    {
        if (records < 0 || bytesPerRecord < 0)
            throw new ArgumentOutOfRangeException();

        return records * bytesPerRecord;
    }

    public static decimal ToGB(decimal bytes)
        => bytes / 1_000_000_000m;

    public static decimal ToGiB(decimal bytes)
        => bytes / 1_073_741_824m;

    public static decimal ToTB(decimal bytes)
        => bytes / 1_000_000_000_000m;

    public static decimal TransferSeconds(
        decimal bytes,
        decimal bitsPerSecond,
        decimal efficiency = 1m)
    {
        if (bytes < 0 ||
            bitsPerSecond <= 0 ||
            efficiency <= 0 ||
            efficiency > 1)
        {
            throw new ArgumentOutOfRangeException();
        }

        return checked(
            bytes * 8m /
            (bitsPerSecond * efficiency)
        );
    }

    public static decimal RetainedVolume(
        decimal annualBytes,
        decimal growth,
        int years)
    {
        if (annualBytes < 0 ||
            growth < -1 ||
            years < 0)
        {
            throw new ArgumentOutOfRangeException();
        }

        decimal total = 0;
        decimal current = annualBytes;

        for (int i = 0; i < years; i++)
        {
            total = checked(total + current);

            if (i + 1 < years)
            {
                current = checked(
                    current * (1 + growth)
                );
            }
        }

        return total;
    }

    public static decimal ProvisionedCapacity(
        decimal occupiedBytes,
        decimal targetUtilization)
    {
        if (occupiedBytes < 0 ||
            targetUtilization <= 0 ||
            targetUtilization > 1)
        {
            throw new ArgumentOutOfRangeException();
        }

        return decimal.Ceiling(
            occupiedBytes / targetUtilization
        );
    }

    public static long AlignUp(
        long size,
        long alignment)
    {
        if (size < 0 || alignment <= 0)
            throw new ArgumentOutOfRangeException();

        long remainder = size % alignment;

        return remainder == 0
            ? size
            : checked(size + alignment - remainder);
    }
}

public static class Program
{
    public static void Main()
    {
        BigInteger dailyBytes =
            EngineeringMath.DataVolume(
                2_000_000,
                1_100
            );

        Console.WriteLine(
            $"Daily bytes: {dailyBytes:N0}"
        );

        Console.WriteLine(
            $"Daily GB: " +
            $"{EngineeringMath.ToGB((decimal)dailyBytes):F3}"
        );

        Console.WriteLine(
            $"Daily GiB: " +
            $"{EngineeringMath.ToGiB((decimal)dailyBytes):F3}"
        );

        decimal annualBytes =
            (decimal)dailyBytes * 365;

        decimal retained =
            EngineeringMath.RetainedVolume(
                annualBytes,
                0.30m,
                7
            );

        Console.WriteLine(
            $"Seven-year logical TB: " +
            $"{EngineeringMath.ToTB(retained):F3}"
        );

        decimal transferTime =
            EngineeringMath.TransferSeconds(
                100_000_000_000m,
                1_000_000_000m,
                0.70m
            );

        Console.WriteLine(
            $"Transfer seconds: {transferTime:F3}"
        );

        string text = "银行🏦";

        Console.WriteLine(
            $"UTF-16 code units: {text.Length}"
        );

        Console.WriteLine(
            $"UTF-8 bytes: " +
            $"{Encoding.UTF8.GetByteCount(text)}"
        );

        Console.WriteLine(
            $"Aligned 17 bytes: " +
            $"{EngineeringMath.AlignUp(17, 8)}"
        );

        Console.WriteLine(
            $"Stopwatch frequency: " +
            $"{Stopwatch.Frequency}"
        );
    }
}

```

Expected deterministic results:

```plaintext
Daily bytes: 2,200,000,000
Daily GB: 2.200
Daily GiB: 2.049
Seven-year logical TB: 14.119
Transfer seconds: 1142.857
UTF-16 code units: 4
UTF-8 bytes: 10
Aligned 17 bytes: 24
```

The `Stopwatch.Frequency` value depends on the execution environment.

## **15.2. Strongly typed engineering quantities**

Raw numerical values make it easy to confuse bytes, bits, seconds and milliseconds.

A lightweight approach is to introduce explicit types.

```csharp
public readonly record struct ByteCount
{
    public long Value { get; }

    public ByteCount(long value)
    {
        if (value < 0)
            throw new ArgumentOutOfRangeException();

        Value = value;
    }
}

public readonly record struct BitsPerSecond
{
    public long Value { get; }

    public BitsPerSecond(long value)
    {
        if (value <= 0)
            throw new ArgumentOutOfRangeException();

        Value = value;
    }
}

public static class NetworkMath
{
    public static TimeSpan TransferDuration(
        ByteCount data,
        BitsPerSecond bandwidth)
    {
        if (bandwidth.Value <= 0)
            throw new ArgumentOutOfRangeException();

        double seconds =
            data.Value * 8.0 / bandwidth.Value;

        return TimeSpan.FromSeconds(seconds);
    }
}
```

Usage:

```csharp
var duration = NetworkMath.TransferDuration(
    new ByteCount(100_000_000_000),
    new BitsPerSecond(1_000_000_000)
);
```

This prevents accidental argument substitution between the two quantity types at compile time.

Production implementations should also define range, rounding and overflow policies. Value types can be default-initialized, so constructors alone cannot guarantee every invariant.

## **15.3. C# elapsed-time and CPU-time experiment**

```csharp
using System.Diagnostics;

static void Measure(string name, Action workload)
{
    using var process = Process.GetCurrentProcess();

    TimeSpan cpuStart =
        process.TotalProcessorTime;

    long start = Stopwatch.GetTimestamp();

    workload();

    TimeSpan elapsed =
        Stopwatch.GetElapsedTime(start);

    TimeSpan cpuUsed =
        process.TotalProcessorTime - cpuStart;

    Console.WriteLine(
        $"{name}: " +
        $"Wall={elapsed.TotalMilliseconds:F3} ms, " +
        $"CPU={cpuUsed.TotalMilliseconds:F3} ms"
    );
}

Measure("Sleep", () =>
{
    Thread.Sleep(100);
});

Measure("CPU", () =>
{
    long total = 0;

    for (long i = 0; i < 10_000_000; i++)
    {
        total += i;
    }

    GC.KeepAlive(total);
});
```

This is a basic educational experiment, not a rigorous .NET microbenchmark. JIT compilation, process-wide CPU accounting and timer granularity can influence results.

## **15.4. Python exact arithmetic reference**

```python

from decimal import Decimal, localcontext
from fractions import Fraction


SECONDS_PER_DAY = 86_400
DAYS_PER_YEAR = 365


def data_volume(records: int, record_bytes: int) -> int:
    if type(records) is not int or type(record_bytes) is not int:
        raise TypeError("Integer quantities required")

    if records < 0 or record_bytes < 0:
        raise ValueError("Negative data quantity")

    return records * record_bytes


def transfer_seconds(
    data_bytes: int,
    bits_per_second: int,
    efficiency: Fraction = Fraction(1)
) -> Fraction:

    if data_bytes < 0 or bits_per_second <= 0:
        raise ValueError("Invalid transfer parameters")

    if not 0 < efficiency <= 1:
        raise ValueError("Invalid efficiency")

    return (
        Fraction(data_bytes * 8, bits_per_second)
        / efficiency
    )


def retained_volume(
    annual_bytes: int,
    growth: Decimal,
    years: int
) -> Decimal:

    if annual_bytes < 0 or growth < -1 or years < 0:
        raise ValueError("Invalid growth parameters")

    with localcontext() as ctx:
        ctx.prec = 50

        return sum(
            (
                Decimal(annual_bytes)
                * (1 + growth) ** i
                for i in range(years)
            ),
            Decimal(0)
        )


def align_up(size: int, alignment: int) -> int:
    if size < 0 or alignment <= 0:
        raise ValueError("Invalid alignment")

    return ((size + alignment - 1) // alignment) * alignment


daily = data_volume(2_000_000, 1_100)

annual = daily * DAYS_PER_YEAR

retained = retained_volume(
    annual,
    Decimal("0.30"),
    7
)

duration = transfer_seconds(
    100_000_000_000,
    1_000_000_000,
    Fraction(7, 10)
)

print("Daily bytes:", daily)
print("Retained TB:", retained / Decimal(10**12))
print("Transfer seconds:", float(duration))
print("Aligned size:", align_up(17, 8))

```

The use of `Fraction` preserves exact rational transfer-time calculations until conversion to a display format.

`Decimal` uses a finite configurable precision context, so it is not automatically unlimited-precision arithmetic.

# **16. Enterprise Banking Engineering Scenario — Complete Capacity Estimation Case Study**

We will extend the **conceptual banking architecture from Lesson 010**, without extending a cumulative software project.

## **16.1. Business workload assumptions**

| Parameter                                 | Planning assumption |
| ----------------------------------------- | ------------------- |
| Registered customers                      | 5 million           |
| Daily active customers                    | 500,000             |
| Daily committed transfers                 | 2 million           |
| Daily balance inquiries                   | 20 million          |
| Total modeled daily API requests          | 22 million          |
| Peak-to-average factor                    | 10                  |
| Annual growth                             | 30%                 |
| Financial retention horizon               | 7 years             |
| Average API request and response combined | 1,500 B             |
| Physical financial database copies        | 3                   |
| Target storage utilization                | 70%                 |

These are illustrative workload assumptions, not production observations or regulatory requirements.

## **16.2. Capacity modeling architecture**

\#chatgpt-mermaid-\_r_bvf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bvf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bvf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bvf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bvf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bvf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bvf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bvf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bvf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bvf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bvf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bvf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bvf\_ p{margin:0;}#chatgpt-mermaid-\_r_bvf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bvf\_ .label text,#chatgpt-mermaid-\_r_bvf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ .node rect,#chatgpt-mermaid-\_r_bvf\_ .node circle,#chatgpt-mermaid-\_r_bvf\_ .node ellipse,#chatgpt-mermaid-\_r_bvf\_ .node polygon,#chatgpt-mermaid-\_r_bvf\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .rough-node .label text,#chatgpt-mermaid-\_r_bvf\_ .node .label text,#chatgpt-mermaid-\_r_bvf\_ .image-shape .label,#chatgpt-mermaid-\_r_bvf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bvf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .rough-node .label,#chatgpt-mermaid-\_r_bvf\_ .node .label,#chatgpt-mermaid-\_r_bvf\_ .image-shape .label,#chatgpt-mermaid-\_r_bvf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bvf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bvf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bvf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bvf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bvf\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bvf\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bvf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bvf\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bvf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bvf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bvf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bvf\_ .icon-shape,#chatgpt-mermaid-\_r_bvf\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bvf\_ .icon-shape p,#chatgpt-mermaid-\_r_bvf\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bvf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bvf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bvf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bvf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bvf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bvf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bvf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bvf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bvf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bvf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bvf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bvf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bvf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bvf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bvf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bvf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .node rect,#chatgpt-mermaid-\_r_bvf\_ .node circle,#chatgpt-mermaid-\_r_bvf\_ .node ellipse,#chatgpt-mermaid-\_r_bvf\_ .node polygon,#chatgpt-mermaid-\_r_bvf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bvf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bvf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bvf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bvf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bvf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking clientsGatewayApplication replicasPrimary financial databaseApplication memory andcacheReplica 1Replica 2Backup storageMessaging infrastructureAnalytical storageOperational telemetryAPI trafficFinancial transactionsReplication trafficReplication trafficBackup dataOutbox eventsFinancial export

Every arrow represents a potential bandwidth requirement. Every retained component represents a storage or memory requirement.

## **16.3. API traffic estimation**

Total daily application payload:

\\[ 22,000,000\times1500 =33,000,000,000\ B \\]

\\[ =33\ GB/day \\]

Annual application payload:

\\[ 33\times365=12.045\ TB/year \\]

Average aggregate payload bandwidth:

\\[ B\_{avg}= \frac{33\times10^9\times8}{86400} \\]

\\[ B\_{avg}=3.056\ Mbit/s \\]

Estimated peak:

\\[ B\_{peak}=3.056\times10 \\]

\\[ B\_{peak}=30.556\ Mbit/s \\]

If protocol overhead adds an illustrative 20%:

\\[ B\_{wire}=30.556\times1.2 =36.667\ Mbit/s \\]

At a target utilization of 70%:

\\[ B\_{provisioned}= \frac{36.667}{0.7} =52.38\ Mbit/s \\]

This is an aggregate bidirectional traffic estimate for the modeled API boundary. Full-duplex network provisioning should evaluate inbound and outbound directions separately.

## **16.4. Financial record size estimation**

Assume each committed transfer produces:

| Record type         | Count | Bytes per record | Total bytes |
| ------------------- | ----- | ---------------- | ----------- |
| Transfer record     | 1     | 200              | 200         |
| Journal entry       | 2     | 120              | 240         |
| Idempotency receipt | 1     | 160              | 160         |
| Outbox event        | 1     | 500              | 500         |
| Total               | 5     | —                | 1,100       |

Daily logical data generation:

\\[ 2,000,000\times1100 =2.2\ GB \\]

**Daily financial data composition**

Transfer records

**0.40 GB**

Journal entries

**0.48 GB**

Idempotency receipts

**0.32 GB**

Outbox events

**1.00 GB**

Total logical generation

**2.20 GB/day**

## **16.5. Annual financial data**

| Record type          | Annual logical volume |
| -------------------- | --------------------- |
| Transfers            | 146 GB                |
| Financial journal    | 175.2 GB              |
| Idempotency receipts | 116.8 GB              |
| Outbox events        | 365 GB                |
| Total                | 803 GB                |

Financial journals, idempotency records and outbox events should generally have independently justified retention policies.

For this first conservative model, all four are retained throughout the seven-year horizon.

## **16.6. Index and structural overhead**

Assume:

- Index overhead: 35% of logical data.
- Database structural overhead: 15% of logical data.

Combined factor:

\\[ A=1+0.35+0.15=1.5 \\]

Initial annual uncompressed database growth:

\\[ 803\times1.5=1204.5\ GB \\]

Assume an effective compression ratio of 2:1 across the combined representation:

\\[ S\_{primary}= \frac{1204.5}{2} =602.25\ GB/year \\]

Actual compression must be measured separately for tables, indexes and different record distributions.

## **16.7. Seven-year storage growth**

The cumulative growth multiplier is:

\\[ F_7= \frac{1.3^7-1}{0.3} =17.582839 \\]

Logical retained data:

\\[ S\_{logical}=803\times17.582839 \\]

\\[ S\_{logical}=14.119\ TB \\]

0 TB2 TB4 TB6 TB1234567

## **16.8. Replication and provisioned database capacity**

Compressed primary database:

\\[ S\_{primary}= 14.119\times\frac{1.5}{2} \\]

\\[ S\_{primary}=10.589\ TB \\]

Three physical copies:

\\[ S\_{replicated}=10.589\times3 \\]

\\[ S\_{replicated}=31.768\ TB \\]

At 70% target utilization:

\\[ S\_{provisioned}= \frac{31.768}{0.7} \\]

\\[ S\_{provisioned}=45.383\ TB \\]

Seven-year logical data

# **14.12 TB**

Compressed primary

# **10.59 TB**

Occupied replicated storage

# **31.77 TB**

Provisioned database storage

# **45.38 TB**

Headroom

Primary

Two replicas

Free capacity

These figures were calculated from the stated model. They are not measurements of a deployed financial database.

## **16.9. Backup capacity**

Assume four independently retained full backup images, each occupying 60% of the modeled primary database size.

\\[ S\_{backup}=4\times10.589\times0.6 \\]

\\[ S\_{backup}=25.414\ TB \\]

This excludes differential backups, transaction-log backups, backup versioning and immutable retention overhead.

Managed snapshot implementations may use incremental storage or deduplication. Therefore, this full-image model must not be interpreted as a specific Azure backup billing estimate.

## **16.10. Backup restoration bandwidth**

Restoring a 6.354 TB backup image within 30 minutes would require ideal sustained transfer bandwidth of:

\\[ B=\frac{6.354\times10^{12}\times8}{1800} \\]

\\[ B\approx28.24\ Gbit/s \\]

At 70% effective utilization:

\\[ B\_{nominal}\approx40.34\ Gbit/s \\]

This calculation exposes an important architectural constraint.

A 30-minute RTO may be incompatible with a conventional full backup restore, even before decompression, database recovery, integrity checks and application validation.

A warm or hot standby architecture may therefore be necessary.

## **16.11. Database replication bandwidth**

Assume each committed transfer generates 1,500 bytes of replication traffic per secondary.

Average transfer rate:

\\[ \lambda=\frac{2,000,000}{86400} =23.148\ TPS \\]

Peak rate:

\\[ \lambda\_{peak}=231.48\ TPS \\]

For two secondary copies:

\\[ B\_{replication}= 231.48\times1500\times8\times2 \\]

\\[ B\_{replication}=5.556\ Mbit/s \\]

This is an illustrative log-generation model.

Actual replication bandwidth depends on transaction log records, page changes, index maintenance, compression, protocol framing, retries and replication topology.

## **16.12. Application memory sizing**

Suppose six application replicas are deployed.

Each replica has the following assumed memory demands:

| Component                        | Memory per replica |
| -------------------------------- | ------------------ |
| Runtime and application baseline | 350 MiB            |
| Database and network buffers     | 128 MiB            |
| Application cache                | 512 MiB            |
| In-flight requests               | 64 MiB             |
| Telemetry buffers                | 64 MiB             |
| Other retained allocations       | 128 MiB            |
| Total                            | 1,246 MiB          |

At 70% target memory utilization:

\\[ M\_{instance}= \frac{1246}{0.7} =1780\ MiB \\]

A possible initial allocation is 2 GiB per replica.

For six replicas:

\\[ M\_{cluster}=12\ GiB \\]

This is a planning candidate. Actual managed heap behavior, native allocations, container limits and garbage-collection requirements must be measured.

## **16.13. Account cache sizing**

Suppose all five million customer cache entries require 256 bytes of logical payload.

\\[ M\_{logical}=5,000,000\times256 \\]

\\[ M\_{logical}=1.28\ GB \\]

\\[ =1.192\ GiB \\]

Assume a measured-or-estimated overhead factor of 2.5 for keys, metadata, allocator overhead and representation:

\\[ M\_{occupied}=1.192\times2.5 =2.98\ GiB \\]

At 70% target utilization:

\\[ M\_{provisioned}= \frac{2.98}{0.7} =4.26\ GiB \\]

This does not establish that all customer records should be cached. Cache scope should be determined by access patterns, privacy requirements, hit ratio and invalidation semantics.

## **16.14. Operational telemetry sizing**

Assume three structured log events per API request, each averaging 400 bytes.

\\[ 22,000,000\times3\times400 =26.4\ GB/day \\]

Thirty-day raw retention:

\\[ 26.4\times30=792\ GB \\]

At 4:1 compression:

\\[ S=198\ GB \\]

Indexing, telemetry replication, ingestion metadata and service-specific billing are excluded.

Notice that telemetry generates substantially more daily logical data than the modeled financial records.

## **16.15. Messaging retention**

Suppose every transfer produces one 500-byte event.

\\[ 2,000,000\times500 =1\ GB/day \\]

For seven-day broker retention:

\\[ S=7\ GB \\]

For three equivalent retained copies:

\\[ S=21\ GB \\]

This excludes broker indexes, segment overhead, headers and compression.

Broker retention is distinct from outbox retention and financial journal retention.

## **16.16. Consolidated capacity estimate**

| Resource                                         | Estimated requirement |
| ------------------------------------------------ | --------------------- |
| Daily API payload                                | 33 GB                 |
| Peak API payload bandwidth                       | 30.56 Mbit/s          |
| Modeled API bandwidth with overhead and headroom | 52.38 Mbit/s          |
| Daily financial logical generation               | 2.2 GB                |
| Initial annual financial generation              | 803 GB                |
| Seven-year financial logical retention           | 14.12 TB              |
| Compressed primary database                      | 10.59 TB              |
| Occupied replicated database                     | 31.77 TB              |
| Provisioned replicated database                  | 45.38 TB              |
| Four retained full backup images                 | 25.41 TB              |
| Database replication peak bandwidth              | 5.56 Mbit/s           |
| Application memory allocation                    | 12 GiB                |
| Modeled account cache capacity                   | 4.26 GiB              |
| Thirty-day compressed log retention              | 198 GB                |
| Seven-day replicated broker retention            | 21 GB                 |

The provisioned database and modeled backup storage together amount to approximately:

\\[ 45.383+25.414=70.797\ TB \\]

This is not the total infrastructure footprint. Analytical storage, transaction-log retention, snapshots, temporary storage and other services remain outside this subtotal.

## **16.17. Sensitivity analysis**

Storage requirements are sensitive to record size, retention, growth, compression and replication.

**Seven-year provisioned database sensitivity**

Low growth

15% annual growth

**28.56 TB**

Base growth

30% annual growth

**45.38 TB**

High growth

50% annual growth

**83.04 TB**

All other assumptions remain constant. Growth uncertainty compounds across the retention horizon.

Capacity plans should include multiple scenarios rather than rely exclusively on one deterministic forecast.

# **17. Practical Laboratories and Controlled Experiments**

The following experiments are independent of any cumulative project.

## **Laboratory 1 — Wall-clock time versus CPU time**

### **Objective**

Demonstrate that elapsed time and CPU consumption are different quantities.

```python
import time
import statistics

for mode in ["sleep", "cpu"]:

    wall_samples = []
    cpu_samples = []

    for _ in range(7):

        wall_start = time.perf_counter_ns()
        cpu_start = time.process_time_ns()

        if mode == "sleep":
            time.sleep(0.02)
        else:
            sum(i * i for i in range(200_000))

        cpu_elapsed = (
            time.process_time_ns() - cpu_start
        )

        wall_elapsed = (
            time.perf_counter_ns() - wall_start
        )

        cpu_samples.append(cpu_elapsed / 1e6)
        wall_samples.append(wall_elapsed / 1e6)

    print(
        mode,
        statistics.median(wall_samples),
        statistics.median(cpu_samples),
        min(wall_samples),
        max(wall_samples)
    )
```

### **Actual execution results**

| Workload            | Median elapsed | Median CPU time |
| ------------------- | -------------- | --------------- |
| Sleep for 20 ms     | 20.132 ms      | 0.036 ms        |
| Sum 200,000 squares | 7.858 ms       | 7.856 ms        |

**Sleep workload**

Elapsed time

20.132 ms

Process CPU time

0.036 ms

**Arithmetic workload**

Elapsed time

7.858 ms

Process CPU time

7.856 ms

### **Observed elapsed-time variation**

| Workload   | Minimum   | Maximum   |
| ---------- | --------- | --------- |
| Sleep      | 20.100 ms | 20.163 ms |
| Arithmetic | 7.473 ms  | 11.889 ms |

### **Interpretation**

The sleeping workload consumed very little CPU time while its elapsed duration remained approximately 20 ms.

The arithmetic workload consumed approximately as much process CPU time as elapsed time.

This illustrates why a slow banking API is not necessarily CPU-bound. It may spend most of its time waiting for database execution, locks, network responses or scheduling.

The experiment used seven repetitions per workload, without a dedicated warm-up phase or isolated hardware.

## **Laboratory 2 — Unicode encoding size**

```python
samples = [
    "BANK",
    "银行",
    "🏦",
    "e\u0301",
    "é",
]

for text in samples:
    print(
        repr(text),
        "code points:", len(text),
        "UTF-8:", len(text.encode("utf-8")),
        "UTF-16LE:", len(text.encode("utf-16-le"))
    )
```

Actual results:

```plaintext
'BANK'  4  4  8
'银行'  2  6  4
'🏦'    1  4  4
'é'     2  3  4
'é'     1  2  2
```

The UTF-16LE measurements exclude a byte-order mark.

The results demonstrate why character counts cannot generally substitute for byte counts.

## **Laboratory 3 — JSON versus binary serialization**

```python
import json
import struct

record = {
    "id": 123456,
    "from": "A001",
    "to": "A002",
    "amountMinor": 10000,
    "currency": "SGD"
}

default_json = json.dumps(record).encode("utf-8")

compact_json = json.dumps(
    record,
    separators=(",", ":")
).encode("utf-8")

binary = struct.pack(
    ">Q4s4sq3s",
    record["id"],
    record["from"].encode("ascii"),
    record["to"].encode("ascii"),
    record["amountMinor"],
    record["currency"].encode("ascii")
)

print(len(default_json))
print(len(compact_json))
print(len(binary))
```

Actual results:

```plaintext
85
76
27
```

The `>` prefix specifies big-endian byte order and standard field sizes without native alignment padding.

### **Binary layout**

A production serializer must validate field lengths. Python's fixed-length `struct` string fields may truncate or pad values, which is unacceptable if done silently to financial identifiers.

## **Laboratory 4 — Compression experiment**

### **Objective**

Measure the compression effectiveness of a repetitive synthetic financial dataset.

```python
import json
import zlib

record = {
    "id": 123456,
    "from": "A001",
    "to": "A002",
    "amountMinor": 10000,
    "currency": "SGD"
}

dataset = b"\n".join(
    json.dumps(
        dict(record, id=i),
        separators=(",", ":")
    ).encode("utf-8")
    for i in range(10_000)
)

compressed = zlib.compress(dataset)

print("Original:", len(dataset))
print("Compressed:", len(compressed))
print("Ratio:", len(dataset) / len(compressed))
```

### **Actual execution results**

Original dataset

# **748,889 B**

Compressed dataset

# **27,027 B**

Compression ratio

# **27.71:1**

Space reduction

# **96.39%**

Original sizeCompressed size

### **Interpretation**

This exceptionally high compression ratio occurs because the synthetic dataset repeats nearly every field except the sequential identifier.

It is not representative evidence for a real banking database containing diverse customer identifiers, amounts, timestamps, encrypted fields and other attributes.

Compression CPU cost and decompression round-trip correctness were not measured in this experiment.

## **Laboratory 5 — Memory object overhead**

```python
import sys

objects = [
    0,
    1 << 60,
    "BANK",
    b"BANK",
    [],
    [1, 2, 3],
    {}
]

for obj in objects:
    print(
        type(obj).__name__,
        repr(obj),
        sys.getsizeof(obj)
    )
```

The actual results are presented in Section 14.8.

For a deeper experiment, use `tracemalloc` to measure the change in traced memory when allocating many independent objects.

```python
import tracemalloc

tracemalloc.start()

before, _ = tracemalloc.get_traced_memory()

records = [
    {
        "id": i,
        "amountMinor": 10000,
        "currency": "SGD"
    }
    for i in range(100_000)
]

after, peak = tracemalloc.get_traced_memory()

print("Retained allocation:", after - before)
print("Peak traced allocation:", peak)

tracemalloc.stop()
```

This additional experiment is provided for local execution. It was not executed during this lesson.

## **Laboratory 6 — Integer overflow and floating-point precision**

### **C#**

```csharp
int records = 2_000_000;
int recordSize = 1_100;

Console.WriteLine(
    unchecked(records * recordSize)
);

Console.WriteLine(
    checked((long)records * recordSize)
);

double boundary = Math.Pow(2, 53);

Console.WriteLine(boundary + 1 == boundary);
Console.WriteLine(boundary + 2 == boundary);
```

Expected results:

```plaintext
-2094967296
2200000000
True
False
```

### **Python**

```python
from decimal import Decimal

boundary = float(2**53)

print(boundary + 1 == boundary)
print(boundary + 2 == boundary)

print(0.1 + 0.2)

print(
    Decimal("0.1") + Decimal("0.2")
)
```

Expected results:

```plaintext
True
False
0.30000000000000004
0.3
```

These outputs follow from the documented numerical representations. This particular standalone code was not separately executed.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Unit conversion and capacity tests**

Create a standalone xUnit test project referencing the engineering calculation application.

```bash
dotnet new xunit -n EngineeringUnitsLab.Tests

dotnet add EngineeringUnitsLab.Tests \
  reference EngineeringUnitsLab
```

Example tests:

```csharp
using Xunit;
using System.Numerics;

public sealed class EngineeringMathTests
{
    [Fact]
    public void DecimalGigabyte_IsOneBillionBytes()
    {
        Assert.Equal(
            1m,
            EngineeringMath.ToGB(
                1_000_000_000m
            )
        );
    }

    [Fact]
    public void BinaryGigabyte_IsTwoToThirtyBytes()
    {
        Assert.Equal(
            1m,
            EngineeringMath.ToGiB(
                1_073_741_824m
            )
        );
    }

    [Fact]
    public void DataVolume_ExceedsInt32Safely()
    {
        BigInteger actual =
            EngineeringMath.DataVolume(
                2_000_000,
                1_100
            );

        Assert.Equal(
            new BigInteger(2_200_000_000L),
            actual
        );
    }

    [Fact]
    public void TransferTime_ConvertsBytesToBits()
    {
        Assert.Equal(
            8m,
            EngineeringMath.TransferSeconds(
                1_000_000_000m,
                1_000_000_000m
            )
        );
    }

    [Fact]
    public void ZeroGrowth_UsesLinearAccumulation()
    {
        Assert.Equal(
            7_000m,
            EngineeringMath.RetainedVolume(
                1_000m,
                0m,
                7
            )
        );
    }

    [Fact]
    public void Headroom_UsesProvisionedCapacity()
    {
        Assert.Equal(
            1000m,
            EngineeringMath.ProvisionedCapacity(
                700m,
                0.7m
            )
        );
    }

    [Theory]
    [InlineData(0, 8, 0)]
    [InlineData(8, 8, 8)]
    [InlineData(9, 8, 16)]
    [InlineData(17, 8, 24)]
    public void Alignment_RoundsUp(
        long size,
        long alignment,
        long expected)
    {
        Assert.Equal(
            expected,
            EngineeringMath.AlignUp(
                size,
                alignment
            )
        );
    }

    [Fact]
    public void NegativeDataVolume_IsRejected()
    {
        Assert.Throws<ArgumentOutOfRangeException>(
            () => EngineeringMath.DataVolume(-1, 100)
        );
    }
}
```

The .NET SDK was not available in the execution environment. The C# implementation and xUnit tests are provided but have not been compiled or executed.

## **18.2. Property-based engineering tests**

Unit tests verify individual examples. Property-based tests verify general relationships.

| Property                    | Mathematical requirement                                        |
| --------------------------- | --------------------------------------------------------------- |
| Conversion round trip       | \\(Convert(Convert(x,A,B),B,A)\approx x\\)                      |
| Nonnegative capacity        | \\(D\geq0\\)                                                    |
| Alignment                   | \\(AlignUp(x,a)\bmod a=0\\)                                     |
| Alignment minimality        | \\(0\leq AlignUp(x,a)-x\<a\\)                                   |
| Growth monotonicity         | Retained data increases with horizon for nonnegative generation |
| Replication proportionality | \\(S(r)=rS(1)\\)                                                |
| Bandwidth monotonicity      | Higher bandwidth reduces modeled transfer time                  |
| Headroom                    | Provisioned capacity is at least occupied capacity              |

Example Python property test for alignment:

```python
import random

rng = random.Random(11)

for _ in range(10_000):

    size = rng.randrange(0, 10**12)
    alignment = rng.choice(
        [1, 2, 4, 8, 16, 64, 4096]
    )

    result = align_up(size, alignment)

    assert result >= size
    assert result % alignment == 0
    assert result - size < alignment
```

This test is supplied for local execution and was not run during the lesson.

## **18.3. Timing measurement correctness**

Avoid tests such as:

```python
assert measured_latency < 0.000001
```

when running in an uncontrolled shared environment.

Such tests may fail because of scheduling, virtualization, background activity or timer overhead.

Correctness tests should be deterministic where possible. Performance regression tests should use representative environments, repeated observations and explicitly defined acceptance criteria.

## **18.4. Actual execution evidence**

| Experiment or artifact            | Verification status         |
| --------------------------------- | --------------------------- |
| Python environment investigation  | Executed                    |
| Monotonic clock inspection        | Executed                    |
| Sleep timing experiment           | 7 runs executed             |
| Arithmetic timing experiment      | 7 runs executed             |
| Unicode encoding measurements     | 5 samples measured          |
| JSON serialization sizes          | Measured                    |
| Fixed-width binary size           | Measured                    |
| Synthetic dataset compression     | Measured                    |
| Python shallow object sizes       | 7 objects measured          |
| Banking capacity arithmetic       | Calculated                  |
| C# engineering library            | Source provided; uncompiled |
| C# timing experiment              | Not executed                |
| xUnit tests                       | Not executed                |
| Additional Python property tests  | Not executed                |
| Deep object allocation experiment | Not executed                |
| Production database capacity      | Unverified                  |
| Production network goodput        | Unverified                  |

The actual experiments establish behavior within the available Python execution environment. They do not establish production performance characteristics.

# **19. Best Practices, Anti-patterns and Limitations**

## **19.1. Engineering best practices**

| Practice                                 | Engineering benefit                              |
| ---------------------------------------- | ------------------------------------------------ |
| Always include units                     | Prevents dimensional mistakes                    |
| Use SI for nominal network rates         | Matches common network specifications            |
| Explicitly distinguish GB and GiB        | Prevents capacity ambiguity                      |
| Use monotonic clocks for elapsed time    | Avoids wall-clock correction errors              |
| Use UTC for recorded instants            | Simplifies cross-system timestamp interpretation |
| Use exact financial arithmetic           | Protects accounting correctness                  |
| Use checked integer operations           | Detects fixed-width overflow                     |
| Measure encoded payload sizes            | Improves network estimates                       |
| Distinguish shallow and retained memory  | Prevents memory underestimation                  |
| Model indexes and replication separately | Improves physical storage forecasts              |
| Include growth and headroom              | Supports long-term planning                      |
| Document rounding policies               | Prevents inconsistent financial outcomes         |
| Preserve uncertainty                     | Avoids false precision                           |
| Verify estimates with experiments        | Converts assumptions into evidence               |

## **19.2. Common anti-patterns**

| Anti-pattern                                        | Consequence                         |
| --------------------------------------------------- | ----------------------------------- |
| Treating 1 GB as 1 GiB                              | Storage calculation errors          |
| Treating 1 Gbit/s as 1 GB/s                         | Eightfold bandwidth error           |
| Using `DateTime.Now` for benchmarking               | Incorrect elapsed-time measurements |
| Assuming nanosecond accuracy from nanosecond APIs   | False measurement precision         |
| Storing Unix nanoseconds in `double`                | Lost timestamp information          |
| Multiplying integers before widening                | Silent overflow                     |
| Using floating-point balances                       | Financial rounding inconsistencies  |
| Using string length as UTF-8 byte count             | Incorrect payload limits            |
| Treating logical row size as physical storage       | Underestimated database capacity    |
| Assuming compression ratios are universal           | Unreliable forecasts                |
| Ignoring backup retention                           | Underestimated storage costs        |
| Using average traffic as peak capacity              | Overload risk                       |
| Confusing added capacity with free-space percentage | Incorrect headroom                  |
| Extrapolating microbenchmarks to production         | Unsupported performance claims      |

## **19.3. Engineering calculation review checklist**

**Capacity calculation review**

0/18

Every quantity has an explicit unit.

Decimal and binary units are distinguished.

Bits and bytes are converted correctly.

Time intervals and calendar periods are distinguished.

Elapsed timing uses a monotonic clock.

CPU time is distinguished from elapsed time.

Integer arithmetic is overflow-safe.

Financial rounding policies are explicit.

Encoded payload sizes are measured where possible.

Memory estimates include object and runtime overhead.

Database estimates include indexes and structural overhead.

Replication and backup retention are modeled separately.

Compression assumptions are representative or marked unverified.

Average and peak workloads are separated.

Growth and retention horizons are documented.

Capacity headroom uses a clearly defined denominator.

Uncertainty and sensitivity are evaluated.

Actual measurements are separated from illustrative estimates.

&#x20;Copy engineering checklist

This checklist is intended for architecture and capacity reviews, not knowledge assessment.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Master mathematical formula reference**

| Engineering concept       | Formula                              |
| ------------------------- | ------------------------------------ |
| Bits from bytes           | \\(b=8B\\)                           |
| Decimal data units        | \\(1000^n\\)                         |
| Binary data units         | \\(1024^n\\)                         |
| General unit conversion   | \\(xF_s/F_t\\)                       |
| Clock period              | \\(T=1/f\\)                          |
| CPU execution time        | \\(IC\times CPI/f\\)                 |
| Elapsed time              | \\(t\_{end}-t\_{start}\\)            |
| Average operation time    | \\(T\_{batch}/N\\)                   |
| Data volume               | \\(\lambda tD\\)                     |
| Average bandwidth         | \\(8D/t\\)                           |
| Effective transfer time   | \\(8D/(B\eta)\\)                     |
| Bandwidth-delay product   | \\(B\times RTT\\)                    |
| Window-limited bandwidth  | \\(8W/RTT\\)                         |
| Compression ratio         | \\(D\_{original}/D\_{compressed}\\)  |
| Compression savings       | \\(1-1/R_c\\)                        |
| Storage amplification     | \\(S\_{physical}/S\_{logical}\\)     |
| Replicated storage        | \\(S\_{primary}r\\)                  |
| Annual growth             | \\(V_0(1+g)^t\\)                     |
| Cumulative growth         | \\(V_0((1+g)^n-1)/g\\)               |
| Provisioned capacity      | \\(Demand/u\\)                       |
| Capacity headroom ratio   | \\(1-Demand/Capacity\\)              |
| CPU core estimation       | \\(\lceil\lambda D\_{CPU}/u\rceil\\) |
| In-flight memory          | \\(\lambda WM\_{request}\\)          |
| Alignment                 | \\(a\lceil x/a\rceil\\)              |
| Signed integer maximum    | \\(2^{n-1}-1\\)                      |
| Unsigned integer maximum  | \\(2^n-1\\)                          |
| Relative estimation error | \\(\|x_m-x_r\|/\|x_r\|\\)            |

## **20.2. Fundamental engineering distinctions**

| Concept A                 | Concept B                  |
| ------------------------- | -------------------------- |
| Bit                       | Byte                       |
| GB                        | GiB                        |
| Bandwidth                 | Data volume                |
| CPU frequency             | Instruction execution rate |
| CPU time                  | Elapsed time               |
| Wall clock                | Monotonic clock            |
| Timer resolution          | Timer accuracy             |
| Timestamp                 | Duration                   |
| Code point                | Encoded byte               |
| Logical data size         | Physical storage size      |
| Shallow object size       | Retained object graph size |
| Floating-point arithmetic | Exact decimal arithmetic   |
| Compression ratio         | Compression savings        |
| Storage amplification     | Write amplification        |
| Average demand            | Peak demand                |
| Occupied capacity         | Provisioned capacity       |
| Theoretical calculation   | Actual measurement         |

Understanding these distinctions is essential before studying latency, throughput, concurrency, queueing theory and distributed-system performance.

## **20.3. Recommended books**

| Book                                                | Relevant topics                                  |
| --------------------------------------------------- | ------------------------------------------------ |
| Systems Performance                                 | Measurement, CPU, memory and I/O                 |
| Computer Systems: A Programmer's Perspective        | Binary representation, arithmetic and memory     |
| Computer Organization and Design                    | CPU performance equations and hardware           |
| Performance Modeling and Design of Computer Systems | Quantitative performance models                  |
| Operating Systems: Three Easy Pieces                | Time, scheduling and memory                      |
| High Performance Browser Networking                 | Bandwidth, latency and networking                |
| Designing Data-Intensive Applications               | Encoding, storage and replication                |
| Database Internals                                  | Physical data representation and storage engines |

## **20.4. Technical references**

| Reference                   | Resource                                                                                                                    |
| --------------------------- | --------------------------------------------------------------------------------------------------------------------------- |
| SI units and prefixes       | [BIPM — International System of Units](https://www.bipm.org/en/measurement-units?utm_source=chatgpt.com)                    |
| Binary prefixes             | IEC 80000-13                                                                                                                |
| Floating-point arithmetic   | IEEE 754                                                                                                                    |
| UTF-8 specification         | [RFC 3629](https://www.rfc-editor.org/rfc/rfc3629?utm_source=chatgpt.com)                                                   |
| Unicode                     | [Unicode Standard](https://www.unicode.org/standard/standard.html?utm_source=chatgpt.com)                                   |
| .NET Stopwatch              | [Microsoft documentation](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.stopwatch?utm_source=chatgpt.com) |
| .NET DateTimeOffset         | [Microsoft documentation](https://learn.microsoft.com/en-us/dotnet/api/system.datetimeoffset?utm_source=chatgpt.com)        |
| .NET BigInteger             | [Microsoft documentation](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)   |
| Python timing               | [Python time documentation](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                             |
| Python decimal              | [Python decimal documentation](https://docs.python.org/3/library/decimal.html?utm_source=chatgpt.com)                       |
| Python binary serialization | [Python struct documentation](https://docs.python.org/3/library/struct.html?utm_source=chatgpt.com)                         |
| Python allocation tracing   | [Python tracemalloc documentation](https://docs.python.org/3/library/tracemalloc.html?utm_source=chatgpt.com)               |
| .NET benchmarking           | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                      |
| Network performance         | [High Performance Browser Networking](https://hpbn.co/?utm_source=chatgpt.com)                                              |

These are foundational further-reading references. Their latest revisions were not independently checked during this lesson.

## **20.5. Lesson completion and limitations**

We have established the mathematical and numerical foundations required for the remaining performance engineering lessons.

The actual Python experiments demonstrated elapsed time versus CPU time, Unicode encoding sizes, serialization overhead, synthetic data compression and shallow memory allocation sizes.

The banking capacity case study used illustrative workload assumptions, compression ratios, retention policies and resource overhead factors selected for educational purposes. Its calculations are not validated production sizing recommendations.

The .NET SDK was unavailable, so the C# implementations and tests remain uncompiled and unverified. No cumulative project or ZIP file was created.

## **20.6. Roadmap progress**

Phase 02 — Performance, Mathematics and Measurement Fundamentals

# **1 / 10 lessons**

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

**11 / 330 lessons**

3.33% completed by lesson delivery, not independently verified mastery.

## **20.7. Next lesson**

**Lesson 012 — Latency, Response Time, Service Time and Waiting Time**

In the next lesson, we will move from basic engineering units to the internal decomposition of request latency.

We will investigate how CPU execution, scheduling, queueing, locks, database operations, serialization, networking and external dependencies contribute to the response time experienced by customers.

This will establish the foundations for throughput modeling, bottleneck analysis, distributed tracing and queueing theory.

## **20.8. Prompt for Lesson 012**

Start Lesson 012 — Latency, Response Time, Service Time and Waiting Time.\
\
Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including latency, response time, service time, processing time, execution time, waiting time, queueing delay, turnaround time, CPU time versus elapsed time, end-to-end latency, component latency, network latency, propagation delay, transmission delay, serialization and deserialization delay, scheduling delay, context-switch overhead, lock contention, connection establishment, DNS resolution, TCP and TLS handshake latency, database query latency, transaction commit latency, storage I/O latency, synchronous and asynchronous request paths, critical-path analysis, serial versus parallel execution, latency decomposition, latency budgets, timeout budgets, deadline propagation, latency amplification, fan-out and fan-in, cold versus warm execution, cache-hit versus cache-miss latency, latency distributions, average versus tail latency, p50, p95, p99, jitter, measurement boundaries, instrumentation overhead, distributed tracing, inclusive versus exclusive duration, Amdahl's Law, introductory queueing-delay models, latency optimization methodology and performance diagnosis.\
\
Include detailed mathematical derivations, internal architecture diagrams, request timelines, interactive latency-budget and critical-path demonstrations, standalone C#/.NET and Python implementations, controlled timing and concurrency experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete end-to-end banking transfer latency case study covering client, gateway, authentication, application processing, database connection pooling, locking, query execution, transaction commit, replication, serialization and response delivery. Compare synchronous and asynchronous designs, serial and parallel execution, and normal versus overloaded operation. Distinguish actual execution results from theoretical models and illustrative assumptions.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 012&#x20;
