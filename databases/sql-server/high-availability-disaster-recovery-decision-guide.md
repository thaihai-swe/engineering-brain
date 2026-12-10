---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server High Availability & Disaster Recovery — Decision Guide

> SQL Server Engineering Handbook · Guide 13 · Baseline: SQL Server 2022 (16.x), compatibility level 160 · Status: engineering reference, proposed standard

**Audience:** database engineers, architects, application engineers, SREs, security teams and continuity owners. **Scope:** self-managed SQL Server, with Windows Server Failover Clustering (WSFC) for clustered examples. Linux/Pacemaker and managed Azure services have different operational contracts. Confirm edition, licensing, supported topology, cumulative update and driver versions before implementation. All examples use synthetic data. No live engine or cluster testing has been performed.

## 01. Core principles and mental models

Availability means a service can accept authorized requests and return correct outcomes. Durability means acknowledged writes survive the failures covered by the durability contract. Recoverability means an independently retained, usable recovery point can be restored. These are separate properties.

- **HA:** minimize disruption from component failures, usually within a failure domain or across nearby zones.
- **DR:** recover from loss of a site, region, storage system or other major dependency.
- **Backup:** independent historical recovery from deletion, corruption, ransomware, operator error and replica-wide logical mistakes.
- **Business continuity:** preserve critical business functions, including identity, networks, applications, external payment rails, people and operational procedures, not just database uptime.
- **RPO:** maximum acceptable loss of committed business data, expressed as time or explicit business outcomes. **RTO:** maximum acceptable elapsed time to restore the agreed service level. Both must be measured, not inferred from a product label.
- **Recovery point:** last consistent and recoverable state. **Recovery time:** includes detection, decision, fencing, restore/failover, application reconnection and verification.

### 1.1 Failure domains and objectives

| Failure | HA response | DR/backup response | Business verification |
|---|---|---|---|
| SQL process/node failure | AG or FCI failover | Restore if topology unavailable | Request outcomes, reconnect |
| Shared storage failure | Independent AG replica | Offsite recovery | Ledger and balances |
| Region loss | Surviving site | DR promotion or restore | Settlement cutoff, external state |
| Accidental DELETE | Replicas normally reproduce change | PITR to independent database | Selective repair and reconciliation |
| Ransomware/credential compromise | Isolate affected domains | Immutable, separately authorized backups | Clean-room recovery and key trust |
| Network partition | Quorum and fencing | Approved DR escalation | Exactly one writable authority |

Illustrative objectives (not regulatory commitments): payment posting RPO zero for a covered single-node loss, RTO 5 minutes; regional catastrophe RPO 5 minutes, RTO 60 minutes; analytics RPO 1 hour, RTO 4 hours. Finance must approve potential regional data loss explicitly. Security and financial correctness are hard constraints, not expendable availability budgets.

```mermaid
flowchart LR
  A[Business impact analysis] --> B[Failure domains and objectives]
  B --> C[HA topology]
  B --> D[Independent backup and DR]
  C --> E[Application recovery contract]
  D --> E
  E --> F[Restore drills and reconciliation]
  F --> A
```

### 1.2 Recovery budget worksheet

RTO = detection + escalation + fencing + promotion/restore + reconnect + validation. Example: 2 + 3 + 4 + 12 + 4 + 5 = 30 minutes. Record actual phase durations in drills. A five-minute backup interval alone does not establish a five-minute RPO: backup duration, copy lag, failed jobs, missing keys and inaccessible storage matter. Measure the last independently recoverable commit, including evidence from the business request registry.

## 02. Architecture and internal mechanisms

### 2.1 Transaction log and recovery

SQL Server uses write-ahead logging: relevant log records must be hardened before dirty data pages are written. On recovery, the engine analyzes log state, redoes necessary changes and undoes uncommitted work (implementation details differ with Accelerated Database Recovery). A normally durable commit hardens its log before acknowledgement; delayed durability deliberately weakens this guarantee. Checkpoint is not a backup. Log truncation permits reuse of inactive virtual log files (VLFs), not automatic physical file shrinkage.

| Recovery model | Log backups | Point-in-time recovery | Typical use |
|---|---|---|---|
| SIMPLE | No | No, recover to data backup endpoint | Rebuildable staging |
| FULL | Yes, after establishing data backup baseline | Yes with intact log chain | Transactional systems |
| BULK_LOGGED | Yes | Restricted within log backup containing minimally logged operations | Controlled bulk windows |

Switching to SIMPLE breaks the log backup chain. After switching from SIMPLE to FULL or BULK_LOGGED, take a data backup to establish the log backup chain; prefer a new regular full backup for operational clarity. Switching between FULL and BULK_LOGGED does not itself break the chain. Do not switch models merely to shrink a log.

### 2.2 Backup types and recovery chain

A full database backup includes enough log to restore a consistent database. A differential captures extents changed since its differential base (normally the last non-copy-only full database backup). A log backup captures log records needed for sequential recovery; regular log backups can allow truncation subject to reuse blockers. Copy-only full backups do not reset the differential base; copy-only log backups preserve the regular log archive point. Full backups do not replace log backups or break the log chain.

```mermaid
flowchart LR
  F[Regular full] --> D[Differential based on F]
  F --> L1[Log backup 1]
  L1 --> L2[Log backup 2]
  L2 --> L3[Log backup 3]
  D --> R[Restore full and matching differential]
  L2 --> R
  L3 --> R
  R --> P[Recover at approved point]
  F -. independent .-> C[Copy-only full]
```

The diagram is conceptual: select log backups by LSN coverage, recovery fork and restored data-backup endpoint, not by the visual position or filename. `NORECOVERY` leaves the database ready for additional restores; `RECOVERY` makes it available and ends that restore sequence; `STANDBY` allows read-only access between restores using an undo file where supported. A tail-log backup can preserve unbacked log records if accessible; `WITH NORECOVERY` intentionally takes the source into restoring state. Never do that to a live primary merely as a diagnostic.

### 2.3 Availability Groups (AG)

An AG groups user databases for failover between SQL Server instances with separate database copies. Log transport, hardening and redo are separate stages. Synchronous commit waits for log hardening on participating synchronous replicas under normal synchronized operation; it does not wait for redo or guarantee read freshness. A disconnected synchronous replica can cease participating, so monitor synchronization and consider `REQUIRED_SYNCHRONIZED_SECONDARIES_TO_COMMIT` where applicable; stricter durability may reduce write availability. Asynchronous commit does not wait for remote hardening. Send and redo queues indicate different risks: unsent/unhardened log can affect RPO; unredone hardened log contributes to recovery time.

```mermaid
flowchart LR
  A[Client read write] --> L[AG listener]
  L --> P[Primary database]
  P -->|Log transport| S[Sync secondary harden]
  S -->|Acknowledgement| P
  S --> R[Redo and readable state]
  P -->|Async transport| D[Remote DR secondary]
  P --> B[Independent backups]
  Q[WSFC quorum and health] --- P
  Q --- S
  Q --- D
```

A traditional AG does not automatically synchronize instance logins, Agent jobs, credentials, linked servers or all server configuration. SQL Server 2022 contained AGs provide specific contained master/msdb capabilities; verify supported scope rather than assuming complete instance mobility. Standard edition Basic AGs have two replicas and one database per AG, without readable secondary or secondary backups. Full AG capabilities require appropriate edition/licensing.

### 2.4 FCI, log shipping and transactional replication

- **Failover Cluster Instance (FCI):** one active SQL Server instance identity moves between cluster nodes, typically using shared or supported replicated storage. Protects instance resources and node failure; shared storage remains a dependency. Existing client sessions are interrupted. An FCI-hosted AG replica does not support AG automatic failover.
- **Log shipping:** regular log backup, copy and restore jobs maintain a warm standby. Optional restore delay provides a window to detect logical errors; monitor each job and last restored recovery point. Promotion and client redirection are manual orchestration. The old primary must be fenced before enabling the new writer.
- **Transactional replication:** snapshot initialization, Log Reader Agent, distribution database and Distribution Agent propagate selected articles. Subscribers are not full physical database replicas; changes, permissions, objects and failover semantics depend on configuration. Use for integration or read distribution, not as an automatic substitute for HA or backups. Monitor undistributed commands, latency, agent errors and retention.

