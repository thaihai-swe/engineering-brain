# **Lesson 60 — Operating System Performance**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension      | Scope                                               |
| ----------------------- | --------------------------------------------------- |
| Lesson                  | 60 of 104                                           |
| Phase                   | 05 of 08                                            |
| Phase progress          | 02 of 16                                            |
| Previous implementation | BankPerf v0.1                                       |
| Target implementation   | BankPerf v0.2                                       |
| Engineering focus       | Operating system internals and resource attribution |
| Platforms               | Linux, Windows, macOS                               |
| Application stack       | .NET, SQL Server, PostgreSQL, MySQL                 |
| Learning standard       | 16 sections                                         |
| Knowledge assessment    | None                                                |

In Lesson 59, we established the foundations of end-to-end performance engineering and implemented BankPerf v0.1, including open-loop and closed-loop workload generation, bounded queues, latency measurement and financial workload validation.

In this lesson, we move beneath the application runtime into the operating system.

Our objective is to understand **why a process consumes CPU, why a thread waits, how memory becomes resident, how storage requests reach hardware, and how these mechanisms affect database and application performance.**

## **1. Operating system performance fundamentals**

### **1.1 The operating system as a resource manager**

An operating system provides abstractions over physical hardware and coordinates competing workloads.

\#chatgpt-mermaid-\_r_e9l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e9l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e9l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e9l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e9l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e9l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e9l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e9l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e9l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e9l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e9l\_ p{margin:0;}#chatgpt-mermaid-\_r_e9l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_e9l\_ .label text,#chatgpt-mermaid-\_r_e9l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ .node rect,#chatgpt-mermaid-\_r_e9l\_ .node circle,#chatgpt-mermaid-\_r_e9l\_ .node ellipse,#chatgpt-mermaid-\_r_e9l\_ .node polygon,#chatgpt-mermaid-\_r_e9l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .rough-node .label text,#chatgpt-mermaid-\_r_e9l\_ .node .label text,#chatgpt-mermaid-\_r_e9l\_ .image-shape .label,#chatgpt-mermaid-\_r_e9l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_e9l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .rough-node .label,#chatgpt-mermaid-\_r_e9l\_ .node .label,#chatgpt-mermaid-\_r_e9l\_ .image-shape .label,#chatgpt-mermaid-\_r_e9l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_e9l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_e9l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_e9l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e9l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e9l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e9l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_e9l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_e9l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_e9l\_ .icon-shape,#chatgpt-mermaid-\_r_e9l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e9l\_ .icon-shape p,#chatgpt-mermaid-\_r_e9l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_e9l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_e9l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e9l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_e9l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_e9l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e9l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e9l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e9l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e9l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e9l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e9l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e9l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_e9l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_e9l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .node rect,#chatgpt-mermaid-\_r_e9l\_ .node circle,#chatgpt-mermaid-\_r_e9l\_ .node ellipse,#chatgpt-mermaid-\_r_e9l\_ .node polygon,#chatgpt-mermaid-\_r_e9l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_e9l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_e9l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_e9l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_e9l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationsApplication runtimesDatabase enginesOS interfacesSystem call boundaryCPU schedulerVirtual memory managerFilesystem and block I/ONetwork stackProcessorsPhysical memoryStorage devicesNetwork interfaces

| Operating system subsystem | Responsibility                           | Performance consequence           |
| -------------------------- | ---------------------------------------- | --------------------------------- |
| Scheduler                  | Allocate CPU execution time              | Scheduling latency                |
| Virtual memory manager     | Manage address spaces and physical pages | Page faults, reclaim              |
| Filesystem                 | Manage files and metadata                | Caching, writeback                |
| Block I/O subsystem        | Submit storage requests                  | IOPS, latency, queueing           |
| Network stack              | Process network communication            | Packet processing, retransmission |
| Synchronization subsystem  | Coordinate concurrent execution          | Blocking, contention              |
| Interrupt subsystem        | Handle hardware events                   | CPU interruption overhead         |
| Resource controller        | Enforce workload limits                  | Throttling, isolation             |

### **1.2 The fundamental execution states**

At any moment, an application thread may be:

- **Running:** executing instructions on a processor.
- **Runnable:** eligible to execute but waiting for CPU time.
- **Blocked:** waiting for I/O, synchronization or another event.
- **Sleeping:** voluntarily waiting until a timer or event expires.
- **Terminated:** no longer executing.

\#chatgpt-mermaid-\_r_e9s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e9s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e9s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e9s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e9s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e9s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e9s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e9s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e9s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e9s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e9s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e9s\_ p{margin:0;}#chatgpt-mermaid-\_r_e9s\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9s\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_e9s\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_e9s\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e9s\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_e9s\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_e9s\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_e9s\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_e9s\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e9s\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_e9s\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_e9s\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_e9s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e9s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e9s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e9s\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_e9s\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9s\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9s\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_e9s\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_e9s\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e9s\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e9s\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9s\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e9s\_ .cluster-label,#chatgpt-mermaid-\_r_e9s\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e9s\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e9s\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e9s\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_e9s\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_e9s\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_e9s\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_e9s\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_e9s\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e9s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e9s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e9s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e9s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e9s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}RunnableRunningBlockedSleepingTerminatedScheduler dispatchPreemptionI/O or lock waitWakeupTimer waitTimer expires

The distinction between runnable and blocked is essential.

A runnable thread needs CPU capacity. A blocked thread needs some other condition to become satisfied.

Adding CPU cores may help the first situation but have little effect on the second.

### **1.3 User mode and kernel mode**

Modern processors provide privilege mechanisms that separate application execution from privileged operating system operations.

| Dimension       | User mode                 | Kernel mode                        |
| --------------- | ------------------------- | ---------------------------------- |
| Execution       | Application instructions  | Privileged OS instructions         |
| Memory access   | Restricted address space  | Privileged mappings                |
| Hardware access | Mediated                  | Direct or driver-mediated          |
| Examples        | C#, Python, SQL operators | Scheduling, filesystem, networking |
| Failure scope   | Usually process-local     | Potentially system-wide            |

A database query can consume both user-mode CPU and kernel-mode CPU.

For example:

```plaintext
SQL Server query
    → Hash join computation        User CPU
    → Read database page            System call
    → Filesystem processing         Kernel CPU
    → Wait for storage              Off-CPU time
    → Resume query execution        User CPU
```

### **1.4 Processes versus threads**

A process owns an address space and operating system resources. Threads are execution contexts within that process.

| Resource              | Process                                | Thread          |
| --------------------- | -------------------------------------- | --------------- |
| Virtual address space | Owned                                  | Shared          |
| Open file descriptors | Owned/shared according to OS semantics | Normally shared |
| Instruction pointer   | —                                      | Individual      |
| CPU registers         | —                                      | Individual      |
| Stack                 | Address space contains stacks          | Individual      |
| Scheduling state      | Aggregate                              | Individual      |
| Thread-local storage  | —                                      | Individual      |

This explains why thread synchronization is required when multiple threads modify shared memory.

### **1.5 Performance engineering mental model**

\\[ T\_{wall}=T\_{running}+T\_{runnable}+T\_{blocked} \\]

This is a simplified decomposition for a single thread over a defined interval.

For a multithreaded process, CPU time is accumulated across threads and can exceed elapsed wall-clock time.

A process consuming four CPU-seconds during one wall-clock second has used approximately four logical CPUs on average.

## **2. Mathematical foundations of operating system performance**

### **2.1 CPU time versus wall-clock time**

The most important distinction in OS performance analysis is between elapsed time and actual processor consumption.

\\[ T\_{CPU}=T\_{user}+T\_{system} \\]

\\[ U\_{process}=\frac{T\_{CPU}}{T\_{wall}}\times100\\% \\]

Consider four application workloads:

| Workload             | Wall time | CPU time | Process CPU |
| -------------------- | --------- | -------- | ----------- |
| CPU-intensive        | 1,000 ms  | 980 ms   | 98%         |
| I/O-intensive        | 1,000 ms  | 50 ms    | 5%          |
| Lock contention      | 1,000 ms  | 20 ms    | 2%          |
| Parallel computation | 1,000 ms  | 3,800 ms | 380%        |

The fourth workload consumes approximately 3.8 logical CPUs.

CPU utilization exceeding 100% is valid when measured relative to one logical CPU.

### **2.2 CPU capacity normalization**

For a process with access to \\(N\\) equivalent logical CPUs:

\\[ U\_{normalized}= \frac{T\_{CPU}}{N T\_{wall}}\times100\\% \\]

### **CPU utilization calculator**

Accumulated CPU time

**3.8 seconds**

Elapsed wall time

**1.0 seconds**

Available logical CPUs

**8**

Process CPU utilization

# **380.0%**

Normalized utilization

# **47.5%**

Values above available capacity indicate inconsistent inputs or an incorrect capacity assumption. CPU quotas and simultaneous multithreading complicate normalization.

### **2.3 CPU service demand**

For a completed workload:

\\[ D\_{CPU}=\frac{T\_{CPU}}{N\_{completed}} \\]

If 10,000 financial operations consume 25 CPU-seconds:

\\[ D\_{CPU}=2.5ms/operation \\]

On 16 effective cores, at a target utilization of 70%:

\\[ X\_{target}= \frac{16\times0.7}{0.0025} =4,480\ operations/s \\]

This is a CPU-based capacity estimate. It does not account for database locks, storage, network limits or memory bandwidth.

### **2.4 Context-switch overhead**

A context switch can introduce direct scheduler overhead and indirect cache or TLB disruption.

A simplified cost model:

\\[ T\_{overhead}=N\_{switches}\times C\_{switch} \\]

Assume:

- 200,000 context switches per second.
- An illustrative average cost of 3 microseconds per switch.

\\[ T\_{overhead}=200,000\times0.000003=0.6 \\]

This represents approximately 0.6 CPU-seconds per second, or 60% of one logical CPU.

The assumed switch cost is illustrative, not a measured universal constant.

### **2.5 Scheduling delay**

For a runnable task:

\\[ W\_{scheduler}=T\_{dispatch}-T\_{runnable} \\]

If a task becomes runnable at 10 ms but receives CPU at 18 ms, its scheduling delay is 8 ms.

Application-level timing usually includes this delay, but application CPU-time counters do not.

### **2.6 CPU quota model**

Linux cgroup v2 can enforce a CPU bandwidth quota using `cpu.max`.

For example:

```plaintext
200000 100000
```

The quota is 200,000 microseconds of CPU time per 100,000-microsecond period.

\\[ EffectiveQuota=\frac{200000}{100000}=2 \\]

The workload has an average CPU bandwidth allowance equivalent to two CPUs, even if its affinity permits execution on eight CPUs.

If eight threads execute simultaneously, they could consume the entire period's quota in approximately 25 ms and subsequently experience throttling.

This is one reason containerized applications may experience periodic latency spikes while the host has idle CPU capacity.

### **2.7 Page-fault cost model**

\\[ T\_{faults}\approx N\_{minor}C\_{minor}+N\_{major}C\_{major} \\]

Consider an illustrative workload:

| Fault type | Count   | Assumed average cost |
| ---------- | ------- | -------------------- |
| Minor      | 100,000 | 2 µs                 |
| Major      | 1,000   | 2 ms                 |

\\[ T\_{minor}=0.2s \\]

\\[ T\_{major}=2s \\]

A relatively small number of major faults can dominate memory-access latency.

Actual page-fault costs vary considerably with the fault path, backing storage, contention and operating system.

### **2.8 Storage performance equations**

\\[ Bandwidth=IOPS\times AverageIOSize \\]

For 50,000 IOPS with 8 KiB operations:

\\[ Bandwidth=409,600,000\ bytes/s \\]

\\[ Bandwidth=390.625\ MiB/s \\]

Using Little's Law for outstanding I/O:

\\[ Q=IOPS\times W \\]

At 50,000 IOPS and 1 ms average latency:

\\[ Q=50 \\]

Approximately 50 I/O operations must be outstanding on average.

### **Storage capacity calculator**

IOPS

**50,000**

Average I/O size

4 KiB8 KiB64 KiB256 KiB

Average I/O latency

**1.0 ms**

Required bandwidth

# **390.6 MiB/s**

Average outstanding I/O

# **50.0**

### **2.9 Memory capacity model**

A database server's memory budget must account for more than its configured buffer pool.

\\[ M\_{total}= M\_{database}+M\_{sessions}+M\_{OS} +M\_{cache}+M\_{agents}+M\_{reserve} \\]

For a 128 GiB server:

| Component                           | Illustrative budget |
| ----------------------------------- | ------------------- |
| Database buffer and internal caches | 80 GiB              |
| Concurrent query memory             | 16 GiB              |
| Application and monitoring agents   | 4 GiB               |
| OS and other filesystem memory      | 12 GiB              |
| Operational reserve                 | 16 GiB              |
| Total                               | 128 GiB             |

These categories must be defined without double-counting overlapping memory allocations.

## **3. CPU scheduling and kernel execution architecture**

### **3.1 System call execution**

A system call allows user-mode software to request kernel services.

Device or subsystemKernelRuntime or libcApplicationDevice or subsystemKernelRuntime or libcApplication#chatgpt-mermaid-\_r_eec\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_eec\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eec\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eec\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eec\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eec\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_eec\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_eec\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_eec\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_eec\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_eec\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_eec\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eec\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eec\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_eec\_ p{margin:0;}#chatgpt-mermaid-\_r_eec\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_eec\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_eec\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eec\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_eec\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_eec\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_eec\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_eec\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eec\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_eec\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_eec\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_eec\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_eec\_ .labelText,#chatgpt-mermaid-\_r_eec\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_eec\_ .loopText,#chatgpt-mermaid-\_r_eec\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_eec\_ .sectionTitle,#chatgpt-mermaid-\_r_eec\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_eec\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_eec\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eec\_ .noteText,#chatgpt-mermaid-\_r_eec\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_eec\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_eec\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_eec\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_eec\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_eec\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_eec\_ .actor-man circle,#chatgpt-mermaid-\_r_eec\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_eec\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eec\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_eec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_eec\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_eec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_eec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_eec\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eec\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}alt[Operation requireswaiting]read / write / socket operationSystem call transitionValidate arguments and permissionsExecute or submit operationBlock task and schedule anotherCompletion notificationMake task runnableReturn resultContinue execution

A system call does not necessarily cause a context switch.

If the requested operation completes immediately, the same thread may return to user mode without another thread being scheduled.

### **3.2 Interrupts, exceptions and system calls**

| Mechanism                | Origin                        | Example                |
| ------------------------ | ----------------------------- | ---------------------- |
| Hardware interrupt       | External hardware event       | Network packet arrival |
| Exception                | Current instruction execution | Page fault             |
| System call              | Explicit application request  | File write             |
| Timer interrupt          | Hardware timer                | Scheduler accounting   |
| Interprocessor interrupt | Another processor             | TLB invalidation       |

Modern systems also use interrupt mitigation, polling and deferred processing to reduce per-event overhead.

### **3.3 Context-switch internals**

A representative context switch involves:

1. Save the current thread's execution context.
2. Update scheduling state and accounting.
3. Select an eligible runnable task.
4. Switch address-space context when required.
5. Restore the selected task's registers and stack.
6. Resume execution.

