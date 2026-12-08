---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Database Observability & Troubleshooting — Decision Guide

> SQL Server Engineering Handbook · Guide 11 · SQL Server 2022 (16.x), compatibility level 160 · Engineering reference, not an automated remediation policy.

**Audience:** database engineers, developers, SREs, platform teams and financial-system operators. **Scope:** boxed SQL Server; Azure SQL and newer releases differ in permissions, available telemetry and operational controls. All times in operational evidence should be UTC. All examples use synthetic data. No live engine or Mermaid renderer was used to validate this guide; expected outcomes are hypotheses to verify, not measured results.

## 01. Core principles and mental models

Observability is the ability to infer internal behavior from evidence. Monitoring detects known failure conditions; troubleshooting tests explanations; incident management restores safe service. A busy database is not necessarily unhealthy, and a quiet database may be unavailable. Start from customer outcomes, not a favorite DMV.

| Signal | Answers | Example | Limitation |
|---|---|---|---|
| Metrics | How much, how often? | Latency histogram, CPU, queue depth | Aggregation hides individual failures |
| Logs | What happened? | SQL error log, application error | Missing context, retention |
| Traces | Where was time spent? | Distributed request spans, XE events | Sampling, cost, sensitive payloads |
| State snapshots | What is happening now? | Active requests, locks, grants | Short-lived work may disappear |
| Historical summaries | What changed? | Query Store plans and runtime intervals | Aggregates, not individual request traces |
| Business controls | Is the result correct? | Ledger reconciliation, duplicate checks | May lag processing |

A symptom (slow payment) is not a cause (blocking), and a mechanism (blocking) is not necessarily the root cause (a deployment that enlarged transaction scope). Establish the affected time range, tenants, operation, deployment version and topology before comparing metrics. Preserve evidence before changing configuration. Distinguish impact mitigation from permanent repair.

### Reliability contracts

- SLI: a measured service property, such as successful eligible payment requests divided by all eligible payment requests. Define eligibility, timeout handling and measurement point. Count requests, not retries, for the customer SLI; track attempts separately.
- SLO: target over an explicit window, e.g. 99.9% of eligible requests finish successfully within 500 ms over rolling 30 days. This is illustrative, not a banking regulatory standard.
- SLA: contractual commitment including exclusions, remedies and reporting. It is not automatically equal to the SLO.
- Error budget: 1 − SLO; at 99.9%, one million eligible requests permit 1,000 bad requests. Burn rate = observed bad fraction / allowed bad fraction. At 1% bad, burn is 10×. For zero traffic, report no sample, not 100% success.
- Latency percentiles must be computed from request-level observations or mergeable histograms; never average p95s. A timeout is a bad outcome even if SQL later commits. Financial correctness (no unauthorized duplicate postings, balanced journals) is a separate invariant, not an expendable error budget.

## 02. Architecture and internal mechanisms

```mermaid
flowchart TD
  A[Application and request traces] --> C[Telemetry collector]
  B[SQL Server engine] --> D[DMVs and counters]
  B --> E[Query Store]
  B --> F[Extended Events and error log]
  D --> C
  E --> C
  F --> C
  C --> G[Restricted time-series and evidence storage]
  G --> H[SLI dashboards and alerts]
  H --> I[Incident response and runbooks]
  J[Business reconciliation] --> H
  I --> K[Verified mitigation and learning]
```

### Engine layers and signals

A connection owns a session; a session may have multiple requests (e.g. MARS). Requests execute tasks, possibly on multiple workers and schedulers. Workers alternate between running, runnable and suspended. Runnable backlog can indicate CPU pressure; suspended work is waiting for a resource. Locks protect logical consistency; latches protect internal structures; neither is equivalent to an OS disk wait. Parallel worker CPU and waits may sum to more than elapsed wall-clock time.

Query Store persists query text, plans and aggregated runtime intervals per database. Its wait statistics aggregate categories rather than raw wait types. SQL Server 2022 enables Query Store by default for newly created databases; existing databases may differ. Capture mode, quotas, retention and actual read/write state matter. It is not a full transaction trace and its plans do not contain actual per-execution operator row counts. An actual plan collected during a controlled execution is different.

DMVs/DMFs expose engine state and counters; cache-based query stats disappear on eviction/recompile/restart. Instance wait counters are cumulative since startup or reset. File I/O counters reset on engine restart and file lifecycle changes. Use deltas, stable identities, timestamps and reset detection; never interpret a lifetime average as a current incident measurement.

Extended Events (XE) captures selected event occurrences with actions, predicates and targets. Event file targets persist evidence subject to rollover; ring buffers are bounded and may truncate XML. Asynchronous dispatch, loss settings and shutdown may affect completeness. `system_health` is a built-in SQL Server session that captures diagnostic events including deadlock reports. Preserve it; create separate targeted sessions. SQL Trace/Profiler is legacy, not the default production approach.

SQL error logs reveal engine startup, recovery, severe errors, failed logins (configuration dependent), and I/O problems. SQL Server Agent job history covers scheduled jobs but may be truncated. Application tracing must link request ID, service, database, operation, retry attempt and outcome without leaking payment details. Connection pooling makes session IDs temporary correlation keys, not durable customer identifiers.

```mermaid
flowchart LR
  R[Request] --> Q[Runnable queue]
  Q --> C[CPU running]
  C --> W[Resource wait]
  W --> Q
  C --> D[Completed]
```

### Collection contract

Record instance identifier, database identity, replica role, UTC sample time, engine start time, collector version and units. Keep counters and gauges distinct. Store raw counters as well as derived rates, and track collection gaps. For SQL Server 2022 many server performance DMVs require `VIEW SERVER PERFORMANCE STATE`; database views may require `VIEW DATABASE PERFORMANCE STATE` or other permissions. Consult each object's permission section: do not grant sysadmin just to collect metrics. XE administration and log reading need separate permissions. Prefer a restricted collector, signed modules or approved exported data; test access using the actual service identity.

## 03. Capability comparison matrices

| Tool | Scope | Best use | Cost/limit |
|---|---|---|---|
| Query Store | Database, historical | Plan regression, weighted runtime trends | Storage quota, aggregation, capture policy |
| sys.dm_exec_requests | Active requests | Live waits, blockers, progress | Instantaneous |
| sys.dm_exec_query_stats | Cached statements | CPU/read-heavy candidates | Completed cached executions only |
| sys.dm_os_wait_stats | Instance cumulative | Resource trend over interval | Includes background waits |
| sys.dm_os_waiting_tasks | Current tasks | Wait chain and parallel tasks | Multiple rows per request |
| sys.dm_io_virtual_file_stats | Database files | Read/write latency deltas | Not device-level queue metrics |
| XE | Selected events | Deadlocks, errors, targeted slow statements | Predicate and target overhead |
| Actual plan / STATISTICS IO,TIME | Executed query | Operator counts, spills, reads, CPU | Executes the query; controlled use only |
| OS metrics | Host/storage | CPU, paging, disk queues | May include other processes |
| Application traces | End-to-end | Client timeout, retries, network | Sampling and instrumentation gaps |