### 2.5 Quorum, fencing and client routing

WSFC quorum determines which partition of cluster membership can operate. Votes, dynamic quorum and witness configuration must match the actual failure domains. A witness is not a database copy. Validate cluster networking, AD/DNS, storage, witness reachability and failure combinations. Do not force quorum or start the isolated former primary just to restore connectivity. Fencing must prevent competing write authorities, including stale worker processes and external integrations.

An AG listener supplies a stable DNS name and port. Multi-subnet deployments need supported clients and `MultiSubnetFailover=True` where appropriate. Read-only routing requires readable secondary configuration, routing URLs and routing lists; connect through the listener with database name and `ApplicationIntent=ReadOnly`. ApplicationIntent is routing intent, not authorization. Secondary reads can lag; use the primary for read-after-write or authoritative balance checks. Test DNS, certificate SAN, Kerberos/SPNs, connection pooling and reconnect behavior.

## 03. Capability comparison matrices

| Mechanism | Protection scope | Failover | Data loss considerations | Important limitation |
|---|---|---|---|---|
| Backup/restore | Database/history | Manual/orchestrated | Last restorable commit | Recovery time depends on size and chain |
| Sync AG | Database group | Automatic when eligible; manual | Normally none for synchronized target and planned/automatic failover | Separate instance objects; latency |
| Async AG | Database group | Forced manual when unsynchronized | Potential loss | Remote transport lag |
| FCI | Instance | Cluster-managed | Depends on surviving storage | Storage failure domain |
| Log shipping | Database | Manual | Last restored log plus available logs | Copy/restore delay |
| Transactional replication | Selected articles | Custom | Distributor/subscriber lag | Not full database recovery |

| Failover mode | Target prerequisites | Data loss | Operational rule |
|---|---|---|---|
| Automatic AG | Synchronous, automatic mode on pair, synchronized, quorum and health conditions | No loss expected under supported conditions | Test policy and client reconnect |
| Planned manual AG | Synchronous synchronized target, quorum | No loss expected | Validate all databases before promotion |
| Forced AG | Authorized disaster decision; eligible surviving target | Possible | Fence former primary, quantify loss, reconcile |
| FCI failover | Healthy eligible node and storage/quorum | Storage-dependent | Verify instance and jobs |
| Log shipping promotion | Restore required logs, recover target | Depends on available chain | Disable old writer, redirect clients |

| Backup option | Benefit | Cost/risk |
|---|---|---|
| CHECKSUM | Detects certain corruption during backup/restore | CPU; not full logical integrity verification |
| COMPRESSION | Smaller transfers, often faster backup | CPU; measure on encrypted/compressed data |
| AES_256 encryption | Protects backup media | Restore requires matching certificate/key and private key |
| COPY_ONLY | Ad hoc recovery baseline without changing regular differential base | Must catalog separately |
| Striping | Parallel I/O | Every required stripe must be present |
| Immutable offsite copy | Protection against shared failure/credential compromise | Retention and retrieval costs |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A[Identify failure and objectives] --> B{Need instance mobility?}
  B -->|Yes| C[Evaluate FCI]
  B -->|No| D{Need low interruption database failover?}
  D -->|Yes| E[Evaluate AG and edition]
  D -->|No| F[Backup restore or log shipping]
  E --> G{Remote latency acceptable for sync?}
  G -->|Yes| H[Evaluate sync commit]
  G -->|No| I[Async DR with approved loss budget]
  C --> J[Independent backup and restore testing]
  F --> J
  H --> J
  I --> J
```

```mermaid
flowchart TD
  A[Incident] --> B{Logical corruption or deletion?}
  B -->|Yes| C[Preserve evidence and isolate writes]
  C --> D[Restore side by side to safe point]
  D --> E[Reconcile and repair]
  B -->|No| F{Healthy synchronized target?}
  F -->|Yes| G[Approved planned or automatic failover]
  F -->|No| H{Disaster declaration and fencing complete?}
  H -->|No| I[Escalate and preserve state]
  H -->|Yes| J[Assess loss and select DR recovery]
  G --> K[Verify service and business invariants]
  E --> K
  J --> K
```

Selection sequence: inventory business dependencies; quantify write latency and peak log generation; identify shared storage, power, network and identity risks; compare edition and operational capability; choose backup frequency from recoverability tests; model failover quorum; test with representative workload; record accepted residual risk. Read scaling is not necessarily HA. Cross-database workflows need consistency across databases and external systems, not simply synchronized individual databases.

## 05. Practical implementation examples and failure-injection laboratories

### Lab A — isolated database and baseline

Run only on a disposable SQL Server 2022 instance. Use SSMS/sqlcmd with `GO` support. Requires appropriate DBA rights, SQL Server service account access to backup directory, disk capacity, and separate restore filenames. Examples use Windows `C:\SQLLab\` and `C:\SQLLab\restore\`; create directories and grant restricted service-account access first. Use a fresh directory per run; never reuse production files. Do not enable unrestricted client access. Disable unrelated backup jobs for this isolated database only to keep the teaching chain deterministic.

```sql
USE master;
GO
IF DB_ID(N'HadrDecisionLab') IS NOT NULL
    THROW 51000, 'Lab database already exists; use a fresh environment.', 1;
GO
CREATE DATABASE HadrDecisionLab;
GO
ALTER DATABASE HadrDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE HadrDecisionLab SET RECOVERY FULL;
ALTER DATABASE HadrDecisionLab SET DELAYED_DURABILITY = DISABLED;
GO
USE HadrDecisionLab;
GO
CREATE TABLE dbo.Payment
(
    PaymentId bigint NOT NULL PRIMARY KEY,
    RequestId uniqueidentifier NOT NULL UNIQUE,
    TenantId int NOT NULL,
    Currency char(3) NOT NULL,
    Amount decimal(19,4) NOT NULL CHECK (Amount > 0),
    CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME()
);
CREATE TABLE dbo.Posting
(
    PaymentId bigint NOT NULL REFERENCES dbo.Payment(PaymentId),
    LineNo tinyint NOT NULL CHECK (LineNo IN (1,2)),
    SignedAmount decimal(19,4) NOT NULL CHECK (SignedAmount <> 0),
    PRIMARY KEY (PaymentId, LineNo)
);
GO
CREATE OR ALTER PROCEDURE dbo.PostPayment
    @PaymentId bigint, @RequestId uniqueidentifier,
    @TenantId int, @Currency char(3), @Amount decimal(19,4)
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT <> 0 THROW 51001, 'Procedure requires transaction ownership.', 1;
    BEGIN TRY
        BEGIN TRAN;
        IF EXISTS (SELECT 1 FROM dbo.Payment WITH (UPDLOCK,HOLDLOCK)
                   WHERE RequestId = @RequestId)
        BEGIN
            IF NOT EXISTS (SELECT 1 FROM dbo.Payment WHERE RequestId=@RequestId
                AND PaymentId=@PaymentId AND TenantId=@TenantId
                AND Currency=@Currency AND Amount=@Amount)
                THROW 51002, 'Request identity payload mismatch.', 1;
        END
        ELSE
        BEGIN
            INSERT dbo.Payment(PaymentId,RequestId,TenantId,Currency,Amount)
            VALUES(@PaymentId,@RequestId,@TenantId,@Currency,@Amount);
            INSERT dbo.Posting VALUES(@PaymentId,1,-@Amount),(@PaymentId,2,@Amount);
        END;
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
EXEC dbo.PostPayment 1,'00000000-0000-0000-0000-000000000001',1,'SGD',100.00;
GO
```

Expected: one payment, two postings, net zero. This is a simplified accounting teaching model, not a complete ledger. Production identity must come from authenticated tenant context; validate all input and permission boundaries separately.

### Lab B — regular full, log, differential and copy-only backup

Use unique paths on fresh storage. `INIT` overwrites backup sets on the specified media; use only the explicitly dedicated lab paths. `CHECKSUM` and `COMPRESSION` are requested; confirm edition and configuration support.

```sql
BACKUP DATABASE HadrDecisionLab TO DISK=N'C:\SQLLab\full.bak'
WITH INIT, CHECKSUM, COMPRESSION, STATS=10;
GO
EXEC HadrDecisionLab.dbo.PostPayment 2,'00000000-0000-0000-0000-000000000002',1,'SGD',250.00;
BACKUP LOG HadrDecisionLab TO DISK=N'C:\SQLLab\log01.trn'
WITH INIT, CHECKSUM, COMPRESSION;
GO
BACKUP DATABASE HadrDecisionLab TO DISK=N'C:\SQLLab\adhoc.bak'
WITH COPY_ONLY, INIT, CHECKSUM, COMPRESSION;
GO
BACKUP DATABASE HadrDecisionLab TO DISK=N'C:\SQLLab\diff.bak'
WITH DIFFERENTIAL, INIT, CHECKSUM, COMPRESSION;
GO
EXEC HadrDecisionLab.dbo.PostPayment 3,'00000000-0000-0000-0000-000000000003',2,'SGD',75.00;
BACKUP LOG HadrDecisionLab TO DISK=N'C:\SQLLab\log02.trn'
WITH INIT, CHECKSUM, COMPRESSION;
GO
```

Expected: source contains three payments totaling SGD 425.00; differential contains state through payment 2 and is based on regular full, not copy-only full. Inspect actual metadata rather than assuming.

### Lab C — catalog, chain verification and side-by-side restore

```sql
SELECT bs.backup_set_id, bs.type, bs.is_copy_only,
       bs.backup_start_date, bs.backup_finish_date,
       bs.first_lsn, bs.last_lsn, bs.checkpoint_lsn,
       bs.database_backup_lsn, bs.differential_base_lsn,
       bs.first_recovery_fork_guid, bs.last_recovery_fork_guid,
       bs.has_backup_checksums, bs.backup_size, bs.compressed_backup_size,
       bmf.physical_device_name