Potential indirect costs include cache disruption, branch predictor effects, TLB misses and migration between NUMA nodes.

### **3.4 Voluntary and involuntary context switches**

| Type        | Typical cause                                              |
| ----------- | ---------------------------------------------------------- |
| Voluntary   | Thread blocks for I/O, sleeps or waits for synchronization |
| Involuntary | Scheduler preempts a runnable thread                       |

High voluntary context-switch counts can indicate frequent waiting.

High involuntary counts can indicate scheduling competition, although neither metric independently proves a bottleneck.

### **3.5 Per-CPU run queues**

Conceptual per-CPU runnable queues. Actual scheduler data structures vary by OS and scheduling class.

Per-CPU scheduling structures reduce centralized contention and improve locality.

Load balancing redistributes tasks when processor demand becomes uneven.

### **3.6 Linux Completely Fair Scheduler**

Historically, Linux CFS models fair CPU allocation using virtual runtime.

A simplified relationship is:

\\[ \Delta vRuntime= \Delta ExecutionTime \times\frac{Weight\_{reference}}{Weight\_{task}} \\]

A task with a higher scheduling weight accumulates virtual runtime more slowly, allowing it to receive a larger CPU share.

Traditional CFS uses an ordered scheduling structure to track runnable entities and their virtual runtimes.

Linux's fair scheduling implementation has evolved toward EEVDF, so historical CFS descriptions must not be treated as exact descriptions of every modern kernel.

### **3.7 Linux EEVDF**

EEVDF stands for **Earliest Eligible Virtual Deadline First**.

It introduces two important concepts:

- Eligibility: whether an entity is owed service according to the fairness model.
- Virtual deadline: an ordering mechanism used to select among eligible entities.

A conceptual deadline relationship is:

\\[ VirtualDeadline= VirtualStart+\frac{RequestedService}{Weight} \\]

The scheduler seeks to balance fairness with responsiveness.

Short service requests may receive better scheduling responsiveness without permanently abandoning proportional fairness.

EEVDF is not the same as Linux's real-time `SCHED_DEADLINE` scheduling policy.

### **3.8 Linux scheduling policies**

| Policy           | Purpose                                |
| ---------------- | -------------------------------------- |
| `SCHED_OTHER`    | Ordinary fair scheduling               |
| `SCHED_BATCH`    | Batch-oriented ordinary tasks          |
| `SCHED_IDLE`     | Very low-priority background work      |
| `SCHED_FIFO`     | Fixed-priority real-time execution     |
| `SCHED_RR`       | Real-time round-robin execution        |
| `SCHED_DEADLINE` | Deadline-oriented real-time scheduling |

Assigning real-time scheduling to ordinary database or application threads can starve essential system services. It should not be used as a generic performance optimization.

### **3.9 Windows scheduling**

Windows uses priority-driven, preemptive thread scheduling.

Important mechanisms include dynamic priorities, thread quanta, processor affinity, priority boosts, processor groups and NUMA awareness.

SQL Server adds its own SQLOS scheduling layer above Windows or Linux operating system threads.

\#chatgpt-mermaid-\_r_eej\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_eej\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eej\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eej\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eej\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_eej\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_eej\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_eej\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_eej\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_eej\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eej\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eej\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_eej\_ p{margin:0;}#chatgpt-mermaid-\_r_eej\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_eej\_ .label text,#chatgpt-mermaid-\_r_eej\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ .node rect,#chatgpt-mermaid-\_r_eej\_ .node circle,#chatgpt-mermaid-\_r_eej\_ .node ellipse,#chatgpt-mermaid-\_r_eej\_ .node polygon,#chatgpt-mermaid-\_r_eej\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .rough-node .label text,#chatgpt-mermaid-\_r_eej\_ .node .label text,#chatgpt-mermaid-\_r_eej\_ .image-shape .label,#chatgpt-mermaid-\_r_eej\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_eej\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .rough-node .label,#chatgpt-mermaid-\_r_eej\_ .node .label,#chatgpt-mermaid-\_r_eej\_ .image-shape .label,#chatgpt-mermaid-\_r_eej\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_eej\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_eej\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eej\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eej\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_eej\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eej\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eej\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eej\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_eej\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_eej\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eej\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_eej\_ .icon-shape,#chatgpt-mermaid-\_r_eej\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eej\_ .icon-shape p,#chatgpt-mermaid-\_r_eej\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_eej\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_eej\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eej\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_eej\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_eej\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_eej\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_eej\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_eej\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_eej\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eej\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_eej\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eej\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eej\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eej\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_eej\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_eej\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .node rect,#chatgpt-mermaid-\_r_eej\_ .node circle,#chatgpt-mermaid-\_r_eej\_ .node ellipse,#chatgpt-mermaid-\_r_eej\_ .node polygon,#chatgpt-mermaid-\_r_eej\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_eej\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_eej\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_eej\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_eej\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eej\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server requestsSQLOS tasksSQLOS workersSQLOS schedulersOperating system threadsOS schedulerLogical processors

SQL Server workers normally cooperate with SQLOS scheduling through yielding and waiting mechanisms, while the operating system still schedules the underlying threads.

A SQL Server scheduler runnable queue is therefore not identical to an operating system run queue.

### **3.10 macOS XNU scheduling**

macOS uses the XNU kernel, combining Mach-derived facilities with BSD operating system components.

Important performance concepts include:

| Mechanism              | Performance relevance                     |
| ---------------------- | ----------------------------------------- |
| Mach threads           | Kernel-scheduled execution                |
| Quality of Service     | Scheduling and resource-priority guidance |
| Grand Central Dispatch | Application-level work scheduling         |
| Processor clusters     | Heterogeneous CPU execution               |
| Power management       | Frequency and placement decisions         |
| Memory compression     | Reduces some swap demand                  |

On Apple Silicon, performance and efficiency cores have different characteristics. Counting them as identical processing resources can produce inaccurate capacity estimates.

### **3.11 CPU affinity and migration**

CPU affinity restricts which processors may execute a task.

Potential advantages include improved cache locality, predictable placement and reduced cross-node memory traffic.

Potential disadvantages include overloaded individual cores, reduced scheduling flexibility and poor utilization.

Linux examples:

```bash
taskset -pc 1234
```

```bash
taskset -c 0-3 python3 benchmark_os.py
```

Affinity changes should be validated with actual measurements rather than assumed to improve performance.

## **4. Virtual memory architecture and performance**

### **4.1 Virtual address translation**

Each process operates in a virtual address space.

If a translation cannot be resolved to a valid accessible mapping, a page fault may occur.

A TLB miss is not necessarily a page fault. A hardware page-table walk can resolve many TLB misses without entering the kernel.

### **4.2 Page tables**

For a representative x86-64 configuration using four-level paging and 4 KiB pages:

PML4

9 bits

PDPT

9 bits

PD

9 bits

PT

9 bits

Offset

12 bits

Illustrative 48-bit virtual address decomposition. Five-level paging and other processor architectures use different layouts.

The page-table entries contain physical frame information and permission or status attributes.

Common attributes include present, writable, user-accessible, accessed, dirty and execute-disable flags.

### **4.3 Translation Lookaside Buffer**

The TLB caches address translations.

For a simplified TLB containing 1,024 translations:

| Page size | Translation coverage |
| --------- | -------------------- |
| 4 KiB     | 4 MiB                |
| 2 MiB     | 2 GiB                |
| 1 GiB     | 1 TiB                |

Actual processors have multiple TLB structures and different capacities for different page sizes.

Large pages can improve translation coverage for large database buffer pools, but they also introduce allocation, fragmentation and operational trade-offs.

### **4.4 Demand paging**

Allocating virtual memory does not necessarily allocate all corresponding physical memory immediately.

\#chatgpt-mermaid-\_r_egs\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_egs\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_egs\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_egs\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_egs\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_egs\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_egs\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_egs\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_egs\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_egs\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_egs\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_egs\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_egs\_ p{margin:0;}#chatgpt-mermaid-\_r_egs\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_egs\_ .label text,#chatgpt-mermaid-\_r_egs\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ .node rect,#chatgpt-mermaid-\_r_egs\_ .node circle,#chatgpt-mermaid-\_r_egs\_ .node ellipse,#chatgpt-mermaid-\_r_egs\_ .node polygon,#chatgpt-mermaid-\_r_egs\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .rough-node .label text,#chatgpt-mermaid-\_r_egs\_ .node .label text,#chatgpt-mermaid-\_r_egs\_ .image-shape .label,#chatgpt-mermaid-\_r_egs\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_egs\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .rough-node .label,#chatgpt-mermaid-\_r_egs\_ .node .label,#chatgpt-mermaid-\_r_egs\_ .image-shape .label,#chatgpt-mermaid-\_r_egs\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_egs\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_egs\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_egs\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_egs\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_egs\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_egs\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_egs\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_egs\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_egs\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_egs\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_egs\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_egs\_ .icon-shape,#chatgpt-mermaid-\_r_egs\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_egs\_ .icon-shape p,#chatgpt-mermaid-\_r_egs\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_egs\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_egs\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_egs\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_egs\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_egs\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_egs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_egs\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_egs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_egs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_egs\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_egs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_egs\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_egs\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_egs\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_egs\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_egs\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .node rect,#chatgpt-mermaid-\_r_egs\_ .node circle,#chatgpt-mermaid-\_r_egs\_ .node ellipse,#chatgpt-mermaid-\_r_egs\_ .node polygon,#chatgpt-mermaid-\_r_egs\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_egs\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_egs\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_egs\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_egs\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_egs\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Reserve virtual memoryApplication accessesaddressPage resident andaccessible?ContinuePage faultValid mapping?Access violation or signalAllocate or retrieve pageUpdate page tableYesNoNoYes

For anonymous memory, the first write to a page often causes physical backing to be established.

This is why allocating a large virtual region and actually touching every page can produce very different resource measurements.

### **4.5 Minor versus major page faults**

| Fault type  | General meaning on Linux              |
| ----------- | ------------------------------------- |
| Minor fault | Resolved without required storage I/O |
| Major fault | Resolution requires I/O               |

Minor faults can arise from demand-zero allocation, copy-on-write or mapping a page already available in memory.

A high minor-fault rate is not automatically evidence of memory exhaustion.

### **4.6 Copy-on-write**

Copy-on-write allows processes or mappings to share physical pages until a modification requires a private copy.

Copy-on-write is particularly relevant to process creation, snapshots and memory-intensive workloads.

Redis background persistence using fork-based mechanisms is a representative case where subsequent writes can increase memory pressure through copy-on-write.

### **4.7 Memory measurement terminology**

| Metric           | Meaning                                                            |
| ---------------- | ------------------------------------------------------------------ |
| Virtual size     | Virtual address-space mappings                                     |
| RSS              | Resident physical pages attributed to a process                    |
| PSS              | Resident shared pages proportionally attributed                    |
| USS              | Memory private to a process, under tool-specific definitions       |
| Peak RSS         | Maximum recorded resident size over process lifetime               |
| Working set      | Platform-dependent resident or actively used memory concept        |
| Committed memory | OS commitment to provide backing, with platform-specific semantics |
| Available memory | Estimate of memory usable without severe pressure                  |

Summing RSS across PostgreSQL backend processes can double-count shared buffers and other shared mappings.

PSS is often more useful for aggregate Linux process-memory accounting.

### **4.8 Anonymous versus file-backed memory**

| Property        | Anonymous                               | File-backed                           |
| --------------- | --------------------------------------- | ------------------------------------- |
| Typical source  | Heap, stack                             | Files, shared libraries               |
| Initial backing | Demand-zero or existing anonymous pages | File contents                         |
| Reclaim options | Swap or discard where permitted         | Drop clean pages or write dirty pages |
| Examples        | .NET managed heap                       | Memory-mapped database files          |

### **4.9 Page cache**

The operating system page cache retains file contents in memory.

\#chatgpt-mermaid-\_r_eh3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_eh3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eh3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eh3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eh3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_eh3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_eh3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_eh3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_eh3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_eh3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eh3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eh3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_eh3\_ p{margin:0;}#chatgpt-mermaid-\_r_eh3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_eh3\_ .label text,#chatgpt-mermaid-\_r_eh3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ .node rect,#chatgpt-mermaid-\_r_eh3\_ .node circle,#chatgpt-mermaid-\_r_eh3\_ .node ellipse,#chatgpt-mermaid-\_r_eh3\_ .node polygon,#chatgpt-mermaid-\_r_eh3\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .rough-node .label text,#chatgpt-mermaid-\_r_eh3\_ .node .label text,#chatgpt-mermaid-\_r_eh3\_ .image-shape .label,#chatgpt-mermaid-\_r_eh3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_eh3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .rough-node .label,#chatgpt-mermaid-\_r_eh3\_ .node .label,#chatgpt-mermaid-\_r_eh3\_ .image-shape .label,#chatgpt-mermaid-\_r_eh3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_eh3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_eh3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eh3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eh3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_eh3\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eh3\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eh3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eh3\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_eh3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_eh3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eh3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_eh3\_ .icon-shape,#chatgpt-mermaid-\_r_eh3\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eh3\_ .icon-shape p,#chatgpt-mermaid-\_r_eh3\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_eh3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_eh3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eh3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_eh3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_eh3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_eh3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_eh3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_eh3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_eh3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eh3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_eh3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eh3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eh3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eh3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_eh3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_eh3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .node rect,#chatgpt-mermaid-\_r_eh3\_ .node circle,#chatgpt-mermaid-\_r_eh3\_ .node ellipse,#chatgpt-mermaid-\_r_eh3\_ .node polygon,#chatgpt-mermaid-\_r_eh3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_eh3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_eh3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_eh3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_eh3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eh3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database or application readOS page cache hit?Return cached bytesSubmit storage I/OStorage completionPopulate page cacheYesNo

A database can maintain its own buffer pool while the OS maintains a filesystem cache.

This may create double caching, although the extent depends on the engine and I/O configuration.

### **4.10 Dirty pages and writeback**

A buffered write can complete after data has been copied into kernel memory, before it has reached durable storage.

```plaintext
Application write
    → Dirty page in memory
    → Writeback scheduling
    → Block I/O submission
    → Device completion
    → Durability boundary when required guarantees are met
```

Large dirty-page accumulation can produce writeback bursts and application throttling.

### **4.11 Memory reclaim**

When available memory declines, Linux may reclaim clean file-backed pages, write dirty pages, swap anonymous memory where configured or perform other reclaim operations.

Reclaim can occur in background kernel threads or directly in the context of an allocating task.

Direct reclaim can increase application latency even before an out-of-memory event occurs.

### **4.12 Linux Pressure Stall Information**

PSI measures time lost because workloads cannot make progress due to resource pressure.

Relevant files include:

```bash
cat /proc/pressure/cpu
cat /proc/pressure/memory
cat /proc/pressure/io
```

A representative output format:

```plaintext
some avg10=2.50 avg60=1.20 avg300=0.80 total=1234567
full avg10=0.50 avg60=0.20 avg300=0.10 total=234567
```

These values are illustrative.

`some` describes periods when at least some tasks are stalled. `full`, where applicable, describes periods when all relevant non-idle tasks are stalled simultaneously.

PSI provides a more direct pressure signal than memory utilization alone.