| Signal | Working hypothesis | Corroborate with | Not sufficient by itself |
|---|---|---|---|
| SOS_SCHEDULER_YIELD | CPU-intensive work | Host CPU, runnable queues, reads | CPU saturation proof |
| THREADPOOL | Worker shortage | Blocking chains, worker usage | Reason to increase max workers blindly |
| LCK_M_* | Lock contention | Head blocker, open transaction | Deadlock proof |
| PAGEIOLATCH_* | Page read/write I/O waits | File latency deltas, workload reads | Bad storage proof |
| PAGELATCH_* | In-memory page contention | Database/file/page, page type | Storage latency proof |
| WRITELOG | Log flush path | Log write latency, commits/sec, HA waits | Log disk alone |
| RESOURCE_SEMAPHORE | Execution memory grant wait | Waiting grants, estimates, concurrency | General OS memory shortage proof |
| CXPACKET / CXCONSUMER | Parallel execution coordination | Plans, skew, CPU and other waits | Reason to set MAXDOP 1 |
| ASYNC_NETWORK_IO | Slow result consumption | Client fetch time, payload size | Network fault proof |
| HADR_SYNC_COMMIT | Synchronous replica hardening | Replica state, transport/log flush | Reason to disable synchronous commit |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A[Customer SLI violation] --> B{One operation or broad impact?}
  B -->|One| C[Compare Query Store plans and runtime]
  B -->|Broad| D[Check host and instance signals]
  C --> E[Capture live requests and waits]
  D --> E
  E --> F{Dominant evidence}
  F -->|Locks| G[Find head blocker and transaction]
  F -->|CPU| H[Find costly queries and runnable backlog]
  F -->|Grant| I[Inspect grants and estimates]
  F -->|IO| J[Sample file latency and read volume]
  F -->|Log or tempdb| K[Check capacity and reuse blockers]
  F -->|Unclear| L[Correlate application traces and targeted XE]
  G --> M[Choose reversible mitigation]
  H --> M
  I --> M
  J --> M
  K --> M
  L --> M
  M --> N[Verify service and business invariants]
```

Select a diagnostic tool based on time horizon: live request snapshots for ongoing issues, Query Store for historical regressions, targeted XE for event-level detail, OS and storage counters for infrastructure, business reconciliation for correctness. If evidence is missing, explicitly record uncertainty rather than guessing. For each proposed change state the causal hypothesis, expected metric movement, validation interval, blast radius, owner, and rollback trigger.

## 05. Practical implementation examples

### Lab setup and safety

Use a disposable SQL Server 2022 Developer instance, SSMS or sqlcmd with separate connections. Do not run workload generation, deliberate blocking, index changes, or XE configuration on a production server. `GO` is a client batch separator. Setup expects a new database; if it already exists, stop and select a different lab instance/name rather than overwriting it. DBA permission is needed for setup; run diagnostic queries with appropriate read-only permissions. SQL Server Agent is not needed. Close all open transactions after each two-session lab. Set a client timeout long enough for the controlled wait, and keep an observer connection available.

```sql
USE master;
GO
CREATE DATABASE ObservabilityDecisionLab;
GO
ALTER DATABASE ObservabilityDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE ObservabilityDecisionLab SET READ_COMMITTED_SNAPSHOT OFF;
ALTER DATABASE ObservabilityDecisionLab SET QUERY_STORE = ON;
ALTER DATABASE ObservabilityDecisionLab SET QUERY_STORE
( OPERATION_MODE = READ_WRITE, QUERY_CAPTURE_MODE = ALL,
  INTERVAL_LENGTH_MINUTES = 1, MAX_STORAGE_SIZE_MB = 128,
  WAIT_STATS_CAPTURE_MODE = ON );