FROM msdb.dbo.backupset AS bs
JOIN msdb.dbo.backupmediafamily AS bmf ON bs.media_set_id=bmf.media_set_id
WHERE bs.database_name=N'HadrDecisionLab'
ORDER BY bs.backup_finish_date, bs.backup_set_id;
GO
RESTORE HEADERONLY FROM DISK=N'C:\SQLLab\full.bak';
RESTORE FILELISTONLY FROM DISK=N'C:\SQLLab\full.bak';
RESTORE VERIFYONLY FROM DISK=N'C:\SQLLab\full.bak' WITH CHECKSUM;
RESTORE VERIFYONLY FROM DISK=N'C:\SQLLab\diff.bak' WITH CHECKSUM;
RESTORE VERIFYONLY FROM DISK=N'C:\SQLLab\log02.trn' WITH CHECKSUM;
GO
```

`VERIFYONLY` checks backup readability/completeness and available checksums; it is not a restore or CHECKDB. Validate recovery fork, database identity, differential base, ordered log coverage, media position and all stripes. Do not simply equate adjacent `first_lsn` and `last_lsn` because valid coverage can overlap. msdb history is helpful but is not proof that media is accessible. Restore commands below assume default logical names shown by FILELISTONLY; substitute actual names and unique destination paths. Do not use REPLACE.

```sql
USE master;
GO
RESTORE DATABASE HadrLab_Restore
FROM DISK=N'C:\SQLLab\full.bak'
WITH MOVE N'HadrDecisionLab' TO N'C:\SQLLab\restore\HadrLab_Restore.mdf',
     MOVE N'HadrDecisionLab_log' TO N'C:\SQLLab\restore\HadrLab_Restore.ldf',
     NORECOVERY, CHECKSUM, STATS=10;
RESTORE DATABASE HadrLab_Restore FROM DISK=N'C:\SQLLab\diff.bak'
WITH NORECOVERY, CHECKSUM;
RESTORE LOG HadrLab_Restore FROM DISK=N'C:\SQLLab\log02.trn'
WITH NORECOVERY, CHECKSUM;
RESTORE DATABASE HadrLab_Restore WITH RECOVERY;
GO
DBCC CHECKDB(N'HadrLab_Restore') WITH NO_INFOMSGS, ALL_ERRORMSGS;
SELECT COUNT_BIG(*) AS PaymentCount, SUM(Amount) AS Total
FROM HadrLab_Restore.dbo.Payment;
GO
```

Expected three payments and 425.00 total. Alternative chain: full + log01 + log02, no differential. Do not restore log01 after the differential if its endpoint precedes the restored state. If unexpected intervening backups exist, select the complete chain from headers. A restore on another instance must also validate users/logins, keys, jobs and database owner.

### Lab D — point-in-time recovery after logical deletion

Use a marked transaction to make the recovery boundary reproducible without wall-clock races. The mark is logged when the transaction modifies data. This intentionally deletes synthetic data; only run on HadrDecisionLab.

```sql
USE HadrDecisionLab;
GO
BEGIN TRANSACTION LabBadDelete WITH MARK N'Before destructive lab operation';
DELETE dbo.Posting WHERE PaymentId=3;
DELETE dbo.Payment WHERE PaymentId=3;
COMMIT;
GO
BACKUP LOG HadrDecisionLab TO DISK=N'C:\SQLLab\log03.trn'
WITH INIT, CHECKSUM, COMPRESSION;
GO
USE master;
GO
RESTORE DATABASE HadrLab_PITR FROM DISK=N'C:\SQLLab\full.bak'
WITH MOVE N'HadrDecisionLab' TO N'C:\SQLLab\restore\HadrLab_PITR.mdf',
     MOVE N'HadrDecisionLab_log' TO N'C:\SQLLab\restore\HadrLab_PITR.ldf',
     NORECOVERY, CHECKSUM;
RESTORE DATABASE HadrLab_PITR FROM DISK=N'C:\SQLLab\diff.bak' WITH NORECOVERY, CHECKSUM;
RESTORE LOG HadrLab_PITR FROM DISK=N'C:\SQLLab\log02.trn' WITH NORECOVERY, CHECKSUM;
RESTORE LOG HadrLab_PITR FROM DISK=N'C:\SQLLab\log03.trn'
WITH STOPBEFOREMARK=N'LabBadDelete', RECOVERY, CHECKSUM;
GO
SELECT COUNT_BIG(*) AS RecoveredPayments,SUM(Amount) AS Total FROM HadrLab_PITR.dbo.Payment;
```

Expected: PITR contains three payments, source contains two. For time-based recovery use `STOPAT = 'yyyy-mm-ddThh:mm:ss.mmm'` with the approved actual source-local recovery timestamp, consistent on the relevant restore sequence; use the same target on log restores, stop once target reached, and verify timezone/DST mapping. Never assume an application UTC timestamp is the engine's restore-time basis. For a multi-database marked transaction, ensure the mark was recorded in every participating database. Side-by-side recovery allows selective repair without discarding later legitimate activity. Do not copy restored rows into live banking tables without approval and reconciliation.

### Lab E — tail-log backup and latest recovery

Run last among source-writing backup labs, or use a dedicated fresh clone. This deliberately leaves the original lab database in RESTORING. Stop writers and confirm all earlier media first.

```sql
USE HadrDecisionLab;
GO
EXEC dbo.PostPayment 4,'00000000-0000-0000-0000-000000000004',2,'SGD',10.00;
GO
USE master;
GO
BACKUP LOG HadrDecisionLab TO DISK=N'C:\SQLLab\tail.trn'
WITH NORECOVERY, INIT, CHECKSUM;
GO
RESTORE DATABASE HadrLab_Latest FROM DISK=N'C:\SQLLab\full.bak'
WITH MOVE N'HadrDecisionLab' TO N'C:\SQLLab\restore\HadrLab_Latest.mdf',
     MOVE N'HadrDecisionLab_log' TO N'C:\SQLLab\restore\HadrLab_Latest.ldf',
     NORECOVERY, CHECKSUM;