### **4.13 Swapping and OOM handling**

When a workload experiences severe memory pressure, consequences can include:

- Increased page reclaim.
- Swap-in and swap-out activity.
- Reduced cache hit rates.
- Longer allocation latency.
- Memory-limit violations.
- Process termination by an OOM mechanism.

In a banking environment, abrupt termination can leave transaction outcomes unknown to clients even when the database itself maintains transactional correctness.

Idempotency and outcome reconciliation remain essential.

## **5. NUMA, large pages and hardware locality**

### **5.1 NUMA architecture**

NUMA stands for Non-Uniform Memory Access.

A processor can access memory attached to another NUMA node, but remote access generally has different latency and bandwidth characteristics.

### **5.2 NUMA weighted latency**

Assume illustrative local and remote memory latencies:

\\[ L\_{local}=80ns,\quad L\_{remote}=140ns \\]

If 30% of accesses are remote:

\\[ L\_{average}=0.7(80)+0.3(140)=98ns \\]

This is 22.5% higher than the assumed local-only latency.

Real workload impact depends on cache hit rates, memory-level parallelism and bandwidth.

### **5.3 First-touch allocation**

Under common Linux memory policies, anonymous physical pages are allocated according to the policy in effect when they are first touched.

A problematic initialization pattern is:

```plaintext
One initialization thread
    → Touches entire large memory region
    → Pages concentrated on one NUMA node
    → Workers on other nodes perform remote accesses
```

Parallel initialization can improve locality when combined with suitable placement policies.

### **5.4 Large pages**

| Property               | Standard pages       | Large pages                        |
| ---------------------- | -------------------- | ---------------------------------- |
| Translation coverage   | Lower                | Higher                             |
| TLB pressure           | Potentially higher   | Potentially lower                  |
| Allocation granularity | Fine                 | Coarse                             |
| Fragmentation risk     | Different trade-offs | Potentially higher                 |
| Operational management | Usually automatic    | May require explicit configuration |

Linux Transparent Huge Pages and explicitly allocated HugeTLB pages are different mechanisms.

Database-specific guidance matters. A large-page setting beneficial to one database engine may be unsuitable for another workload.

### **5.5 Linux NUMA diagnostics**

```bash
lscpu
numactl --hardware
numastat
numastat -p 1234
cat /proc/1234/numa_maps
```

These commands can expose topology, memory placement and process-level NUMA distribution.

The actual BankPerf v0.2 implementation does not yet collect NUMA counters.

## **6. Storage I/O and kernel event architecture**

### **6.1 Complete storage I/O path**

\#chatgpt-mermaid-\_r_ei0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ei0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ei0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ei0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ei0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ei0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ei0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ei0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ei0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ei0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ei0\_ p{margin:0;}#chatgpt-mermaid-\_r_ei0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ei0\_ .label text,#chatgpt-mermaid-\_r_ei0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ .node rect,#chatgpt-mermaid-\_r_ei0\_ .node circle,#chatgpt-mermaid-\_r_ei0\_ .node ellipse,#chatgpt-mermaid-\_r_ei0\_ .node polygon,#chatgpt-mermaid-\_r_ei0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .rough-node .label text,#chatgpt-mermaid-\_r_ei0\_ .node .label text,#chatgpt-mermaid-\_r_ei0\_ .image-shape .label,#chatgpt-mermaid-\_r_ei0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ei0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .rough-node .label,#chatgpt-mermaid-\_r_ei0\_ .node .label,#chatgpt-mermaid-\_r_ei0\_ .image-shape .label,#chatgpt-mermaid-\_r_ei0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ei0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ei0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ei0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ei0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ei0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ei0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ei0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ei0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ei0\_ .icon-shape,#chatgpt-mermaid-\_r_ei0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ei0\_ .icon-shape p,#chatgpt-mermaid-\_r_ei0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ei0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ei0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ei0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ei0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ei0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ei0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ei0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ei0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ei0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ei0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ei0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ei0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ei0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ei0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .node rect,#chatgpt-mermaid-\_r_ei0\_ .node circle,#chatgpt-mermaid-\_r_ei0\_ .node ellipse,#chatgpt-mermaid-\_r_ei0\_ .node polygon,#chatgpt-mermaid-\_r_ei0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ei0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ei0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ei0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ei0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application or databaseSystem callVirtual filesystemI/O modePage cacheFilesystem direct I/O pathFilesystem block mappingBlock layerRequest queue andschedulerDevice driverStorage controllerPersistent mediaBufferedDirect

### **6.2 Buffered versus direct I/O**

| Dimension                    | Buffered I/O                         | Direct I/O                                    |
| ---------------------------- | ------------------------------------ | --------------------------------------------- |
| OS page cache                | Normally involved                    | Data caching largely bypassed where supported |
| Alignment restrictions       | Usually less strict                  | Often required                                |
| Application cache management | Optional                             | Frequently important                          |
| Read-ahead                   | OS can assist                        | Application may manage                        |
| Durability                   | Requires appropriate synchronization | Not automatically guaranteed                  |
| Typical use                  | General file access                  | Database-managed I/O                          |

Direct I/O is not synonymous with durable I/O.

### **6.3 Synchronous versus asynchronous I/O**

A synchronous operation may occupy the calling thread until completion.

An asynchronous operation separates submission from completion, allowing other work to proceed.

StorageKernelApplicationStorageKernelApplication#chatgpt-mermaid-\_r_ei1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ei1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ei1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ei1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ei1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ei1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ei1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ei1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ei1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ei1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ei1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ei1\_ p{margin:0;}#chatgpt-mermaid-\_r_ei1\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_ei1\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei1\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei1\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_ei1\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei1\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei1\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei1\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ei1\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei1\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei1\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei1\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_ei1\_ .labelText,#chatgpt-mermaid-\_r_ei1\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei1\_ .loopText,#chatgpt-mermaid-\_r_ei1\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei1\_ .sectionTitle,#chatgpt-mermaid-\_r_ei1\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei1\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_ei1\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ei1\_ .noteText,#chatgpt-mermaid-\_r_ei1\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_ei1\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ei1\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ei1\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ei1\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_ei1\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_ei1\_ .actor-man circle,#chatgpt-mermaid-\_r_ei1\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_ei1\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ei1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ei1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ei1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ei1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ei1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ei1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit I/ODevice requestSubmission acceptedExecute other workI/O completionCompletion notification

Asynchronous submission can increase outstanding I/O concurrency. It does not remove the physical device's service time.

### **6.4&#x20;**`write`**,&#x20;**`flush`**,&#x20;**`fsync`**&#x20;and durability**

| Operation                 | General purpose                                               |
| ------------------------- | ------------------------------------------------------------- |
| `write()`                 | Transfer bytes to the OS or configured I/O path               |
| Language-level `flush()`  | Flush user-space buffering                                    |
| `fsync()`                 | Request synchronization of file data and required metadata    |
| `fdatasync()`             | Synchronize data and metadata required for data retrieval     |
| Directory synchronization | Persist relevant directory-entry changes on supported systems |

A successful `fsync()` is an important durability boundary under the filesystem and device contract. It is not independent proof that every underlying storage controller honors power-loss guarantees.

### **6.5 Write-ahead logging correlation**

From our previous database internals lessons:

StorageOS I/OLog managerTransactionStorageOS I/OLog managerTransaction#chatgpt-mermaid-\_r_ei8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ei8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ei8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ei8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ei8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ei8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ei8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ei8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ei8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ei8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ei8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ei8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ei8\_ p{margin:0;}#chatgpt-mermaid-\_r_ei8\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_ei8\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei8\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ei8\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_ei8\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei8\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei8\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei8\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ei8\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei8\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_ei8\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei8\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_ei8\_ .labelText,#chatgpt-mermaid-\_r_ei8\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei8\_ .loopText,#chatgpt-mermaid-\_r_ei8\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei8\_ .sectionTitle,#chatgpt-mermaid-\_r_ei8\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_ei8\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_ei8\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ei8\_ .noteText,#chatgpt-mermaid-\_r_ei8\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_ei8\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ei8\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ei8\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_ei8\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_ei8\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_ei8\_ .actor-man circle,#chatgpt-mermaid-\_r_ei8\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_ei8\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ei8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ei8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ei8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ei8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ei8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ei8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ei8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Commit requestConstruct log recordsWrite and synchronize logStorage operationCompletionSynchronization returnsCommit acknowledgement

Commit latency can therefore be dominated by the storage synchronization path even when SQL execution requires little CPU.

### **6.6 Group commit mathematics**

Assume a log flush requires 2 ms.

Without grouping, a serialized flush path has a simplified upper bound of:

\\[ X=\frac{1}{0.002}=500\ commits/s \\]

If each flush includes 20 independent transactions:

\\[ X=\frac{20}{0.002}=10,000\ commits/s \\]

Actual group commit introduces batching delay, coordination overhead and other constraints.

### **6.7 Linux block I/O schedulers**

Representative Linux multiqueue scheduling choices include:

| Scheduler     | General objective                    |
| ------------- | ------------------------------------ |
| `none`        | Minimal additional scheduling        |
| `mq-deadline` | Request ordering and latency control |
| `kyber`       | Latency-oriented queue regulation    |
| `bfq`         | Fairness and responsiveness          |

Availability depends on kernel configuration and device type.

Modern NVMe devices support substantial internal concurrency, making historical rotational-disk tuning assumptions unreliable.

### **6.8 Queue depth and saturation**

0 kIOPS30 kIOPS60 kIOPS90 kIOPS120 kIOPS1248163264128

0 ms0.35 ms0.7 ms1.05 ms1.4 ms1248163264128

Analytical example consistent with Little's Law. Throughput plateaus while latency continues increasing.

### **6.9 Event notification mechanisms**

| Mechanism  | Platform      | Abstraction                      |
| ---------- | ------------- | -------------------------------- |
| `select`   | Multiple      | Readiness polling                |
| `poll`     | POSIX systems | Readiness polling                |
| `epoll`    | Linux         | Scalable readiness notification  |
| `kqueue`   | BSD/macOS     | Kernel event notification        |
| IOCP       | Windows       | I/O completion notification      |
| `io_uring` | Linux         | Submission and completion queues |

### **6.10 epoll architecture**

\#chatgpt-mermaid-\_r_ej3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ej3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ej3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ej3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ej3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ej3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ej3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ej3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ej3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ej3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ej3\_ p{margin:0;}#chatgpt-mermaid-\_r_ej3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ej3\_ .label text,#chatgpt-mermaid-\_r_ej3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ .node rect,#chatgpt-mermaid-\_r_ej3\_ .node circle,#chatgpt-mermaid-\_r_ej3\_ .node ellipse,#chatgpt-mermaid-\_r_ej3\_ .node polygon,#chatgpt-mermaid-\_r_ej3\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .rough-node .label text,#chatgpt-mermaid-\_r_ej3\_ .node .label text,#chatgpt-mermaid-\_r_ej3\_ .image-shape .label,#chatgpt-mermaid-\_r_ej3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ej3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .rough-node .label,#chatgpt-mermaid-\_r_ej3\_ .node .label,#chatgpt-mermaid-\_r_ej3\_ .image-shape .label,#chatgpt-mermaid-\_r_ej3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ej3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ej3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ej3\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ej3\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ej3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ej3\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ej3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ej3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ej3\_ .icon-shape,#chatgpt-mermaid-\_r_ej3\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ej3\_ .icon-shape p,#chatgpt-mermaid-\_r_ej3\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ej3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ej3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ej3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ej3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ej3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ej3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ej3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ej3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ej3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ej3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ej3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ej3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ej3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ej3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .node rect,#chatgpt-mermaid-\_r_ej3\_ .node circle,#chatgpt-mermaid-\_r_ej3\_ .node ellipse,#chatgpt-mermaid-\_r_ej3\_ .node polygon,#chatgpt-mermaid-\_r_ej3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ej3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ej3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ej3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ej3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application event loopepoll_waitSocket becomes readyKernel readiness trackingReady descriptorsApplication read or write

Readiness means an operation may be able to proceed without blocking. It is not necessarily notification that a previously submitted I/O operation has completed.

### **6.11 io_uring architecture**

\#chatgpt-mermaid-\_r_ej4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ej4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ej4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ej4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ej4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ej4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ej4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ej4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ej4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ej4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ej4\_ p{margin:0;}#chatgpt-mermaid-\_r_ej4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ej4\_ .label text,#chatgpt-mermaid-\_r_ej4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ .node rect,#chatgpt-mermaid-\_r_ej4\_ .node circle,#chatgpt-mermaid-\_r_ej4\_ .node ellipse,#chatgpt-mermaid-\_r_ej4\_ .node polygon,#chatgpt-mermaid-\_r_ej4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .rough-node .label text,#chatgpt-mermaid-\_r_ej4\_ .node .label text,#chatgpt-mermaid-\_r_ej4\_ .image-shape .label,#chatgpt-mermaid-\_r_ej4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ej4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .rough-node .label,#chatgpt-mermaid-\_r_ej4\_ .node .label,#chatgpt-mermaid-\_r_ej4\_ .image-shape .label,#chatgpt-mermaid-\_r_ej4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ej4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ej4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ej4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ej4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ej4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ej4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ej4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ej4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ej4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ej4\_ .icon-shape,#chatgpt-mermaid-\_r_ej4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ej4\_ .icon-shape p,#chatgpt-mermaid-\_r_ej4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ej4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ej4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ej4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ej4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ej4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ej4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ej4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ej4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ej4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ej4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ej4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ej4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ej4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ej4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ej4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .node rect,#chatgpt-mermaid-\_r_ej4\_ .node circle,#chatgpt-mermaid-\_r_ej4\_ .node ellipse,#chatgpt-mermaid-\_r_ej4\_ .node polygon,#chatgpt-mermaid-\_r_ej4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ej4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ej4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ej4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ej4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ej4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationSubmission queueKernelI/O executionCompletion queue

Shared submission and completion structures can reduce some system call and copying overhead.

Actual behavior depends on the operation, kernel version, configuration and execution path. Not every `io_uring` operation is handled identically.

## **7. Cross-platform and database execution correlation**

### **7.1 Operating system comparison**

| Dimension           | Linux                 | Windows                          | macOS                               |
| ------------------- | --------------------- | -------------------------------- | ----------------------------------- |
| Kernel              | Linux                 | NT                               | XNU                                 |
| Ordinary scheduling | Fair scheduler family | Priority-driven                  | XNU scheduling and QoS              |
| Resource isolation  | cgroups, namespaces   | Job Objects and related controls | Platform-specific controls          |
| Process diagnostics | procfs, perf          | ETW, performance counters        | Mach APIs, Instruments              |
| Event I/O           | epoll, io_uring       | IOCP                             | kqueue                              |
| Memory pressure     | Reclaim, PSI, OOM     | Working sets, commit, paging     | Compression, pressure, swap         |
| Filesystems         | ext4, XFS, others     | NTFS, ReFS                       | APFS                                |
| Deep tracing        | perf, eBPF, ftrace    | ETW/WPA                          | Instruments, DTrace where supported |

### **7.2 Database process architecture**