GO
USE ObservabilityDecisionLab;
GO
CREATE TABLE dbo.Payment
(
    PaymentId bigint NOT NULL CONSTRAINT PK_Payment PRIMARY KEY,
    TenantId int NOT NULL,
    PostedAt datetime2(0) NOT NULL,
    Amount decimal(19,4) NOT NULL CHECK (Amount > 0),
    Status char(1) NOT NULL CHECK (Status IN ('P','S')),
    Payload char(100) NOT NULL
);
WITH digits(n) AS
(
    SELECT n FROM (VALUES (0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) d(n)
), nums AS
(
    SELECT 1+a.n+10*b.n+100*c.n+1000*d.n+10000*e.n AS n
    FROM digits a CROSS JOIN digits b CROSS JOIN digits c
    CROSS JOIN digits d CROSS JOIN digits e
)
INSERT dbo.Payment(PaymentId,TenantId,PostedAt,Amount,Status,Payload)
SELECT n, CASE WHEN n <= 80000 THEN 1 ELSE 2 END,
       DATEADD(minute,n,CONVERT(datetime2(0),'20260101')),
       CONVERT(decimal(19,4), 1+n%1000),
       CASE WHEN n%5=0 THEN 'P' ELSE 'S' END, REPLICATE('x',100)
FROM nums;
CREATE INDEX IX_Payment_Tenant_Date ON dbo.Payment(TenantId,PostedAt)
INCLUDE(Amount,Status);
CREATE TABLE dbo.Account(AccountId int NOT NULL PRIMARY KEY,
    Balance decimal(19,4) NOT NULL CHECK (Balance >= 0));
INSERT dbo.Account VALUES (1,1000),(2,1000);
SELECT TenantId,COUNT_BIG(*) AS rows FROM dbo.Payment GROUP BY TenantId;
```

Expected distribution: 100,000 rows, 80,000 tenant 1 and 20,000 tenant 2; accounts begin at 1,000 each. No actual timings are assumed.

### Lab A — Query Store baseline and regression

```sql
USE ObservabilityDecisionLab;
GO
CREATE OR ALTER PROCEDURE dbo.ReportPayments @TenantId int, @From datetime2(0), @To datetime2(0)
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT_BIG(*) AS PaymentCount, SUM(Amount) AS TotalAmount
    FROM dbo.Payment
    WHERE TenantId=@TenantId AND PostedAt>=@From AND PostedAt<@To;
END;
GO
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
EXEC dbo.ReportPayments 1,'20260101','20260102';
EXEC dbo.ReportPayments 2,'20260301','20260302';
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
EXEC sys.sp_query_store_flush_db;
SELECT actual_state_desc,desired_state_desc,current_storage_size_mb,
       max_storage_size_mb,readonly_reason,query_capture_mode_desc
FROM sys.database_query_store_options;
```

Use Include Actual Execution Plan in SSMS (or `SET STATISTICS XML ON` for one controlled execution). Record actual versus estimated rows, executions, seek and residual predicates, key lookups, memory grant, warnings and actual plan shape. Plan cost percentages are estimates, not measured time. Compare identical input and output under equivalent cache/load conditions.

```sql
-- Historical per-plan, per-interval weighted metrics. Units: microseconds and 8KB pages.
SELECT q.query_id,p.plan_id,i.start_time,i.end_time,
       SUM(rs.count_executions) AS executions,
       SUM(rs.avg_duration*rs.count_executions)/NULLIF(SUM(rs.count_executions),0)/1000.0 AS mean_ms,
       SUM(rs.avg_cpu_time*rs.count_executions)/NULLIF(SUM(rs.count_executions),0)/1000.0 AS mean_cpu_ms,
       SUM(rs.avg_logical_io_reads*rs.count_executions)/NULLIF(SUM(rs.count_executions),0) AS mean_logical_pages,
       MAX(rs.max_duration)/1000.0 AS max_ms
FROM sys.query_store_query q
JOIN sys.query_store_plan p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval i ON i.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE q.object_id=OBJECT_ID(N'dbo.ReportPayments') AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id,i.start_time,i.end_time
ORDER BY i.start_time,p.plan_id;
```

Active intervals can contain multiple rows for the same plan and execution type; aggregation is essential. Failed/aborted executions are not included in this particular performance query; collect separately for reliability. Interval boundaries are not exact per-execution timestamps. For a controlled regression, remove the lab index, execute the same parameters, capture plan and reads, then recreate the index exactly. Do not force a plan that requires an absent index. Capture before and after in separate labeled intervals if possible; compare actual plans even when Query Store merges intervals.

```sql
DROP INDEX IX_Payment_Tenant_Date ON dbo.Payment;
EXEC dbo.ReportPayments 1,'20260101','20260102';
EXEC sys.sp_query_store_flush_db;
CREATE INDEX IX_Payment_Tenant_Date ON dbo.Payment(TenantId,PostedAt) INCLUDE(Amount,Status);
EXEC dbo.ReportPayments 1,'20260101','20260102';
```

Plan forcing is a temporary, monitored mitigation when a compatible previously successful plan exists. Inspect `sys.query_store_plan` fields `is_forced_plan`, `force_failure_count`, `last_force_failure_reason_desc` and compare multiple parameter classes. After review, use `EXEC sys.sp_query_store_force_plan @query_id = ..., @plan_id = ...;` and reverse with `sys.sp_query_store_unforce_plan` using the same IDs. Ellipses are placeholders, not executable SQL. Query Store hints are available on SQL Server 2022; use `sys.sp_query_store_set_hints` and `sys.sp_query_store_clear_hints` only after reviewing eligibility and testing. Avoid forcing as a substitute for fixing data skew or query design.

### Lab B — Active requests, blockers and sleeping sessions

```sql
SELECT r.session_id,r.request_id,r.status,r.command,DB_NAME(r.database_id) AS db_name,
       r.cpu_time AS cpu_ms,r.total_elapsed_time AS elapsed_ms,r.logical_reads,
       r.wait_type,r.wait_time AS current_wait_ms,r.wait_resource,r.blocking_session_id,
       s.open_transaction_count,s.program_name,
       SUBSTRING(t.text,(r.statement_start_offset/2)+1,
          ((CASE r.statement_end_offset WHEN -1 THEN DATALENGTH(t.text)
             ELSE r.statement_end_offset END-r.statement_start_offset)/2)+1) AS statement_text
FROM sys.dm_exec_requests r JOIN sys.dm_exec_sessions s ON s.session_id=r.session_id
OUTER APPLY sys.dm_exec_sql_text(r.sql_handle) t
WHERE s.is_user_process=1 AND r.session_id<>@@SPID;

-- Blocker may be idle with no active request.
SELECT s.session_id,s.status,s.open_transaction_count,s.last_request_end_time,
       b.event_info AS last_input
FROM sys.dm_exec_sessions s
OUTER APPLY sys.dm_exec_input_buffer(s.session_id,NULL) b
WHERE s.is_user_process=1 AND s.open_transaction_count>0;
```

SQL text and input buffers can contain sensitive data: keep access restricted. Last input is not proof of which statement acquired a lock. Follow positive blocking session IDs to the head; negative IDs indicate special cases (e.g. orphaned distributed transactions or unavailable latch owners), not ordinary session IDs. Observe waiting tasks and locks for identified sessions, not a full unfiltered lock dump on a busy instance.

Session A:
```sql
USE ObservabilityDecisionLab;
BEGIN TRAN;
UPDATE dbo.Account SET Balance=Balance-10 WHERE AccountId=1;
-- Leave open temporarily. Run ROLLBACK in this same connection after observing B.
```
Session B:
```sql
USE ObservabilityDecisionLab;
SET LOCK_TIMEOUT 15000;
BEGIN TRY
    SELECT Balance FROM dbo.Account WHERE AccountId=1;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS error_number,ERROR_MESSAGE() AS message;
END CATCH;
SET LOCK_TIMEOUT -1;
```
Observer: run the live requests query while B is waiting; inspect A's sleeping session. Expected B waits on a lock, returns original committed balance if A rolls back before timeout, or error 1222 if timeout expires. A must execute `ROLLBACK;` and verify both balances. Do not use NOLOCK to hide financial blocking.

### Lab C — Deadlock graph and retry evidence

In two independent sessions, run the first block of each before either second block. Use a low deadlock priority in B for predictable victim preference. Keep both windows open. Session A:
```sql
USE ObservabilityDecisionLab;
SET DEADLOCK_PRIORITY NORMAL;
BEGIN TRAN;
UPDATE dbo.Account SET Balance=Balance+1 WHERE AccountId=1;
```
Session B:
```sql
USE ObservabilityDecisionLab;
SET DEADLOCK_PRIORITY LOW;
BEGIN TRAN;
UPDATE dbo.Account SET Balance=Balance+1 WHERE AccountId=2;
```
Now execute A's next block asynchronously, then B's next block while A waits.
```sql
-- A, second block
BEGIN TRY
    UPDATE dbo.Account SET Balance=Balance-1 WHERE AccountId=2;
    ROLLBACK;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    SELECT ERROR_NUMBER() AS error_number;
END CATCH;
```
```sql
-- B, second block
BEGIN TRY
    UPDATE dbo.Account SET Balance=Balance-1 WHERE AccountId=1;
    ROLLBACK;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    SELECT ERROR_NUMBER() AS error_number;
END CATCH;
SET DEADLOCK_PRIORITY NORMAL;
```
Expected one error 1205; both transactions leave no lasting updates. If unexpected timeout/cancel occurs, explicitly clean both sessions. Read recent graphs from the built-in ring buffer (bounded; event files are preferred for durable evidence):
```sql
WITH x AS (
 SELECT TRY_CAST(t.target_data AS xml) AS doc
 FROM sys.dm_xe_sessions s JOIN sys.dm_xe_session_targets t ON t.event_session_address=s.address
 WHERE s.name=N'system_health' AND t.target_name=N'ring_buffer'
)
SELECT e.n.value('@timestamp','datetime2(3)') AS utc_time,
       e.n.query('(data/value/deadlock)[1]') AS deadlock_graph
FROM x CROSS APPLY x.doc.nodes('/RingBufferTarget/event[@name="xml_deadlock_report"]') e(n)
ORDER BY utc_time DESC;
```
Inspect victim-list, process-list and resource-list. Determine lock owners and waiters, statements, object/index IDs, isolation and transaction context. Correlate with application attempts. Fix inconsistent resource acquisition order; shorten transactions and tune access paths. Retry whole transaction only after rollback with bounded jitter and stable request identity (Guide 06). No graph found does not prove no deadlocks: inspect event files via SSMS and retention.

```mermaid
flowchart LR
  A[Session A] -->|waits for| R2[Account 2]
  R2 -->|owned by| B[Session B]
  B -->|waits for| R1[Account 1]
  R1 -->|owned by| A
```

### Lab D — Wait statistics over a bounded interval

```sql
SELECT wait_type,waiting_tasks_count,wait_time_ms,signal_wait_time_ms
INTO #wait_before FROM sys.dm_os_wait_stats;
DECLARE @start datetime2(3)=SYSUTCDATETIME(),
        @boot datetime2=(SELECT sqlserver_start_time FROM sys.dm_os_sys_info);
WAITFOR DELAY '00:00:10'; -- run representative lab workload in another session
IF @boot<>(SELECT sqlserver_start_time FROM sys.dm_os_sys_info)
    THROW 51001,'Engine restarted; discard sample',1;
SELECT TOP (20) w.wait_type,w.waiting_tasks_count-b.waiting_tasks_count AS tasks,
       w.wait_time_ms-b.wait_time_ms AS total_wait_ms,
       (w.wait_time_ms-b.wait_time_ms)-(w.signal_wait_time_ms-b.signal_wait_time_ms) AS resource_wait_ms,
       w.signal_wait_time_ms-b.signal_wait_time_ms AS signal_wait_ms,
       DATEDIFF_BIG(millisecond,@start,SYSUTCDATETIME()) AS sample_ms
FROM sys.dm_os_wait_stats w JOIN #wait_before b ON b.wait_type=w.wait_type
WHERE w.wait_time_ms>=b.wait_time_ms AND w.signal_wait_time_ms>=b.signal_wait_time_ms
  AND w.waiting_tasks_count>=b.waiting_tasks_count AND w.wait_time_ms>b.wait_time_ms
ORDER BY total_wait_ms DESC;
DROP TABLE #wait_before;
```

This includes idle waits and the sample's own WAITFOR. Classify rather than using a universal hard-coded exclusion list. External counter resets between samples can invalidate deltas even when values recover above previous values; the collector must record reset events and discard suspect intervals. Wait totals are across tasks, not elapsed wall time. Never clear production wait stats as routine monitoring.

### Lab E — CPU and cache-based query candidates

```sql
SELECT scheduler_id,status,runnable_tasks_count,current_tasks_count,
       current_workers_count,active_workers_count,work_queue_count
FROM sys.dm_os_schedulers WHERE status=N'VISIBLE ONLINE';
SELECT TOP (20) qs.execution_count,qs.total_worker_time/1000.0 AS total_cpu_ms,
       qs.total_worker_time/NULLIF(qs.execution_count,0)/1000.0 AS mean_cpu_ms,
       qs.total_logical_reads,qs.last_execution_time,
       SUBSTRING(t.text,qs.statement_start_offset/2+1,
         (CASE qs.statement_end_offset WHEN -1 THEN DATALENGTH(t.text)
          ELSE qs.statement_end_offset END-qs.statement_start_offset)/2+1) AS statement_text
FROM sys.dm_exec_query_stats qs CROSS APPLY sys.dm_exec_sql_text(qs.sql_handle) t
ORDER BY qs.total_worker_time DESC;
```

Generate bounded CPU/read activity in lab with 10 executions of a non-SARGable expression on the date column; compare a half-open date predicate with the same result. Do not generate unbounded CPU saturation or clear server caches.
```sql
USE ObservabilityDecisionLab;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
DECLARE @i int=0;
WHILE @i<10
BEGIN
 SELECT SUM(Amount) FROM dbo.Payment WHERE TenantId=1 AND DATEDIFF(day,'20260101',PostedAt)=0;
 SET @i+=1;
END;
SELECT SUM(Amount) FROM dbo.Payment WHERE TenantId=1 AND PostedAt>='20260101' AND PostedAt<'20260102';
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```
Compare per-execution reads/CPU, not total cost of ten executions versus one. A scheduler snapshot is not host CPU utilization. Collect OS process CPU, total CPU, runnable queue trend and query throughput concurrently. Investigate compilations, plan regression, excessive scans and scalar work before changing MAXDOP or capacity.

### Lab F — Memory pressure and grants

```sql
SELECT total_physical_memory_kb,available_physical_memory_kb,system_memory_state_desc
FROM sys.dm_os_sys_memory;
SELECT physical_memory_in_use_kb,process_physical_memory_low,process_virtual_memory_low
FROM sys.dm_os_process_memory;
SELECT TOP (15) type,SUM(pages_kb)/1024.0 AS allocated_mb
FROM sys.dm_os_memory_clerks GROUP BY type ORDER BY allocated_mb DESC;
SELECT session_id,request_id,requested_memory_kb,granted_memory_kb,
       used_memory_kb,max_used_memory_kb,required_memory_kb,wait_time_ms,grant_time
FROM sys.dm_exec_query_memory_grants ORDER BY requested_memory_kb DESC;
SELECT resource_semaphore_id,target_memory_kb,available_memory_kb,granted_memory_kb,
       grantee_count,waiter_count FROM sys.dm_exec_query_resource_semaphores;
```

Run the following query with an actual plan in the lab; a grant or spill is not guaranteed because the optimizer may choose a different plan and available memory varies.
```sql
SELECT TOP (5000) PaymentId,Amount,Payload
FROM dbo.Payment ORDER BY Amount DESC,Payload,PaymentId
OPTION (MAXDOP 1);
```
Inspect MemoryGrantInfo requested/granted/max-used memory and sort/hash warnings. If no spill occurs, record that observation. Optional controlled spill experiment: add `MAX_GRANT_PERCENT = 0.1` to the OPTION clause in a disposable instance; the engine may grant a minimum or fail depending on configuration. Never set server memory artificially low in production. Distinguish OS pressure, buffer pool churn, compilation pressure, and workspace grants. Check query concurrency and estimates before changing max server memory or granting hints. Memory grant feedback can adjust subsequent executions; inspect compatibility and feature eligibility. Do not interpret a low free-memory gauge in isolation.

### Lab G — File latency and throughput deltas

```sql
SELECT database_id,file_id,num_of_reads,num_of_writes,num_of_bytes_read,num_of_bytes_written,
       io_stall_read_ms,io_stall_write_ms INTO #io_before FROM sys.dm_io_virtual_file_stats(NULL,NULL);
DECLARE @t datetime2(3)=SYSUTCDATETIME();
WAITFOR DELAY '00:00:10';
DECLARE @seconds decimal(19,3)=DATEDIFF_BIG(millisecond,@t,SYSUTCDATETIME())/1000.0;
SELECT DB_NAME(v.database_id) AS db_name,f.name,f.type_desc,
       v.num_of_reads-b.num_of_reads AS reads,v.num_of_writes-b.num_of_writes AS writes,
       1.0*(v.io_stall_read_ms-b.io_stall_read_ms)/NULLIF(v.num_of_reads-b.num_of_reads,0) AS read_ms_per_io,
       1.0*(v.io_stall_write_ms-b.io_stall_write_ms)/NULLIF(v.num_of_writes-b.num_of_writes,0) AS write_ms_per_io,
       (v.num_of_bytes_read-b.num_of_bytes_read)/1048576.0/NULLIF(@seconds,0) AS read_mib_s,
       (v.num_of_bytes_written-b.num_of_bytes_written)/1048576.0/NULLIF(@seconds,0) AS write_mib_s
FROM sys.dm_io_virtual_file_stats(NULL,NULL) v JOIN #io_before b
 ON b.database_id=v.database_id AND b.file_id=v.file_id
JOIN sys.master_files f ON f.database_id=v.database_id AND f.file_id=v.file_id
WHERE v.num_of_reads>=b.num_of_reads AND v.num_of_writes>=b.num_of_writes
 AND v.io_stall_read_ms>=b.io_stall_read_ms AND v.io_stall_write_ms>=b.io_stall_write_ms
 AND v.num_of_bytes_read>=b.num_of_bytes_read AND v.num_of_bytes_written>=b.num_of_bytes_written;
DROP TABLE #io_before;
```

Run a lab scan or ordinary bounded writes in another session. Zero I/O means latency is undefined (NULL), not zero. A read served from buffer cache does not produce physical I/O. Production collector must additionally validate engine startup and file identity/lifecycle (IDs can be reused), sample low counts cautiously, and correlate with storage telemetry. Average latency hides tails; use storage histograms where available. Do not inject disk failures or throttle shared disks; simulate such events using recorded metrics or isolated infrastructure testing.

### Lab H — Transaction log and reuse

```sql
USE ObservabilityDecisionLab;
SELECT name,recovery_model_desc,log_reuse_wait_desc FROM sys.databases WHERE database_id=DB_ID();
SELECT total_log_size_in_bytes/1048576.0 AS total_mib,
       used_log_space_in_bytes/1048576.0 AS used_mib,used_log_space_in_percent
FROM sys.dm_db_log_space_usage;
SELECT total_log_size_mb,active_log_size_mb,total_vlf_count,active_vlf_count,
       log_truncation_holdup_reason FROM sys.dm_db_log_stats(DB_ID());
SELECT file_id,name,size/128.0 AS size_mib,growth,is_percent_growth,max_size
FROM sys.database_files WHERE type_desc='LOG';
```
Session A: begin transaction and update a single lab account (as in Lab B); observer checks active transactions and log reuse. In a disposable lab with SIMPLE recovery, a CHECKPOINT may help show active-transaction reuse delay; outcome is workload-dependent. Roll back A. Do not fill the log deliberately.
```sql
SELECT st.session_id,at.transaction_id,at.transaction_begin_time,
       dt.database_transaction_log_bytes_used,dt.database_transaction_log_bytes_reserved
FROM sys.dm_tran_session_transactions st
JOIN sys.dm_tran_active_transactions at ON at.transaction_id=st.transaction_id
JOIN sys.dm_tran_database_transactions dt ON dt.transaction_id=st.transaction_id
WHERE dt.database_id=DB_ID();
```
`LOG_BACKUP` under FULL recovery: validate backup chain and successful scheduled log backups. `ACTIVE_TRANSACTION`: find transaction owner; `AVAILABILITY_REPLICA`: inspect replica progress; `REPLICATION`: check replication/CDC backlog. Truncation frees reusable logical log space, not physical disk space. Do not switch recovery models or shrink log as routine remediation; assess recoverability. For log full error 9002, preserve durability, add approved capacity or address the specific reuse blocker, and confirm backup health.

### Lab I — tempdb footprint and contention

```sql
USE tempdb;
SELECT file_id,total_page_count*8.0/1024 AS total_mib,
       unallocated_extent_page_count*8.0/1024 AS free_mib,
       user_object_reserved_page_count*8.0/1024 AS user_mib,
       internal_object_reserved_page_count*8.0/1024 AS internal_mib,
       version_store_reserved_page_count*8.0/1024 AS version_mib
FROM sys.dm_db_file_space_usage;
SELECT TOP (20) session_id,request_id,
       SUM(user_objects_alloc_page_count-user_objects_dealloc_page_count)*8.0/1024 AS user_net_mib,
       SUM(internal_objects_alloc_page_count-internal_objects_dealloc_page_count)*8.0/1024 AS internal_net_mib
FROM sys.dm_db_task_space_usage GROUP BY session_id,request_id ORDER BY internal_net_mib DESC;
SELECT TOP (20) session_id,
       (user_objects_alloc_page_count-user_objects_dealloc_page_count)*8.0/1024 AS user_net_mib,
       (internal_objects_alloc_page_count-internal_objects_dealloc_page_count)*8.0/1024 AS internal_net_mib
FROM sys.dm_db_session_space_usage ORDER BY user_net_mib DESC;
SELECT session_id,wait_type,wait_duration_ms,resource_description
FROM sys.dm_os_waiting_tasks WHERE wait_type LIKE 'PAGELATCH%' OR wait_type LIKE 'PAGEIOLATCH%';
```
Session counters reflect completed tasks, task counters current work; don't sum indiscriminately. In another session materialize a bounded working set and observe user-object allocation, then drop it.
```sql
USE ObservabilityDecisionLab;
SELECT PaymentId,TenantId,Amount,Payload INTO #Work FROM dbo.Payment WHERE TenantId=1;
-- Observe from another connection before cleanup.
DROP TABLE #Work;
```
For tempdb allocation latch contention, identify page type and confirm database ID 2; `sys.dm_db_page_info` can inspect an identified page using db/file/page IDs. Use equal-sized data files and growth settings, measured file-count tuning, and workload reduction. SQL Server 2019+ memory-optimized tempdb metadata addresses specific metadata contention, not spills or I/O. On SQL Server 2022, ADR-enabled user databases keep their persistent version store in the user database; traditional version store is in tempdb. Investigate long-running snapshot consumers with `sys.dm_tran_active_snapshot_database_transactions` and, where ADR applies, `sys.dm_tran_persistent_version_store_stats`. Do not terminate long readers without impact review.

### Lab J — Targeted Extended Events and diagnostic evidence

Use a fresh named lab session only. This bounded ring-buffer session captures completed statements longer than 5 ms for the current database. Verify available event fields in `sys.dm_xe_object_columns` before deploying to other versions. The filter uses microseconds. Keep sensitive SQL text inside restricted lab evidence.
```sql
USE ObservabilityDecisionLab;
DECLARE @db int=DB_ID();
DECLARE @ddl nvarchar(max)=N'CREATE EVENT SESSION [ObsLabSlow] ON SERVER
ADD EVENT sqlserver.sql_statement_completed
(ACTION(sqlserver.database_id,sqlserver.session_id,sqlserver.sql_text)
 WHERE ([duration]>=(5000) AND [sqlserver].[database_id]=('+CONVERT(nvarchar(12),@db)+N')))
ADD TARGET package0.ring_buffer(SET max_memory=(1024))
WITH (MAX_MEMORY=4096 KB,EVENT_RETENTION_MODE=ALLOW_SINGLE_EVENT_LOSS,
 MAX_DISPATCH_LATENCY=5 SECONDS,STARTUP_STATE=OFF);';
EXEC sys.sp_executesql @ddl;
ALTER EVENT SESSION [ObsLabSlow] ON SERVER STATE=START;
SELECT SUM(Amount) FROM dbo.Payment WHERE Payload=REPLICATE('x',100);
WAITFOR DELAY '00:00:06';
SELECT TRY_CAST(t.target_data AS xml) AS event_data
FROM sys.dm_xe_session_targets t JOIN sys.dm_xe_sessions s ON s.address=t.event_session_address
WHERE s.name=N'ObsLabSlow' AND t.target_name=N'ring_buffer';
ALTER EVENT SESSION [ObsLabSlow] ON SERVER STATE=STOP;
DROP EVENT SESSION [ObsLabSlow] ON SERVER;
```
No event may exceed the threshold; lower it only in the disposable lab if needed. For production use a narrowly scoped event_file target with approved path, rollover and ACLs, query via `sys.fn_xe_file_target_read_file`, and monitor dropped events and target overhead. Avoid showplan capture for all requests. `system_health` remains untouched. For errors, use `error_reported` with carefully chosen severity/error predicates; client attentions can indicate timeout/cancel but are not proof of transaction outcome. Configure blocked-process reporting only through an approved instance-level change; the default disabled threshold is not evidence of no blocking.

### Lab K — Operational cleanup

```sql
USE ObservabilityDecisionLab;
SELECT AccountId,Balance FROM dbo.Account;
IF EXISTS(SELECT 1 FROM dbo.Account WHERE Balance<>1000)
    THROW 51002,'Unexpected account balance; investigate',1;
SELECT COUNT_BIG(*) AS payment_count FROM dbo.Payment;
```
Expected 100,000 payments and both balances 1,000. Verify any lab XE session is removed and all lab transactions closed. After saving evidence, close lab connections and optionally execute `DROP DATABASE ObservabilityDecisionLab;` from master on the disposable instance only. Do not use forced disconnect against a shared server.

## 06. Enterprise scenarios and operational runbooks

### Banking operating model

| Service | Customer SLI | Business control | Diagnostic evidence |
|---|---|---|---|
| Payment authorization | Eligible requests completed within deadline | No double debit; authorization limits | Request ID, blocking, grant and CPU trends |
| Ledger posting | Durable posting success and freshness | Balanced debit/credit per currency and journal | Commit outcome, log health, reconciliation |
| Settlement | Batch completion before business cutoff | Manifest counts and monetary control totals | Job history, staging throughput, log/tempdb |
| Account inquiry | Successful latency-bounded reads | Authorized tenant visibility | Query Store, plans, application spans |
| Integration relay | Age of oldest undelivered event | Durable outbox/inbox receipts | CDC lag, queue depth, retries, consumer state |

Use a correlation identifier that is opaque and non-sensitive; keep the mapping to customer identity in a separately protected business system. An application timeout after SQL COMMIT is an unknown outcome until resolved by the stable command identifier. Do not replay a debit simply because the client saw a timeout. A replica's lagging state is not authoritative evidence that a payment did not commit.

### Runbook A — Payment latency and blocking

**Trigger:** latency SLO burn plus elevated lock waits. **Owner:** database on-call with payment service owner. **First evidence:** affected operation, UTC window, request IDs, current requests and sleeping transactions. Identify head blocker and verify resource ownership, transaction start time, application version and rollback consequences. Capture evidence twice, several seconds apart, to distinguish a transient queue from sustained contention.

**Mitigation:** pause or throttle the specific offending batch if approved; ask its owner to complete or roll back safely. Terminating a session is last resort, requires incident commander and DBA approval, and can cause prolonged rollback or unknown client outcome. If already terminating, `KILL <session_id> WITH STATUSONLY` reports rollback progress; placeholder must be replaced with confirmed session ID. Never issue a second unconditional KILL on an ID that may have been reused. Do not add NOLOCK or weaken isolation to make the dashboard green.

**Verify:** reduced blocked duration and customer latency, no open leaked transactions, idempotency and ledger reconciliation. **Permanent repair:** transaction boundaries, access order, index coverage, bounded batches. **Rollback:** revert the scoped deployment or restore previous workload policy only if correctness remains intact.

### Runbook B — Plan regression after deployment

**Trigger:** same operation becomes slower with a new plan ID or altered parameter mix. Compare weighted Query Store intervals with equivalent query identity, tenant class, data volume and execution counts. Review actual plans in a representative safe environment; inspect statistics dates, cardinality, indexes, compatibility, query hints and deployment diff. A plan ID change is not sufficient proof of regression.

**Mitigation:** revert query/index change or force a verified compatible historical plan using approved IDs. Record previous forcing/hint state and owner. Monitor force failures, new parameters, reads, CPU, memory and error rate. Unforce if it worsens any critical workload class. **Permanent repair:** fix query shape, skew, statistics or indexing. **Verify:** customer SLI and representative parameter matrix, including cold tenants.

### Runbook C — Settlement CPU or memory saturation

**Trigger:** sustained high host CPU/runnable tasks or pending grants with batch deadline risk. Capture current grants, scheduler queues, Query Store top consumers and overlapping job history. Separate CPU pressure from workspace pressure; assess whether the batch competes with online payment operations.

**Mitigation:** reduce approved batch concurrency, pause nonessential reporting, or route eligible reporting to a provisioned read replica with explicit freshness limits. Do not change max server memory, MAXDOP or worker count without understanding workload and host constraints. **Verify:** throughput remains sufficient to meet cutoff, p95 latency recovers, no grant starvation or incorrect reports. **Permanent repair:** workload scheduling, query/index tuning, better estimates, capacity planning or governed workload isolation.

### Runbook D — Log capacity and storage latency

**Trigger:** rising log utilization/time-to-full, WRITELOG or file latency, failed backups, or error 9002. Capture log reuse reason, active transactions, backup success, free disk, file latency deltas and replica/CDC lag. Check storage health and OS logs; escalate severe I/O errors such as 823, 824 or repeated 825 promptly to DBA and storage owners. Preserve evidence and assess integrity using an approved DBCC CHECKDB strategy; do not run repair with data loss as routine response.

**Mitigation:** approved space expansion or restore normal log backup/replication flow, reduce ingestion if necessary. Avoid recovery-model changes or deleting logs/backups to recover space. **Verify:** usable log space, successful backups, restored ingestion, no unresolved integrity errors. Confirm recoverability with a restore drill, not merely backup-job success.

### Runbook E — tempdb pressure

**Trigger:** sustained growth or allocation waits with failing queries. Determine user objects, internal spills, version store, allocation latch versus catalog latch versus storage I/O. Identify largest consumers and long snapshot transactions. **Mitigation:** reduce affected query concurrency, stop approved nonessential jobs, add capacity if needed. **Verify:** free space, wait deltas, query correctness and no failed transactions. **Permanent repair:** tune plans, right-size equal data files, evaluate metadata optimization only for matching bottlenecks.

### Runbook F — Integration backlog and ambiguous outcomes

Compare oldest unpublished event age, source generation and durable apply rates, CDC retention headroom, consumer lag and replay errors. Net drain rate = processing rate − arrival rate; estimated recovery time = backlog / net drain rate only if positive and reasonably stable. Pause unsafe retries if ledger or idempotency invariants fail. Resolve durable source command outcome before compensation. If cursor expired, reinitialize and reconcile rather than silently skipping missing history. Validate counts and amounts per tenant/currency/business date; never compare an unconstrained live source with a target at an earlier watermark.

```mermaid
sequenceDiagram
  participant A as Alerting
  participant I as Incident commander
  participant D as DBA
  participant P as Payment owner
  A->>I: SLI burn and affected operation
  I->>D: Capture diagnostic evidence
  I->>P: Establish business impact
  D-->>I: Hypothesis and mitigation options
  P-->>I: Correctness and replay constraints
  I->>D: Approve scoped mitigation
  D-->>I: Post-change metrics
  P-->>I: Reconciliation result
  I->>A: Confirm recovery and close incident
```

### Incident response contract

Declare severity according to actual impact: suspected corruption, unauthorized access or duplicate financial posting warrants urgent escalation even at low volume; broad payment outage is critical; isolated report delay may be lower severity. Assign incident commander, technical lead, communications lead and scribe. Keep a UTC timeline of observations, hypotheses, changes, approvals, outcomes and evidence IDs. Communicate known impact and uncertainty; do not announce recovery before verification. Preserve incident evidence according to legal/security retention policy.

Root-cause analysis template: impact and scope; detection and timeline; trigger; contributing conditions; causal evidence; mitigations and trade-offs; what prevented broader harm; why alerts/tests missed it; corrective and preventive actions with owners, due dates and verification criteria. Avoid blame and unsupported single-cause claims. A postmortem should distinguish correlation from demonstrated causal mechanism.

## 07. Performance, security and operations

### Baseline collection design

| Signal | Illustrative cadence | Dimensions | Retention example |
|---|---|---|---|
| Request outcome and latency | Continuous histogram; 1 min rollup | Service, operation, bounded tenant class | 30 days detailed, longer aggregates |
| Host CPU, memory, storage | 15–60 seconds | Host, process, volume | 30 days |
| Wait and file counters | 30–60 seconds | Instance, wait type, database/file identity | 30 days |
| Active blocking and grants | 15–60 seconds, burst on incident | Instance, database, request | Restricted short retention |
| Query Store runtime | 15–60 min intervals normally | Database/query/plan | 30–90 days, workload dependent |
| Log/tempdb capacity | 30–60 seconds | Database/file | 30 days |
| XE deadlocks and serious errors | Event-driven | Instance, database | Restricted retention by policy |
| Financial reconciliation | Per batch and scheduled checks | Tenant, currency, cutoff | Approved business retention |

These values are starting points, not vendor thresholds. Benchmark collection overhead; avoid high-cardinality labels such as raw request IDs or query text in metric dimensions. Retain detailed evidence separately. Include telemetry heartbeats, freshness alerts, exporter errors, backpressure and dropped-event counters. A missing collector is not a healthy database. For HA, collect from each replica and label its role; detect failover and counter reset. Avoid combining lifetime counters across primary changes.

### Alerting strategies and SLO calculation

For a 99.9% rolling 30-day request SLO, a 14.4× burn for one hour would consume approximately 2% of a 30-day time-proportional budget under uniform traffic; a 6× burn over six hours consumes approximately 5%. Actual request-weighted consumption depends on traffic. An illustrative multi-window page policy uses both a 1-hour and 5-minute burn above 14.4×, or both a 6-hour and 30-minute burn above 6×. Adjust for traffic, deadlines and incident response capacity. Set minimum eligible volume and missing-data policy; low-volume critical business invariants must have independent alerts. Use ticket-level alerts for slow budget consumption and capacity trends. Deduplicate by service/incident, inhibit downstream symptom pages when a verified upstream incident exists, and maintain escalation and recovery notifications.

```mermaid
flowchart TD
  A[SLI numerator and denominator] --> B[Short and long window burn]
  B --> C{Sustained fast burn?}
  C -->|Yes| D[Page responsible on-call]
  C -->|No| E{Slow burn or capacity trend?}
  E -->|Yes| F[Create investigation ticket]
  E -->|No| G[Continue monitoring]
  H[Integrity breach or telemetry missing] --> I[Independent escalation policy]
```

Example aggregation from a hypothetical telemetry warehouse; not part of lab setup. Each row must represent a non-overlapping one-minute bucket with already deduplicated eligible requests. `Bad` includes failures and deadline misses, without double counting.

```sql
-- Example standalone calculation, replace VALUES with measured buckets.
WITH b(Eligible,Bad) AS (
    SELECT * FROM (VALUES (10000,5),(15000,30),(5000,15)) v(Eligible,Bad)
)
SELECT SUM(CONVERT(bigint,Eligible)) AS eligible,
       SUM(CONVERT(bigint,Bad)) AS bad,
       1.0-SUM(CONVERT(bigint,Bad))*1.0/NULLIF(SUM(CONVERT(bigint,Eligible)),0) AS sli,
       SUM(CONVERT(bigint,Bad))*1.0/NULLIF(SUM(CONVERT(bigint,Eligible)),0)/0.001 AS burn_rate
FROM b;
```

Expected 30,000 requests, 50 bad, SLI 99.8333%, burn 1.6667×. Never average ratios across buckets of unequal volume. In an operational alert, compute the relevant windows independently and include their sample sizes.

### Diagnostic configuration and capacity

- Query Store: inspect actual state, storage, capture mode, cleanup and stale query threshold; use AUTO or CUSTOM capture policies when appropriate, rather than ALL everywhere. Monitor read-only reason and export required history. Wait-category summaries need weighted totals, not averages of averages. Example:

```sql
USE ObservabilityDecisionLab;
SELECT p.query_id,w.plan_id,w.runtime_stats_interval_id,w.wait_category_desc,
       SUM(w.total_query_wait_time_ms) AS total_wait_ms
FROM sys.query_store_wait_stats w
JOIN sys.query_store_plan p ON p.plan_id=w.plan_id
WHERE w.execution_type=0
GROUP BY p.query_id,w.plan_id,w.runtime_stats_interval_id,w.wait_category_desc
ORDER BY total_wait_ms DESC;
```

- SQL Server error log and Agent history: inspect via SSMS with approved permissions; collect timestamp, severity/source, message category, job/step and outcome. Normalize timezone explicitly. Do not export secrets or unfiltered command text.
- PerfMon counters: `SQLServer:Memory Manager\Memory Grants Pending`, `SQLServer:SQL Statistics\Batch Requests/sec`, `SQLServer:Databases\Log Bytes Flushed/sec` and OS CPU/disk counters are useful on Windows; named instances use different object prefixes. SQL DMV `sys.dm_os_performance_counters` values have counter types; rate and ratio counters require interval calculations or base counters. On Linux use appropriate host telemetry rather than assuming PerfMon exists.
- File growth: track growth events, available disk, growth duration and peak utilization. Time to full = free usable capacity / net growth rate only under a positive stable trend. Include max size and storage headroom, not only percent free inside files.
- XE: restrict events by database, duration or operation; cap target size and rollover, test event loss and overhead. Protect `.xel` files and avoid collecting full SQL or plans unless justified. Disable only the custom session after investigation; do not disable system_health.
- Security: encryption in transit, access-controlled telemetry storage, least-privilege roles, immutable or tamper-evident incident evidence as appropriate, retention/deletion and audit of diagnostic access. Never collect secrets, PANs, full customer records or production payloads unnecessarily. Review signed module changes and permissions at each release.

## 08. Best practices and anti-patterns

| Anti-pattern | Why it fails | Better approach |
|---|---|---|
| Alert only on CPU | Misses customer failures | Customer SLI plus resource evidence |
| Fixed universal wait thresholds | Workloads differ | Compare baseline and impact |
| Lifetime wait ranking as incident evidence | Old workload dominates | Interval deltas |
| Clearing wait stats daily | Destroys history | Preserve counters, detect resets |
| Averaging p95s | Invalid distribution merge | Merge histograms |
| Average of Query Store averages | Unequal execution counts | Weighted aggregation |
| Treating Query Store as actual plan | No actual operator row counts | Capture actual plan safely |
| Assuming every scan is bad | May be optimal for large result | Compare reads, CPU and output |
| Clearing plan cache in production | Compile storm, evidence lost | Scoped reviewed change |
| Forcing any older plan | May not suit current workload | Compatibility and parameter tests |
| Killing every blocker | Rollback and ambiguous outcomes | Identify head and approve action |
| NOLOCK for financial queries | Dirty/missing/duplicate observations | Correct isolation and transaction design |
| Setting MAXDOP 1 for all CX waits | Parallelism may be beneficial | Diagnose skew and resource pressure |
| Adding tempdb files for all spills | Does not correct estimates | Tune query/grants first |
| Confusing latch and I/O waits | Wrong remediation | Identify resource/page and storage evidence |
| Shrinking log routinely | Growth churn and performance | Right-size and address reuse |
| Changing recovery model to clear log | Recovery exposure | Preserve backup chain |
| Reading every lock continuously | Collection overhead | Target identified sessions |
| Unfiltered showplan XE | Large overhead and sensitive data | Narrow, time-boxed capture |
| sysadmin collector | Excessive privilege | Minimal tested permissions |
| Treating no telemetry as healthy | Blindness | Freshness and heartbeat alerts |
| Blind payment retry after timeout | Duplicate financial effects | Idempotency and reconciliation |
| Comparing source/target at different cutoffs | False reconciliation failures | Common durable watermark |
| Alerting on every transient wait | Alert fatigue | Sustained burn and corroboration |
| Declaring recovery on CPU alone | Correctness may remain broken | SLI plus business checks |
| Root cause from temporal correlation | Confounding factors | Test hypothesis and verify reversal |

## 09. Testing and validation strategies

Use disposable infrastructure and synthetic data. Define one controlled variable per experiment. Record SQL build, compatibility, database settings, indexes, row counts, hardware, concurrent workload, warm/cold cache conditions, and parameter distribution. Do not flush shared caches. Run repeated trials with matched inputs; report sample size, median and tail latency from raw observations, not just best runs. Separate setup and warm-up from measurement. Record observer overhead by comparing collection enabled/disabled in the lab. Keep expected outcomes distinct from actual measurements.

| ID | Test | Expected or acceptance contract |
|---|---|---|
| T01 | Setup counts | 100,000 payments; tenant split 80k/20k |
| T02 | Query rewrite | Identical output for matching date range |
| T03 | Index regression | Compare actual plans and logical reads; no assumed speedup |
| T04 | Query Store flush | Runtime captured when eligible; check actual state |
| T05 | Weighted aggregation | 1 execution at 100 ms + 9 at 10 ms = 19 ms mean |
| T06 | Blocking | B waits until A rollback or lock timeout |
| T07 | Idle blocker | A visible in sessions despite no active request |
| T08 | Deadlock | One error 1205 in coordinated schedule; no lasting updates |
| T09 | Deadlock evidence | Graph if retained; otherwise record evidence gap |
| T10 | Wait delta | Nonnegative, reset-aware, correctly labeled units |
| T11 | CPU candidate | Compare bounded workloads with equivalent results |
| T12 | Memory grant | Record actual grant/spill or explicitly no grant/spill |
| T13 | File I/O | Zero operations yields NULL latency |
| T14 | Counter reset | Simulate lower counter or epoch change; reject interval |
| T15 | Log reuse | Observe actual reason; no forced disk exhaustion |
| T16 | tempdb | Working-set allocation visible, cleanup after drop |
| T17 | XE threshold | Capture eligible event or record none; remove custom session |
| T18 | Collector permissions | Allowed diagnostics work; DDL and business writes denied |
| T19 | Missing telemetry | Freshness alert; no false 100% success |
| T20 | SLO arithmetic | 50/30,000 bad gives 1.6667× burn at 99.9% target |
| T21 | Alert replay | Synthetic sustained burn pages; brief transient suppressed |
| T22 | Incident rollback | Restore previous configuration and verify correctness |
| T23 | Ambiguous commit | Stable command ID resolves result without duplicate debit |
| T24 | Failover simulation | Replica roles and counter epochs change; no false rates |
| T25 | Cleanup | Both account balances 1,000; all lab sessions cleaned |

T18–T24 require integration harnesses or tabletop/synthetic replay tests beyond the standalone SQL lab. For failover and infrastructure failure, use approved isolated HA environments; never inject faults into live banking systems merely to prove monitoring works.

### Benchmark worksheet (intentionally blank)

| Trial | Workload/parameter | Executions | p50 ms | p95 ms | CPU ms/request | Logical pages/request | Error fraction | Evidence ID |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Baseline | | | | | | | | |
| Candidate | | | | | | | | |
| Rollback | | | | | | | | |

Illustrative release criteria: zero correctness regressions; p95 within approved SLO for every critical class; throughput meets agreed peak; no material increase in error rate; diagnostic overhead within measured budget (e.g. less than 2% additional CPU under representative load, subject to agreement); no new sustained blocking or memory grant starvation. Averages cannot substitute for tail or error measurements. Record unsuccessful tests as failures rather than filling in predicted values.

## 10. Production readiness checklist

- [ ] Service owners define eligible requests, SLI numerator/denominator, latency deadline and measurement window.
- [ ] Business invariants and reconciliation have independent monitoring and escalation.
- [ ] SLO targets and SLA distinctions are documented and approved.
- [ ] Telemetry timestamps use UTC; clock synchronization and skew are monitored.
- [ ] Instance/database/replica identities and counter reset handling are verified.
- [ ] Query Store capture, quota, retention and actual state are reviewed per database.
- [ ] Historical query aggregates are weighted and unit conversions tested.
- [ ] system_health is preserved and deadlock retention is understood.
- [ ] Custom XE sessions are scoped, bounded, secured and removable.
- [ ] Blocking diagnostics include sleeping sessions and open transactions.
- [ ] CPU and scheduler baselines cover peak and batch windows.
- [ ] Memory grant and host memory telemetry distinguish resource classes.
- [ ] File latency deltas and storage headroom are monitored.
- [ ] Log reuse, backup failures and replica/CDC lag are monitored.
- [ ] tempdb space classes, contention and version-store location are understood.
- [ ] Collector privileges are tested under the deployed identity.
- [ ] Query text, plans and customer information are redacted or access restricted.
- [ ] Telemetry retention, incident holds and deletion policy are approved.
- [ ] Alert routing, deduplication, minimum traffic and missing-data policies are tested.
- [ ] Runbooks identify owner, trigger, evidence, mitigation, verification and escalation.
- [ ] Destructive or correctness-impacting remediation requires explicit authorization.
- [ ] Plan forcing and query hints have recorded rollback and expiry review.
- [ ] Failure drills demonstrate safe rollback, retry and financial reconciliation.
- [ ] Capacity, HA and backup restore exercises use separate approved environments.
- [ ] Operational dashboards and postmortem action tracking have accountable owners.

## 11. Architecture Decision Record (ADR)

### ADR-011 — Evidence-driven SQL Server observability and incident response

**Status:** proposed; pending workload, security and operations approval. **Context:** a multi-tenant financial platform needs to diagnose latency and availability regressions without compromising transaction correctness, customer privacy or recovery objectives. SQL Server 2022 is the baseline.

**Decision:** use application SLIs and business reconciliation as impact signals; collect reset-aware wait and file deltas and bounded live DMV snapshots; enable and govern Query Store per database; preserve system_health and deploy targeted XE only for justified evidence; correlate with host metrics and restricted traces. Use multi-window burn alerts with independent integrity alerts. Mitigation is manual/approved and reversible by default. Never trade ledger correctness for latency. Validate all diagnostic privileges and operational changes in staging.

| Alternative | Reason not selected as sole approach |
|---|---|
| Infrastructure metrics only | Cannot identify query regressions or business failures |
| Query Store only | Aggregates omit detailed blocking chains and client outcome |
| Unfiltered event tracing | Overhead, retention and privacy risk |
| Automatic kill/cache-clear response | High blast radius and ambiguous outcomes |
| Application logs only | Insufficient engine resource and plan evidence |

**Consequences:** additional telemetry storage, access governance and collector maintenance; need to validate overhead and retention; improved historical comparison and incident accountability. Residual risks include missing events, sampling bias, unavailable telemetry during outages and inference from aggregate data. **Acceptance:** pass T01–T25 as applicable, agree budgets and retention, demonstrate rollback and reconciliation, review with DBA/SRE/security/payment owners. **Review triggers:** SQL version/compatibility change, topology change, repeated incident, missed alert, retention failure, or quarterly operational review. **Rollback:** disable only new custom collectors/sessions or revert their configuration; preserve system_health and necessary historical evidence; maintain minimum service and integrity monitoring.

### Reusable ADR template

```markdown
# ADR-NNN — Decision title
- Status / date / accountable owner:
- Context and business invariants:
- Workload evidence and affected SLI/SLO:
- Options and measurable trade-offs:
- Decision and scope (version/topology):
- Permissions, privacy and retention:
- Expected impact and residual risks:
- Test evidence and acceptance gates:
- Mitigation/rollback and recovery verification:
- Review date and triggers:
```

## 12. Official Microsoft references and further reading

Primary reading (Microsoft Learn; version-specific behavior should be confirmed for the deployed build):

1. [Monitor performance by using Query Store (SQL Server 2022)](https://learn.microsoft.com/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?view=sql-server-ver16)
2. [Troubleshoot slow-running queries](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-slow-running-queries)
3. [Troubleshoot slow SQL Server performance across all queries](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-entire-sqlserver-slow/)
4. [Understand and resolve SQL Server blocking](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/understand-resolve-blocking)
5. [Deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?view=sql-server-ver16)
6. [Use the system_health session](https://learn.microsoft.com/sql/relational-databases/extended-events/use-the-system-health-session)
7. [Extended Events quickstart](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/quick-start-extended-events-in-sql-server?view=sql-server-ver16)
8. [Troubleshoot high CPU usage](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-high-cpu-usage-issues)
9. [Troubleshoot memory grant issues](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-grant-issues)
10. [Troubleshoot low memory issues](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-issues)
11. [Troubleshoot SQL Server I/O performance](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-sql-io-performance)
12. [Resolve lock escalation blocking](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/resolve-blocking-problems-caused-lock-escalation)

Implementation reference links for further review:

13. [sys.dm_exec_requests](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-requests-transact-sql?view=sql-server-ver16)
14. [sys.dm_os_wait_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?view=sql-server-ver16)
15. [sys.dm_io_virtual_file_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-io-virtual-file-stats-transact-sql?view=sql-server-ver16)
16. [sys.dm_exec_query_memory_grants](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-query-memory-grants-transact-sql?view=sql-server-ver16)
17. [sys.dm_db_log_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-log-stats-transact-sql?view=sql-server-ver16)
18. [tempdb database](https://learn.microsoft.com/en-us/sql/relational-databases/databases/tempdb-database?view=sql-server-ver16)
19. [sys.query_store_runtime_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-catalog-views/sys-query-store-runtime-stats-transact-sql?view=sql-server-ver16)
20. [sys.query_store_wait_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-catalog-views/sys-query-store-wait-stats-transact-sql?view=sql-server-ver16)
21. [Troubleshoot a full transaction log (error 9002)](https://learn.microsoft.com/en-us/sql/relational-databases/logs/troubleshoot-a-full-transaction-log-sql-server-error-9002?view=sql-server-ver16)
22. [Azure Well-Architected Framework: reliability metrics](https://learn.microsoft.com/en-us/azure/well-architected/reliability/metrics)

Related handbook guides: 02 Indexing; 03 Query Optimization; 04 Transactions and Concurrency; 06 Error Handling; 07 Security; 08 Temporary Data; 09 Partitioning; 10 Integration Patterns. Next: Guide 12 — Database DevOps & Schema Evolution.

**Validation disclosure:** document structure and fence balance checked programmatically; T-SQL reviewed as examples but not executed on a live SQL Server; Mermaid diagrams not render-tested. Operational thresholds are illustrative, banking examples educational, and environment-specific permissions, XE targets, backup/restore, HA and alerting require deployment validation.