RESTORE DATABASE HadrLab_Latest FROM DISK=N'C:\SQLLab\diff.bak' WITH NORECOVERY, CHECKSUM;
RESTORE LOG HadrLab_Latest FROM DISK=N'C:\SQLLab\log02.trn' WITH NORECOVERY,CHECKSUM;
RESTORE LOG HadrLab_Latest FROM DISK=N'C:\SQLLab\log03.trn' WITH NORECOVERY,CHECKSUM;
RESTORE LOG HadrLab_Latest FROM DISK=N'C:\SQLLab\tail.trn' WITH RECOVERY,CHECKSUM;
GO
SELECT COUNT_BIG(*) AS PaymentCount,SUM(Amount) AS Total FROM HadrLab_Latest.dbo.Payment;
```

Expected latest state: payments 1,2,4; total 360.00. If log inaccessible or media damaged, tail capture may be impossible. Record actual loss; do not assume `NO_TRUNCATE` or `CONTINUE_AFTER_ERROR` repairs damage. Those options belong to incident-specific salvage procedures. Use `HadrLab_Latest` for subsequent read/write standalone labs, not the source in RESTORING.

### Lab F — encrypted backup and independent key recovery

Run on the restored `HadrLab_Latest`. The following is a SQLCMD-mode template: inject strong unique passwords through an approved secret provisioning process, never commit substituted scripts or log passwords. If master already has a database master key, reuse it under DBA control; do not replace it. Key export paths must not exist. Store key material separately from backup media, with access review and dual custody.

```sql
USE master;
GO
IF NOT EXISTS (SELECT 1 FROM sys.symmetric_keys WHERE name=N'##MS_DatabaseMasterKey##')
    CREATE MASTER KEY ENCRYPTION BY PASSWORD='$(MasterKeyPassword)';
GO
CREATE CERTIFICATE HadrLabBackupCert WITH SUBJECT='Disposable HADR lab backup protector';
GO
BACKUP CERTIFICATE HadrLabBackupCert
TO FILE='C:\SQLLab\key\HadrLabBackupCert.cer'
WITH PRIVATE KEY
(
    FILE='C:\SQLLab\key\HadrLabBackupCert.pvk',
    ENCRYPTION BY PASSWORD='$(ExportPassword)'
);
GO
BACKUP DATABASE HadrLab_Latest TO DISK=N'C:\SQLLab\encrypted.bak'
WITH COPY_ONLY, INIT, CHECKSUM, COMPRESSION,
ENCRYPTION (ALGORITHM=AES_256, SERVER CERTIFICATE=HadrLabBackupCert);
GO
```

On a separate isolated restore instance, create its master key if absent and import the certificate with private key using its export password. The original thumbprint, not the certificate name, identifies the protector. If TDE was enabled on the source, also provision the original TDE protector and other required keys. Never remove a production certificate to simulate failure.

```sql
USE master;
GO
-- On the separate restore instance only; if no master key exists:
IF NOT EXISTS (SELECT 1 FROM sys.symmetric_keys WHERE name=N'##MS_DatabaseMasterKey##')
    CREATE MASTER KEY ENCRYPTION BY PASSWORD='$(TargetMasterKeyPassword)';
GO
CREATE CERTIFICATE HadrLabImportedCert FROM FILE='C:\SQLLab\key\HadrLabBackupCert.cer'
WITH PRIVATE KEY (FILE='C:\SQLLab\key\HadrLabBackupCert.pvk',
                  DECRYPTION BY PASSWORD='$(ExportPassword)');
GO
RESTORE FILELISTONLY FROM DISK=N'C:\SQLLab\encrypted.bak';
RESTORE VERIFYONLY FROM DISK=N'C:\SQLLab\encrypted.bak' WITH CHECKSUM;
-- Use actual logical names returned by FILELISTONLY.
RESTORE DATABASE HadrLab_EncryptedRestore FROM DISK=N'C:\SQLLab\encrypted.bak'
WITH MOVE N'HadrDecisionLab' TO N'C:\SQLLab\restore\HadrLab_EncryptedRestore.mdf',
     MOVE N'HadrDecisionLab_log' TO N'C:\SQLLab\restore\HadrLab_EncryptedRestore.ldf',
     RECOVERY, CHECKSUM;
GO
DBCC CHECKDB(N'HadrLab_EncryptedRestore') WITH NO_INFOMSGS, ALL_ERRORMSGS;
```

Expected: restore fails without the required protector on the clean target, succeeds after import, and preserves three payments totaling 360.00. Keep historical protectors until every dependent backup expires, including legal holds. Test key retrieval in clean-room drills. Encryption does not replace immutable retention or TLS.

### Lab G — missing log and recovery-chain failure injection

Use copied media and a new restore database (unique name and MOVE destinations as in Lab C). Restore full with NORECOVERY, deliberately omit log01 and attempt log02. Expect a gap error if log02 does not cover the full backup endpoint; confirm actual LSN coverage in headers. Restore log01 and then log02, recover and reconcile. Repeat with a differential from a different full backup base and expect rejection. Never delete original media to simulate a missing file. A successful unexpected restore indicates overlap or a different chain; investigate rather than treating it as proof of missing-log tolerance.

### Lab H — AG topology, planned failover and routing

Infrastructure-dependent lab; not executable on a single instance. Provision an isolated two-node WSFC, approved witness and independent disks; enable Always On on both SQL instances and restart as required. Confirm domain/service account endpoint authentication, firewall, DNS and SQL edition. Use a fresh full-recovery database `HadrAgLab` with the schema and initial data from Lab A (change database name). Take a full and log backup and restore them on the second instance WITH NORECOVERY; keep writes stopped until joined. The endpoint examples assume dedicated port 5022 and trusted domain service identities; if identities differ, create their Windows logins and grant CONNECT on the endpoint on the receiving instances. Do not create a second mirroring endpoint if one already exists.

```sql
-- On each dedicated instance, after checking existing endpoints:
CREATE ENDPOINT HadrEndpoint STATE=STARTED
AS TCP (LISTENER_PORT=5022)
FOR DATABASE_MIRRORING (ROLE=ALL, AUTHENTICATION=WINDOWS NEGOTIATE,
                        ENCRYPTION=REQUIRED ALGORITHM AES);
GO
-- On initial primary; replace names and URLs with actual infrastructure.
CREATE AVAILABILITY GROUP HadrLabAG
WITH (CLUSTER_TYPE=WSFC, AUTOMATED_BACKUP_PREFERENCE=PRIMARY)
FOR DATABASE HadrAgLab
REPLICA ON
 N'SQLNODE1' WITH (ENDPOINT_URL=N'TCP://sqlnode1.lab.example:5022',
    AVAILABILITY_MODE=SYNCHRONOUS_COMMIT, FAILOVER_MODE=AUTOMATIC,
    SEEDING_MODE=MANUAL, SECONDARY_ROLE(ALLOW_CONNECTIONS=READ_ONLY)),
 N'SQLNODE2' WITH (ENDPOINT_URL=N'TCP://sqlnode2.lab.example:5022',
    AVAILABILITY_MODE=SYNCHRONOUS_COMMIT, FAILOVER_MODE=AUTOMATIC,
    SEEDING_MODE=MANUAL, SECONDARY_ROLE(ALLOW_CONNECTIONS=READ_ONLY));