| Engine           | OS execution model                                     | Important implication                                            |
| ---------------- | ------------------------------------------------------ | ---------------------------------------------------------------- |
| SQL Server       | Workers and tasks managed through SQLOS                | Internal scheduling must be correlated with OS scheduling        |
| PostgreSQL       | Multiple backend processes and background processes    | Process-level CPU and shared memory accounting matter            |
| MySQL InnoDB     | Server and storage-engine threads                      | Thread-level profiling is particularly useful                    |
| Redis            | Main command execution plus background and I/O threads | A single saturated execution thread can limit command throughput |
| .NET application | Managed threads, ThreadPool and runtime workers        | Runtime queues and OS queues must be distinguished               |

### **7.3 SQL Server wait correlation**

| SQL Server signal     | Potential OS-level relationship                       |
| --------------------- | ----------------------------------------------------- |
| `SOS_SCHEDULER_YIELD` | CPU-intensive cooperative execution                   |
| `THREADPOOL`          | SQL Server worker availability                        |
| `PAGEIOLATCH_*`       | Waiting for database page I/O                         |
| `WRITELOG`            | Transaction-log flush waiting                         |
| `LCK_M_*`             | Logical database locking                              |
| `RESOURCE_SEMAPHORE`  | Query memory-grant waiting                            |
| `ASYNC_NETWORK_IO`    | Client consumption or network-related response delays |

These signals are not direct proof of a specific operating system bottleneck.

For example, `WRITELOG` may involve storage latency, log coordination or other parts of the flush path.

### **7.4 SQL Server scheduler diagnostics**

```sql
SELECT
    scheduler_id,
    cpu_id,
    status,
    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count,
    pending_disk_io_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

Investigate sustained runnable queues across schedulers rather than relying on one instantaneous observation.

### **7.5 SQL Server file I/O diagnostics**

```sql
SELECT
    DB_NAME(vfs.database_id) AS database_name,
    mf.type_desc,
    mf.physical_name,
    vfs.num_of_reads,
    vfs.num_of_writes,
    vfs.io_stall_read_ms,
    vfs.io_stall_write_ms,
    1.0 * vfs.io_stall_read_ms /
        NULLIF(vfs.num_of_reads, 0) AS avg_read_ms,
    1.0 * vfs.io_stall_write_ms /
        NULLIF(vfs.num_of_writes, 0) AS avg_write_ms
FROM sys.dm_io_virtual_file_stats(NULL, NULL) AS vfs
JOIN sys.master_files AS mf
    ON mf.database_id = vfs.database_id
   AND mf.file_id = vfs.file_id;
```

For incident investigation, capture two snapshots and calculate deltas over the incident interval. Lifetime averages can conceal recent regressions.

### **7.6 PostgreSQL operating system correlation**

```sql
SELECT
    pid,
    backend_type,
    application_name,
    state,
    wait_event_type,
    wait_event
FROM pg_stat_activity
WHERE state IS DISTINCT FROM 'idle';
```

The PostgreSQL PID can be correlated with OS process measurements.

```bash
pidstat -p 1234 -u -r -w 1
```

PostgreSQL I/O statistics:

```sql
SELECT *
FROM pg_stat_io;
```

`pg_stat_io` is available in PostgreSQL 16 and later, with columns and coverage evolving across releases.

A PostgreSQL shared-buffer miss does not necessarily require physical storage access. The operating system page cache may satisfy the read.

### **7.7 MySQL operating system correlation**

```sql
SELECT
    THREAD_ID,
    THREAD_OS_ID,
    NAME,
    TYPE,
    PROCESSLIST_STATE
FROM performance_schema.threads;
```

Where the OS thread ID is exposed, it can help correlate Performance Schema events with Linux thread diagnostics.

```bash
pidstat -t -p 1234 1
```

### **7.8 .NET runtime correlation**

\#chatgpt-mermaid-\_r_ekk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ekk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ekk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ekk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ekk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ekk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ekk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ekk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ekk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ekk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ekk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ekk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ekk\_ p{margin:0;}#chatgpt-mermaid-\_r_ekk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ekk\_ .label text,#chatgpt-mermaid-\_r_ekk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ .node rect,#chatgpt-mermaid-\_r_ekk\_ .node circle,#chatgpt-mermaid-\_r_ekk\_ .node ellipse,#chatgpt-mermaid-\_r_ekk\_ .node polygon,#chatgpt-mermaid-\_r_ekk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .rough-node .label text,#chatgpt-mermaid-\_r_ekk\_ .node .label text,#chatgpt-mermaid-\_r_ekk\_ .image-shape .label,#chatgpt-mermaid-\_r_ekk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ekk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .rough-node .label,#chatgpt-mermaid-\_r_ekk\_ .node .label,#chatgpt-mermaid-\_r_ekk\_ .image-shape .label,#chatgpt-mermaid-\_r_ekk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ekk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ekk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ekk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ekk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ekk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ekk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ekk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ekk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ekk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ekk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ekk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ekk\_ .icon-shape,#chatgpt-mermaid-\_r_ekk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ekk\_ .icon-shape p,#chatgpt-mermaid-\_r_ekk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ekk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ekk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ekk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ekk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ekk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ekk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ekk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ekk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ekk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ekk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ekk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ekk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ekk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ekk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ekk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ekk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .node rect,#chatgpt-mermaid-\_r_ekk\_ .node circle,#chatgpt-mermaid-\_r_ekk\_ .node ellipse,#chatgpt-mermaid-\_r_ekk\_ .node polygon,#chatgpt-mermaid-\_r_ekk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ekk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ekk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ekk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ekk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ekk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core requestThreadPool work itemManaged thread executionOperating system threadRunnable queueProcessorAsync I/OKernel I/O subsystemCompletion

Three different queues may affect one request:

| Queue                     | Owner                     |
| ------------------------- | ------------------------- |
| Application request queue | Application or web server |
| ThreadPool work queue     | .NET runtime              |
| Runnable thread queue     | Operating system          |

Increasing ThreadPool concurrency does not increase available CPU bandwidth.

## **8. Source-code investigation**

### **8.1 Linux kernel source map**

The Linux kernel provides a valuable implementation reference for understanding operating system performance.

| Source area               | Investigation target                         |
| ------------------------- | -------------------------------------------- |
| `kernel/sched/core.c`     | Core scheduling and context switching        |
| `kernel/sched/fair.c`     | Fair scheduling and EEVDF-related mechanisms |
| `kernel/sched/rt.c`       | Real-time scheduling                         |
| `kernel/sched/deadline.c` | Deadline scheduling                          |
| `kernel/sched/psi.c`      | Pressure Stall Information                   |
| `mm/memory.c`             | Page faults and memory mappings              |
| `mm/vmscan.c`             | Memory reclaim                               |
| `mm/page_alloc.c`         | Physical page allocation                     |
| `mm/huge_memory.c`        | Transparent huge pages                       |
| `mm/filemap.c`            | File-backed memory and page cache            |
| `mm/page-writeback.c`     | Dirty-page accounting and writeback          |
| `block/blk-mq.c`          | Multiqueue block I/O                         |
| `fs/eventpoll.c`          | epoll implementation                         |
| `io_uring/`               | io_uring implementation                      |

### **8.2 Representative scheduler investigation**

A useful source-reading sequence is:

```plaintext
Task becomes runnable
    → Wakeup path
    → Scheduling-class enqueue
    → Run queue accounting
    → Eligibility and selection
    → Context switch
    → Execution accounting
```

Representative symbols to investigate include `try_to_wake_up`, `__schedule`, `context_switch`, `enqueue_task_fair` and `pick_eevdf`.

Their exact call relationships and signatures are kernel-version dependent.

### **8.3 Representative page-fault investigation**

```plaintext
Processor page-fault exception
    → Architecture-specific fault handler
    → Virtual memory area lookup
    → Permission validation
    → Generic memory fault handling
    → Anonymous allocation or file-backed fault
    → Page-table update
    → Return to interrupted instruction
```

Relevant Linux implementation symbols include `handle_mm_fault`, `do_anonymous_page`, `do_wp_page` and `filemap_fault`.

### **8.4 Block I/O investigation**

```plaintext
Filesystem submits I/O
    → Bio representation
    → Request construction or merging
    → blk-mq software submission context
    → Hardware dispatch queue
    → Device driver
    → Completion
```

Investigate queue accounting, request merging, dispatch limits and completion handling.

### **8.5 PostgreSQL source map**

| Source area                           | Purpose                          |
| ------------------------------------- | -------------------------------- |
| `src/backend/storage/buffer/bufmgr.c` | Buffer management                |
| `src/backend/storage/file/fd.c`       | File-descriptor management       |
| `src/backend/storage/smgr/`           | Storage manager                  |
| `src/backend/access/transam/xlog.c`   | WAL management                   |
| `src/backend/storage/lmgr/lwlock.c`   | Lightweight locks                |
| `src/backend/storage/ipc/latch.c`     | Process notification and waiting |
| `src/port/`                           | Platform portability             |

### **8.6 .NET runtime source map**

| Source area              | Purpose                                  |
| ------------------------ | ---------------------------------------- |
| `src/coreclr/pal/`       | Platform abstraction                     |
| `src/coreclr/gc/`        | Garbage collector                        |
| `src/coreclr/vm/`        | Runtime execution services               |
| `System.Private.CoreLib` | Managed threading and runtime interfaces |
| `System.Net.Sockets`     | OS socket integration                    |
| `System.IO`              | File I/O abstractions                    |

### **8.7 XNU source investigation**

Apple's open-source XNU repository contains representative areas such as:

```plaintext
osfmk/kern/       Mach scheduling and kernel services
osfmk/vm/         Virtual memory
bsd/kern/         BSD kernel facilities
bsd/vfs/          Virtual filesystem
```

Windows kernel scheduling implementation is not generally available as a comparable complete public source tree. Its analysis relies more heavily on documented behavior, symbols, ETW and debugger evidence.

### **8.8 Evidence boundary**

The source paths above are investigation guides based on representative architecture.

No upstream Linux, XNU, PostgreSQL or .NET repository was checked out or traced during this lesson. The actual source inspection and execution focused on BankPerf v0.1 and the new v0.2 implementation.

## **9. Build from scratch — BankPerf v0.2**

### **9.1 Actual implementation results**

## **BankPerf v0.2**

Operating system resource measurement laboratory

Download complete BankPerf v0.2 package

Inherited baseline tests

# **10 / 10**

0.356 seconds

Complete regression suite

# **19 / 19**

0.377 seconds

Controlled experiments

# **12**

Inherited files preserved

# **7 / 7**

&#x20;Actual v0.1 archive inspected and extracted

&#x20;Inherited files verified byte-for-byte

&#x20;ZIP integrity verified

### **9.2 Package structure**

```plaintext
bankperf_v02/
├── bankperf.py                 Inherited
├── test_bankperf.py            Inherited
├── benchmark_bankdds.py        Inherited
├── README.md                   Inherited
├── regression.txt              Inherited
├── benchmarks.json             Inherited
├── bankdds-benchmark.json      Inherited
│
├── osmetrics.py                New
├── test_osmetrics.py           New
├── benchmark_os.py              New
├── baseline-v02.txt            New
├── regression-v02.txt          New
├── os-benchmarks.json           New
└── README-v02.md               New
```

All seven inherited archive members remain unchanged.

### **9.3 Implementation architecture**

\#chatgpt-mermaid-\_r_eln\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_eln\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eln\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eln\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eln\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_eln\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_eln\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_eln\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_eln\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_eln\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_eln\_ p{margin:0;}#chatgpt-mermaid-\_r_eln\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_eln\_ .label text,#chatgpt-mermaid-\_r_eln\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ .node rect,#chatgpt-mermaid-\_r_eln\_ .node circle,#chatgpt-mermaid-\_r_eln\_ .node ellipse,#chatgpt-mermaid-\_r_eln\_ .node polygon,#chatgpt-mermaid-\_r_eln\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .rough-node .label text,#chatgpt-mermaid-\_r_eln\_ .node .label text,#chatgpt-mermaid-\_r_eln\_ .image-shape .label,#chatgpt-mermaid-\_r_eln\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_eln\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .rough-node .label,#chatgpt-mermaid-\_r_eln\_ .node .label,#chatgpt-mermaid-\_r_eln\_ .image-shape .label,#chatgpt-mermaid-\_r_eln\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_eln\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_eln\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_eln\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eln\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eln\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eln\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_eln\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_eln\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_eln\_ .icon-shape,#chatgpt-mermaid-\_r_eln\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eln\_ .icon-shape p,#chatgpt-mermaid-\_r_eln\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_eln\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_eln\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eln\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_eln\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_eln\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_eln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_eln\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_eln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_eln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_eln\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eln\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eln\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_eln\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_eln\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .node rect,#chatgpt-mermaid-\_r_eln\_ .node circle,#chatgpt-mermaid-\_r_eln\_ .node ellipse,#chatgpt-mermaid-\_r_eln\_ .node polygon,#chatgpt-mermaid-\_r_eln\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_eln\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_eln\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_eln\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf configurationResource snapshot beforeInherited BankPerf workloadengineOpen-loop or closed-loopexecutionResource snapshot afterResource interval calculatorCounter deltasMemory gauge endpointsCPU utilizationCapability informationInherited latency reportCombined JSON report

### **9.4 Measurement boundaries**

The new implementation wraps the existing workload engine instead of modifying it.

```python
def measured_run(config, work=None):
    a = snapshot()

    result = run(config, work)

    b = snapshot()

    return {
        "workload": result,
        "resources": interval(a, b),
        "environment": {
            "platform": platform.platform(),
            "python": platform.python_version(),
            "logical_cpus": os.cpu_count(),
            "affinity_cpus": (
                len(os.sched_getaffinity(0))
                if hasattr(os, "sched_getaffinity")
                else None
            )
        }
    }
```

The resource measurement interval includes thread creation and report construction. The inherited workload elapsed-time interval excludes some of those operations.

Consequently, the two elapsed times are not expected to be identical.

### **9.5 Counter versus gauge semantics**

| Metric                  | Type                     | Correct interval treatment |
| ----------------------- | ------------------------ | -------------------------- |
| Process CPU time        | Counter                  | End minus start            |
| User CPU time           | Counter                  | End minus start            |
| System CPU time         | Counter                  | End minus start            |
| Minor page faults       | Counter                  | End minus start            |
| Major page faults       | Counter                  | End minus start            |
| Context switches        | Counter                  | End minus start            |
| Storage read bytes      | Counter                  | End minus start            |
| Storage write bytes     | Counter                  | End minus start            |
| Current RSS             | Gauge                    | Before and after values    |
| Peak RSS                | Lifetime high-water mark | Before and after values    |
| Available system memory | Gauge                    | Before and after values    |

A gauge is not a monotonically increasing counter.

A negative RSS change is valid. A decreasing cumulative counter requires special handling.

### **9.6 Portable process CPU measurement**

The implementation uses:

```python
time.process_time()
```

This provides process CPU time, excluding time spent sleeping.

On supported POSIX platforms, additional measurements come from:

```python
resource.getrusage(resource.RUSAGE_SELF)
```

Relevant fields:

```python
r.ru_utime
r.ru_stime
r.ru_minflt
r.ru_majflt
r.ru_nvcsw
r.ru_nivcsw
r.ru_maxrss
```

These are process-wide measurements rather than individual request measurements.

### **9.7 Cross-platform memory units**

An important implementation detail is that `ru_maxrss` units differ by platform.

```python
if sys.platform.startswith("linux") \
        or sys.platform == "darwin":

    out["peak_rss_bytes"] = (
        r.ru_maxrss *
        (1 if sys.platform == "darwin" else 1024)
    )
```

| Platform        | `ru_maxrss` interpretation |
| --------------- | -------------------------- |
| Linux           | KiB                        |
| macOS           | Bytes                      |
| Other platforms | Not assumed by BankPerf    |

The implementation does not fabricate a value for unsupported platforms.

### **9.8 Linux procfs collection**

Linux-specific measurements use:

```plaintext
/proc/self/status
/proc/self/io
/proc/meminfo
/proc/stat
```

The collector extracts:

```python
out["rss_bytes"] = number(
    read_fields("/proc/self/status"),
    "VmRSS",
    1024
)
```

```python
io = read_fields("/proc/self/io")

for k in ("read_bytes", "write_bytes"):
    out[k] = number(io, k)
```

```python
out["available_memory_bytes"] = number(
    read_fields("/proc/meminfo"),
    "MemAvailable",
    1024
)
```

The Linux I/O counters are kernel storage accounting values. They are not direct measurements of physical SSD or NAND traffic.

### **9.9 System CPU accounting**

Linux `/proc/stat` provides cumulative CPU tick counters.

BankPerf reads the first eight aggregate CPU fields:

```plaintext
user nice system idle iowait irq softirq steal
```

The implementation calculates:

\\[ NonIdle\\%= 100\times \frac{\Delta Total-\Delta Idle-\Delta IOWait} {\Delta Total} \\]

This convention excludes idle and I/O wait and includes steal time in the remaining fraction.

It is explicitly named `system_nonidle_pct`, not application CPU utilization.

It is system-wide accounting and is not necessarily restricted to the process's container or CPU affinity.

### **9.10 Unsupported metrics**

Unavailable fields are represented by `None`, serialized as JSON `null`.

```python
delta = {
    k: (
        None
        if a[k] is None
        or b[k] is None
        or b[k] < a[k]
        else b[k] - a[k]
    )
    for k in COUNTERS
}
```

This avoids confusing unavailable metrics with actual zero-valued measurements.

For example:

```json
{
  "major_faults": 0,
  "write_bytes": null
}
```

The first value means zero major faults were observed. The second means the write-byte delta was unavailable.

### **9.11 Process CPU calculation**

```python
process_cpu_pct = (
    None
    if delta["cpu_s"] is None
    else 100 * delta["cpu_s"] / wall
)
```

The implementation intentionally does not cap CPU utilization at 100%.

### **9.12 Capability matrix**

| Measurement           | Linux           | macOS           | Windows                          |
| --------------------- | --------------- | --------------- | -------------------------------- |
| Monotonic wall time   | Supported       | Supported       | Supported                        |
| Process CPU time      | Supported       | Supported       | Supported                        |
| User/system CPU split | POSIX collector | POSIX collector | Unavailable in current collector |
| Page faults           | POSIX collector | POSIX collector | Unavailable                      |
| Context switches      | POSIX collector | POSIX collector | Unavailable                      |
| Peak RSS              | Supported       | Supported       | Unavailable                      |
| Current RSS           | procfs          | Unavailable     | Unavailable                      |
| Storage bytes         | procfs          | Unavailable     | Unavailable                      |
| System CPU ticks      | procfs          | Unavailable     | Unavailable                      |

Linux support was actually executed. macOS and Windows entries describe the implemented capability paths, not validated native-platform results.

## **10. Controlled operating system experiments — actual results**

### **10.1 Execution environment**

| Property                   | Actual environment             |
| -------------------------- | ------------------------------ |
| Operating system           | Linux                          |
| Kernel                     | 6.18.64                        |
| Architecture               | x86-64                         |
| Python                     | 3.13.5                         |
| Logical CPUs reported      | 5                              |
| Affinity CPUs reported     | 5                              |
| Workload engine            | Actual inherited BankPerf v0.1 |
| Trials                     | 3 per workload                 |
| Workloads                  | 4                              |
| Operations per trial       | 40                             |
| Workers                    | 1                              |
| Total completed operations | 480                            |

These experiments were performed in the available Linux execution environment, not on a dedicated production performance-testing server.

### **10.2 Experiment A — CPU-intensive workload**

Actual implementation:

```python
def cpu(i):
    b = b"x"

    for _ in range(10000):
        b = hashlib.sha256(b).digest()
```

Each trial executes:

\\[ 40\times10,000=400,000 \\]

SHA-256 calls on short inputs.

This workload includes Python loop overhead, object creation and native hash computation. It is not a pure cryptographic hardware benchmark.

### **10.3 Experiment B — waiting-based workload**

```python
lambda i: time.sleep(.005)
```

The nominal aggregate sleep duration per trial is:

\\[ 40\times5ms=200ms \\]

Actual wall time also includes timer overshoot, scheduling and harness overhead.

### **10.4 Experiment C — memory allocation**

```python
def memory(i):
    b = bytearray(8 * 1024 * 1024)

    for j in range(0, len(b), 4096):
        b[j] = 1
```

Each callback allocates an 8 MiB byte array and touches it at 4 KiB intervals.

The cumulative requested allocation per trial is:

\\[ 40\times8MiB=320MiB \\]

This does not mean the process retains 320 MiB simultaneously.

Memory can be freed and reused between callbacks.

### **10.5 Experiment D — file I/O with synchronization**

```python
payload = b"x" * 262144

def io(i):
    with open(
        os.path.join(d, "data"),
        "wb"
    ) as f:
        f.write(payload)
        f.flush()
        os.fsync(f.fileno())
```

Each trial rewrites the same temporary file 40 times, writing 256 KiB per callback and invoking `fsync()`.

Total logical payload:

\\[ 40\times256KiB=10MiB \\]

This measures the local file-write and synchronization path, not raw device throughput.

### **10.6 Actual benchmark results**

| Workload     | Trial | Wall time | CPU time  | CPU utilization |
| ------------ | ----- | --------- | --------- | --------------- |
| CPU          | 1     | 317.83 ms | 317.35 ms | 99.85%          |
| CPU          | 2     | 339.95 ms | 326.65 ms | 96.09%          |
| CPU          | 3     | 297.78 ms | 291.77 ms | 97.98%          |
| Wait         | 1     | 270.13 ms | 4.94 ms   | 1.83%           |
| Wait         | 2     | 233.98 ms | 6.80 ms   | 2.91%           |
| Wait         | 3     | 226.54 ms | 13.59 ms  | 6.00%           |
| Memory       | 1     | 70.44 ms  | 69.24 ms  | 98.30%          |
| Memory       | 2     | 33.20 ms  | 32.47 ms  | 97.80%          |
| Memory       | 3     | 33.01 ms  | 28.94 ms  | 87.67%          |
| File + fsync | 1     | 72.77 ms  | 21.01 ms  | 28.87%          |
| File + fsync | 2     | 58.10 ms  | 13.90 ms  | 23.92%          |
| File + fsync | 3     | 50.05 ms  | 11.15 ms  | 22.28%          |

All 480 callbacks completed successfully.

### **10.7 Wall-clock versus CPU time**

Median wall time

Median CPU time

0 ms85 ms170 ms255 ms340 msCPUWaitMemoryFile + fsync

The difference between CPU-intensive and waiting-based workloads is clearly visible.

The waiting workload takes substantial elapsed time while consuming relatively little CPU.

The CPU workload spends almost its entire interval executing on a processor.

### **10.8 CPU utilization comparison**

Trial 1

Trial 2

Trial 3

0%25%50%75%100%CPUWaitMemoryFile + fsync

### **10.9 Actual context-switch measurements**

| Workload     | Trial | Voluntary | Involuntary |
| ------------ | ----- | --------- | ----------- |
| CPU          | 1     | 4         | 3           |
| CPU          | 2     | 3         | 2           |
| CPU          | 3     | 3         | 4           |
| Wait         | 1     | 45        | 0           |
| Wait         | 2     | 43        | 0           |
| Wait         | 3     | 43        | 0           |
| Memory       | 1     | 3         | 0           |
| Memory       | 2     | 3         | 1           |
| Memory       | 3     | 4         | 0           |
| File + fsync | 1     | 127       | 0           |
| File + fsync | 2     | 126       | 1           |
| File + fsync | 3     | 126       | 0           |

Median voluntary switches

Median involuntary switches

03570105140CPUWaitMemoryFile + fsync

The file workload produced approximately three voluntary context switches per callback, while the waiting workload produced approximately one per callback.

These are process-wide counts, including harness activity. They do not establish the exact kernel wait reason for every switch.

### **10.10 Actual page-fault measurements**

| Workload     | Trial 1 minor | Trial 2 minor | Trial 3 minor | Major faults |
| ------------ | ------------- | ------------- | ------------- | ------------ |
| CPU          | 21            | 3             | 1             | 0            |
| Wait         | 1             | 1             | 1             | 0            |
| Memory       | 4,099         | 2             | 3             | 0            |
| File + fsync | 2             | 2             | 1             | 0            |

01.5K3K4.5KTrial 1Trial 2Trial 3

This is one of the most interesting results of the lesson.

The first memory trial experienced 4,099 minor page faults. Subsequent trials experienced only two and three.

A plausible explanation is that the first trial established memory backing that was subsequently reused by the allocator or runtime.

However, allocator internals and individual page-fault events were not traced, so that explanation remains a hypothesis rather than a verified causal finding.

### **10.11 First-touch memory calculation**

An 8 MiB allocation contains:

\\[ \frac{8\times1024^2}{4096}=2048 \\]

4 KiB regions.

Two such regions correspond to 4,096 pages, close to the first trial's observed 4,099 minor faults.

This numerical similarity is consistent with initial page establishment and reuse, but it is not proof that exactly two allocations caused all faults.

### **10.12 Actual storage accounting**

| Trial | Logical payload | Kernel-accounted write bytes |
| ----- | --------------- | ---------------------------- |
| 1     | 10,485,760      | 10,493,952                   |
| 2     | 10,485,760      | 10,485,760                   |
| 3     | 10,485,760      | 10,485,760                   |

The first trial recorded 8,192 additional bytes.

\\[ \frac{10,493,952}{10,485,760} \approx1.00078125 \\]

This is a ratio of kernel-accounted write bytes to logical payload, not a measurement of physical device write amplification.

All measured storage read-byte deltas were zero for these workloads.

### **10.13 CPU service demand derived from measurements**

Using CPU trial 1:

\\[ D\_{CPU}= \frac{317.35ms}{40} =7.934ms/operation \\]

For the waiting workload, trial 2:

\\[ D\_{CPU}= \frac{6.8ms}{40} =0.17ms/operation \\]

For the file workload, trial 2:

\\[ D\_{CPU}= \frac{13.9ms}{40} =0.3475ms/operation \\]

These are approximate per-operation process CPU demands that include harness overhead.

### **10.14 Actual system versus process utilization**

CPU trial 1 reported:

| Metric                     | Actual value |
| -------------------------- | ------------ |
| Process CPU utilization    | 99.85%       |
| System non-idle percentage | 20.13%       |
| Reported logical CPUs      | 5            |

One almost fully occupied logical CPU in a five-CPU environment is consistent with approximately 20% aggregate utilization.

This illustrates why an application can be CPU-bound on one execution thread while overall system CPU utilization remains low.

### **10.15 Experiment conclusions**

| Workload             | Dominant observed characteristic                                             |
| -------------------- | ---------------------------------------------------------------------------- |
| CPU-intensive        | High process CPU consumption                                                 |
| Waiting              | Low CPU consumption with substantial elapsed time                            |
| Memory allocation    | High CPU consumption and strong first-trial fault effects                    |
| File synchronization | Substantial elapsed time outside process CPU and frequent voluntary switches |

The experiments successfully distinguish several resource-consumption signatures.

They do not yet provide exact scheduler-delay attribution, hardware performance counters, memory bandwidth, device latency or per-request off-CPU stack traces.

## **11. Operating system observability and diagnostics**

### **11.1 Linux performance tool map**

| Tool           | Primary purpose                       |
| -------------- | ------------------------------------- |
| `top` / `htop` | Process and thread overview           |
| `pidstat`      | Process CPU, memory, I/O and switches |
| `mpstat`       | Per-CPU accounting                    |
| `vmstat`       | Runnable tasks, memory and paging     |
| `iostat`       | Device-level I/O statistics           |
| `sar`          | Historical system activity            |
| `perf`         | Hardware counters and profiling       |
| `strace`       | System call tracing                   |
| `numastat`     | NUMA memory distribution              |
| `bpftrace`     | Programmable kernel tracing           |
| `ss`           | Socket and TCP diagnostics            |
| PSI            | Resource stall accounting             |

### **11.2 Linux CPU diagnostics**

```bash
mpstat -P ALL 1
```

Important columns include:

| Column    | Meaning                                 |
| --------- | --------------------------------------- |
| `%usr`    | User-mode execution                     |
| `%sys`    | Kernel execution                        |
| `%iowait` | Idle time classified as I/O wait        |
| `%irq`    | Hardware interrupt processing           |
| `%soft`   | Software interrupt processing           |
| `%steal`  | Hypervisor-related unavailable CPU time |
| `%idle`   | Idle time                               |

Linux `%iowait` is not a direct measurement of the percentage of application time spent waiting for storage.

### **11.3 Process-level resource measurements**

```bash
pidstat -u -r -w -d -p 1234 1
```

This can expose:

```plaintext
CPU utilization
Minor and major page-fault rates
Resident memory
Voluntary and involuntary context switches
Storage read and write rates
```

Thread-level investigation:

```bash
pidstat -t -p 1234 1
```

### **11.4 Linux load average**

```bash
uptime
cat /proc/loadavg
```

Linux load average includes runnable tasks and certain uninterruptible sleeping tasks.

Therefore, a high load average does not necessarily imply CPU saturation.

A system with heavy storage waits can exhibit high load average while CPU utilization remains relatively low.

### **11.5 vmstat**

```bash
vmstat 1
```

| Field | Interpretation                                   |
| ----- | ------------------------------------------------ |
| `r`   | Runnable tasks                                   |
| `b`   | Tasks blocked in relevant uninterruptible states |
| `si`  | Swap-in activity                                 |
| `so`  | Swap-out activity                                |
| `in`  | Interrupt rate                                   |
| `cs`  | Context-switch rate                              |
| `us`  | User CPU                                         |
| `sy`  | System CPU                                       |
| `wa`  | I/O wait accounting                              |

Inspect interval trends rather than relying solely on the first report, which may summarize activity since boot.

### **11.6 iostat**

```bash
iostat -xz 1
```

Common diagnostic dimensions include:

| Metric               | Interpretation                   |
| -------------------- | -------------------------------- |
| `r/s`, `w/s`         | Read/write operations per second |
| `rkB/s`, `wkB/s`     | Read/write bandwidth             |
| `r_await`, `w_await` | Average request latency          |
| `aqu-sz`             | Average outstanding queue size   |
| `%util`              | Device busy-time accounting      |

On modern parallel storage devices, `%util` near 100% does not by itself prove that the device has reached its maximum throughput.

### **11.7 Hardware performance counters**

```bash
perf stat \
  -e task-clock,context-switches,cpu-migrations,page-faults,cycles,instructions,cache-misses \
  -- python3 benchmark_os.py