GO
-- On secondary, after preparing database with NORECOVERY:
ALTER AVAILABILITY GROUP HadrLabAG JOIN;
ALTER DATABASE HadrAgLab SET HADR AVAILABILITY GROUP=HadrLabAG;
GO
```

Readable secondaries in this example require full AG edition capabilities. For Standard Basic AG omit readable secondary and routing configuration. Configure listener on primary through cluster-authorized tooling; this static IPv4 example requires a reserved address, subnet, AD permissions and DNS registration in the actual lab. Addresses below are documentation examples, not usable allocations.

```sql
-- Primary, after infrastructure team supplies correct IP and subnet:
ALTER AVAILABILITY GROUP HadrLabAG ADD LISTENER N'HadrLabListener'
(WITH IP ((N'192.0.2.50',N'255.255.255.0')), PORT=1433);
GO
ALTER AVAILABILITY GROUP HadrLabAG MODIFY REPLICA ON N'SQLNODE1'
WITH (SECONDARY_ROLE (READ_ONLY_ROUTING_URL=N'TCP://sqlnode1.lab.example:1433'));
ALTER AVAILABILITY GROUP HadrLabAG MODIFY REPLICA ON N'SQLNODE2'
WITH (SECONDARY_ROLE (READ_ONLY_ROUTING_URL=N'TCP://sqlnode2.lab.example:1433'));
ALTER AVAILABILITY GROUP HadrLabAG MODIFY REPLICA ON N'SQLNODE1'
WITH (PRIMARY_ROLE (READ_ONLY_ROUTING_LIST=(N'SQLNODE2',N'SQLNODE1')));
ALTER AVAILABILITY GROUP HadrLabAG MODIFY REPLICA ON N'SQLNODE2'
WITH (PRIMARY_ROLE (READ_ONLY_ROUTING_LIST=(N'SQLNODE1',N'SQLNODE2')));
GO
```

Connection string examples (Microsoft.Data.SqlClient; deploy trusted certificate and actual name):

```text
Server=HadrLabListener.lab.example,1433;Database=HadrAgLab;Integrated Security=True;Encrypt=True;TrustServerCertificate=False;MultiSubnetFailover=True;ApplicationIntent=ReadWrite;
Server=HadrLabListener.lab.example,1433;Database=HadrAgLab;Integrated Security=True;Encrypt=True;TrustServerCertificate=False;MultiSubnetFailover=True;ApplicationIntent=ReadOnly;
```

On each connection inspect `SELECT @@SERVERNAME, sys.fn_hadr_is_primary_replica(N'HadrAgLab');`. Read routing must never be relied upon to prohibit writes; enforce least privilege. Before planned failover verify all databases are synchronized, target synchronous and quorum healthy, no suspended data movement, and operational approval. Connect directly to the intended secondary, not listener, for the command.

```sql
-- Only on verified synchronized target, isolated approved lab:
ALTER AVAILABILITY GROUP HadrLabAG FAILOVER;
GO
```

Measure client-visible interruption with a bounded probe that submits unique request IDs. Reconnect through listener, verify new primary role, reconcile every acknowledged request and retry unknown outcomes by stable ID. Test automatic failover separately by stopping the primary SQL service through the approved lab controller after confirming target eligibility. Restore original service, verify it rejoins as secondary; never assume immediate failback is safe.

### Lab I — remote asynchronous replica and forced failover tabletop

Extend Lab H only in a separately provisioned multi-site topology. Set remote replica asynchronous/manual, monitor send queue and commit timestamps. In a planned exercise suspend data movement on the remote secondary using `ALTER DATABASE HadrAgLab SET HADR SUSPEND;`, generate bounded synthetic writes on primary, observe queue growth, and `ALTER DATABASE HadrAgLab SET HADR RESUME;` on that secondary. Watch log capacity; stop test if threshold exceeded. Verify convergence. For region-loss exercise, use a disposable cluster and infrastructure fencing, never an active production cluster. Record last acknowledged request set, stop or isolate old authority, establish supported quorum and have incident owner explicitly accept possible loss. The emergency command on the designated surviving secondary is shown for recognition, **not a routine execution step**:

```sql
-- Disaster-only, approved and fenced isolated topology:
ALTER AVAILABILITY GROUP HadrLabAG FORCE_FAILOVER_ALLOW_DATA_LOSS;
```

Forced failover may create a divergent recovery fork; keep former primary isolated, preserve evidence, assess missing transactions, and reseed/rejoin only under a reviewed recovery plan. Do not simply resume all replicas or fail back. Test lost acknowledged requests and external payment confirmations independently. Prefer planned no-loss failover when feasible.

### Lab J — log shipping and delayed recovery

Separate two-instance SQL Agent lab. Configure via SSMS log shipping wizard using a dedicated FULL recovery database and backup share accessible to required service accounts. Set backup/copy/restore intervals (illustrative 2/2/2 minutes), optional 10-minute restore delay and alerts based on expected total lag. Ensure no competing unmanaged log backup job creates gaps in the shipped media. On monitoring instance (or relevant local msdb):

```sql
SELECT primary_server,primary_database,last_backup_file,last_backup_date,
       backup_threshold,threshold_alert_enabled
FROM msdb.dbo.log_shipping_monitor_primary;
SELECT secondary_server,secondary_database,last_copied_file,last_restored_file,
       last_copied_date,last_restored_date,last_restored_latency,
       restore_threshold,threshold_alert_enabled
FROM msdb.dbo.log_shipping_monitor_secondary;
```

Inject copy failure by stopping only the lab copy job; verify alert, resume job, observe catch-up. Inject logical deletion on primary while standby delay is active; stop restore before bad log is applied, recover to an approved point using retained media. For planned promotion quiesce writers, capture final tail if possible, copy/restore outstanding logs in order, disable shipping jobs and fence old primary, then recover target (`RESTORE DATABASE HadrShipLab WITH RECOVERY;` only after verification). Redirect clients and reconcile. Reversal requires a new validated shipping chain, not simply restarting old jobs.

### Lab K — FCI and transactional replication validation

FCI lab: separately provision validated WSFC and supported shared/replicated storage, install FCI and add node through SQL setup; test planned move through Failover Cluster Manager, then isolated node outage. Verify virtual server name, databases, Agent jobs, logins, storage reachability and application reconnect. Capture cluster logs and elapsed phase times. Do not simulate storage destruction in shared infrastructure.

Replication lab: separately provision publisher, distributor and subscriber via supported SSMS wizard; publish a synthetic Payment article with primary key, initialize subscriber, start agents, insert/update/delete synthetic rows, and verify ordered delivery and expected latency. Use Replication Monitor and tracer tokens. Stop only lab Distribution Agent, verify backlog and recover. Test schema change compatibility and reinitialization. A subscriber is not a full database recovery image and must not become a writer without a separately designed failover protocol. These two labs are infrastructure procedures, not complete unattended installation scripts.

### Lab L — financial reconciliation and cleanup

Run on each recovered database (substitute context). Compare against independent expected request manifest; count and totals alone can hide offsetting discrepancies.

```sql
USE HadrLab_Latest;
GO
IF EXISTS (
    SELECT p.PaymentId FROM dbo.Payment p
    LEFT JOIN dbo.Posting j ON j.PaymentId=p.PaymentId
    GROUP BY p.PaymentId,p.Amount
    HAVING COUNT(j.LineNo)<>2 OR SUM(j.SignedAmount)<>0
       OR MIN(j.SignedAmount)<>-p.Amount OR MAX(j.SignedAmount)<>p.Amount
) THROW 51010,'Unbalanced or incomplete posting',1;
SELECT TenantId,Currency,COUNT_BIG(*) AS Payments,SUM(Amount) AS GrossAmount
FROM dbo.Payment GROUP BY TenantId,Currency;
DECLARE @Expected TABLE (PaymentId bigint PRIMARY KEY,Amount decimal(19,4));
INSERT @Expected VALUES(1,100),(2,250),(4,10);
IF EXISTS (SELECT PaymentId,Amount FROM @Expected EXCEPT SELECT PaymentId,Amount FROM dbo.Payment)
 OR EXISTS (SELECT PaymentId,Amount FROM dbo.Payment EXCEPT SELECT PaymentId,Amount FROM @Expected)
    THROW 51011,'Unexpected recovered payment set',1;