```

Useful derived metrics:

\\[ IPC=\frac{Instructions}{Cycles} \\]

\\[ CPI=\frac{Cycles}{Instructions} \\]

\\[ MPKI= \frac{CacheMisses}{Instructions}\times1000 \\]

Hardware event availability depends on the CPU, kernel, virtualization and permissions.

We will investigate these counters deeply in Lesson 61.

### **11.8 CPU profiling**

```bash
perf record -F 99 -g -p 1234 -- sleep 30
perf report
```

CPU profiling answers which code paths consume processor time.

It does not independently explain threads that are blocked and not executing.

### **11.9 Scheduler profiling**

```bash
perf sched record -- python3 benchmark_os.py
perf sched timehist
```

This can help investigate scheduling events, runnable delays and task execution intervals.

### **11.10 System call investigation**

```bash
strace -f -c python3 benchmark_os.py
```

For a targeted file I/O investigation:

```bash
strace -f -T \
  -e trace=read,write,fsync,fdatasync,openat,close \
  python3 benchmark_os.py
```

`strace` can materially alter timing, especially for system-call-intensive workloads. Use it as diagnostic evidence rather than treating traced execution as an unchanged baseline.

### **11.11 eBPF tracing**

A representative `bpftrace` example:

```bash
sudo bpftrace -e '
tracepoint:sched:sched_switch
{
    @[comm] = count();
}'
```

This counts scheduler switch tracepoint events grouped by the current command name.

A deeper scheduler investigation would correlate wakeup and switch events to calculate runnable latency.

Representative BCC tools include `runqlat`, `offcputime`, `biolatency`, `biosnoop` and `cachestat`, subject to installation and platform support.

### **11.12 Container CPU and memory diagnostics**

For a relevant cgroup v2 directory:

```bash
cat cpu.max
cat cpu.stat
cat memory.current
cat memory.max
cat memory.events
cat memory.stat
cat io.stat
```

Important CPU fields can include:

```plaintext
usage_usec
user_usec
system_usec
nr_periods
nr_throttled
throttled_usec
```

A useful throttling frequency indicator is:

\\[ ThrottlePeriodRatio= \frac{\Delta nr\_{throttled}} {\Delta nr\_{periods}} \\]

This measures the fraction of accounted periods experiencing throttling, not directly the fraction of CPU capacity lost.

### **11.13 Windows performance monitoring**

Representative Performance Monitor counters:

| Counter                               | Diagnostic purpose        |
| ------------------------------------- | ------------------------- |
| `Processor(_Total)\% Processor Time`  | Aggregate CPU utilization |
| `System\Processor Queue Length`       | Runnable demand indicator |
| `System\Context Switches/sec`         | Scheduling activity       |
| `Process(*)\% Processor Time`         | Process CPU consumption   |
| `Process(*)\Working Set`              | Resident process memory   |
| `Memory\Available MBytes`             | Available memory          |
| `Memory\Pages Input/sec`              | Paging-related input      |
| `PhysicalDisk(*)\Avg. Disk sec/Read`  | Read latency              |
| `PhysicalDisk(*)\Avg. Disk sec/Write` | Write latency             |

Counter availability and semantics vary across Windows versions and configurations.

PowerShell example:

```powershell
Get-Counter `
  '\Processor(_Total)\% Processor Time', `
  '\System\Processor Queue Length' `
  -SampleInterval 1 `
  -MaxSamples 30
```

### **11.14 Windows ETW and WPA**

\#chatgpt-mermaid-\_r_esd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_esd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_esd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_esd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_esd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_esd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_esd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_esd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_esd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_esd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_esd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_esd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_esd\_ p{margin:0;}#chatgpt-mermaid-\_r_esd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_esd\_ .label text,#chatgpt-mermaid-\_r_esd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ .node rect,#chatgpt-mermaid-\_r_esd\_ .node circle,#chatgpt-mermaid-\_r_esd\_ .node ellipse,#chatgpt-mermaid-\_r_esd\_ .node polygon,#chatgpt-mermaid-\_r_esd\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .rough-node .label text,#chatgpt-mermaid-\_r_esd\_ .node .label text,#chatgpt-mermaid-\_r_esd\_ .image-shape .label,#chatgpt-mermaid-\_r_esd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_esd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .rough-node .label,#chatgpt-mermaid-\_r_esd\_ .node .label,#chatgpt-mermaid-\_r_esd\_ .image-shape .label,#chatgpt-mermaid-\_r_esd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_esd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_esd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_esd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_esd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_esd\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_esd\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_esd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_esd\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_esd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_esd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_esd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_esd\_ .icon-shape,#chatgpt-mermaid-\_r_esd\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_esd\_ .icon-shape p,#chatgpt-mermaid-\_r_esd\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_esd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_esd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_esd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_esd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_esd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_esd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_esd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_esd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_esd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_esd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_esd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_esd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_esd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_esd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_esd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_esd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .node rect,#chatgpt-mermaid-\_r_esd\_ .node circle,#chatgpt-mermaid-\_r_esd\_ .node ellipse,#chatgpt-mermaid-\_r_esd\_ .node polygon,#chatgpt-mermaid-\_r_esd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_esd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_esd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_esd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_esd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_esd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Kernel and runtime providersETW eventsWindows PerformanceRecorderETL traceWindows PerformanceAnalyzer

Representative workflow:

```powershell
wpr -start GeneralProfile -filemode
```

Reproduce the performance problem, then:

```powershell
wpr -stop bankperf.etl
```

Analyze CPU usage, thread scheduling, disk activity and other captured providers in WPA.

### **11.15 macOS diagnostics**

For a macOS development workstation:

```bash
top -l 1
vm_stat 1
iostat -w 1
memory_pressure
```

Process sampling:

```bash
sample 1234 10
```

Instruments CLI:

```bash
xcrun xctrace list templates
```

```bash
xcrun xctrace record \
  --template 'Time Profiler' \
  --attach 1234 \
  --time-limit 30s
```

Instruments' System Trace and allocation-related instruments provide additional scheduling and memory evidence.

None of the native Windows or macOS commands above were executed during the current Linux-based laboratory.

## **12. C# instrumentation and enterprise banking scenarios**

### **12.1 Measuring process resources in C#**

The following representative .NET example measures process CPU consumption and memory endpoints.

```csharp
using System;
using System.Diagnostics;

public sealed record ResourceSnapshot(
    long Timestamp,
    TimeSpan TotalCpu,
    TimeSpan UserCpu,
    TimeSpan SystemCpu,
    long WorkingSetBytes,
    long PeakWorkingSetBytes
);

public static class ProcessResources
{
    public static ResourceSnapshot Capture()
    {
        using Process process =
            Process.GetCurrentProcess();

        process.Refresh();

        return new ResourceSnapshot(
            Stopwatch.GetTimestamp(),
            process.TotalProcessorTime,
            process.UserProcessorTime,
            process.PrivilegedProcessorTime,
            process.WorkingSet64,
            process.PeakWorkingSet64
        );
    }
}
```

Calculate interval utilization:

```csharp
ResourceSnapshot before =
    ProcessResources.Capture();

await ExecuteWorkloadAsync();

ResourceSnapshot after =
    ProcessResources.Capture();

double elapsedSeconds =
    Stopwatch.GetElapsedTime(
        before.Timestamp,
        after.Timestamp
    ).TotalSeconds;

double cpuSeconds =
    (after.TotalCpu - before.TotalCpu)
        .TotalSeconds;

double processCpuPercent =
    100.0 * cpuSeconds / elapsedSeconds;

Console.WriteLine(
    $"CPU: {processCpuPercent:F2}%"
);

Console.WriteLine(
    $"Working set before: {before.WorkingSetBytes}"
);

Console.WriteLine(
    $"Working set after: {after.WorkingSetBytes}"
);
```

The same caveat applies as in Python: process-wide CPU consumption includes other concurrent activity in the process.

### **12.2 Asynchronous file I/O example**

```csharp
using System.IO;

public static async Task WriteFileAsync(
    string path,
    ReadOnlyMemory<byte> payload,
    CancellationToken cancellationToken)
{
    await using var stream = new FileStream(
        path,
        FileMode.Create,
        FileAccess.Write,
        FileShare.None,
        bufferSize: 65536,
        options: FileOptions.Asynchronous
    );

    await stream.WriteAsync(
        payload,
        cancellationToken
    );

    await stream.FlushAsync(
        cancellationToken
    );
}
```

Asynchronous flushing should not be assumed to establish the same durable-storage contract as an explicit flush-to-disk operation.

Where the financial durability contract requires it, investigate:

```csharp
stream.Flush(flushToDisk: true);
```

This is a synchronous operation and must be considered in the execution and waiting model.

These C# examples were not compiled or executed in this lesson.

### **12.3 Banking scenario A — CPU throttling**

Suppose a payment service runs with:

| Configuration              | Value             |
| -------------------------- | ----------------- |
| CPU affinity               | 8 logical CPUs    |
| Container CPU quota        | 2 CPU equivalents |
| CPU demand per transaction | 1 ms              |
| Offered rate               | 3,000 TPS         |

Required CPU:

\\[ 3,000\times0.001=3 \\]

The workload requires three CPU-seconds per second but has a quota of two.

Idealized CPU-limited capacity:

\\[ X\_{max}=\frac{2}{0.001}=2,000TPS \\]

At least 1,000 TPS of offered demand cannot be sustained without queueing, rejection or additional capacity.

The host may still have substantial idle CPU.

### **12.4 Banking scenario B — transaction-log latency**

Assume:

| Metric            | Before | During incident |
| ----------------- | ------ | --------------- |
| SQL execution CPU | 2 ms   | 2 ms            |
| Log flush latency | 1 ms   | 20 ms           |
| Other processing  | 3 ms   | 3 ms            |
| Simplified total  | 6 ms   | 25 ms           |

Before

Incident

0 ms6 ms12 ms18 ms24 msSQL CPULog flushOther

End-to-end latency increases by more than fourfold without any increase in query CPU cost.

Appropriate evidence includes SQL Server `WRITELOG` waits, file I/O interval deltas, OS device latency and storage service metrics.

Removing durable commits is not an acceptable default optimization for a financial ledger.

### **12.5 Banking scenario C — memory pressure**

Consider a 64 GiB database server with:

| Memory consumer       | Demand |
| --------------------- | ------ |
| Database cache        | 44 GiB |
| Concurrent queries    | 12 GiB |
| OS and services       | 6 GiB  |
| Monitoring and backup | 4 GiB  |
| Total                 | 66 GiB |

The proposed demand exceeds physical memory by 2 GiB.

Depending on configuration and reclaimability, the system may experience cache eviction, paging, direct reclaim or allocation failures.

The correct response requires determining which memory consumers are reclaimable and which are critical to database performance.

### **12.6 Banking scenario D — PostgreSQL shared-memory accounting**

Suppose 100 PostgreSQL backend processes each report:

```plaintext
RSS = 2 GiB
```

Summing RSS produces:

\\[ 100\times2GiB=200GiB \\]

But the server may have only 64 GiB of physical memory.

Shared mappings can appear in the RSS of multiple processes.

Use PSS, private-memory accounting and system-wide measurements to avoid incorrectly diagnosing a memory leak.

### **12.7 Banking scenario E — batch interference**

An end-of-day reconciliation job competes with the online payment service for CPU and storage.

\#chatgpt-mermaid-\_r_eug\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_eug\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eug\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eug\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eug\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_eug\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_eug\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_eug\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_eug\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_eug\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eug\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eug\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_eug\_ p{margin:0;}#chatgpt-mermaid-\_r_eug\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_eug\_ .label text,#chatgpt-mermaid-\_r_eug\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ .node rect,#chatgpt-mermaid-\_r_eug\_ .node circle,#chatgpt-mermaid-\_r_eug\_ .node ellipse,#chatgpt-mermaid-\_r_eug\_ .node polygon,#chatgpt-mermaid-\_r_eug\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .rough-node .label text,#chatgpt-mermaid-\_r_eug\_ .node .label text,#chatgpt-mermaid-\_r_eug\_ .image-shape .label,#chatgpt-mermaid-\_r_eug\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_eug\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .rough-node .label,#chatgpt-mermaid-\_r_eug\_ .node .label,#chatgpt-mermaid-\_r_eug\_ .image-shape .label,#chatgpt-mermaid-\_r_eug\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_eug\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_eug\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eug\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eug\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_eug\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eug\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eug\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eug\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_eug\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_eug\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eug\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_eug\_ .icon-shape,#chatgpt-mermaid-\_r_eug\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eug\_ .icon-shape p,#chatgpt-mermaid-\_r_eug\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_eug\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_eug\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eug\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_eug\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_eug\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_eug\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_eug\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_eug\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_eug\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eug\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_eug\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eug\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eug\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eug\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_eug\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_eug\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .node rect,#chatgpt-mermaid-\_r_eug\_ .node circle,#chatgpt-mermaid-\_r_eug\_ .node ellipse,#chatgpt-mermaid-\_r_eug\_ .node polygon,#chatgpt-mermaid-\_r_eug\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_eug\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_eug\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_eug\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_eug\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eug\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Online payment workloadShared CPUEnd-of-day reconciliationShared storageScheduling delayI/O queue growthPayment latency regression

Potential engineering controls include separate resource pools, workload-specific quotas, I/O isolation, controlled batch concurrency and scheduling heavy maintenance outside critical transaction windows.

These controls must be evaluated against both online-payment SLOs and batch completion deadlines.

## **13. Practical laboratories and actual regression testing**

### **13.1 Download and run**

Download BankPerf v0.2.

```bash
unzip bankperf_v02.zip -d bankperf_v02
cd bankperf_v02

python3 -m unittest -v
```

Run the controlled OS experiments:

```bash
python3 benchmark_os.py > os-benchmarks-local.json
```

The implementation requires only Python's standard library.

### **13.2 Lab A — resource snapshot**

```python
import json
from osmetrics import snapshot

print(
    json.dumps(
        snapshot(),
        indent=2
    )
)
```

Inspect the available counters and memory gauges on your operating system.

### **13.3 Lab B — waiting versus computation**

```python
import time
import json

from bankperf import Config
from osmetrics import measured_run

def waiting(i):
    time.sleep(.01)

def computation(i):
    sum(x * x for x in range(100000))

for name, work in [
    ("waiting", waiting),
    ("computation", computation)
]:
    result = measured_run(
        Config(requests=100, workers=1),
        work
    )

    print(name)
    print(json.dumps(result, indent=2))
```

Compare CPU time, elapsed time and context-switch deltas.

### **13.4 Lab C — memory allocation versus first touch**

```python
import mmap

from osmetrics import snapshot, interval

size = 128 * 1024 * 1024

a = snapshot()

region = mmap.mmap(-1, size)

b = snapshot()

for offset in range(0, size, 4096):
    region[offset] = 1

c = snapshot()

print("Allocation:", interval(a, b))
print("First touch:", interval(b, c))

region.close()
```

This experiment can help distinguish virtual mapping creation from physical page establishment.

Reduce the allocation size on memory-constrained environments.

### **13.5 Lab D — worker concurrency**

```python
from bankperf import Config
from osmetrics import measured_run
from benchmark_os import cpu

for workers in [1, 2, 4, 8]:
    result = measured_run(
        Config(
            requests=200,
            workers=workers
        ),
        cpu
    )

    print(
        workers,
        result["workload"]["goodput"],
        result["resources"]["process_cpu_pct"]
    )
```

On conventional GIL-enabled CPython, short CPU-bound Python operations do not necessarily scale with thread count.

This experiment is distinct from the single-worker measurements actually performed in this lesson.

### **13.6 Lab E — CPU affinity comparison**

On Linux, after verifying permitted CPU IDs:

```bash
taskset -pc $$
```

Run the benchmark with different allowed processor subsets:

```bash
taskset -c 0 python3 benchmark_os.py
```

```bash
taskset -c 0-3 python3 benchmark_os.py
```

Adapt the CPU IDs to the environment's permitted affinity.

### **13.7 Lab F — buffered write versus synchronized write**

Create two temporary-file workloads with identical payload sizes.

The first should perform buffered writes and close the file. The second should explicitly flush and call `os.fsync()`.

Compare elapsed time, CPU time, context switches and storage accounting.

The first workload does not provide the same durability semantics as the second. A speed difference must not be interpreted as a free optimization.

### **13.8 Lab G — open-loop overload with OS measurements**

```python
from bankperf import Config
from osmetrics import measured_run

result = measured_run(
    Config(
        requests=1000,
        workers=4,
        capacity=32,
        rate=800,
        service=.01
    )
)

print(result)
```

This extends Lesson 59 by correlating application queueing and rejection with process CPU and OS resource measurements.

A sleep-based workload may overload its worker slots without saturating CPU.

### **13.9 Lab H — BankDDS financial workload resource correlation**

The actual BankDDS v1.0 authority can be integrated through the new measurement wrapper.

```python
from platform_bank import Bank
from bankperf import Config
from osmetrics import measured_run

import tempfile

with tempfile.TemporaryDirectory() as d:
    bank = Bank(d)

    bank.command("a", "open", "A")
    bank.command("b", "open", "B")

    bank.command(
        "deposit",
        "deposit",
        "A",
        100000
    )

    result = measured_run(
        Config(50, 1, 4, 0, 0),
        lambda i: bank.command(
            "t" + str(i),
            "transfer",
            "A",
            1,
            "B"
        )
    )

    bank.sync()

    audit = bank.audit()

    assert result["workload"]["success"] == 50
    assert bank.balance("A") == 99950
    assert bank.balance("B") == 50
    assert not audit["authority_errors"]
    assert audit["converged"]

    print(result)
```

This is a proposed extension laboratory. The previous BankDDS adapter and its historical results were preserved, but this new resource-correlated financial benchmark was not executed in Lesson 60.

### **13.10 Actual inherited baseline**

Before adding the v0.2 modules, the complete inherited suite was executed:

```plaintext
----------------------------------------------------------------------
Ran 10 tests in 0.356s

OK
```

### **13.11 Actual new regression tests**

| Test            | Verified behavior                             | Result |
| --------------- | --------------------------------------------- | ------ |
| `test_snapshot` | Expected resource fields and CPU availability | Pass   |
| `test_interval` | Counter deltas and CPU utilization above 100% | Pass   |
| `test_reset`    | Decreasing counters yield unavailable deltas  | Pass   |
| `test_invalid`  | Nonpositive measurement interval rejected     | Pass   |
| `test_gauges`   | Memory gauge decreases remain valid           | Pass   |
| `test_closed`   | Closed-loop workload integration              | Pass   |
| `test_open`     | Open-loop completion and rejection accounting | Pass   |
| `test_failure`  | Callback failures remain accounted for        | Pass   |
| `test_parser`   | Unit conversion and missing field handling    | Pass   |

### **13.12 Complete regression result**

```plaintext
----------------------------------------------------------------------
Ran 19 tests in 0.377s