GO
```

For PITR use expected IDs 1,2,3; for a real drill compare full request identity, tenant, currency, amount, posting and external acknowledgement. Retain test evidence. Cleanup only exact disposable databases after closing sessions; remove AG membership, listener, replication and shipping through approved lab teardown before dropping associated databases. Do not remove keys before dependent media is retired. No automatic destructive cleanup script is provided.

## 06. Enterprise scenarios and operational runbooks

### 6.1 Banking architecture and continuity contracts

```mermaid
flowchart TD
  C[Clients and payment rails] --> G[Gateway with idempotency]
  G --> P[Primary site writer]
  P --> S[Local synchronous replica]
  P --> D[Remote asynchronous replica]
  P --> O[Independent encrypted immutable backups]
  O --> X[Clean room restore environment]
  D --> V[DR promotion after fencing]
  X --> R[Reconciliation and release gates]
  V --> R
  S --> R
  R --> C
```

| Service | Continuity design | Critical verification |
|---|---|---|
| Payment authorization | Local sync AG, stable request key, regional DR | No double debit, resolve unknown outcomes |
| Core journal | Fully durable commit, encrypted independent backups | Balanced postings by currency and entity |
| Settlement batch | Durable checkpoints, delayed recovery where justified | Cutoff, manifest and totals |
| Customer inquiry | Read routing only for stale-tolerant queries | Tenant authorization, freshness budget |
| Integration relay | Transactional outbox/inbox, durable external receipts | Replay gaps, no duplicate effects |
| Reporting warehouse | Log shipping/replication or reload | Reconcile watermark and source totals |

Keep application, database, message broker and payment processor recovery contracts separate. A restored inbox/outbox may forget already published or consumed events. Retain independent external receipts; quarantine replay until reconciliation. Never treat a missing local row after forced failover as proof a payment did not execute externally. Reconcile by immutable request ID and obtain authoritative external status before resubmitting or compensating. Use controlled compensating entries, never silently rewrite historical financial facts.

### 6.2 Runbooks

Each incident record must contain UTC timestamps, owner, severity, scope, approved recovery point, command evidence, decision maker, actual RPO/RTO and validation sign-off. Separate technical operator from authorization for data-loss decisions.

| Runbook | Trigger and evidence | Mitigation | Verification / escalation |
|---|---|---|---|
| A — local AG failover | Primary unavailable; cluster role, replica state, listener probes | Allow eligible automatic failover or approved planned action | Writer role, client reconnect, all DBs healthy, request manifest |
| B — region outage | Site unavailable; network/witness/replica evidence | Fence former writer, establish quorum using approved cluster procedure, authorize loss if forced | Compare remote durable point to external receipts; isolate former primary |
| C — accidental deletion | Audit and transaction evidence, affected identifiers | Stop damaging workflow, preserve logs, side-by-side PITR | CHECKDB, compare affected rows, approved selective correction |
| D — failed log backup | Job error, inaccessible media, reuse wait | Repair destination/credentials, secure capacity, retry regular log backup | Chain coverage and offsite copy; no model change or routine shrink |
| E — replica lag | Queue size, send/redo rate, network/storage, log growth | Throttle bulk workload, fix bottleneck, resume after cause resolved | RPO/RTO estimate and actual catch-up; capacity guardrails |
| F — ransomware | Security alert, abnormal admin activity | Isolate, preserve evidence, rotate credentials, clean-room recovery | Independent backup authenticity, key trust, security sign-off |
| G — FCI failure | Cluster resource status, storage path, node health | Approved resource-group move or repair | Instance identity, Agent jobs, database consistency |
| H — failed recovery | Missing media, wrong fork, missing certificate, checksum failure | Stop, locate alternate verified chain or earlier recovery point | Document new loss bound; obtain owner approval before service |
| I — failback | DR site stable, primary site repaired | Rebuild/reseed former primary, synchronize, planned migration | Reconciliation, routing, rollback plan and renewed backup evidence |

Incident commander sequence: declare → preserve evidence → establish exclusive authority → recover → validate → release gradually → reconcile → postmortem. Failback is a separate change, not an automatic reversal. Stop if fencing cannot be established, data loss exceeds approval, recovery integrity fails, or credentials remain compromised.

## 07. Performance, security and operations

### 7.1 Read-only health queries

Run under least-privilege monitoring identity. SQL Server 2022 server-scoped performance DMVs generally require VIEW SERVER PERFORMANCE STATE; verify each DMV and msdb grants. Do not give application accounts sysadmin. On the primary, AG DMV rows include remote observations which can be stale; on secondary visibility is limited. Include collection time and replica role.

```sql
SELECT SYSUTCDATETIME() AS SampleUtc, ag.name AS AGName,
       ar.replica_server_name, adc.database_name,
       rs.role_desc, rs.connected_state_desc,
       drs.is_local,drs.synchronization_state_desc,
       drs.synchronization_health_desc,drs.is_suspended,
       drs.log_send_queue_size AS SendQueueKB,drs.log_send_rate AS SendKBps,
       drs.redo_queue_size AS RedoQueueKB,drs.redo_rate AS RedoKBps,
       drs.last_hardened_time,drs.last_redone_time,drs.last_commit_time,
       drs.redo_queue_size*1.0/NULLIF(drs.redo_rate,0) AS ApproxRedoSeconds
FROM sys.dm_hadr_database_replica_states drs
JOIN sys.availability_groups ag ON ag.group_id=drs.group_id
JOIN sys.availability_replicas ar ON ar.replica_id=drs.replica_id
JOIN sys.availability_databases_cluster adc ON adc.group_database_id=drs.group_database_id
LEFT JOIN sys.dm_hadr_availability_replica_states rs
 ON rs.replica_id=drs.replica_id AND rs.group_id=drs.group_id;
GO
SELECT name,recovery_model_desc,state_desc,log_reuse_wait_desc
FROM sys.databases WHERE database_id>4;
GO
SELECT d.name,ls.total_log_size_mb,ls.active_log_size_mb,
       ls.total_vlf_count,ls.log_truncation_holdup_reason,ls.log_backup_time
FROM sys.databases d CROSS APPLY sys.dm_db_log_stats(d.database_id) ls
WHERE d.state=0 AND d.database_id>4;
GO
```

Queue/rate is an approximate drain-time model, not guaranteed failover time. Redo rate may vary or be zero; NULL means unavailable estimate, not zero risk. Potential loss depends on unhardened log, workload generation and observation freshness, not merely send duration. A timestamp can be old during idle periods. Corroborate with workload probes and role state.

```sql
-- Most recent successful regular full/log recorded on this instance only.
SELECT d.name,
 MAX(CASE WHEN b.type='D' AND b.is_copy_only=0 THEN b.backup_finish_date END) AS LastFull,
 MAX(CASE WHEN b.type='I' THEN b.backup_finish_date END) AS LastDiff,
 MAX(CASE WHEN b.type='L' AND b.is_copy_only=0 THEN b.backup_finish_date END) AS LastLog
FROM sys.databases d LEFT JOIN msdb.dbo.backupset b ON b.database_name=d.name
WHERE d.database_id>4 GROUP BY d.name;
```

Aggregate across replicas and backup repositories; names can be reused, so correlate database identity/fork. On SQL Server 2022 secondary AG backups have restrictions: copy-only full and log backups supported subject to replica state; differential backups not supported on secondary. Backup preference is advisory; jobs must explicitly honor it. A regular full and differential strategy should schedule those on primary. Example for AG-aware log job (evaluate per database on every replica):

```sql
IF sys.fn_hadr_backup_is_preferred_replica(N'HadrAgLab')=1
BEGIN
    -- Supply unique destination via approved job configuration.
    BACKUP LOG HadrAgLab TO DISK=N'C:\SQLLab\unique-log-backup.trn'
    WITH CHECKSUM,COMPRESSION;