OK
```

&#x20;All tests passed

**19/19**

10 inherited

9 new

### **13.13 Laboratory execution status**

| Laboratory                                    | Status             |
| --------------------------------------------- | ------------------ |
| Inherited baseline regression                 | Executed           |
| Complete v0.2 regression                      | Executed           |
| CPU-intensive workload                        | Executed, 3 trials |
| Waiting workload                              | Executed, 3 trials |
| Memory allocation workload                    | Executed, 3 trials |
| File synchronization workload                 | Executed, 3 trials |
| Archive preservation verification             | Executed           |
| Standalone mmap first-touch comparison        | Proposed           |
| Multithreaded CPU scaling                     | Proposed           |
| CPU affinity sweep                            | Proposed           |
| Buffered versus synchronized write comparison | Proposed           |
| Extended open-loop resource benchmark         | Proposed           |
| Resource-correlated BankDDS benchmark         | Proposed           |
| Native perf/eBPF investigation                | Proposed           |
| Native Windows and macOS profiling            | Proposed           |

## **14. Production dashboards and incident runbooks**

### **14.1 Operating system performance dashboard**

The following is an example of how to organize an operational dashboard. Its values are illustrative, not live production telemetry.

### **Core banking application host**

Illustrative telemetry

Host CPU

# **42%**

Application CPU quota usage

# **98%**

Available memory

# **18.4 GiB**

Runnable scheduling delay p99

# **38 ms**

Storage write latency

# **1.8 ms**

Payment API p99

# **246 ms**

CPU throttling frequency over six intervals

0%25%50%75%100%10:0010:0110:0210:0310:0410:05

Investigation priority: application CPU quota and scheduler pressure, rather than aggregate host CPU.

### **14.2 Runbook — high application latency with low host CPU**

\#chatgpt-mermaid-\_r_f1s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_f1s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_f1s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_f1s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_f1s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_f1s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_f1s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_f1s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_f1s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_f1s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_f1s\_ p{margin:0;}#chatgpt-mermaid-\_r_f1s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_f1s\_ .label text,#chatgpt-mermaid-\_r_f1s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ .node rect,#chatgpt-mermaid-\_r_f1s\_ .node circle,#chatgpt-mermaid-\_r_f1s\_ .node ellipse,#chatgpt-mermaid-\_r_f1s\_ .node polygon,#chatgpt-mermaid-\_r_f1s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .rough-node .label text,#chatgpt-mermaid-\_r_f1s\_ .node .label text,#chatgpt-mermaid-\_r_f1s\_ .image-shape .label,#chatgpt-mermaid-\_r_f1s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_f1s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .rough-node .label,#chatgpt-mermaid-\_r_f1s\_ .node .label,#chatgpt-mermaid-\_r_f1s\_ .image-shape .label,#chatgpt-mermaid-\_r_f1s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_f1s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_f1s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_f1s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_f1s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f1s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f1s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_f1s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_f1s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_f1s\_ .icon-shape,#chatgpt-mermaid-\_r_f1s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_f1s\_ .icon-shape p,#chatgpt-mermaid-\_r_f1s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_f1s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_f1s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f1s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_f1s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_f1s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_f1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_f1s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_f1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_f1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_f1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_f1s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_f1s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_f1s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_f1s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .node rect,#chatgpt-mermaid-\_r_f1s\_ .node circle,#chatgpt-mermaid-\_r_f1s\_ .node ellipse,#chatgpt-mermaid-\_r_f1s\_ .node polygon,#chatgpt-mermaid-\_r_f1s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_f1s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_f1s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_f1s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_f1s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application latency increasesCheck process CPUProcess or quota saturated?Inspect per-thread CPU andthrottlingInspect off-CPU waitingStorage latencyLocks and synchronizationNetwork and downstreamservicesRuntime worker starvationControlled mitigationValidate latency, goodputand correctnessYesNo

Do not conclude that CPU is irrelevant merely because aggregate host utilization is low.

### **14.3 Runbook — memory pressure**

| Investigation     | Evidence                           |
| ----------------- | ---------------------------------- |
| Physical capacity | Available memory and cgroup limits |
| Reclaim           | PSI and reclaim activity           |
| Paging            | Swap activity and major faults     |
| Process growth    | RSS, PSS and heap profiles         |
| Database memory   | Buffer pool and query grants       |
| OOM risk          | Memory events and kernel logs      |

Possible mitigations include reducing workload concurrency, correcting memory leaks, adjusting database memory limits or adding memory capacity.

Avoid indiscriminately clearing filesystem caches in production.

### **14.4 Runbook — transaction-log I/O regression**

\#chatgpt-mermaid-\_r_f1u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_f1u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_f1u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_f1u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_f1u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_f1u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_f1u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_f1u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_f1u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_f1u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_f1u\_ p{margin:0;}#chatgpt-mermaid-\_r_f1u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_f1u\_ .label text,#chatgpt-mermaid-\_r_f1u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ .node rect,#chatgpt-mermaid-\_r_f1u\_ .node circle,#chatgpt-mermaid-\_r_f1u\_ .node ellipse,#chatgpt-mermaid-\_r_f1u\_ .node polygon,#chatgpt-mermaid-\_r_f1u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .rough-node .label text,#chatgpt-mermaid-\_r_f1u\_ .node .label text,#chatgpt-mermaid-\_r_f1u\_ .image-shape .label,#chatgpt-mermaid-\_r_f1u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_f1u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .rough-node .label,#chatgpt-mermaid-\_r_f1u\_ .node .label,#chatgpt-mermaid-\_r_f1u\_ .image-shape .label,#chatgpt-mermaid-\_r_f1u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_f1u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_f1u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_f1u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_f1u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f1u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f1u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_f1u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_f1u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f1u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_f1u\_ .icon-shape,#chatgpt-mermaid-\_r_f1u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_f1u\_ .icon-shape p,#chatgpt-mermaid-\_r_f1u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_f1u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_f1u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f1u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_f1u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_f1u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_f1u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_f1u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_f1u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_f1u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_f1u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f1u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_f1u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_f1u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_f1u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_f1u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .node rect,#chatgpt-mermaid-\_r_f1u\_ .node circle,#chatgpt-mermaid-\_r_f1u\_ .node ellipse,#chatgpt-mermaid-\_r_f1u\_ .node polygon,#chatgpt-mermaid-\_r_f1u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_f1u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_f1u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_f1u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_f1u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f1u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Commit latency increasesInspect database log waitsMeasure log file I/O deltasCorrelate OS device latencyDevice or service limit?Reduce competing I/O orrestore capacityInspect log coordination andbatchingVerify durable commitlatencyValidate ledger andtransaction outcomesYesNo

### **14.5 Runbook — excessive context switches**

Investigate the switch type, thread count, lock contention, I/O activity, timer frequency and scheduler pressure.

A large number of voluntary switches may be appropriate for an I/O-intensive workload. A reduction in switch count is not automatically an improvement.

The relevant question is whether the switching contributes materially to CPU cost or latency.

### **14.6 Runbook — CPU migration and NUMA regression**

Collect CPU topology, affinity, migration counts, memory placement, per-node bandwidth where available and application CPU profiles.

Potential interventions include correcting uneven affinity, NUMA-aware allocation and reducing unnecessary cross-node shared-state access.

Validate changes using representative workloads, since excessive pinning can worsen performance.

### **14.7 Operating system tuning risks**

| Tuning action                           | Potential adverse effect                  |
| --------------------------------------- | ----------------------------------------- |
| Increase thread priority                | Starvation of essential services          |
| Increase worker count                   | More contention and memory use            |
| Disable swapping                        | Earlier OOM under memory pressure         |
| Aggressively increase dirty-page limits | Writeback bursts                          |
| Disable filesystem cache                | Higher storage demand                     |
| Pin every worker                        | Uneven CPU utilization                    |
| Increase I/O queue depth                | Higher tail latency                       |
| Enable large pages indiscriminately     | Fragmentation or allocation issues        |
| Remove synchronization                  | Lost durability guarantees                |
| Apply unrestricted tracing              | High overhead and sensitive data exposure |

## **15. Engineering decision matrices, ADRs and technical debt**

### **15.1 Resource bottleneck decision matrix**

| Observed signature               | Preferred next investigation                |
| -------------------------------- | ------------------------------------------- |
| High process CPU, low host CPU   | Single-thread saturation or quota           |
| High CPU and runnable delay      | CPU capacity and scheduling                 |
| Low CPU, high elapsed time       | Off-CPU profiling                           |
| High minor faults during startup | Allocation and first-touch behavior         |
| Sustained major faults           | Backing storage and memory pressure         |
| Growing RSS                      | Heap, native allocations and mappings       |
| High context switches            | Blocking frequency and synchronization      |
| High system CPU                  | System calls, kernel processing, networking |
| High I/O latency                 | Device queueing and storage limits          |
| High CPU migrations              | Placement and locality                      |
| High throttling frequency        | Container CPU quota                         |
| High memory PSI                  | Reclaim and memory contention               |
| High I/O PSI                     | Storage-related workload stalls             |

### **15.2 BankPerf architecture decision records**

Continuing the ADR sequence introduced in Lesson 59:

| ADR          | Decision                                                  |
| ------------ | --------------------------------------------------------- |
| ADR-PERF-013 | Preserve the actual inherited workload engine unchanged   |
| ADR-PERF-014 | Wrap workload execution with resource snapshots           |
| ADR-PERF-015 | Separate cumulative counters from gauges                  |
| ADR-PERF-016 | Use portable process CPU time as the minimum capability   |
| ADR-PERF-017 | Use POSIX resource accounting where available             |
| ADR-PERF-018 | Add Linux procfs collectors without external dependencies |
| ADR-PERF-019 | Normalize known platform-specific memory units            |
| ADR-PERF-020 | Represent unavailable measurements as null                |
| ADR-PERF-021 | Reject invalid measurement intervals                      |
| ADR-PERF-022 | Permit process CPU utilization above 100%                 |
| ADR-PERF-023 | Distinguish system-wide and process-wide accounting       |
| ADR-PERF-024 | Preserve open-loop and closed-loop semantics              |
| ADR-PERF-025 | Execute repeated resource-characterization workloads      |
| ADR-PERF-026 | Avoid claims of per-request OS resource attribution       |

### **15.3 Risk register**

| Risk                                              | Severity | Control                               |
| ------------------------------------------------- | -------- | ------------------------------------- |
| Misinterpreting process CPU percentages           | High     | Explicit denominator                  |
| Confusing CPU time with elapsed time              | High     | Separate measurements                 |
| Treating missing metrics as zero                  | High     | Null semantics                        |
| Summing shared RSS                                | High     | PSS/private memory analysis           |
| Incorrect platform memory units                   | High     | Platform-aware conversion             |
| Mistaking page faults for storage reads           | High     | Separate minor and major faults       |
| Ignoring container quotas                         | Critical | Collect cgroup limits and throttling  |
| Misattributing process-wide resource usage        | High     | Explicit measurement scope            |
| Treating `fsync` benchmark as raw SSD performance | High     | Preserve I/O contract                 |
| Excessive tracing overhead                        | Medium   | Controlled sampling                   |
| OOM during benchmarking                           | High     | Bounded allocation                    |
| Removing financial durability for throughput      | Critical | Correctness and durability validation |

### **15.4 New BankPerf technical debt**

| ID         | Outstanding capability                       |
| ---------- | -------------------------------------------- |
| PERF-TD027 | Native Windows resource collector            |
| PERF-TD028 | Native macOS current-memory collector        |
| PERF-TD029 | Per-thread CPU accounting                    |
| PERF-TD030 | Scheduler runnable-delay measurement         |
| PERF-TD031 | cgroup CPU quota collection                  |
| PERF-TD032 | cgroup throttling accounting                 |
| PERF-TD033 | cgroup memory and I/O limits                 |
| PERF-TD034 | Pressure Stall Information collector         |
| PERF-TD035 | Periodic resource sampling                   |
| PERF-TD036 | Interval-specific peak memory                |
| PERF-TD037 | PSS and private-memory accounting            |
| PERF-TD038 | NUMA topology and placement                  |
| PERF-TD039 | Hardware performance counters                |
| PERF-TD040 | CPU migration accounting                     |
| PERF-TD041 | Device-level storage statistics              |
| PERF-TD042 | I/O latency distributions                    |
| PERF-TD043 | Off-CPU stack attribution                    |
| PERF-TD044 | Collector overhead measurement               |
| PERF-TD045 | Counter-reset and capability diagnostics     |
| PERF-TD046 | Process-isolated benchmark trials            |
| PERF-TD047 | Warm-up and cold-start experiment separation |
| PERF-TD048 | Resource-correlated financial benchmark      |
| PERF-TD049 | Native cross-platform validation             |
| PERF-TD050 | Atomicity and timestamp-skew improvements    |

The outstanding v0.1 technical debt remains applicable.

### **15.5 Actual implementation limitations and decisions**

The new implementation is deliberately a lightweight, standard-library measurement layer rather than a production profiling agent.

Important limitations include:

- Resource snapshots are sequential rather than atomic. Different counters may represent slightly different sampling instants.
- Process resource counters include all threads and harness activity, not just the workload callback.
- The resource interval is wider than the inherited workload timing interval.
- Current RSS is sampled only at interval boundaries. Peak RSS is a lifetime high-water mark, not the maximum for an individual benchmark.
- Linux RSS accounting can be approximate. The actual collected RSS and lifetime peak RSS values are not guaranteed to be mutually consistent.
- System CPU measurements are not container-specific. CPU quota normalization has not been implemented.
- The capability map reports field availability, but does not provide detailed reasons for every invalid or decreasing counter.
- The 12 benchmark trials were short, sequential and executed without dedicated warm-up or process isolation. Allocator and filesystem state carried across trials.
- The file benchmark does not measure raw physical device latency, device write amplification or power-loss durability.
- No upstream operating system source checkout, native Windows/macOS execution, C# compilation, hardware-counter profiling or eBPF tracing was performed.
- The new resource-correlated BankDDS financial experiment remains proposed rather than executed.

These are explicit engineering boundaries, not capabilities that should be assumed to exist in BankPerf v0.2.

## **16. References, engineering summary and next milestone**

### **16.1 Foundational literature**

| Reference                                    | Focus                                       |
| -------------------------------------------- | ------------------------------------------- |
| Systems Performance                          | Operating system performance engineering    |
| Operating Systems: Three Easy Pieces         | Virtualization, concurrency and persistence |
| Computer Systems: A Programmer's Perspective | Hardware and operating system interaction   |
| Windows Internals                            | Windows kernel and system architecture      |
| Understanding the Linux Kernel               | Historical Linux kernel internals           |
| BPF Performance Tools                        | Kernel tracing and observability            |

### **16.2 Official documentation and source repositories**

| Technology                 | Reference                                                                                                                          |
| -------------------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| Linux kernel               | [Kernel documentation](https://docs.kernel.org/?utm_source=chatgpt.com)                                                            |
| Linux source               | [Torvalds Linux repository](https://github.com/torvalds/linux?utm_source=chatgpt.com)                                              |
| Linux EEVDF                | [Scheduler documentation](https://docs.kernel.org/scheduler/sched-eevdf.html?utm_source=chatgpt.com)                               |
| Linux PSI                  | [Pressure Stall Information](https://docs.kernel.org/accounting/psi.html?utm_source=chatgpt.com)                                   |
| Linux cgroup v2            | [Resource control documentation](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                        |
| Linux procfs               | [Proc filesystem documentation](https://docs.kernel.org/filesystems/proc.html?utm_source=chatgpt.com)                              |
| Linux performance          | [perf documentation](https://perf.wiki.kernel.org/?utm_source=chatgpt.com)                                                         |
| eBPF                       | [Kernel BPF documentation](https://docs.kernel.org/bpf/?utm_source=chatgpt.com)                                                    |
| Windows performance        | [Windows Performance Toolkit](https://learn.microsoft.com/en-us/windows-hardware/test/wpt/?utm_source=chatgpt.com)                 |
| Windows scheduling         | [Microsoft scheduling documentation](https://learn.microsoft.com/en-us/windows/win32/procthread/scheduling?utm_source=chatgpt.com) |
| macOS kernel               | [Apple XNU source](https://github.com/apple-oss-distributions/xnu?utm_source=chatgpt.com)                                          |
| Apple performance          | [Developer documentation](https://developer.apple.com/documentation/xcode/improving-your-app-s-performance?utm_source=chatgpt.com) |
| Python resource accounting | [resource module](https://docs.python.org/3/library/resource.html?utm_source=chatgpt.com)                                          |
| Python timing              | [time module](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                                                  |
| .NET runtime               | [Runtime source repository](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                              |
| PostgreSQL                 | [Source repository](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                                   |
| SQL Server                 | [Microsoft SQL documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                       |
| MySQL                      | [Reference documentation](https://dev.mysql.com/doc/?utm_source=chatgpt.com)                                                       |

These reference entry points were not live-verified for current release-specific content during this lesson.

### **16.3 Essential operating system performance principles**

| Principle                                  | Engineering implication                 |
| ------------------------------------------ | --------------------------------------- |
| Wall time is not CPU time                  | Distinguish execution from waiting      |
| Runnable is not running                    | Measure scheduler pressure              |
| Host CPU is not application capacity       | Account for quotas and affinity         |
| More threads do not create CPU capacity    | Control concurrency                     |
| Virtual memory is not resident memory      | Measure physical backing                |
| Minor faults are not necessarily harmful   | Understand first-touch allocation       |
| RSS can double-count shared pages          | Use suitable memory accounting          |
| Page cache changes I/O behavior            | Distinguish logical and physical reads  |
| Buffered writes are not durable commits    | Preserve synchronization contracts      |
| Queue depth affects latency                | Avoid excessive outstanding work        |
| Context switches require context           | Correlate with workload behavior        |
| NUMA affects memory access                 | Preserve locality where beneficial      |
| OS metrics require application correlation | Investigate the complete execution path |
| Measurement scope defines interpretation   | Avoid unsupported attribution           |

### **16.4 BankPerf development progress**

| Lesson | Topic                                  | Version | Status    |
| ------ | -------------------------------------- | ------- | --------- |
| 59     | End-to-End Performance Engineering     | v0.1    | Completed |
| 60     | Operating System Performance           | v0.2    | Completed |
| 61     | CPU & Memory Performance               | v0.3    | Next      |
| 62     | Network Performance Engineering        | v0.4    | Pending   |
| 63     | .NET Runtime & CLR Internals           | v0.5    | Pending   |
| 64     | .NET Garbage Collection                | v0.6    | Pending   |
| 65     | C# Async/Await & Thread Pool Internals | v0.7    | Pending   |
| 66     | ASP.NET Core Performance               | v0.8    | Pending   |
| 67     | EF Core Performance Engineering        | v0.9    | Pending   |
| 68     | ADO.NET & Connection Pooling           | v0.10   | Pending   |
| 69     | Redis Performance Engineering          | v0.11   | Pending   |
| 70     | Messaging Performance Engineering      | v0.12   | Pending   |
| 71     | API & Microservices Performance        | v0.13   | Pending   |
| 72     | Container & Kubernetes Performance     | v0.14   | Pending   |
| 73     | Distributed Tracing & Profiling        | v0.15   | Pending   |
| 74     | End-to-End Performance Capstone        | v1.0    | Pending   |

### **16.5 Master curriculum progress**

Overall curriculum

# **57.69%**

60 of 104 lessons covered

Phase 05 progress

# **12.5%**

2 of 16 lessons covered

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

2/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

44 lessons remaining. Progress represents curriculum coverage, not independently assessed mastery.

# **Next lesson — Lesson 61: CPU & Memory Performance**

Lesson 60 explained how the operating system schedules execution and manages resources.

Lesson 61 will investigate what happens when instructions actually execute on a processor and access the memory hierarchy.

We will study the hardware mechanisms that explain why two algorithms with identical computational complexity can exhibit dramatically different execution times.

## **Proposed BankPerf v0.3 architecture**

\#chatgpt-mermaid-\_r_f4i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_f4i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_f4i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_f4i\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_f4i\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_f4i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_f4i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_f4i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_f4i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_f4i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f4i\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f4i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_f4i\_ p{margin:0;}#chatgpt-mermaid-\_r_f4i\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_f4i\_ .label text,#chatgpt-mermaid-\_r_f4i\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ .node rect,#chatgpt-mermaid-\_r_f4i\_ .node circle,#chatgpt-mermaid-\_r_f4i\_ .node ellipse,#chatgpt-mermaid-\_r_f4i\_ .node polygon,#chatgpt-mermaid-\_r_f4i\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .rough-node .label text,#chatgpt-mermaid-\_r_f4i\_ .node .label text,#chatgpt-mermaid-\_r_f4i\_ .image-shape .label,#chatgpt-mermaid-\_r_f4i\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_f4i\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .rough-node .label,#chatgpt-mermaid-\_r_f4i\_ .node .label,#chatgpt-mermaid-\_r_f4i\_ .image-shape .label,#chatgpt-mermaid-\_r_f4i\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_f4i\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_f4i\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f4i\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f4i\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_f4i\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_f4i\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f4i\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f4i\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_f4i\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_f4i\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_f4i\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_f4i\_ .icon-shape,#chatgpt-mermaid-\_r_f4i\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_f4i\_ .icon-shape p,#chatgpt-mermaid-\_r_f4i\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_f4i\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_f4i\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_f4i\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_f4i\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_f4i\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_f4i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_f4i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_f4i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_f4i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f4i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_f4i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_f4i\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_f4i\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_f4i\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_f4i\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_f4i\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .node rect,#chatgpt-mermaid-\_r_f4i\_ .node circle,#chatgpt-mermaid-\_r_f4i\_ .node ellipse,#chatgpt-mermaid-\_r_f4i\_ .node polygon,#chatgpt-mermaid-\_r_f4i\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_f4i\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_f4i\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_f4i\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_f4i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_f4i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf v0.2Hardware capabilitydetectionControlled microbenchmarksCPU topologyCache hierarchyOptional hardware countersSequential versus randomaccessBranch behaviorAllocation and data layoutConcurrency and sharingCorrelated hardware report

## **Complete Lesson 61 prompt**

Start Lesson 61 — CPU & Memory Performance.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Teach me in full technical detail following our established 16-section learning standard.

Include modern processor architecture, instruction execution, fetch, decode, dispatch, execution and retirement, pipelining, superscalar execution, out-of-order execution, register renaming, reorder buffers, execution ports, instruction-level parallelism, branch prediction, branch misprediction, speculative execution fundamentals, simultaneous multithreading, heterogeneous processor cores, CPU frequency scaling, thermal throttling and processor power management.

Include CPU cycles, instructions retired, IPC, CPI, frontend stalls, backend stalls, cache misses, cache miss penalties, memory-level parallelism, hardware prefetching, software prefetching, L1/L2/L3 caches, cache lines, cache associativity, cache replacement, spatial and temporal locality, TLB behavior, page walks, cache coherence, MESI concepts, false sharing, atomic instructions, memory barriers, memory ordering, NUMA locality, DRAM architecture, memory channels, memory latency and bandwidth.

Include mathematical models for CPU execution time, CPI decomposition, cache average memory access time, multilevel cache miss costs, branch misprediction overhead, bandwidth saturation, arithmetic intensity, Roofline modeling, memory footprint, data-layout efficiency, cache-line utilization, coherence traffic, false-sharing costs and parallel scalability.

Compare representative Intel, AMD and Apple Silicon processor architecture without assuming identical hardware capabilities. Correlate CPU and memory behavior with SQL Server row and batch execution, PostgreSQL tuple processing, MySQL InnoDB page access, B-tree traversal, hash joins, sorting, aggregation, columnar storage, vectorized execution, SIMD, .NET managed objects, C# structs, arrays, Span, memory allocation and garbage collection.

Build upon Lesson 31 database CPU and hardware optimization and Lessons 59–60 without unnecessary repetition.

Include source-code investigation of representative database execution operators, PostgreSQL tuple and memory management, .NET runtime memory interfaces and open-source hardware-performance tooling. Distinguish actual inspected source from documented and conceptual architecture.

Implement BankPerf v0.2 to v0.3 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Add hardware capability detection, CPU topology and cache information where supported, controlled CPU and memory microbenchmarks, sequential versus randomized memory access, pointer-chasing or dependent access, working-set-size sweeps, contiguous versus object-oriented data layouts, branch-pattern comparisons, allocation measurements and concurrency experiments.

Where supported, add optional hardware-performance-counter collection using appropriate operating-system interfaces or external tools. Detect permissions and tool availability explicitly. Do not fabricate cycles, instructions, cache misses, branch misses or hardware counter measurements.

Distinguish Python interpreter overhead from native hardware behavior. Where feasible, include a small compiled native benchmark for hardware-sensitive experiments, with actual compiler and execution evidence. Provide C# examples and distinguish compiled examples from unexecuted examples.

Execute actual regression tests and controlled benchmark experiments. Provide downloadable BankPerf v0.3 source code, complete regression evidence, structured measurements, reproducible execution instructions and explicit implementation limitations.

Include internal diagrams, mathematical calculations, cache and memory access visualizations, hardware counter interpretation, CPU and memory profiling, enterprise banking scenarios, database execution correlation, practical laboratories, production incident runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

No knowledge assessment. Maximum 5,000 lines.

Start Lesson 61 — CPU & Memory Performance&#x20;

## **Lesson 60 deliverables**

**BankPerf v0.2 — Complete package**

14 files, including all seven unchanged inherited files and seven new implementation and evidence files.

**Operating system resource collector**

Process CPU, page faults, context switches, memory, Linux storage accounting and capability detection.

**Controlled benchmark implementation**

CPU, waiting, memory allocation and synchronized file I/O workloads.

**Actual OS benchmark results**

12 experiments, 480 completed callbacks, structured workload and resource measurements.

**New regression tests**

Inherited baseline evidence · Complete regression evidence

10 inherited tests and 9 new tests passed.

**BankPerf v0.2 documentation**

Measurement semantics, reproducibility instructions, platform support and implementation limitations.

**Lesson 60 completed. BankPerf v0.2 implemented and tested. All 19 regression tests passed.**

The next milestone is hardware-level performance attribution: understanding how processor execution, cache behavior, memory locality and data layout determine the real cost of application and database operations.