END;
```

Avoid reusing the sample filename in real jobs. Ensure successful backups regardless of role transition, coordinate with log shipping or other log backup consumers, and test recovery from media taken on different replicas. SQL Server 2025 changes some secondary backup capabilities; do not apply newer syntax or behavior to 2022 without verification.

### 7.2 Monitoring and alerting policy

| Signal | Illustrative trigger | Response |
|---|---|---|
| Last recoverable point age | Approaches 5-minute DR budget | Page continuity owner; verify offsite media |
| Log backup failures | Two expected intervals missed | Repair job, check log reuse and capacity |
| Sync replica not synchronized | Sustained 60 seconds on critical DB | Page DBA; evaluate durability policy |
| Send/redo backlog | Forecast exceeds approved RPO/RTO | Check rate, network, log and redo bottlenecks |
| Log free space | Below workload-specific safety headroom | Capacity response; investigate reuse blockers |
| Listener probe | Repeated failed authorized synthetic transactions | Correlate DNS, cluster, authentication |
| Restore test overdue | Missed scheduled drill | Escalate recovery assurance gap |
| Key expiry/rotation | Before approved deadline | Verify historical key retention and restore |
| Financial discrepancies | Any unexplained mismatch | Stop affected workflow, reconcile |

Use multiple samples, customer impact and role-aware suppression; never suppress actual safety invariant failures. Collect `AlwaysOn_health` XE, SQL error logs, Windows cluster events, Agent job history and application traces with restricted access. Monitor `HADR_SYNC_COMMIT`, log send/redo rates, log flush latency, network throughput and CPU using interval baselines (Guide 11). High synchronous commit latency may be network or remote log I/O; verify before changing availability mode. Changing sync to async changes the durability contract and requires explicit authorization.

### 7.3 Capacity and recovery planning

Estimate backup transfer time = compressed bytes / effective sustained throughput. Example: 600 GiB / 200 MiB/s = 3,072 seconds (51.2 minutes), excluding initialization, log application, CHECKDB and service validation. A 60-minute RTO might require pre-seeded standby or faster storage. Measure actual restore throughput, not backup throughput. Estimate redo backlog drain under no new work as queue KB / redo KB/s; under ongoing workload use net drain rate. Allocate log capacity for longest expected backup/replica interruption plus peak generation and margin; do not assume truncation is immediate after backup. Pre-size files, monitor autogrowth, test I/O and network contention during backups and CHECKDB. Compression ratio = uncompressed backup bytes / compressed bytes; measure CPU and restore speed with representative encrypted data.

### 7.4 Independent backup protection and system recovery

Use multiple copies across failure domains, including one immutable/offline copy and verified restore evidence. Separate backup writers from deletion/retention administrators, use encryption at rest and in transit, and store key exports and recovery credentials in separate protected custody. Test recovery without access to original domain or cloud account. Retain full/diff/log dependencies as a unit; legal hold overrides automatic expiration. Restore to a supported same or newer SQL Server major version; backwards restore to an older major version is unsupported. Restore master/msdb/system configuration following documented version-specific procedures; keep scripts for logins with correct SIDs, jobs, credentials, certificates, linked servers, endpoints and server configuration. Tempdb is recreated, not backed up. Test authentication, RLS policies, module signatures, encryption, CDC/replication dependencies and service accounts after restore. Do not enable TRUSTWORTHY as a shortcut.

## 08. Best practices and anti-patterns

| Anti-pattern | Safer alternative |
|---|---|
| HA treated as backup | Independent point-in-time copies |
| One storage array for every copy | Independent failure domains |
| Backup success treated as recovery proof | Actual restore and business tests |
| VERIFYONLY treated as CHECKDB | Restore and integrity check |
| SIMPLE to fix log growth | Diagnose reuse blocker |
| Daily full without log backups for minute RPO | Validated frequent log chain |
| Ad hoc full changes differential base | COPY_ONLY for independent backup |
| Delete old logs by age alone | Dependency-aware retention |
| Assume filenames identify chain | Inspect headers, LSN and fork |
| Restore WITH RECOVERY too early | NORECOVERY until correct endpoint |
| Blind WITH REPLACE | Side-by-side restore with unique files |
| Tail backup on healthy production for testing | Isolated lab only |
| Lose encryption certificate | Protected key export and restore drill |
| Same admin can erase all backups | Separate immutable custody |
| Assume sync always means zero loss | Monitor participation and synchronization |
| Assume secondary reads current | Explicit freshness contract |
| Assume automatic failover across all replicas | Verify eligibility and quorum |
| Force quorum during uncertainty | Fence and use authorized cluster recovery |
| Promote both sites | Exclusive writer authority |
| Treat witness as data replica | Separate recoverable data copies |
| Change sync to async to improve latency silently | Approve changed durability contract |
| Ignore Agent jobs and logins | Instance dependency inventory |
| Blind replay after DR | Stable identities and external reconciliation |
| Fail back immediately | Reseed, synchronize and validate |
| Use replication as full DR | Appropriate physical backup/HA |
| Measure RTO only to SQL ONLINE | End-to-end service recovery |
| Invent drill metrics | Record actual timestamps and evidence |
| Test destructive operations on shared systems | Isolated environment and stop gates |

## 09. Testing and validation

### 9.1 Test matrix

| ID | Test | Pass condition |
|---|---|---|
| T01 | Full restore | Data consistent at full endpoint |
| T02 | Differential restore | Correct base and expected records |
| T03 | Log sequence | All eligible changes restored |
| T04 | Copy-only full | Differential base unchanged |
| T05 | Missing log | Gap detected or verified overlapping coverage |
| T06 | Wrong differential | Restore rejected |
| T07 | PITR before marked deletion | Deleted synthetic record recovered |
| T08 | Tail capture | Latest committed state recovered |
| T09 | Missing backup certificate | Recovery fails closed |
| T10 | Imported certificate | Encrypted backup restores |
| T11 | CHECKDB | No reported corruption |
| T12 | Financial manifest | Exact request set, correct totals, balanced postings |
| T13 | Planned AG failover | No missing acknowledged requests |
| T14 | Automatic AG failover | Eligibility and measured service interruption |
| T15 | Read routing | Intended replica, acceptable freshness |
| T16 | Async lag | Alert and catch-up observed |
| T17 | Region loss | Fenced writer, accepted loss bound, reconciliation |
| T18 | Quorum loss tabletop | No unauthorized dual writer |
| T19 | Log shipping interruption | Alert, copy and restore recover |
| T20 | Delayed log shipping | Recover before bad operation |
| T21 | FCI node move | Instance dependencies available |
| T22 | Replication backlog | Agents recover, article state verified |
| T23 | Lost client acknowledgement | Stable ID returns prior outcome or reconciles |
| T24 | Backup repository unavailable | Independent media retrieval succeeds |
| T25 | Clean-room recovery | Identity/key recovery, no original-site dependency |
| T26 | Failback | Exclusive authority, sync and reconciled state |

### 9.2 Benchmark protocol and acceptance record

Capture baseline throughput, p50/p95/p99 request latency, log generation, backup size, restore rate, queue depth, CPU and storage latency. Use representative data size and skew, peak concurrent workload and realistic network bandwidth. Use an external test driver storing immutable request IDs and acknowledgement timestamps outside the tested failure domain. Exercise each fault in isolation, then approved compound failures. Record SQL version, edition, CU, cluster topology, backup policy and test configuration. Repeat trials and report range, not a single favorable result. No production load generation or real payment data.

| Trial | Fault | Last acknowledged ID / time | Last recovered commit / time | Detection | Fencing | Restore / failover | Reconnect | Reconcile | Actual RPO / RTO | Result |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Local node loss | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | Not run |
| 2 | Remote site loss | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | Not run |
| 3 | Logical deletion | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | Not run |
| 4 | Clean-room restore | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD | Not run |

Acceptance requires actual RPO/RTO within approved targets, no unexplained financial discrepancies, no unauthorized writes, no missing dependency, and verified recovery media. Record deviations and owners. A successful database restore alone is insufficient. Drill at least on an approved periodic schedule and after material changes to topology, keys, driver, backup tools or schema. Frequency is a risk decision, not a universal compliance requirement.

## 10. Production readiness checklist

- [ ] Business impact and RPO/RTO signed off per service and failure domain.
- [ ] Edition, licensing, version, CU and supported topology verified.
- [ ] Failure domains, network and storage dependencies documented.
- [ ] WSFC validation, witness and quorum failure scenarios reviewed.
- [ ] Exclusive writer fencing and disaster decision authority tested.
- [ ] Sync/async commit policy and participation monitoring approved.
- [ ] Recovery model and initial full backup verified.
- [ ] Full/differential/log cadence and chain catalog implemented.
- [ ] Copy-only and backup preference policies coordinated.
- [ ] Checksums and compression benchmarked.
- [ ] Backup encryption, key export and historical retention tested.
- [ ] Immutable offsite retention and independent credential boundary verified.
- [ ] Capacity for data, logs, backups and recovery staging reserved.
- [ ] Side-by-side restore and PITR executed successfully.
- [ ] Tail-log feasibility and loss escalation documented.
- [ ] CHECKDB and exact financial reconciliation completed.
- [ ] Listener DNS, TLS, SPNs and driver reconnect tested.
- [ ] Read routing and freshness requirements verified.
- [ ] Instance-level objects, jobs and credentials synchronized appropriately.
- [ ] AG, FCI or shipping failover drills executed as applicable.
- [ ] Replication and integration recovery dependencies tested.
- [ ] Monitoring, thresholds, escalation and on-call ownership configured.
- [ ] DR promotion, failback and clean-room recovery runbooks rehearsed.
- [ ] Unknown payment outcome and replay reconciliation tested.
- [ ] Actual RPO/RTO and residual risks approved before production.

## 11. Architecture Decision Record

### ADR-013 — Layered availability and independent recoverability

**Status:** Proposed; illustrative financial platform, not an approved production design.

**Context:** Critical payment and ledger workloads require low interruption on local node failure, recoverability from regional loss and logical corruption, and provable financial integrity. Workload measurements, licensing costs and network distances are not supplied.

**Decision:** Evaluate a local two-replica synchronous full AG with automatic failover under supported WSFC conditions and an independently hosted asynchronous DR replica with manual disaster promotion. Use listener-based write routing, stale-tolerant read routing only, and independently encrypted immutable full/differential/log backups. Maintain regular full and differential backups on primary for SQL Server 2022; coordinate log jobs across eligible replicas. Require stable request IDs, outbox/inbox and external reconciliation. Establish quorum and fencing with infrastructure owners. Test recovery through clean-room restore and failover drills. Do not authorize asynchronous data loss merely because technical promotion is possible.

**Alternatives:** FCI where instance mobility and storage architecture justify it; log shipping for lower-cost warm standby; database restore for less critical systems; Basic AG where edition limitations suffice; distributed AG only with proven cross-cluster requirements and supported orchestration. Replication serves integration, not the primary recovery contract.

**Consequences:** Additional licensing, hardware, network and operations; sync latency; async data-loss exposure; independent backup and key custody costs; complex failback and reconciliation. Benefits include local availability, independent recoverability and explicit risk ownership. The design remains conditional until measured RPO/RTO, quorum, capacity, security and failover tests pass.

**Review triggers:** changes in business RPO/RTO, transaction volume, topology, SQL version, security obligations, restore throughput or actual incident outcomes.

### Reusable ADR template

```text
ADR-ID / Title:
Status / date / owner:
Business services and invariants:
Failure domains and assumptions:
RPO / RTO by failure type:
Options and measured trade-offs:
Selected topology / edition / commit policy:
Backup chain / encryption / retention:
Quorum / fencing / client recovery:
Operational ownership and escalation:
Reconciliation and recovery acceptance:
Costs / residual risks / approval:
Evidence links and review triggers:
```

## 12. Official Microsoft references

Core references reviewed against Microsoft Learn search results; links use SQL Server 2022 context where practical. Supplemental links support implementation and should be checked against the deployed version.

1. [Business continuity and database recovery](https://learn.microsoft.com/en-us/sql/database-engine/sql-server-business-continuity-dr?view=sql-server-ver16)
2. [Recovery models](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/recovery-models-sql-server?view=sql-server-ver16)
3. [Backup overview](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/backup-overview-sql-server?view=sql-server-ver16)
4. [Copy-only backups](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/copy-only-backups-sql-server?view=sql-server-ver16)
5. [Tail-log backups](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/tail-log-backups-sql-server?view=sql-server-ver16)
6. [Complete database restores](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/complete-database-restores-full-recovery-model?view=sql-server-ver16)
7. [Apply transaction log backups](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/apply-transaction-log-backups-sql-server?view=sql-server-ver16)
8. [BACKUP syntax](https://learn.microsoft.com/en-us/sql/t-sql/statements/backup-transact-sql?view=sql-server-ver16)
9. [Backup encryption](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/backup-encryption?view=sql-server-ver16)
10. [Create encrypted backups](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/create-an-encrypted-backup?view=sql-server-ver16)
11. [Always On AG overview](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server?view=sql-server-ver16)
12. [AG availability modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups?view=sql-server-ver16)
13. [AG failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups?view=sql-server-ver16)
14. [CREATE AVAILABILITY GROUP](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-availability-group-transact-sql?view=sql-server-ver16)
15. [FCI and AG interaction](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-clustering-and-always-on-availability-groups-sql-server?view=sql-server-ver16)
16. [WSFC quorum and voting](https://learn.microsoft.com/en-us/sql/sql-server/failover-clusters/windows/wsfc-quorum-modes-and-voting-configuration-sql-server?view=sql-server-ver16)
17. [Log shipping overview](https://learn.microsoft.com/en-us/sql/database-engine/log-shipping/about-log-shipping-sql-server?view=sql-server-ver16)
18. [Log shipping and replication](https://learn.microsoft.com/en-us/sql/database-engine/log-shipping/log-shipping-and-replication-sql-server?view=sql-server-ver16)
19. [Monitor AG performance](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/monitor-performance-for-always-on-availability-groups?view=sql-server-ver16)
20. [Monitor AGs with T-SQL](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/monitor-availability-groups-transact-sql?view=sql-server-ver16)
21. [AG troubleshooting and monitoring](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-troubleshooting-and-monitoring-guide?view=sql-server-ver16)
22. [Backup and restore troubleshooting](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/backup-restore/backup-restore-operations)
23. [RESTORE syntax](https://learn.microsoft.com/en-us/sql/t-sql/statements/restore-statements-transact-sql?view=sql-server-ver16)
24. [RESTORE VERIFYONLY](https://learn.microsoft.com/en-us/sql/t-sql/statements/restore-statements-verifyonly-transact-sql?view=sql-server-ver16)
25. [Configure read-only routing](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/configure-read-only-routing-for-an-availability-group-sql-server?view=sql-server-ver16)
26. [Transactional replication](https://learn.microsoft.com/en-us/sql/relational-databases/replication/transactional/transactional-replication?view=sql-server-ver16)
27. [DBCC CHECKDB](https://learn.microsoft.com/en-us/sql/t-sql/database-console-commands/dbcc-checkdb-transact-sql?view=sql-server-ver16)

**Related handbook guides:** 04 Transactions, Isolation & Concurrency; 06 Error Handling; 07 Security; 09 Partitioning; 10 Integration; 11 Observability; 12 DevOps; 14 Enterprise Database Architecture.

**Validation limitations:** All T-SQL and infrastructure templates are illustrative and statically reviewed, not live-executed. Mermaid source is supplied without renderer verification. No benchmark measurements are invented. SQL Server paths, credentials, IPs, node names, permissions, edition and infrastructure require environment-specific provisioning. The banking examples are synthetic teaching models, not a complete production ledger or regulatory compliance certification.
