# Guide 08 — Enterprise Database & Data Security

**Phase 04 — Enterprise Security Engineering Handbook | ADR-SEC-008 | 2026-12-12**

Baseline: SQL Server 2022 (16.x), compatibility 160, C# 14, .NET 10, ASP.NET Core 10, EF Core 10, Microsoft.Data.SqlClient, Azure SQL and Redis where appropriate. Azure-specific and newer-version features require separate capability verification. All laboratories use synthetic data in disposable environments. No knowledge assessment; engineering verification is included. No live deployment or compliance certification is claimed.

## 01 — Core principles and mental models

### 1.1 Security is a boundary, not a feature

Protect information throughout collection, processing, transmission, storage, replication, archival and destruction. A database is both a policy enforcement point and a high-value concentration of sensitive information. An authorized query can disclose data even when disk encryption is enabled. A valid application identity can still exceed its business entitlement. A database administrator may be able to alter controls; independent custody is necessary for meaningful evidence.

| Property | Banking requirement | Independent evidence |
|---|---|---|
| Confidentiality | Only authorized parties see customer data | Access tests, data flow inventory |
| Integrity | Exact authorized payment effects | Posting reconstruction, receipts |
| Availability | Critical operations recover safely | Restore and load tests |
| Authenticity | Verified human and workload identity | Identity mapping and token validation |
| Accountability | Attributable actions and changes | Protected audit, approval records |
| Privacy | Purpose and retention constraints | Classification and deletion evidence |

### 1.2 Classification and discovery

| Class | Example | Default handling | Retention owner |
|---|---|---|---|
| Public | Published product rate | Approved public projection | Product |
| Internal | Operational capacity report | Workforce access | Platform |
| Confidential | Customer contact details | Scoped access, encrypted storage | Data owner |
| Restricted | Government identifiers, payment instruments | Tokenization or client-side encryption, restricted export | Privacy/security |
| Critical integrity | Ledger postings, entitlement and recovery epochs | Transactional controls, external evidence | Finance |
| Secret | Credentials, private keys | Separate vault, never ordinary application tables | Key custodian |

Classification is multidimensional: a public rate may have high integrity requirements. Record owner, purpose, subject population, residency, retention, legal hold, consumers, protection and approved export destinations. Discover columns by catalog metadata and authorized scanning, then confirm with owners; automated labels are hypotheses, not proof. Include backups, replicas, temp tables, CDC, caches, test fixtures, query text, BI extracts and dead letters. Use synthetic data for engineering. Do not copy production rows to developer machines. SQL sensitivity labels document classification; they do not enforce access.

### 1.3 Non-negotiable invariants

1. Every runtime principal has an explicit capability and data scope.
2. Tenant identity comes from verified mapping, never a request header alone.
3. Composite tenant keys and foreign keys prevent cross-tenant relationships.
4. Runtime payment identities cannot directly modify balances or postings.
5. Maker and checker are distinct current authorized actors; limits are enforced at commit.
6. Financial instructions bind stable identity to exact immutable payload.
7. Posting, success audit, receipt state and outbox commit atomically.
8. Unknown outcomes preserve the original identity; no blind replacement.
9. Sensitive plaintext is returned only to an authorized consumer for its intended purpose.
10. Keys and protected data are independently governed and recoverable.
11. Permission changes and sensitive reads have protected evidence.
12. Historical ledger digests and expected obligations are held independently.
13. Recovery does not reintroduce revoked principals, old grants or stale write ownership.
14. No production release with unresolved tenant leakage or financial discrepancy.

## 02 — Architecture and internal mechanisms

### 2.1 Defense in depth and trust boundaries

```mermaid
flowchart TD
 Client --> Gateway[Authenticated ingress]
 Gateway --> API[Resource authorization]
 API --> Proc[Procedure-only writer]
 Proc --> DB[(Financial SQL boundary)]
 Reader[Dedicated reader] --> View[Restricted view and RLS]
 View --> DB
 DB --> Outbox[Durable outbox]
 Outbox --> Consumer[Independent inbox and projection]
 DB --> Audit[Audit and ledger digests]
 Audit --> Evidence[Independent immutable evidence]
 Vault[Separate key custody] --> API
 Vault --> DB
 Backup[Encrypted backups] --> Restore[Isolated recovery]
 DB --> Backup
 Restore --> Verify[Reconcile and verify authority]
```

Separate runtime, reporting, migration, grant administration, key custody, audit reading, backup restoration and recovery activation identities. The public gateway is not a database security boundary. Private network access reduces exposure, but authenticated compromised workloads still need limited permissions. Define explicit egress routes for data and backups; require TLS and hostname validation. For Azure SQL, configure private endpoint DNS, disable public network access after testing private connectivity, and apply resource-specific Entra data-plane grants; a private endpoint does not itself disable the public endpoint.

### 2.2 Principal resolution and permission evaluation

SQL Server logins authenticate at instance scope; users represent database principals. Windows integrated authentication and supported Entra authentication avoid application-owned passwords. SQL authentication remains a compatibility option with vault custody. Contained database users authenticate at database scope (partially contained SQL Server requires instance configuration); Azure SQL external users are provisioned in the target database. Map SIDs across recovery; orphaned users can occur when logins are missing or mismatched. Do not confuse Entra application client ID, service principal object ID and database SID. Groups simplify administration but nested membership and token size affect effective privileges.

```mermaid
flowchart LR
 L[Login or external identity] --> U[Database user]
 U --> R[Roles and group membership]
 R --> P[Effective permissions]
 U --> P
 P --> O[Object or column]
 O --> Q[Row predicate]
 Q --> D[Approved projection]
```

GRANT adds permission; DENY generally overrides grants; REVOKE removes an explicit grant or denial, not all inherited rights. SQL Server has a historical exception in which a column-level GRANT can override a table-level DENY for the same permission. Owners and sysadmin have special behavior. Validate effective permissions by executing as the actual restricted principal, not by inspecting one catalog row. Avoid broad fixed roles: db_datareader grants wide read access, db_datawriter broad mutation, db_owner control. CONNECT, EXECUTE, SELECT, UPDATE, ALTER, CONTROL, IMPERSONATE and grant option differ. `public` grants apply broadly. Application roles use a password to switch database security context with sp_setapprole; pooled connections require carefully managed context restoration. Prefer distinct workload users and roles; app roles are legacy compatibility, not a substitute for identity federation.

### 2.3 Module boundaries

Ownership chaining skips underlying object permission checks for applicable static statements when owners match. It does not grant access to arbitrary dynamic SQL. EXECUTE AS changes context and can change RLS behavior; use a narrow proxy instead of OWNER where possible. Module signing temporarily contributes certificate-user permissions without changing caller context. Altering a signed module drops its signature; a release must re-sign and verify. Nested modules need separate analysis and possibly countersignatures. Do not enable TRUSTWORTHY or cross-database ownership chaining to avoid designing explicit permissions. Separate schema owners when testing signatures, because a same-owner chain can conceal the contribution.

```mermaid
sequenceDiagram
 participant C as Runtime caller
 participant M as Signed module
 participant T as Restricted table
 C->>M: EXECUTE only
 Note over M: Signature adds narrow permission
 M->>T: Approved static operation
 T-->>M: Restricted result
 M-->>C: Explicit DTO
 Note over C,T: Direct SELECT remains denied
```

### 2.4 Tenant and field isolation

RLS uses an inline table-valued predicate and security policy. Filter predicates remove unauthorized rows from SELECT and relevant update/delete operations. Block predicates reject prohibited mutations; AFTER INSERT/UPDATE checks new state, BEFORE UPDATE/DELETE checks old state where appropriate. RLS does not grant permissions. A privileged administrator can change the policy; maintain separate audit. Identity-based predicates suit separate database principals. Shared API identity with SESSION_CONTEXT requires trusted middleware, connection initialization on every checkout, reset tests, no arbitrary SQL, and verified context handling with MARS and pooling. A client-supplied context is not a trusted entitlement. Avoid using context as sole defense against a compromised shared principal. EF Core named filters add defense in depth, not a security perimeter; raw SQL, bulk adapters and IgnoreQueryFilters require review. Composite keys prevent wrong-tenant references even in paths that bypass read filters.

```mermaid
flowchart LR
 Request --> Map[Trusted tenant mapping]
 Map --> Filter[EF tenant filter]
 Filter --> View[SQL restricted view]
 View --> RLS[Filter predicate]
 Write[Approved write] --> Block[Block predicate]
 Block --> FK[Composite tenant FK]
 RLS --> Rows[Authorized rows]
```

Column permissions and restricted views remove access to unnecessary values. Dynamic data masking transforms display for users without UNMASK; inference via permitted predicates and privileged access remain possible. It is not encryption. Prefer omitting restricted fields over masking them when they are not necessary. SQL Server 2022 permits granular UNMASK; check target version. A shared reader principal that can read multiple tenants cannot be made secure solely with an EF filter.

### 2.5 Encryption boundaries and key custody

```mermaid
flowchart LR
 A[Authorized client plaintext] -->|TLS| B[SQL engine]
 B -->|TDE| C[Encrypted files and backups]
 A -->|Always Encrypted or application AEAD| D[Ciphertext in SQL]
 D --> E[Ciphertext at rest]
 K[External CMK or KEK] --> A
```

TDE encrypts data/log files and TDE backups; SQL queries see plaintext. Protect the database encryption key with server certificate or supported external protector. Preserve certificate private key, master key recovery and historical protectors. Backup encryption may be used separately; test restoration on an independent instance. Always Encrypted uses a driver to encrypt/decrypt selected values: CMK protects CEK, CEK encrypts columns. Deterministic encryption supports limited equality operations but leaks equality patterns; randomized encryption has stricter query limits. Secure enclaves expand supported operations inside a trusted enclave, with platform and attestation constraints. Do not assume every query, edition or host supports enclaves. Column-level SQL encryption with symmetric keys protects selected values but plaintext and keys can be available within the engine. Application AEAD with tenant/record/revision AAD can enforce contextual binding, but sacrifices SQL search flexibility. Use Guide 06 for envelope format and rotation. Encryption is not authorization, anonymization or proof of business integrity.

### 2.6 Evidence: audit, Extended Events and Ledger

SQL Server Audit captures configured security actions, including successes and failures; select categories and retention based on requirements. Extended Events diagnoses engine behavior, not a durable compliance audit replacement. Query Store stores query text and runtime history; restrict access because text may include sensitive literals. Audit targets can fail or be modified by administrators; choose failure behavior deliberately and export to independently controlled storage. Avoid sensitive payloads in logs. Ledger (SQL Server 2022+) uses cryptographic history and externally retained digests. Append-only ledger tables prohibit ordinary update/delete, updatable ledger tables maintain historical versions. Neither prevents a privileged actor from inserting a semantically fraudulent but validly recorded instruction. Verification needs authentic externally stored digests and coverage across restored history; a digest generated only after tampering is not independent evidence. SQL Ledger is not a financial accounting ledger or distributed blockchain consensus service.

```mermaid
sequenceDiagram
 participant DB as Ledger database
 participant Cust as Independent evidence custodian
 participant V as Verifier
 DB->>Cust: Periodic digest and database identity
 Note over Cust: Immutable retention and independent access
 V->>Cust: Retrieve trusted historical digest
 V->>DB: Verify ledger history
 V->>V: Compare expected instructions and postings
```

### 2.7 Tokenization, pseudonymization and exfiltration prevention

A token is an opaque reference to a protected value, typically reversible only through an authorized token service. Pseudonymization replaces direct identifiers but retains reidentification risk; it is not anonymization. For stable joins, use purpose-scoped tokens or keyed HMAC of canonical identifiers, with restricted key custody; low-entropy inputs remain vulnerable to guessing by authorized oracle users. Separate token vault from analytics and payment runtime. Never expose raw hashes of government IDs as if anonymous. Control exports by purpose, row/column scope, approval, destination, expiry, watermarks and audit. Restrict bulk utilities, unmanaged BI accounts, ad-hoc external connectivity and backup copies. DLP is a detection/control layer, not a substitute for removing unnecessary access. Set bounded query and export quotas without silently dropping accepted financial obligations.

### 2.8 Secure evolution and recovery

Schema migration is a privileged workload separate from runtime. Review permission diffs, RLS predicate changes, signing state, sensitive columns, CDC and default grants. Expand/contract migration: add compatible structures, backfill bounded batches with checkpoint and reconciliation, switch readers, retire only after retention obligations. Never disable RLS for an ordinary migration convenience. If a controlled maintenance bypass is required, isolate it, record scope, use independently approved identity, verify policies before reopening. Recovery restores old data and potentially old entitlements; compare external entitlement history, reapply revocations, verify restored keys and independently fence old writer before reopening. See Guide DS-017 for regional authority.

## 03 — Capability comparison matrices

| Mechanism | Restricts | Does not guarantee | Failure mode |
|---|---|---|---|
| Scoped role | Object operations | Business intent | Overbroad inherited grant |
| Procedure-only role | Authorized entry point | Human authenticity | Compromised trusted API |
| Signed module | Extra narrow permission | Safe module logic | Lost signature after ALTER |
| EXECUTE AS | Execution context | Original-user tenant | Proxy overreach |
| RLS | Rows | Column confidentiality | Wrong context or policy change |
| Restricted view | Columns and shape | Correct underlying entitlement | Unrestricted base access |
| DDM | Presentation | Confidentiality against arbitrary query | Inference |
| TDE | Offline storage | Live SQL secrecy | Lost protector |
| Always Encrypted | Selected column plaintext | All query support | Missing CMK access |
| AEAD envelope | Field confidentiality and context | Arbitrary SQL operations | Lost KEK or context mismatch |
| Audit | Configured activity evidence | Exact financial effects | Target outage |
| Extended Events | Diagnostic events | Immutable audit | Session stop or event loss |
| SQL Ledger | Tamper evidence | Business validity/completeness | Untrusted digest custody |
| Independent reconciliation | Expected versus committed effects | Prevention by itself | Correlated evidence loss |

| Isolation topology | Benefits | Trade-offs |
|---|---|---|
| Shared table with RLS | Economical, consolidated operations | Predicate and shared-resource complexity |
| Schema per tenant | Logical naming separation | Permission drift, many migrations |
| Database per tenant | Stronger administrative boundary | Connection and deployment overhead |
| Cell per tenant group | Fault and blast-radius isolation | Routing, ownership, migration complexity |
| Separate token vault | Minimize identifier exposure | Additional availability dependency |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Classify data and threat] --> B{Need live SQL confidentiality?}
 B -->|No| C[TDE plus access control]
 B -->|Yes| D{Need supported database comparisons?}
 D -->|Yes| E[Always Encrypted and evaluate enclaves]
 D -->|No| F[Application AEAD or tokenization]
 C --> G[Recovery test]
 E --> G
 F --> G
 G --> H[Verify independent audit and reconciliation]
```

Select a topology based on data sensitivity, tenant contractual isolation, operational capacity and recovery independence. First reduce access; then select cryptographic boundary for remaining threat. Prefer a narrow static procedure over broad table DML; add module signing for explicit cross-owner permission; choose RLS for shared-table row isolation where trusted context is enforceable. If the threat includes a compromised DBA, separate keys and audit evidence from that DBA. Never choose masking as an encryption alternative solely because application changes are inconvenient. Reject unknown policy decisions for new financial effects; allow independent receipt investigation with separate authorized read paths. Establish workload-specific RPO/RTO and verify data, keys, permissions and business obligations before declaring recovery.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment and execution plan

Use SQL Server 2022 Developer in an isolated instance, SQL client supporting GO, .NET 10 SDK, a dedicated Entra test directory and Redis only if exercising the optional cache. Use trusted TLS certificates, never production secrets. Bootstrap packages with approved patch versions, commit lock files and restore locked in CI. The following labs deliberately use separate databases: DataSecurityFinancialLab (procedure-only financial core), DataSecurityIsolationLab (principal-based RLS and module delegation), DataSecurityLedgerLab (tamper evidence). They are not interchangeable schemas. Run initial DDL as lab administrator, then test restricted roles. Verify database names are unused before running. The financial API uses an approved test directory and fixed business tenant 1. The two-user fixture must be mapped to actual test users; no production assumption of directory/business tenant equality.

```bash
dotnet new web -n DataSecurityLab -f net10.0
cd DataSecurityLab
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Azure.Identity
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.0.*'
dotnet restore --use-lock-file
```

Review resolved dependencies and use `dotnet restore --locked-mode` thereafter. Configure Auth:DirectoryId, Auth:Audience and ConnectionStrings:Bank securely; scope Payments.Access on the approved API registration. Use test clients with approved delegated consent. No custom token minting or credentials are included.

### Lab B — Database boundary and maker-checker transaction

Synthetic internal transfer in SGD minor units, fixed account universe. Maker creates immutable instruction; separate checker approves and posts it atomically. Membership row lock serializes permission revocation with sensitive writes; account locks are acquired in ascending ID order. All role changes and other account writers must follow compatible protocols. Application authenticates the caller; database receives trusted mapped actor ID, not arbitrary HTTP body data. A compromised application principal can impersonate actors at this boundary: consider per-user delegation or signed requests and independent controls for stronger threat models.

```sql
CREATE DATABASE DataSecurityFinancialLab;
GO
ALTER DATABASE DataSecurityFinancialLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DataSecurityFinancialLab;
GO
CREATE TABLE dbo.Member(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 CanMake bit NOT NULL, CanCheck bit NOT NULL, Active bit NOT NULL,
 ApprovalLimitMinor bigint NOT NULL DEFAULT 0 CHECK(ApprovalLimitMinor>=0),
 EntitlementRevision bigint NOT NULL DEFAULT 1,
 PRIMARY KEY(TenantId,ActorId));
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 OwnerId uniqueidentifier NOT NULL,
 PRIMARY KEY(TenantId,AccountId),
 FOREIGN KEY(TenantId,OwnerId) REFERENCES dbo.Member(TenantId,ActorId));
CREATE TABLE dbo.Payment(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 MakerId uniqueidentifier NOT NULL, CheckerId uniqueidentifier NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 150000),
 State varchar(12) NOT NULL DEFAULT 'Pending',
 Version rowversion NOT NULL,
 PRIMARY KEY(TenantId,PaymentId),
 FOREIGN KEY(TenantId,MakerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,CheckerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK(SourceId<>DestinationId),
 CHECK((State='Pending' AND CheckerId IS NULL) OR
       (State='Posted' AND CheckerId IS NOT NULL AND CheckerId<>MakerId)));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 AccountId int NOT NULL, DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(TenantId,PaymentId,AccountId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.SecurityAudit(
 AuditId bigint IDENTITY PRIMARY KEY, TenantId int NOT NULL,
 PaymentId uniqueidentifier NOT NULL, ActorId uniqueidentifier NOT NULL,
 Action varchar(20) NOT NULL, PolicyVersion bigint NULL, EntitlementRevision bigint NULL, OccurredUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL, PRIMARY KEY(TenantId,PaymentId,EventType));
-- Replace the first two UUIDs with test users' approved internal IDs.
INSERT dbo.Member(TenantId,ActorId,CanMake,CanCheck,Active) VALUES
 (1,'11111111-1111-1111-1111-111111111111',1,1,1),
 (1,'22222222-2222-2222-2222-222222222222',0,1,1),
 (2,'33333333-3333-3333-3333-333333333333',1,1,1);
INSERT dbo.Account VALUES
 (1,1,100000,'11111111-1111-1111-1111-111111111111'),
 (1,2,50000,'22222222-2222-2222-2222-222222222222'),
 (2,1,90000,'33333333-3333-3333-3333-333333333333');
CREATE TABLE dbo.CheckerScope(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL, SourceId int NOT NULL,
 PRIMARY KEY(TenantId,ActorId,SourceId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.PolicyGate(Id int PRIMARY KEY CHECK(Id=1),
 Version bigint NOT NULL, Frozen bit NOT NULL);
INSERT dbo.PolicyGate VALUES(1,1,0);
UPDATE dbo.Member SET ApprovalLimitMinor=50000 WHERE TenantId=1;
INSERT dbo.CheckerScope VALUES
 (1,'22222222-2222-2222-2222-222222222222',1),
 (1,'11111111-1111-1111-1111-111111111111',1);
GO
CREATE OR ALTER PROCEDURE dbo.CreatePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Caller transaction not supported',1;
 IF @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 150000
    OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId
    THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanMake=1)
    THROW 51002,'Not authorized',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@ActorId)
    THROW 51002,'Not authorized',1;
  IF EXISTS(SELECT 1 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND PaymentId=@PaymentId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId
    AND MakerId=@ActorId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
     THROW 51003,'Request identity conflict',1;
   COMMIT; RETURN;
  END;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@DestinationId)
    THROW 51001,'Invalid instruction',1;
  INSERT dbo.Payment(TenantId,PaymentId,MakerId,SourceId,DestinationId,AmountMinor)
    VALUES(@TenantId,@PaymentId,@ActorId,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action)
    VALUES(@TenantId,@PaymentId,@ActorId,'Created');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApprovePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @ExpectedVersion binary(8),@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Caller transaction not supported',1;
 DECLARE @maker uniqueidentifier,@checker uniqueidentifier,@state varchar(12),
  @version binary(8),@limit bigint,@policy bigint,@revision bigint,@frozen bit,@src int,@dst int,@amount bigint,@lo int,@hi int,@dummy bigint;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @policy=Version,@frozen=Frozen FROM dbo.PolicyGate WITH(HOLDLOCK) WHERE Id=1;
  IF @policy IS NULL OR @frozen=1 THROW 51002,'Not authorized',1;
  SELECT @limit=ApprovalLimitMinor,@revision=EntitlementRevision FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanCheck=1;
  IF @limit IS NULL THROW 51002,'Not authorized',1;
  SELECT @maker=MakerId,@checker=CheckerId,@state=State,@version=Version,
    @src=SourceId,@dst=DestinationId,@amount=AmountMinor
  FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @maker IS NULL THROW 51004,'Not found',1;
  IF @maker=@ActorId OR @amount>@limit THROW 51002,'Not authorized',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.CheckerScope WITH(HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND SourceId=@src)
    THROW 51002,'Not authorized',1;
  -- Check role and distinct actor BEFORE returning replay outcome.
  IF @state='Posted' AND @checker=@ActorId BEGIN COMMIT; RETURN; END;
  IF @state<>'Pending' OR @ExpectedVersion IS NULL OR @version<>@ExpectedVersion
    THROW 51003,'State conflict',1;
  SET @lo=IIF(@src<@dst,@src,@dst); SET @hi=IIF(@src<@dst,@dst,@src);
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@lo;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@hi;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@amount
    WHERE TenantId=@TenantId AND AccountId=@src AND OwnerId=@maker AND BalanceMinor>=@amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Cannot post instruction',1;
  IF @InjectFailure=1 THROW 51006,'Lab rollback test',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@amount
    WHERE TenantId=@TenantId AND AccountId=@dst;
  IF @@ROWCOUNT<>1 THROW 51005,'Cannot post instruction',1;
  INSERT dbo.Posting VALUES(@TenantId,@PaymentId,@src,-@amount),(@TenantId,@PaymentId,@dst,@amount);
  UPDATE dbo.Payment SET State='Posted',CheckerId=@ActorId
    WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action,PolicyVersion,EntitlementRevision)
    VALUES(@TenantId,@PaymentId,@ActorId,'Approved',@policy,@revision);
  INSERT dbo.Outbox(TenantId,PaymentId,EventType) VALUES(@TenantId,@PaymentId,'PaymentPosted');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadPayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 SELECT p.PaymentId,p.MakerId,p.SourceId,p.DestinationId,p.AmountMinor,p.State,p.Version
 FROM dbo.Payment p JOIN dbo.Member m ON m.TenantId=p.TenantId AND m.ActorId=@ActorId
 WHERE p.TenantId=@TenantId AND p.PaymentId=@PaymentId AND m.Active=1
 AND ((m.CanMake=1 AND p.MakerId=@ActorId) OR (m.CanCheck=1 AND EXISTS(SELECT 1 FROM dbo.CheckerScope c WHERE c.TenantId=p.TenantId AND c.ActorId=@ActorId AND c.SourceId=p.SourceId)));
END;
GO
CREATE ROLE payment_api;
GRANT EXECUTE ON dbo.CreatePayment TO payment_api;
GRANT EXECUTE ON dbo.ApprovePayment TO payment_api;
GRANT EXECUTE ON dbo.ReadPayment TO payment_api;
-- Production: remove the failure switch from the deployed procedure signature.
-- Provision a separate least-privilege login/user using approved identity tooling.
-- ALTER ROLE payment_api ADD MEMBER [approved_api_user];
```

Ownership chaining lets same-owner static procedures access underlying tables without granting direct DML to the caller. Do not grant db_owner or broad schema execute. For production, split maker/checker workload principals when warranted, add portfolio hierarchies, daily aggregate limits and approval expiry, explicit risk decisions, revocation of maker authorization at posting if required by policy, and immutable external audit. Lab checker entitlement is source-account scoped and has a per-instruction SGD limit. Read scope does not depend on the approval amount limit. Scope and member administration must follow the locking protocol described in Lab E. Lab lock order reduces common deadlocks but does not eliminate them (create locks account before payment; approval locks payment before account). Treat deadlock as bounded whole-operation retry with original ID. The receipt here is the immutable payment identity and posted state; preserve it across retries. Unknown outcomes are verified from primary, not cache. Denied attempts are logged separately from rolled-back transactions; success audit is atomic with business effects.

### Lab C — ASP.NET Core 10 JWT and authorization

Use the following minimal API in Program.cs. For this lab a single approved directory maps its test OIDs to business tenant 1 and the same internal UUIDs in the seed; production requires an authoritative identity mapping store. The API accepts only delegated tokens with approved scope and does not accept app-only credentials. Directory IDs, issuer, audience are configuration, not request values. Set exact issuer metadata appropriate to cloud; example public cloud v2.0 only. The SQL role is the primary resource authorization boundary, not a direct table reader.

```csharp
using System.Data;
using System.Security.Claims;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;

var b = WebApplication.CreateBuilder(args);
string Required(string k) => b.Configuration[k] ?? throw new InvalidOperationException(k);
var directory = Guid.Parse(Required("Auth:DirectoryId")).ToString();
var issuer = $"https://login.microsoftonline.com/{directory}/v2.0";
var audience = Required("Auth:Audience");
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority = issuer;
    o.Audience = audience;
    o.MapInboundClaims = false;
    o.RequireHttpsMetadata = true;
    o.TokenValidationParameters = new TokenValidationParameters
    {
        ValidateIssuer = true, ValidIssuer = issuer,
        ValidateAudience = true, ValidAudience = audience,
        ValidateLifetime = true, ValidateIssuerSigningKey = true,
        RequireSignedTokens = true, ClockSkew = TimeSpan.FromSeconds(60)
    };
});
b.Services.AddAuthorization(o =>
{
    var policy = new AuthorizationPolicyBuilder(JwtBearerDefaults.AuthenticationScheme)
        .RequireAuthenticatedUser()
        .RequireAssertion(c => Guid.TryParse(c.User.FindFirst("tid")?.Value,out var tid)
            && tid.ToString() == directory
            && Guid.TryParse(c.User.FindFirst("oid")?.Value,out _)
            && (c.User.FindFirst("scp")?.Value.Split(' ') ?? [])
                 .Contains("Payments.Access",StringComparer.Ordinal)).Build();
    o.DefaultPolicy = policy;
    o.FallbackPolicy = policy;
});
b.Services.AddProblemDetails();
b.Services.AddScoped(_ => new PaymentStore(Required("ConnectionStrings:Bank")));
var app=b.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.UseHttpsRedirection();
app.UseAuthentication(); app.UseAuthorization();
app.Use(async (ctx,next) => { ctx.Response.Headers.CacheControl="no-store"; await next(); });
// Fixed business tenant is a lab assumption. Never bind it from a caller DTO.
static Guid Actor(ClaimsPrincipal p) => Guid.Parse(p.FindFirst("oid")!.Value);
app.MapPost("/payments/{id:guid}", async (Guid id, CreateDto dto, ClaimsPrincipal user,
    PaymentStore store,CancellationToken ct) =>
{
    if(id==Guid.Empty || dto.SourceId<=0 || dto.DestinationId<=0 ||
       dto.SourceId==dto.DestinationId || dto.AmountMinor is <1 or >150000)
        return Results.Problem(statusCode:400,title:"Invalid instruction");
    try { await store.Create(1,Actor(user),id,dto,ct); return Results.Accepted($"/payments/{id}"); }
    catch(SqlException e) { return Map(e); }
});
app.MapGet("/payments/{id:guid}", async (Guid id,ClaimsPrincipal user,PaymentStore store,CancellationToken ct) =>
{
    var p=await store.Read(1,Actor(user),id,ct);
    return p is null ? Results.NotFound() : Results.Ok(p);
});
app.MapPost("/payments/{id:guid}/approve", async (Guid id,ApproveDto dto,ClaimsPrincipal user,
    PaymentStore store,CancellationToken ct) =>
{
    byte[] version;
    try { version=Convert.FromBase64String(dto.Version ?? ""); }
    catch(FormatException) { return Results.BadRequest(); }
    if(version.Length!=8) return Results.BadRequest();
    try { await store.Approve(1,Actor(user),id,version,ct); return Results.NoContent(); }
    catch(SqlException e) { return Map(e); }
});
app.Run();
static IResult Map(SqlException e) => e.Number switch
{
    51001 => Results.Problem(statusCode:400,title:"Invalid instruction"),
    51002 => Results.Problem(statusCode:403,title:"Not authorized"),
    51004 => Results.NotFound(),
    51003 or 51005 => Results.Problem(statusCode:409,title:"Payment conflict"),
    _ => Results.Problem(statusCode:503,title:"Outcome not established",
        detail:"Verify or retry the original payment identity; do not create a new one.")
};
public record CreateDto(int SourceId,int DestinationId,long AmountMinor);
public record ApproveDto(string Version);
public record PaymentView(Guid PaymentId,Guid MakerId,int SourceId,int DestinationId,
    long AmountMinor,string State,byte[] Version);
public sealed class PaymentStore(string cs)
{
    private static SqlCommand Command(SqlConnection c,string name,int tenant,Guid actor,Guid id)
    {
        var q=new SqlCommand(name,c){CommandType=CommandType.StoredProcedure};
        q.Parameters.Add("@TenantId",SqlDbType.Int).Value=tenant;
        q.Parameters.Add("@ActorId",SqlDbType.UniqueIdentifier).Value=actor;
        q.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
        return q;
    }
    public async Task Create(int t,Guid a,Guid id,CreateDto dto,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.CreatePayment",t,a,id);
        q.Parameters.Add("@SourceId",SqlDbType.Int).Value=dto.SourceId;
        q.Parameters.Add("@DestinationId",SqlDbType.Int).Value=dto.DestinationId;
        q.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=dto.AmountMinor;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task Approve(int t,Guid a,Guid id,byte[] v,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ApprovePayment",t,a,id);
        q.Parameters.Add("@ExpectedVersion",SqlDbType.Binary,8).Value=v;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task<PaymentView?> Read(int t,Guid a,Guid id,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ReadPayment",t,a,id);
        await using var r=await q.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct) ? new(r.GetGuid(0),r.GetGuid(1),r.GetInt32(2),
            r.GetInt32(3),r.GetInt64(4),r.GetString(5),r.GetFieldValue<byte[]>(6)) : null;
    }
}
public partial class Program { }
```

The example returns broad 503 for unclassified SQL errors conservatively; production must log safe diagnostic category, classify permanent faults versus transient/unknown outcomes, add bounded retries and trace IDs, and avoid exposing internal messages. No custom tokens, secrets, or bypass endpoints are included. Use an authorized test client to POST a stable GUID and then GET the returned base64 version. Maker attempts approve => 403. Checker approves using version => 204; repeated identical approval by same checker => 204 with no additional posting. Third actor without membership => no access. Amount above 50000 minor units => 403. Checker outside the assigned source scope => 403. Wrong issuer/audience, expired or tampered token => 401; valid token missing scope => 403. Request body cannot grant role or change tenant. Add strict unknown JSON member handling if contract requires rejection rather than ignoring extras. Use server rate limits and request-size bounds before deployment.

### Lab D — EF Core tenant filters and resource policies

This is a separate read-side extension, using a dedicated read principal granted SELECT only on an approved projection/view; do not grant that access to the procedure-only writer by default. EF filters are convenience, not a complete boundary. Raw SQL, direct connections and IgnoreQueryFilters can bypass filters. EF Core 10 named filters allow selective disabling; security-sensitive tenant filters must never be disabled by general business code.

```csharp
using Microsoft.EntityFrameworkCore;
using Microsoft.AspNetCore.Authorization;
public sealed record TenantContext(int Id,Guid Actor);
public sealed class AccountRow
{
    public int TenantId {get;set;}
    public int AccountId {get;set;}
    public Guid OwnerId {get;set;}
    public long BalanceMinor {get;set;}
}
public sealed class ReadDb(DbContextOptions<ReadDb> options,TenantContext tenant):DbContext(options)
{
    public DbSet<AccountRow> Accounts => Set<AccountRow>();
    protected override void OnModelCreating(ModelBuilder m)
    {
        var a=m.Entity<AccountRow>();
        a.ToTable("Account","dbo"); a.HasKey(x=>new{x.TenantId,x.AccountId});
        a.HasQueryFilter("TenantIsolation",x=>x.TenantId==tenant.Id);
        a.HasQueryFilter("OwnerIsolation",x=>x.OwnerId==tenant.Actor);
    }
}
public sealed class OwnAccount : IAuthorizationRequirement { }
public sealed class OwnAccountHandler(TenantContext tenant)
    : AuthorizationHandler<OwnAccount,AccountRow>
{
    protected override Task HandleRequirementAsync(AuthorizationHandlerContext c,
        OwnAccount requirement,AccountRow resource)
    {
        if(c.User.Identity?.IsAuthenticated==true && resource.TenantId==tenant.Id &&
           resource.OwnerId==tenant.Actor) c.Succeed(requirement);
        return Task.CompletedTask;
    }
}
```

Register TenantContext scoped from verified identity mapping, ReadDb with AddDbContext and OwnAccountHandler scoped. Use `AuthorizeAsync(User, resource, new OwnAccount())` after lookup; check Succeeded before projecting safe DTO. Never serialize entity graph. For live revocation, query current membership and enforce relevant operation policy; this snippet only checks ownership. Avoid pooled contexts capturing scoped tenant state. Validate every ID in bulk query, use explicit tenant predicate for raw DML and composite FKs. RLS can add SQL-side filter/block predicates with trusted session context; use separate constrained connection setup that sets context before any query, test pooled connection resets and do not allow arbitrary caller SQL to change context. For high assurance, prefer database-per-tenant or identity-based RLS if feasible. RLS does not defend against every privileged administrator or compromised writer.

### Lab E — Entitlement changes and policy freeze

Only a distinct administrative principal may manage grants. Do not grant these procedures to `payment_api`. Every change affecting one actor must acquire the member row lock before changing scoped grants. A freeze uses the policy row lock; approvals hold shared locks on that row until commit. Keep a durable administrative change journal; the following minimal exercise records reason and revision but relies on trusted administrative identity supplied by the deployment environment.

```sql
USE DataSecurityFinancialLab;
GO
CREATE TABLE dbo.EntitlementAudit(
 ChangeId bigint IDENTITY PRIMARY KEY, TenantId int NOT NULL,
 ActorId uniqueidentifier NOT NULL, AdminId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL, Reason nvarchar(200) NOT NULL,
 ChangedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
GO
CREATE OR ALTER PROCEDURE dbo.SetCheckerGrant
 @TenantId int,@ActorId uniqueidentifier,@SourceId int,
 @Allow bit,@Limit bigint,@AdminId uniqueidentifier,@Reason nvarchar(200)
AS
BEGIN
 SET XACT_ABORT ON; SET NOCOUNT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Ambient transaction',1;
 IF @Limit IS NULL OR @Limit<0 OR @Allow IS NULL OR @AdminId IS NULL
    OR NULLIF(LTRIM(RTRIM(@Reason)),'') IS NULL THROW 51001,'Invalid change',1;
 DECLARE @rev bigint;
 BEGIN TRY
  BEGIN TRAN;
  UPDATE dbo.Member SET ApprovalLimitMinor=@Limit,EntitlementRevision=EntitlementRevision+1
   WHERE TenantId=@TenantId AND ActorId=@ActorId;
  IF @@ROWCOUNT<>1 THROW 51004,'Member not found',1;
  SELECT @rev=EntitlementRevision FROM dbo.Member WHERE TenantId=@TenantId AND ActorId=@ActorId;
  IF @Allow=1 AND NOT EXISTS(SELECT 1 FROM dbo.CheckerScope WHERE TenantId=@TenantId AND ActorId=@ActorId AND SourceId=@SourceId)
   INSERT dbo.CheckerScope VALUES(@TenantId,@ActorId,@SourceId);
  IF @Allow=0 DELETE dbo.CheckerScope WHERE TenantId=@TenantId AND ActorId=@ActorId AND SourceId=@SourceId;
  INSERT dbo.EntitlementAudit(TenantId,ActorId,AdminId,Revision,Reason)
   VALUES(@TenantId,@ActorId,@AdminId,@rev,@Reason);
  COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE ROLE entitlement_admin;
GRANT EXECUTE ON dbo.SetCheckerGrant TO entitlement_admin;
-- Lab-only operator experiment, not a runtime grant:
UPDATE dbo.PolicyGate SET Frozen=1,Version=Version+1 WHERE Id=1;
-- Verify approval is refused, then restore via a separately approved change.
UPDATE dbo.PolicyGate SET Frozen=0,Version=Version+1 WHERE Id=1;
```

The grant limit applies to all scopes of the member; design a separate per-scope limit if that is the business policy. Removing a scope is not the same as disabling membership. In production, revoke membership and increment its revision atomically, emit invalidation events and journal the administrator's verified identity. Direct edits by DB administrators are privileged changes requiring external oversight. The freeze changes above intentionally demonstrate locking only; implement an audited, independently authorized freeze procedure before deployment. Changes to policy definitions beyond the freeze need a separately governed versioned deployment. Never restore an old revision as if it were current.


### Lab F — Database, principals and tenant integrity

```sql
USE master;
GO
-- Run only after confirming this database name is unused.
CREATE DATABASE DataSecurityIsolationLab;
GO
ALTER DATABASE DataSecurityIsolationLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE DataSecurityIsolationLab SET TRUSTWORTHY OFF;
ALTER DATABASE DataSecurityIsolationLab SET DB_CHAINING OFF;
GO
USE DataSecurityIsolationLab;
GO
CREATE SCHEMA bank AUTHORIZATION dbo;
GO
CREATE SCHEMA api AUTHORIZATION dbo;
GO
CREATE SCHEMA sec AUTHORIZATION dbo;
GO
CREATE USER TenantA WITHOUT LOGIN;
CREATE USER TenantB WITHOUT LOGIN;
CREATE USER UnmappedUser WITHOUT LOGIN;
CREATE ROLE TenantReader;
ALTER ROLE TenantReader ADD MEMBER TenantA;
ALTER ROLE TenantReader ADD MEMBER TenantB;
ALTER ROLE TenantReader ADD MEMBER UnmappedUser;
GO
CREATE TABLE bank.Tenant (
    TenantId int NOT NULL PRIMARY KEY,
    TenantName nvarchar(80) NOT NULL UNIQUE
);
CREATE TABLE bank.Customer (
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    CustomerId int NOT NULL,
    DisplayName nvarchar(80) NOT NULL,
    Email varchar(120) MASKED WITH (FUNCTION = 'email()') NOT NULL,
    CONSTRAINT PK_Customer PRIMARY KEY (TenantId, CustomerId)
);
CREATE TABLE bank.Account (
    TenantId int NOT NULL,
    AccountId int NOT NULL,
    CustomerId int NOT NULL,
    Balance decimal(19,4) NOT NULL CHECK (Balance >= 0),
    CONSTRAINT PK_Account PRIMARY KEY (TenantId, AccountId),
    CONSTRAINT FK_Account_Customer FOREIGN KEY (TenantId, CustomerId)
        REFERENCES bank.Customer(TenantId, CustomerId)
);
INSERT bank.Tenant VALUES (1,N'Alpha'),(2,N'Beta');
INSERT bank.Customer VALUES
 (1,101,N'Alex Example','alex@example.invalid'),
 (2,202,N'Blair Example','blair@example.invalid');
INSERT bank.Account VALUES (1,1001,101,1000),(2,2002,202,2000);
CREATE TABLE sec.TenantPrincipal (
    PrincipalName sysname NOT NULL,
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    PRIMARY KEY (PrincipalName,TenantId)
);
INSERT sec.TenantPrincipal VALUES (N'TenantA',1),(N'TenantB',2);
GO
```

Mapping by database user name is easy to demonstrate; production provisioning must remove stale mappings before user deletion/rename/recreation, prevent untrusted impersonation and preferably bind to a managed immutable identity with explicit lifecycle controls. No application role receives access to the mapping table. Composite foreign keys enforce tenant consistency independently of RLS.

```mermaid
erDiagram
    TENANT ||--o{ CUSTOMER : contains
    TENANT ||--o{ TENANT_PRINCIPAL : authorizes
    CUSTOMER ||--o{ ACCOUNT : owns
    TENANT {
        int TenantId PK
    }
    CUSTOMER {
        int TenantId PK,FK
        int CustomerId PK
        string DisplayName
    }
    ACCOUNT {
        int TenantId PK,FK
        int AccountId PK
        int CustomerId FK
        decimal Balance
    }
    TENANT_PRINCIPAL {
        string PrincipalName PK
        int TenantId PK,FK
    }
```

### Lab G — GRANT, DENY, REVOKE and effective permissions

```sql
CREATE TABLE sec.PermissionDemo (Id int PRIMARY KEY);
INSERT sec.PermissionDemo VALUES (1);
GRANT SELECT ON OBJECT::sec.PermissionDemo TO TenantReader;
DENY SELECT ON OBJECT::sec.PermissionDemo TO TenantA;
EXECUTE AS USER = 'TenantA';
SELECT HAS_PERMS_BY_NAME('sec.PermissionDemo','OBJECT','SELECT') AS Allowed;
REVERT;
-- Expected: 0.
REVOKE SELECT ON OBJECT::sec.PermissionDemo FROM TenantA;
EXECUTE AS USER = 'TenantA';
SELECT HAS_PERMS_BY_NAME('sec.PermissionDemo','OBJECT','SELECT') AS Allowed;
REVERT;
-- Expected: 1, inherited from TenantReader.
REVOKE SELECT ON OBJECT::sec.PermissionDemo FROM TenantReader;
```

For production server identities, use approved provisioning (example for an existing Windows group on a domain-joined server; replace name):

```sql
-- Illustrative only; requires actual directory group.
-- USE master;
-- CREATE LOGIN [CONTOSO\BankRuntime] FROM WINDOWS;
-- USE DataSecurityIsolationLab;
-- CREATE USER [CONTOSO\BankRuntime] FOR LOGIN [CONTOSO\BankRuntime];
-- ALTER ROLE TenantReader ADD MEMBER [CONTOSO\BankRuntime];
```

Do not grant tenant access to a group without a verified mapping model; a shared group may represent many individuals. Prefer separate capability and tenant entitlement assignments.

### Lab H — Row filtering and block predicates

```sql
CREATE FUNCTION sec.fn_TenantAccess(@TenantId int)
RETURNS TABLE WITH SCHEMABINDING
AS RETURN
    SELECT 1 AS Allowed
    WHERE EXISTS (
        SELECT 1 FROM sec.TenantPrincipal AS p
        WHERE p.PrincipalName = USER_NAME() AND p.TenantId = @TenantId
    );
GO
CREATE SECURITY POLICY sec.TenantPolicy
ADD FILTER PREDICATE sec.fn_TenantAccess(TenantId) ON bank.Customer,
ADD BLOCK PREDICATE sec.fn_TenantAccess(TenantId) ON bank.Customer AFTER INSERT,
ADD BLOCK PREDICATE sec.fn_TenantAccess(TenantId) ON bank.Customer AFTER UPDATE,
ADD FILTER PREDICATE sec.fn_TenantAccess(TenantId) ON bank.Account,
ADD BLOCK PREDICATE sec.fn_TenantAccess(TenantId) ON bank.Account AFTER INSERT,
ADD BLOCK PREDICATE sec.fn_TenantAccess(TenantId) ON bank.Account AFTER UPDATE
WITH (STATE = ON, SCHEMABINDING = ON);
GO
CREATE VIEW api.AccountSummary AS
SELECT TenantId,AccountId,CustomerId,Balance FROM bank.Account;
GO
GRANT SELECT ON OBJECT::api.AccountSummary TO TenantReader;
EXECUTE AS USER = 'TenantA';
SELECT * FROM api.AccountSummary; -- Only tenant 1.
REVERT;
EXECUTE AS USER = 'TenantB';
SELECT * FROM api.AccountSummary; -- Only tenant 2.
REVERT;
EXECUTE AS USER = 'UnmappedUser';
SELECT * FROM api.AccountSummary; -- Zero rows.
REVERT;
```

The policy does not grant access by itself. The view is authorized and shares ownership with the table. The lab has no privileged bypass in its predicate; dbo sees no rows unless mapped or policy changed. Do not treat empty dbo results as missing data. For maintenance, use a dedicated, reviewed identity with explicit tenant entitlements, not a permanent bypass for application users.

Temporarily grant a lab writer the minimum access needed to verify block predicates; revoke immediately after tests. This is deliberately separate from the normal application permission model.

```sql
GRANT INSERT ON OBJECT::bank.Account TO TenantA;
EXECUTE AS USER = 'TenantA';
BEGIN TRY
    INSERT bank.Account VALUES (2,2999,202,10);
    SELECT 'FAIL: unauthorized insert succeeded' AS Result;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, ERROR_MESSAGE() AS ErrorMessage;
END CATCH;
REVERT;
REVOKE INSERT ON OBJECT::bank.Account FROM TenantA;
-- Expected: block predicate rejects the cross-tenant insert.
```

### Lab I — Same-owner stored procedure and restricted columns

```sql
CREATE PROCEDURE api.GetAccounts
    @AccountId int
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TenantId,AccountId,Balance FROM bank.Account
    WHERE AccountId = @AccountId;
END;
GO
GRANT EXECUTE ON OBJECT::api.GetAccounts TO TenantReader;
EXECUTE AS USER = 'TenantA';
EXEC api.GetAccounts @AccountId=1001; -- One row.
EXEC api.GetAccounts @AccountId=2002; -- No rows.
SELECT HAS_PERMS_BY_NAME('bank.Account','OBJECT','SELECT') AS DirectRead;
REVERT;
-- Expected DirectRead = 0; static module works through ownership chaining.
```

An API should often return a uniform not-found/unauthorized result to reduce unnecessary disclosure. Never accept a tenant parameter as an authorization substitute.

### Lab J — EXECUTE AS limited proxy

```sql
CREATE USER ReportProxy WITHOUT LOGIN;
GRANT SELECT ON OBJECT::bank.Account TO ReportProxy;
INSERT sec.TenantPrincipal VALUES (N'ReportProxy',1);
GO
CREATE PROCEDURE api.FixedTenantReport
WITH EXECUTE AS 'ReportProxy'
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TenantId,COUNT_BIG(*) AS AccountCount
    FROM bank.Account GROUP BY TenantId;
END;
GO
CREATE ROLE TenantAReportRole;
ALTER ROLE TenantAReportRole ADD MEMBER TenantA;
GRANT EXECUTE ON OBJECT::api.FixedTenantReport TO TenantAReportRole;
EXECUTE AS USER = 'TenantA';
EXEC api.FixedTenantReport; -- Proxy can see tenant 1 only.
REVERT;
```

This fixed-scope report is intentionally granted only to TenantA. Granting it to TenantB would expose tenant 1 data because the predicate sees the proxy context, not the original caller. Never reuse this pattern for arbitrary tenants without a separate reliable entitlement check. ORIGINAL_LOGIN() refers to the original connection login, not necessarily the application end user; in this impersonation lab it is the administrator login.

### Lab K — Certificate-signed module with independent ownership

Use a separate schema owner to break the static ownership chain so the signature's permission contribution can be observed. A certificate-protected private key is used solely for this disposable example; replace the placeholder with an injected lab secret before execution and never commit actual passwords. Use a protected database master key or controlled signing pipeline in production.

```sql
CREATE USER VaultOwner WITHOUT LOGIN;
GO
CREATE SCHEMA vault AUTHORIZATION VaultOwner;
GO
CREATE TABLE vault.ServiceStatus (StatusCode int NOT NULL);
INSERT vault.ServiceStatus VALUES (1);
GO
CREATE PROCEDURE api.GetServiceStatus
AS
    SELECT StatusCode FROM vault.ServiceStatus;
GO
CREATE CERTIFICATE LabModuleCert
    ENCRYPTION BY PASSWORD = 'REPLACE_WITH_UNIQUE_LAB_SECRET!'
    WITH SUBJECT = 'DataSecurityIsolationLab module signing only';
CREATE USER LabModuleCertUser FOR CERTIFICATE LabModuleCert;
GRANT SELECT ON OBJECT::vault.ServiceStatus TO LabModuleCertUser;
GRANT EXECUTE ON OBJECT::api.GetServiceStatus TO TenantReader;
GO
EXECUTE AS USER = 'TenantA';
BEGIN TRY
    EXEC api.GetServiceStatus;
    SELECT 'FAIL: unsigned call succeeded' AS Result;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber; -- Expected permission failure.
END CATCH;
REVERT;
GO
ADD SIGNATURE TO OBJECT::api.GetServiceStatus
BY CERTIFICATE LabModuleCert
WITH PASSWORD = 'REPLACE_WITH_UNIQUE_LAB_SECRET!';
GO
EXECUTE AS USER = 'TenantA';
EXEC api.GetServiceStatus; -- Expected status 1.
SELECT HAS_PERMS_BY_NAME('vault.ServiceStatus','OBJECT','SELECT') AS DirectRead;
REVERT;
-- Expected DirectRead = 0.
```

Verify signatures after deployments using `sys.crypt_properties` and `sys.certificates`. Separate signer approval from module authoring; signing a procedure that can execute arbitrary user-controlled SQL defeats narrow delegation. For cross-database designs, provision corresponding certificate identities and explicit permissions in target databases; do not enable TRUSTWORTHY as a shortcut. Validate cross-database and nested-call behavior separately.

### Lab L — Dynamic data masking and column access

```sql
GRANT SELECT ON OBJECT::bank.Customer TO TenantReader;
EXECUTE AS USER = 'TenantA';
SELECT CustomerId,Email FROM bank.Customer; -- Masked, tenant 1 only.
REVERT;
GRANT UNMASK ON OBJECT::bank.Customer(Email) TO TenantA;
EXECUTE AS USER = 'TenantA';
SELECT CustomerId,Email FROM bank.Customer; -- Full synthetic email.
REVERT;
REVOKE UNMASK ON OBJECT::bank.Customer(Email) FROM TenantA;
REVOKE SELECT ON OBJECT::bank.Customer FROM TenantReader;
```

Prefer restricted views/procedures omitting unnecessary sensitive attributes. Masking is a display feature, not an authorization boundary for users who can issue arbitrary predicates. UNMASK does not itself grant SELECT. Verify export/ETL behavior as the actual identity. Avoid granting database-wide UNMASK for one column.

### Lab M — SQL injection prevention and safe dynamic SQL

Prefer static SQL and strongly typed parameters. For required dynamic ordering, map external choices to a fixed identifier allowlist. Use QUOTENAME for the already validated identifier and pass data values separately to sp_executesql. QUOTENAME is not a sanitizer for arbitrary SQL fragments and has a 128-character input limit. Parameterization does not replace authorization or business validation.

```sql
CREATE PROCEDURE api.FindAccounts
    @MinimumBalance decimal(19,4),
    @SortChoice nvarchar(30)
AS
BEGIN
    SET NOCOUNT ON;
    IF @MinimumBalance IS NULL OR @MinimumBalance < 0
        THROW 51001, 'Invalid minimum balance.', 1;
    DECLARE @Column sysname = CASE @SortChoice
        WHEN N'account' THEN N'AccountId'
        WHEN N'balance' THEN N'Balance' END;
    IF @Column IS NULL
        THROW 51002, 'Unsupported sort choice.', 1;
    DECLARE @sql nvarchar(max) =
        N'SELECT TenantId,AccountId,Balance FROM api.AccountSummary '
        + N'WHERE Balance >= @min ORDER BY ' + QUOTENAME(@Column)
        + N', TenantId, AccountId;';
    EXEC sys.sp_executesql @sql,N'@min decimal(19,4)',@min=@MinimumBalance;
END;
GO
GRANT EXECUTE ON OBJECT::api.FindAccounts TO TenantReader;
EXECUTE AS USER = 'TenantA';
EXEC api.FindAccounts @MinimumBalance=0,@SortChoice=N'balance';
BEGIN TRY
    EXEC api.FindAccounts @MinimumBalance=0,@SortChoice=N'unsupported';
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber; -- Expected 51002.
END CATCH;
REVERT;
```

Dynamic SQL here reads an explicitly granted restricted view; it does not depend on the procedure's static ownership chain. Use typed application parameters (`SqlParameter` with explicit type/length/precision/scale); never concatenate values, filter fragments, sort directions or object names from untrusted requests. Validate allowed values and cap result sizes. Avoid storing raw SQL input in error logs.


### Lab N — TDE and recoverable encryption keys (optional instance-level lab)

Run only on a dedicated disposable instance. Create an approved writable certificate backup folder outside the database files; paths below are Windows examples on the SQL Server host, not the client. Replace passwords with securely injected unique secrets. If master already has a database master key, do not create or replace it; consult its custodian. Enabling TDE may encrypt tempdb for the instance and incur scan/CPU overhead. Do not casually disable it or drop its protector.

```sql
USE master;
GO
-- Only if master has no database master key, and with custodian approval:
-- CREATE MASTER KEY ENCRYPTION BY PASSWORD = 'REPLACE_MASTER_KEY_SECRET!';
-- If needed, open the existing master key using the authorized procedure.
CREATE CERTIFICATE SecurityLabTdeCert
    WITH SUBJECT = 'DataSecurityIsolationLab TDE protector';
GO
BACKUP CERTIFICATE SecurityLabTdeCert
TO FILE = 'D:\LabKeys\SecurityLabTdeCert.cer'
WITH PRIVATE KEY (
    FILE = 'D:\LabKeys\SecurityLabTdeCert.pvk',
    ENCRYPTION BY PASSWORD = 'REPLACE_BACKUP_KEY_SECRET!'
);
GO
USE DataSecurityIsolationLab;
GO
CREATE DATABASE ENCRYPTION KEY
WITH ALGORITHM = AES_256
ENCRYPTION BY SERVER CERTIFICATE SecurityLabTdeCert;
GO
ALTER DATABASE DataSecurityIsolationLab SET ENCRYPTION ON;
GO
SELECT DB_NAME(database_id) AS DatabaseName,
       encryption_state, percent_complete, key_algorithm, key_length
FROM sys.dm_database_encryption_keys
WHERE database_id = DB_ID(N'DataSecurityIsolationLab');
```

Expected: encryption_state eventually reaches 3 (encrypted). Monitor completion before asserting protection. Back up the database to an approved destination; restore on a separate test instance after importing the certificate and private key into master under its own master key. A certificate file alone cannot restore a TDE database; protect the private key and backup password independently. Retain historical protectors until all dependent backups and log chains expire. Rehearse recovery before rotating a protector. Verify recovery of replicas, log shipping targets and DR environments. Do not delete keys merely because the active database no longer uses them.

### Lab O — Always Encrypted and key custody (driver-assisted lab)

Provision a CMK in a separate approved key store using SSMS/PowerShell or supported tooling, then generate a CEK and corresponding database metadata with that tool. Do not put actual CMK credentials, unencrypted CEK material or fabricated encrypted values in a migration. Use a test identity authorized for key access and a separate database-only identity without key access. The following template assumes tooling has created `LabCEK`; execute only after that prerequisite.

```sql
CREATE TABLE bank.ConfidentialIdentity (
    IdentityId int NOT NULL PRIMARY KEY,
    ExternalIdentifier nvarchar(40) COLLATE Latin1_General_BIN2
        ENCRYPTED WITH (
            COLUMN_ENCRYPTION_KEY = LabCEK,
            ENCRYPTION_TYPE = RANDOMIZED,
            ALGORITHM = 'AEAD_AES_256_CBC_HMAC_SHA_256'
        ) NOT NULL
);
```

Use a supported client driver configured for Always Encrypted (for example, `Column Encryption Setting=Enabled` in a compatible SqlClient connection string). Insert with a typed nvarchar(40) parameter, not a T-SQL plaintext literal. Use an authorized driver to read the value; compare to an authorized database reader without Always Encrypted enabled, which should receive ciphertext for the encrypted column. A driver configured to decrypt but lacking key access should fail rather than reveal plaintext. Grant access to this standalone test table only to dedicated lab identities; it is not part of the tenant API and has no RLS policy. Test denied database access separately from denied key access. Deterministic encryption permits supported equality operations but reveals equality patterns; randomized encryption normally offers stronger confidentiality with more limited operations. Enclaves can expand supported computations; assess enclave trust and attestation configuration explicitly. Rotation requires distinguishing CMK rewrapping from CEK/data re-encryption and testing availability, performance and backups at each step.

### Lab P — SQL Server Audit (optional instance-level lab)

Use an approved writable audit directory and unique audit names. For this disposable example, CONTINUE keeps service available if auditing fails; production must explicitly decide whether to fail audited operations or continue with alerts and compensation. SHUTDOWN has instance-wide availability implications. Configure audit retention, access, forwarding and alerts before enabling. Do not record sensitive query payloads unnecessarily.

```sql
USE master;
GO
CREATE SERVER AUDIT SecurityLabAudit
TO FILE (FILEPATH = 'D:\LabAudit\', MAXSIZE = 100 MB,
         MAX_ROLLOVER_FILES = 10)
WITH (QUEUE_DELAY = 1000, ON_FAILURE = CONTINUE);
GO
ALTER SERVER AUDIT SecurityLabAudit WITH (STATE = ON);
GO
USE DataSecurityIsolationLab;
GO
CREATE DATABASE AUDIT SPECIFICATION SecurityLabDbAudit
FOR SERVER AUDIT SecurityLabAudit
ADD (SELECT ON OBJECT::api.AccountSummary BY public),
ADD (EXECUTE ON OBJECT::api.GetAccounts BY public),
ADD (DATABASE_OBJECT_PERMISSION_CHANGE_GROUP),
ADD (DATABASE_ROLE_MEMBER_CHANGE_GROUP)
WITH (STATE = ON);
GO
EXECUTE AS USER = 'TenantA';
SELECT * FROM api.AccountSummary;
EXEC api.GetAccounts @AccountId=1001;
REVERT;
GO
-- Authorized audit reader, after allowing queued events to flush:
SELECT TOP (100) event_time, action_id, succeeded,
       server_principal_name, database_principal_name,
       database_name, schema_name, object_name
FROM sys.fn_get_audit_file('D:\LabAudit\*.sqlaudit',DEFAULT,DEFAULT)
WHERE database_name = N'DataSecurityIsolationLab'
ORDER BY event_time DESC;
```

Expected: recorded access and permission events matching configured audit actions. A successful audited access need not mean any rows were returned. SQL Server 2022 audit readers require VIEW SERVER SECURITY AUDIT (or appropriate higher authority); restrict audit file access and avoid granting CONTROL SERVER solely for reading logs. Configure separate server audit specifications for login and server-level security changes where required. Test audit failure only on a disposable instance; alert on delivery gaps, not just engine error events.


### Lab Q — SQL Ledger, independent digest and verification

Use a separate disposable SQL Server 2022 database. The following append-only table is an evidence journal, not the accounting ledger. In production, insert evidence in the same transaction as the financial effect when using the same database, and export digests and independent accepted instructions through distinct custodians.

```sql
CREATE DATABASE DataSecurityLedgerLab;
GO
USE DataSecurityLedgerLab;
GO
CREATE TABLE dbo.ApprovalEvidence(
 TenantId int NOT NULL,
 PaymentId uniqueidentifier NOT NULL,
 ActorId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 RecordedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,PaymentId)
) WITH (LEDGER = ON (APPEND_ONLY = ON));
GO
INSERT dbo.ApprovalEvidence(TenantId,PaymentId,ActorId,AmountMinor)
VALUES(1,'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa',
 '22222222-2222-2222-2222-222222222222',12500);
EXEC sys.sp_generate_database_ledger_digest;
```

Capture the exact returned digest JSON through an approved independent export process, including database identity, collection time and custody evidence. Preserve a series of digests in immutable storage controlled by a separate identity. The following template expects a trusted historical digest array, not a fresh digest generated by the target being investigated. Use the official verification procedure documentation to prepare the input.

```sql
-- In a SQL client, supply a parameter containing the independently retained JSON array.
-- EXEC sys.sp_verify_database_ledger @digests = @TrustedDigestArray;
SELECT name, ledger_type_desc FROM sys.tables WHERE ledger_type<>0;
```

Verify that an ordinary UPDATE or DELETE on the append-only table is rejected in a disposable test; do not tamper with physical files. Insert a second valid synthetic row that is not in the expected instruction manifest: the ledger may remain cryptographically valid, but reconciliation must flag the unexpected instruction. This proves that cryptographic history is not an authorization or accounting proof. An updatable ledger table tracks historical versions and has storage/retention implications. Do not enable ledger indiscriminately on mutable high-volume data; evaluate history growth, digest cadence, verification cost and recovery lineage. Use independent evidence across restore incarnations; a new digest alone cannot prove old history.

### Lab R — Data discovery, restricted exports and tokenization

Catalog classification is a metadata operation. Execute as authorized data steward; do not sample or export customer values merely to discover the schema.

```sql
USE DataSecurityIsolationLab;
GO
ADD SENSITIVITY CLASSIFICATION TO bank.Customer.Email
WITH (LABEL='Confidential', INFORMATION_TYPE='Contact Info', RANK=HIGH);
SELECT OBJECT_SCHEMA_NAME(major_id) AS SchemaName,
 OBJECT_NAME(major_id) AS TableName, COL_NAME(major_id,minor_id) AS ColumnName,
 label, information_type, rank_desc
FROM sys.sensitivity_classifications;
```

For analytics use a separate token-vault database and identity; issue random 128-bit or larger tokens with uniqueness constraints. Store the original identifier encrypted with Guide 06 envelope encryption. A deterministic keyed pseudonym may be useful for approved joins; separate keys by purpose and tenant and record key version. This illustrative HMAC helper expects a canonical identifier already normalized under a documented domain policy, and a key obtained from approved custody. Do not place the key or identifier in telemetry.

```csharp
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
public static class AnalyticsPseudonym
{
    public static string Create(byte[] key, int tenant, string canonicalId)
    {
        if (key.Length < 32 || tenant <= 0 || canonicalId.Length is < 1 or > 128)
            throw new ArgumentException("Invalid token context");
        // Fixed tuple format; versioned, unambiguous component boundaries.
        byte[] input = JsonSerializer.SerializeToUtf8Bytes(
            new object[] { "analytics-subject-v1", tenant, canonicalId });
        try { return Convert.ToHexString(HMACSHA256.HashData(key, input)); }
        finally { CryptographicOperations.ZeroMemory(input); }
    }
}
```

This is pseudonymization, not anonymization. Protect mapping and key service from unauthorized enumeration, rate-limit token lookup, allow only approved dataset purposes, and handle key rotation with a controlled join-migration strategy. Never use a pseudonym as authorization proof. For irreversible anonymization, assess linkability and auxiliary data separately. Export through a dedicated worker with fixed projections, row count bounds, approved destination, short-lived access and a durable manifest; verify deletion and recipient retention. No general export API is provided.

### Lab S — Secretless Azure SQL, Redis and recovery boundary

Cloud extension: provision a distinct managed identity per API, audit exporter and reconciliation worker. Use the Azure SQL Entra admin only for provisioning. In the approved target database, create an external user and grant the appropriate narrow role (actual principal names must be unique and verified). Example template:

```sql
-- Azure SQL only; replace with the actual approved managed identity name.
-- CREATE USER [bank-payment-api] FROM EXTERNAL PROVIDER;
-- ALTER ROLE payment_api ADD MEMBER [bank-payment-api];
```

Use the following alternative to password-bearing connection strings on supported Azure hosts. Check SqlClient version and authentication package requirements; do not combine with AccessTokenCallback. Reuse a stable connection configuration per identity.

```text
Server=tcp:<approved-server>.database.windows.net,1433;Database=<approved-db>;Authentication=Active Directory Managed Identity;User ID=<user-assigned-client-id>;Encrypt=True;TrustServerCertificate=False;Connect Timeout=5;Max Pool Size=32;
```

Private endpoint DNS must resolve the normal SQL hostname to the approved private address; keep hostname validation. Test from the workload subnet and an unauthorized network. Restrict public access and egress through approved policies. Token renewal is not session revocation; see Guide 07 for independent workload epochs and connection draining. Provision separate read identity for EF Core projection access; never expand the procedure-only writer simply to make EF queries convenient.

Redis extension: cache public catalog or non-sensitive derived records with tenant and policy version in cache key. Do not cache authoritative balances for approval, current grants for financial commits, raw payment identifiers in shared telemetry, or database passwords. The following adapter deliberately caches only public product descriptions. Use TLS, ACL or supported Entra authentication, bounded timeouts and memory limits; make cache failure a bounded miss, not unlimited origin fallback.

```csharp
using Microsoft.Extensions.Caching.Distributed;
public sealed class PublicCatalogCache(IDistributedCache cache)
{
    public Task<string?> Get(int productId,CancellationToken ct) =>
        cache.GetStringAsync($"public:catalog:v1:{productId}",ct);
    public Task Set(int productId,string description,CancellationToken ct) =>
        cache.SetStringAsync($"public:catalog:v1:{productId}",description,
            new DistributedCacheEntryOptions { AbsoluteExpirationRelativeToNow=TimeSpan.FromSeconds(30) },ct);
}
```

Register through AddStackExchangeRedisCache with a protected configuration or supported identity-aware connection implementation; this helper is not wired into the payment API. Exercise Redis outage and verify no authorization bypass. For financial DR, restore isolated database, certificate/private key, CMK/KEK dependencies and external ledger digests; compare historical accepted instructions and current entitlements; establish independently enforced regional ownership before reopening. Guide 17 contains the local epoch simulation, which does not substitute for actual cross-region fencing.

### Lab T — Financial concurrency, fault injection and reconciliation


Use administrator-only SQL fixture inspection. For each independent case reset the disposable DB or use new stable IDs and appropriate opening funds. Check current fixture grant (50000 minor units; source 1 only). Maker and checker both have checker flag, so self-approval test proves dynamic SoD independently of role.

```sql
USE DataSecurityFinancialLab;
DECLARE @id uniqueidentifier='aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa';
EXEC dbo.CreatePayment 1,'11111111-1111-1111-1111-111111111111',@id,1,2,12500;
DECLARE @v binary(8)=(SELECT Version FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id);
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'11111111-1111-1111-1111-111111111111',@id,@v;
 THROW 51999,'Unexpected permit',1;
END TRY BEGIN CATCH IF ERROR_NUMBER()<>51002 THROW; END CATCH;
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v,1;
 THROW 51999,'Unexpected commit',1;
END TRY BEGIN CATCH IF ERROR_NUMBER()<>51006 THROW; END CATCH;
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
-- Expect 100000 and 50000. Payment remains pending.
EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v;
EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v;
-- Expect 87500 and 62500, one approval, two postings, one outbox.
SELECT * FROM dbo.SecurityAudit WHERE PaymentId=@id;
```

Two-session revocation: session A locks and updates member Active=0 and EntitlementRevision+1 inside a transaction; session B calls approve on a fresh pending payment. B should wait until A commits then reject. Reverse order may permit the earlier serialized approval. Repeat with scope deletion through the grant procedure and with lowering approval limit. For freeze, hold policy row X lock in session A, execute approval in B, commit freeze, observe refusal. Two concurrent same-checker duplicate approvals should commit one effect. Two competing 45000 payments against a fresh 50000 balance should yield at most one success. Use authorized administrator fixture preparation and reconcile opening balances separately. Repeating an approval after revocation can return 403 despite original success; recover outcome through an appropriately authorized receipt path, not a new payment identity. For test-only lost response, discard successful HTTP response and read the original record. Do not use production traffic or customer accounts.

```sql
SELECT p.TenantId,p.PaymentId FROM dbo.Payment p
LEFT JOIN dbo.Posting j ON j.TenantId=p.TenantId AND j.PaymentId=p.PaymentId
GROUP BY p.TenantId,p.PaymentId,p.State,p.SourceId,p.DestinationId,p.AmountMinor
HAVING (p.State='Posted' AND (COUNT(j.AccountId)<>2 OR SUM(j.DeltaMinor)<>0
 OR SUM(CASE WHEN j.AccountId=p.SourceId AND j.DeltaMinor=-p.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN j.AccountId=p.DestinationId AND j.DeltaMinor=p.AmountMinor THEN 1 ELSE 0 END)<>1))
 OR (p.State='Pending' AND COUNT(j.AccountId)<>0);
SELECT p.TenantId,p.PaymentId FROM dbo.Payment p WHERE p.State='Posted' AND
 (p.MakerId=p.CheckerId OR NOT EXISTS(SELECT 1 FROM dbo.SecurityAudit a
 WHERE a.TenantId=p.TenantId AND a.PaymentId=p.PaymentId AND a.ActorId=p.CheckerId
 AND a.Action='Approved' AND a.PolicyVersion IS NOT NULL AND a.EntitlementRevision IS NOT NULL)
 OR NOT EXISTS(SELECT 1 FROM dbo.Outbox o WHERE o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId AND o.EventType='PaymentPosted'));
```

Both queries must return zero rows. Additionally compare exact audit count, balances against independent opening manifest plus signed postings, and historical entitlement evidence at approval time. A current grant does not prove a historical approval was valid. Keep immutable grant history and independent accepted-instruction manifest in production; the lab only journals change revision/reason, not a complete historical policy snapshot.


Extend reconciliation with an independently retained opening manifest. The following fixture values must come from a separately controlled record in real operation. Run under consistent snapshot or quiesced test state. The three-account fixture is fixed, so any unexpected account is a discrepancy.

```sql
WITH Opening(TenantId,AccountId,OpeningMinor) AS (
 SELECT * FROM (VALUES(1,1,CONVERT(bigint,100000)),(1,2,CONVERT(bigint,50000)),
 (2,1,CONVERT(bigint,90000))) v(TenantId,AccountId,OpeningMinor)
), Movement AS (
 SELECT TenantId,AccountId,SUM(CONVERT(decimal(38,0),DeltaMinor)) AS Delta
 FROM dbo.Posting GROUP BY TenantId,AccountId
)
SELECT COALESCE(a.TenantId,o.TenantId) TenantId,
 COALESCE(a.AccountId,o.AccountId) AccountId
FROM dbo.Account a FULL JOIN Opening o ON o.TenantId=a.TenantId AND o.AccountId=a.AccountId
LEFT JOIN Movement m ON m.TenantId=a.TenantId AND m.AccountId=a.AccountId
WHERE a.AccountId IS NULL OR o.AccountId IS NULL
 OR CONVERT(decimal(38,0),a.BalanceMinor)<>o.OpeningMinor+COALESCE(m.Delta,0);
```

Expected zero rows. Independent expected instruction manifests must also detect missing payments, not just mismatched existing payments. Compare exact tenant, payment, source, destination, amount, checker and expected posting legs. Compare counts and identity sets; net-zero totals alone cannot detect offsetting errors. Check one approved audit record and one outbox record per posted instruction. For real settlement, compare provider evidence and outstanding holds from the Phase 03 workflow; this lab performs internal transfer only. Test rollback after debit and lost acknowledgement using the original request ID. Never log raw financial payloads to reproduce an incident.

### Lab U — Architecture tests, migrations and benchmark harness

Run catalog checks under an authorized release-verifier principal. Ensure explicit grants are expected and no roles transitively expand authority. Catalog queries are evidence inputs, not a complete effective-permission proof.

```sql
USE DataSecurityFinancialLab;
SELECT r.name RoleName,u.name MemberName FROM sys.database_role_members rm
JOIN sys.database_principals r ON r.principal_id=rm.role_principal_id
JOIN sys.database_principals u ON u.principal_id=rm.member_principal_id;
SELECT USER_NAME(grantee_principal_id) PrincipalName,state_desc,permission_name,
 OBJECT_SCHEMA_NAME(major_id) SchemaName,OBJECT_NAME(major_id) ObjectName
FROM sys.database_permissions WHERE class=1;
CREATE USER financial_test WITHOUT LOGIN;
ALTER ROLE payment_api ADD MEMBER financial_test;
EXECUTE AS USER='financial_test';
SELECT HAS_PERMS_BY_NAME('dbo.Account','OBJECT','UPDATE') DirectWrite,
 HAS_PERMS_BY_NAME('dbo.Payment','OBJECT','SELECT') DirectRead,
 HAS_PERMS_BY_NAME('dbo.ApprovePayment','OBJECT','EXECUTE') ApprovedOperation;
REVERT;
-- Expected 0,0,1. Also perform actual denied operations in disposable tests.
ALTER ROLE payment_api DROP MEMBER financial_test;
DROP USER financial_test;
```

Migration gate: record expected signed module object IDs and certificate thumbprints before deployment; inspect sys.crypt_properties and sys.certificates after deployment, verify actual restricted-caller execution and direct table denial. In the isolation lab, verify sys.security_policies.is_enabled, expected sys.security_predicates operations and scoped grants. A successful migration that drops a signature or policy is a failed security deployment. Use an independent deployment identity; enforce approved artifact and review. For safe rollback, deploy a forward-compatible correction that preserves current permissions, rather than blindly restoring old grants.

For integration tests create the SQL databases from the preceding scripts in a real SQL Server 2022 test container or disposable instance, run under test users with approved permissions and reset state per case. EF InMemory is not suitable for proving SQL RLS, ownership chaining, locking or encryption. Example xUnit test (separate test project with SqlClient and xUnit; environment connection uses approved dedicated principal, not administrator):

```csharp
using Microsoft.Data.SqlClient;
using Xunit;
public sealed class PermissionTests
{
    [Fact]
    public async Task WriterCannotReadAccountTable()
    {
        var cs=Environment.GetEnvironmentVariable("TEST_PAYMENT_SQL")
            ?? throw new InvalidOperationException("Missing restricted test identity");
        await using var c=new SqlConnection(cs);
        await c.OpenAsync();
        await using var q=new SqlCommand("SELECT TOP (1) AccountId FROM dbo.Account",c);
        var e=await Assert.ThrowsAsync<SqlException>(async ()=> { await q.ExecuteScalarAsync(); });
        Assert.Equal(229,e.Number);
    }
}
```

Add tests for direct DML denial, wrong-tenant lookup, same-role maker self-approval, over-limit checker, policy freeze, revocation before commit and duplicate replay. Execute actual commands through both approved and denied principals. If a test cannot connect, fail setup rather than treating connection failure as proof of authorization. Test auditing and backup recovery on separate instances only.

Benchmark with a fixed synthetic row count and data skew. Compare same query/result under unrestricted baseline, RLS, RLS + indexed mapping and restricted projection. Do not disable production RLS for comparison. Record logical reads, actual plan, CPU, p50/p95/p99, allocations, throughput and errors; compare results as appropriate per authorized tenant, not unrestricted result counts. Use a test-only reference table containing identical authorized rows to control selectivity.

```sql
SET STATISTICS IO, TIME ON;
-- DataSecurityIsolationLab, execute under TenantA and capture actual plan.
EXECUTE AS USER='TenantA';
SELECT TenantId,AccountId,Balance FROM api.AccountSummary WHERE AccountId=1001;
REVERT;
SET STATISTICS IO, TIME OFF;
```

Scale the fixture intentionally for meaningful measurements. Run repeated warm and cold tests without clearing shared production caches. BenchmarkDotNet can measure pure DTO projection or tokenization CPU separately; use k6 constant-arrival-rate against a disposable authenticated API for end-to-end goodput, with fixed stable IDs per instruction and synthetic actors. Never benchmark using production accounts. Record offered vs completed rate, rejects, timeout uncertainty and invariant checks after each run. No measured results are supplied.

## 06 — Enterprise banking scenarios

| Scenario | Threat | Selected controls | Acceptance evidence |
|---|---|---|---|
| Retail statement | Cross-tenant disclosure | Principal-bound RLS, safe projection | Exact authorized row set |
| Corporate payment | Self-approval or over-limit | Current checker scope and SQL transaction | Distinct actor, exact postings |
| Financial reporting | Broad export of identifiers | Tokenized dataset and bounded exporter | Approved manifest and destination |
| DBA operations | Unauthorized live plaintext | Always Encrypted or AEAD with separate custody | Key-access denial tests |
| Backup theft | Offline disclosure | TDE/backup encryption, isolated storage | Restore with approved protector only |
| Malicious privilege change | Runtime gains admin | Scoped roles, PIM, independent audit | Effective-permission diff |
| Regional outage | Restored obsolete grants | Fencing, current entitlement history, restore test | Recovery journal, reconciliation |
| Audit outage | Missing accountability | Health alert, risk-based fail behavior, independent export | Measured gap and incident record |
| Cache outage | Unbounded database load | Admission limits, origin concurrency | Settlement goodput maintained |
| Settlement uncertainty | Duplicate or premature release | Durable workflow and provider reference | Exact original outcome evidence |

### Corporate banking transaction

An authenticated maker submits a stable payment ID. The restricted API calls CreatePayment; the database checks membership and source ownership. A checker requests the current version through the scoped read procedure, then approves only within the source-account scope and amount limit. The database locks current policy and membership, checks immutable instruction revision and distinct identity, locks accounts, debits conditionally and writes both legs, approved state, audit and outbox atomically. A timeout after dispatch is unknown until the authoritative record is read. The application cannot grant itself checker access. Runtime database identity is nevertheless trusted to supply mapped actor IDs; stronger compromised-API resistance requires independent signed or delegated transaction evidence from Guide 02/06.

### Regional recovery

An encrypted backup without recoverable protector is unusable. Restore data and protectors into an isolated target; verify database integrity and historical ledger digests, reconcile against external expected instructions and provider evidence, compare security principal mappings and revocation versions, fence obsolete writers, then approve reopening. Do not promote based on a healthy connection or a successful RESTORE VERIFYONLY alone. Test legal residency, key location, retention and access to backup copies separately. Immutable backup storage protects against certain destructive actions but does not guarantee business-correct history.

## 07 — Performance, security and operations

### Worked capacity models

These are assumptions for engineering exercises, not product limits or measured benchmarks. Use decimal MB/GB unless MiB/GiB is explicit.

| Model | Calculation | Result / interpretation |
|---|---|---|
| SQL occupancy | 800 ops/s × 0.025 s | 20 concurrent operations average |
| Admission capacity | 32 permits / 0.025 s | 1,280/s ideal ceiling |
| 70% utilization | 20 / 0.7 | 29 permits rounded up |
| Pool fleet ceiling | 40 replicas × 32 | 1,280 sessions configured upper bound |
| Rotation overlap | 1,280 × 2 generations | 2,560 potential sessions |
| RLS CPU overhead | 2,000/s × 0.2 ms | 0.4 CPU cores incremental |
| RLS scan amplification | 10,000 pages / 100 pages | 100× reads; compare same result |
| Tenant skew | 40% of 5,000/s | 2,000/s hot tenant demand |
| Audit ingress | 3,000 events/s × 700 B | 2.1 MB/s |
| Audit retention | 2.1 MB/s × 86,400 × 30 | 5,443.2 GB raw |
| Evidence copies | 5,443.2 × 2 | 10,886.4 GB before compression |
| Audit outage buffer | 2.1 MB/s × 600 s | 1,260 MB minimum payload |
| Audit catch-up | 1,260 MB / (5 − 2.1) MB/s | 434.5 s under continued ingress |
| Ledger digest cadence | 86,400 / 300 | 288 digests/day; not RPO guarantee |
| History growth | 100 updates/s × 300 B × 86,400 | 2.592 GB/day raw history |
| TDE scan ideal | 2 TB / 200 MB/s | 10,000 s = 2.78 h lower bound |
| Backup restoration | 600 GB / 150 MB/s | 4,000 s = 66.7 min lower bound |
| Restore RTO | 5+10+67+20+8 min | 110 min sequential modeled recovery |
| Log replay | 40 GB / 80 MB/s | 500 s ideal redo time |
| RPO exposure | 12 s × 400 accepted/s | 4,800 potentially missing identities |
| Key operation demand | 500 writes/s × 1 wrap | 500 wraps/s |
| Key rotation | 6M rows × 2 operations / 400 ops/s | 8.33 h ideal rewrap (excludes verification) |
| Envelope overhead | 512 B payload + 28 + 384 + 100 | 1,024 B, 100% raw overhead |
| Export bound | 50,000 rows × 400 B | 20 MB raw payload |
| Cache origin load | 2,000/s × (1−0.95) | 100/s normal, 2,000/s outage |
| Retry amplification | 800/s × 2 attempts | 1,600/s worst-case if all retry once |
| Revocation exposure | 5 min stale permit × 20 ops/s | 6,000 candidate attempts; must be denied at resource |
| Token collision approximation | n=10^9, n(n−1)/(2×2^128) | ~1.47×10^-21; enforce uniqueness regardless |
| Reconciliation throughput | 12M rows / 20,000 rows/s | 600 s ideal scan |
| N−1 reserve | 3 cells × 2,000/s, one lost | 4,000/s surviving; at 70% target 2,800/s |

### Monitoring and evidence

Record bounded security event categories: auth_failed, access_denied, policy_changed, module_signature_missing, audit_export_failed, ledger_verify_failed, recovery_fence_denied. Distinguish denial from infrastructure failure and known rollback from uncertain outcome. Protect subject/payment identifiers in restricted audit; do not use them as metric labels. Use separate audit pipeline with immutable retention and monitored delivery. Measure newest independently received audit timestamp, oldest unexported record, missing digests, restore age, discrepancy count and permission drift. Alert immediately on integrity violations; availability error budgets do not permit unauthorized financial effects.

```promql
sum(rate(bank_security_decisions_total{outcome="deny"}[5m]))
# custom application metrics; ensure series exist and alerts handle missing data
max(bank_audit_oldest_unexported_seconds)
max(bank_reconciliation_discrepancies)
```

SQL inspection (restricted diagnostic principal): sys.dm_database_encryption_keys for TDE progress, sys.database_permissions and sys.database_role_members for grant review, sys.security_policies and sys.security_predicates for RLS drift, sys.crypt_properties for signing, sys.dm_exec_requests and blocking diagnostics for pressure. SQL Server 2022 DMV permissions vary; grant only documented permissions, not sysadmin. Query Store plan/history access is sensitive. Extended Events exercise on disposable instance:

```sql
CREATE EVENT SESSION DataSecErrors ON SERVER
ADD EVENT sqlserver.error_reported(WHERE ([error_number]=(229)))
ADD TARGET package0.ring_buffer;
ALTER EVENT SESSION DataSecErrors ON SERVER STATE=START;
-- Execute approved denied-operation test, inspect via sys.dm_xe_session_targets.
-- Stop and drop when complete; event payload may contain sensitive details.
ALTER EVENT SESSION DataSecErrors ON SERVER STATE=STOP;
DROP EVENT SESSION DataSecErrors ON SERVER;
```

### Operational runbooks

| Incident | Immediate containment | Recovery evidence |
|---|---|---|
| Tenant leakage | Disable affected route/export, preserve evidence | Correct scoped queries; negative isolation tests |
| Unexpected broad grant | Freeze affected financial capability; isolate principal | Effective-permission diff and independent review |
| Missing module signature | Stop affected release, no broad fallback grant | Re-sign reviewed module and verify restricted execution |
| RLS drift | Block affected access path | Restore reviewed predicate and validate row set |
| Key unavailable | Stop affected decrypt/write paths; preserve obligations | Restore correct historical protector, verify decrypt |
| Key compromise | Isolate key operations, scope affected data | Approved rotation, re-encryption where needed, incident evidence |
| Audit pipeline failure | Apply approved fail behavior; alert custodian | Restore delivery, bound and investigate gaps |
| Ledger verification failure | Freeze suspect financial effects, preserve immutable evidence | Independent digest and accounting investigation |
| Backup restore failure | Keep recovery target isolated | Successful restore with valid protector and integrity check |
| Regional split brain | Independently fence writers, stop unsafe promotion | Exclusive authority, verified history |
| Redis outage | Bound origin concurrency, shed optional read work | SQL goodput and no authorization bypass |
| Unknown payment outcome | Preserve original ID, no duplicate instruction | Authoritative receipt and provider evidence |

## 08 — Best practices and anti-patterns

| Anti-pattern | Replacement |
|---|---|
| Shared sysadmin credentials | Dedicated narrowly scoped principals |
| Runtime db_owner | Explicit execute grants |
| Broad schema EXECUTE | Enumerated approved modules |
| REVOKE assumed to deny | Test inherited permissions |
| DENY assumed universal | Review ownership and column exception |
| Login name used as customer identity | Stable verified business mapping |
| Contained user without lifecycle | Provision/revoke and audit |
| App role used without pool reset | Prefer workload principal; test restoration |
| TRUSTWORTHY for convenience | Explicit module delegation |
| EXECUTE AS OWNER for all modules | Narrow proxy or certificate signature |
| Signing arbitrary dynamic SQL | Reviewed typed restricted operations |
| ALTER without re-signing | Release signature gate |
| Tenant header as entitlement | Authoritative mapping |
| RLS as sole compromised-DBA defense | Independent admin controls |
| EF filter as only isolation | SQL permissions and row scope |
| Mutable context in pooled connection | Verified initialization/reset |
| Missing composite tenant FK | Composite relationship keys |
| DDM treated as encryption | Remove access or encrypt |
| TDE assumed to protect live reader | Client-side encryption where needed |
| CMK accessible to all DBAs | Separate key custody |
| Deterministic encryption everywhere | Evaluate equality leakage |
| Lost TDE certificate | Tested protected key backup |
| Backup verification only | Actual isolated restore |
| Raw ID hash labeled anonymous | Purpose-scoped tokenization |
| Unbounded data export | Approved bounded manifest |
| Query parameters concatenated | Typed SQL parameters |
| Dynamic identifier from request | Fixed allowlist |
| Secrets in connection string logs | Redaction and managed identity |
| Telemetry as financial receipt | Durable authoritative records |
| Audit kept solely by same DBA | Independent evidence custody |
| Ledger digest generated after incident only | Continuous historical anchoring |
| Ledger valid means payment valid | Independent authorization and reconciliation |
| Net-zero totals as only check | Exact identity and leg matching |
| Old backup promoted immediately | Current entitlement and fencing checks |
| Revoking login assumes session termination | Verify target sessions and resource gate |
| Cache approval as truth | Current transaction check |
| Migration disables RLS silently | Governed maintenance and release gate |
| Production payload in test DB | Synthetic fixtures |
| Benchmark bypasses security | Equivalent authorized workloads |
| Timeout interpreted as rollback | Recover original receipt |

## 09 — Testing and validation

The following are proposed verification cases, not completed results. Execute only against owned/authorized disposable environments. Record fixture, identity, expected result, observed result, version, timestamp and evidence location. A setup failure is not a passing negative test.

| ID | Verification | Required result |
|---|---|---|
| V01 | Valid mapped maker creates instruction | One pending record |
| V02 | Invalid token | No operation |
| V03 | Wrong issuer/audience | Authentication rejected |
| V04 | Workload token on human endpoint | Denied |
| V05 | Maker attempts self-approval | No posting |
| V06 | Independent authorized checker | Two exact legs |
| V07 | Checker over amount limit | Denied |
| V08 | Checker outside account scope | Denied |
| V09 | Inactive member | Denied |
| V10 | Policy frozen | Denied |
| V11 | Stale payment revision | Conflict |
| V12 | Exact submission replay | One instruction |
| V13 | Same ID changed amount | Conflict |
| V14 | Duplicate approval | One effect |
| V15 | Competing debits | No negative balance |
| V16 | Inject failure after debit | Atomic rollback |
| V17 | Lost successful response | Original record recovered |
| V18 | Revocation commits before approval | Denied |
| V19 | Approval commits before revocation | One historically authorized effect |
| V20 | Unprivileged direct account SELECT | Permission denied |
| V21 | Unprivileged direct account UPDATE | Permission denied |
| V22 | Runtime modifies grant | Denied |
| V23 | Runtime modifies RLS | Denied |
| V24 | Runtime alters procedure | Denied |
| V25 | Role-derived grant | Effective permission matches |
| V26 | Explicit DENY test | Denied as expected |
| V27 | REVOKE inherited grant test | Remaining grant recognized |
| V28 | Tenant A RLS read | Only tenant A |
| V29 | Tenant B RLS read | Only tenant B |
| V30 | Unmapped principal | No rows |
| V31 | Cross-tenant insert | Blocked |
| V32 | Cross-tenant tenant-key update | Blocked |
| V33 | Cross-tenant foreign key | Rejected |
| V34 | Restricted view | No sensitive field |
| V35 | Direct base read without grant | Denied |
| V36 | Masked email | Masked display |
| V37 | Granular UNMASK | Only approved scope |
| V38 | Revoke UNMASK | Mask restored |
| V39 | Unsigned cross-owner procedure | Denied |
| V40 | Signed procedure | Scoped result |
| V41 | Direct read after signing | Still denied |
| V42 | Alter signed module | Signature gate fails until re-signed |
| V43 | Fixed proxy scope | No unauthorized caller grant |
| V44 | Unsupported sort | Rejected |
| V45 | Parameterized benign unusual string | Treated as data |
| V46 | Pooled tenant reuse | No cross-tenant leakage |
| V47 | EF filter bypass review | Restricted database identity still enforced as designed |
| V48 | TDE encryption completion | State verified |
| V49 | Restore without protector | Fails safely |
| V50 | Restore with authorized protector | Integrity and decrypt verified |
| V51 | Always Encrypted authorized client | Plaintext accessible as approved |
| V52 | Database-only reader | Ciphertext or denied |
| V53 | Driver without key access | Decryption fails |
| V54 | Historical key rotation | Old backups recoverable |
| V55 | Audit successful operation | Expected event captured |
| V56 | Audit denied operation | Expected configured event captured |
| V57 | Audit exporter outage | Alert and defined failure behavior |
| V58 | Append-only ledger update | Rejected |
| V59 | Trusted digest verification | Expected history verified |
| V60 | Valid ledger but unexpected instruction | Reconciliation detects mismatch |
| V61 | Missing expected payment | Independent manifest flags it |
| V62 | Wrong posting leg | Exact reconciliation flags it |
| V63 | Missing outbox | Discrepancy detected |
| V64 | Account reconstruction | Exact match |
| V65 | Private endpoint access | Approved path succeeds |
| V66 | Unapproved network | Access refused |
| V67 | Expired or revoked workload | No new unauthorized effect |
| V68 | Redis unavailable | Bounded fallback, no policy bypass |
| V69 | Migration changes grants | Review gate detects drift |
| V70 | Restore old entitlement | Reopening blocked until current history verified |
| V71 | Old region writer | Resource rejects obsolete authority |
| V72 | Export over quota | No unapproved data transfer |
| V73 | Pseudonym domain separation | Distinct tenant/purpose outputs |
| V74 | Sensitive telemetry inspection | No raw keys or customer identifiers in general telemetry |
| V75 | Saturated reporting | Protected settlement capacity |
| V76 | Restore drill | Observed RTO/RPO and reconciled obligations |

## 10 — Production readiness checklist

All boxes remain open until evidence is collected and approved. Assign owners and expiry for any approved exception. Financial and tenant-isolation failures are release blockers.

- [ ] Data inventory complete across replicas, backups, CDC and cache.
- [ ] Owners and classification verified.
- [ ] Purpose and retention defined.
- [ ] Data residency constraints documented.
- [ ] Synthetic test data only.
- [ ] Secrets excluded from source and telemetry.
- [ ] Runtime identities individually scoped.
- [ ] Deployment identity separate.
- [ ] Reporting identity separate.
- [ ] Audit reader separate.
- [ ] Key custodian separate.
- [ ] Recovery approver separate.
- [ ] Effective permissions reviewed including nested roles.
- [ ] No runtime sysadmin/db_owner.
- [ ] No unnecessary public grants.
- [ ] Login/user mapping lifecycle tested.
- [ ] TLS hostname validation enabled.
- [ ] Private access tested.
- [ ] Public exposure restricted.
- [ ] Outbound destinations approved.
- [ ] Stored procedures use typed parameters.
- [ ] Dynamic identifiers allowlisted.
- [ ] Module signatures verified after release.
- [ ] Impersonation scope reviewed.
- [ ] TRUSTWORTHY and chaining configuration reviewed.
- [ ] Tenant keys and foreign keys composite.
- [ ] RLS predicates validated.
- [ ] RLS block coverage validated.
- [ ] Pooled context isolation tested.
- [ ] EF filters not sole boundary.
- [ ] Restricted projections validated.
- [ ] Masking not relied on for secrecy.
- [ ] Current maker-checker entitlement checked.
- [ ] Amount limits enforced at commit.
- [ ] Immutable intent and stable ID enforced.
- [ ] Concurrent overspend tests pass.
- [ ] Rollback tests pass.
- [ ] Unknown outcome recovery tested.
- [ ] TDE and backup encryption policy approved.
- [ ] Historical protectors retained.
- [ ] Independent restore succeeded.
- [ ] Always Encrypted threat boundary verified.
- [ ] Secure enclave configuration reviewed where used.
- [ ] Key rotation tested.
- [ ] Tokenization scope and key custody approved.
- [ ] Export bounds and destination verified.
- [ ] Audit configuration and failure policy approved.
- [ ] Audit delivery monitored independently.
- [ ] Sensitive diagnostic access limited.
- [ ] Ledger digest custody verified.
- [ ] Historical ledger verification tested.
- [ ] Independent expected-instruction manifest retained.
- [ ] Exact posting and balance reconciliation passes.
- [ ] Cache failure cannot bypass authorization.
- [ ] Security-aware load tests completed.
- [ ] Recovery RTO/RPO measured.
- [ ] Current entitlements verified after restore.
- [ ] Old regional writer independently fenced.
- [ ] Migration and permission drift gates pass.
- [ ] Incident runbooks exercised.
- [ ] Residual risk approved by accountable owners.
- [ ] External settlement integration verified before real money use.

## 11 — Architecture Decision Record — ADR-SEC-008

**Status:** Proposed, awaiting runtime verification and governance approval.

**Context:** Banking cells share financial and customer data with reporting, settlement, audit and recovery services. Privileged database access, tenant leakage, credential compromise, offline theft and correlated evidence loss require distinct controls. The earlier security guides establish trusted identity, resource authorization, OAuth, API protection, cryptographic custody and workload identity.

**Decision:** Adopt procedure-scoped financial writes with current authoritative maker-checker guards; principal-bound RLS and restricted projections for suitable read workloads; composite tenant keys; client-side encryption where the SQL reader is outside the trust boundary; managed workload identities; separate key, audit and recovery custody; independently retained ledger digests and exact financial reconciliation. Use TDE/backup encryption as media controls, not live-query secrecy. Avoid broad role grants and arbitrary privileged modules. Verify restored security state and independent fencing before regional promotion.

**Alternatives:** Application-only filters are simpler but cannot constrain other data paths. Database-per-tenant gives stronger separation but increases fleet cost and migrations; choose for contractual or risk requirements. Full client-side encryption restricts queries and increases key dependencies; use selectively. External policy decisions alone cannot serialize mutable financial state. Ledger alone cannot prove correct business intent. Choose scoped controls based on threat, not product count.

**Consequences:** Increased provisioning, key recovery and evidence management effort; narrower blast radius; explicit separation of responsibilities; query and migration performance must be measured. Shared API actor mapping remains trusted and must be strengthened where the compromised-application threat requires it.

**Verification:** V01–V76 and readiness gates. No production approval without effective-permission tests, independent restore, exact reconciliation and security evidence review.

**Review triggers:** New tenant model, data classification, sensitive export, identity provider, schema migration, SQL upgrade, key rotation, ledger configuration, region or regulatory obligation, security incident.

### Handbook integration and next guide

- [Phase 01 SQL Server security and access control](../../databases/sql-server/database-security-access-control.md)
- [Phase 01 enterprise database architecture](../../databases/sql-server/enterprise-database-architecture.md)
- [Phase 02 enterprise backend architecture](../../system-design/decision-guides/enterprise-reference-architecture.md)
- [Phase 03 distributed reference architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md)
- [Phase 03 multi-region recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md)
- [SEC-001 threat modeling](guide-01-architecture-and-threat-modeling.md)
- [SEC-002 identity](guide-02-identity-and-authentication.md)
- [SEC-003 authorization](guide-03-authorization-and-access-control.md)
- [SEC-004 OAuth/OIDC](guide-04-oauth2-and-openid-connect.md)
- [SEC-005 API security](guide-05-api-and-web-application-security.md)
- [SEC-006 cryptography](guide-06-cryptography-and-key-management.md)
- [SEC-007 workload identity](guide-07-secrets-and-workload-identity.md)
- [Master roadmap](../../roadmaps/enterprise-engineering/README.md)

Next: Guide 09 — Zero Trust & Network Security. Phase 04 authored 8/15; overall 60/128. These are authoring milestones, not assurance completion.

## 12 — Official technical references

Selected Microsoft RLS, certificate signing, TDE, enclave and Ledger documentation was checked during authoring. Additional links are recommended technical references, not individually revalidated. Use the SQL Server 2022 view and actual provider/version before deployment.

1. [SQL Server security best practices](https://learn.microsoft.com/en-us/sql/relational-databases/security/sql-server-security-best-practices?view=sql-server-ver16)
2. [Database Engine permissions](https://learn.microsoft.com/en-us/sql/relational-databases/security/permissions-database-engine?view=sql-server-ver16)
3. [Getting started with Database Engine permissions](https://learn.microsoft.com/en-us/sql/relational-databases/security/authentication-access/getting-started-with-database-engine-permissions?view=sql-server-ver16)
4. [Determine effective permissions](https://learn.microsoft.com/en-us/sql/relational-databases/security/authentication-access/determining-effective-database-engine-permissions?view=sql-server-ver16)
5. [DENY](https://learn.microsoft.com/en-us/sql/t-sql/statements/deny-transact-sql?view=sql-server-ver16)
6. [Ownership chains and context switching](https://learn.microsoft.com/en-us/sql/relational-databases/tutorial-ownership-chains-and-context-switching?view=sql-server-ver16)
7. [EXECUTE AS clause](https://learn.microsoft.com/en-us/sql/t-sql/statements/execute-as-clause-transact-sql?view=sql-server-ver16)
8. [Signing stored procedures with a certificate](https://learn.microsoft.com/en-us/sql/relational-databases/tutorial-signing-stored-procedures-with-a-certificate?view=sql-server-ver16)
9. [Row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security?view=sql-server-ver16)
10. [Dynamic data masking](https://learn.microsoft.com/en-us/sql/relational-databases/security/dynamic-data-masking?view=sql-server-ver16)
11. [Transparent data encryption](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/transparent-data-encryption?view=sql-server-ver16)
12. [SQL Server and database encryption keys](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/sql-server-and-database-encryption-keys-database-engine?view=sql-server-ver16)
13. [Backup encryption](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/backup-encryption?view=sql-server-ver16)
14. [Always Encrypted key management](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/overview-of-key-management-for-always-encrypted?view=sql-server-ver16)
15. [Always Encrypted with secure enclaves](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/always-encrypted-enclaves?view=sql-server-ver16)
16. [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine?view=sql-server-ver16)
17. [Create a server audit and database audit specification](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/create-a-server-audit-and-database-audit-specification?view=sql-server-ver16)
18. [CREATE SERVER AUDIT](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-server-audit-transact-sql?view=sql-server-ver16)
19. [SQL injection](https://learn.microsoft.com/en-us/sql/relational-databases/security/sql-injection?view=sql-server-ver16)
20. [Writing secure dynamic SQL](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/writing-secure-dynamic-sql?view=sql-server-ver16)
21. [SQL Server security documentation hub](https://learn.microsoft.com/en-us/sql/relational-databases/security/security-center-for-sql-server-database-engine-and-azure-sql-database?view=sql-server-ver16)

22. [SQL Server Ledger overview](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview?view=sql-server-ver16)
23. [Ledger digest management](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-digest-management)
24. [Verify ledger from digest storage](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sys-sp-verify-database-ledger-from-digest-storage-transact-sql)
25. [ADD SIGNATURE](https://learn.microsoft.com/en-us/sql/t-sql/statements/add-signature-transact-sql)
26. [Always Encrypted enclave configuration](https://learn.microsoft.com/sql/relational-databases/security/encryption/configure-always-encrypted-enclaves)
27. [Azure SQL auditing managed identity](https://learn.microsoft.com/en-us/azure/azure-sql/database/auditing-managed-identity)
28. [EF Core global query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
29. [EF Core SQL queries](https://learn.microsoft.com/en-us/ef/core/querying/sql-queries)
30. [SQL Server connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling)
31. [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication)
32. [Azure SQL private endpoint](https://learn.microsoft.com/en-us/azure/azure-sql/database/private-endpoint-overview)
33. [Azure SQL data discovery and classification](https://learn.microsoft.com/en-us/azure/azure-sql/database/data-discovery-and-classification-overview)
34. [Azure Key Vault keys](https://learn.microsoft.com/en-us/azure/key-vault/keys/about-keys)
35. [Azure immutable blob storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview)
36. [Azure SQL TDE customer-managed keys](https://learn.microsoft.com/en-us/azure/azure-sql/database/transparent-data-encryption-byok-overview)
37. [Microsoft Entra PIM](https://learn.microsoft.com/en-us/entra/id-governance/privileged-identity-management/pim-configure)
38. [OWASP SQL injection prevention](https://cheatsheetseries.owasp.org/cheatsheets/SQL_Injection_Prevention_Cheat_Sheet.html)
39. [OWASP database security](https://cheatsheetseries.owasp.org/cheatsheets/Database_Security_Cheat_Sheet.html)
40. [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
41. [NIST Zero Trust Architecture](https://csrc.nist.gov/pubs/sp/800/207/final)
42. [NIST key management](https://csrc.nist.gov/pubs/sp/800/57/pt1/r5/final)
43. [Redis security](https://redis.io/docs/latest/operate/oss_and_stack/management/security/)
44. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/net/)
45. [ASP.NET Core authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/)
46. [ASP.NET Core resource authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased)
47. [SQL Server Extended Events](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/extended-events)
48. [SQL Server backup and restore](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/back-up-and-restore-of-sql-server-databases)
49. [SQL Server Ledger documentation](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-landing-sql-server)
50. [Azure SQL failover groups](https://learn.microsoft.com/en-us/azure/azure-sql/database/failover-group-sql-db)

**Validation and limitations:** This guide adapts the actual SEC-003 procedure-only financial laboratory and Phase 01 principal/RLS/module-signing/encryption exercises, with additional ledger, classification, export, cloud and recovery exercises. The databases are deliberately separate; the SQL Ledger example is not wired atomically to the financial lab. The fixed tenant, direct mapping of approved test OIDs, per-instruction approval limit, privileged fault switch and synthetic SGD internal transfers are teaching choices. Production requires independent identity mapping, trusted step-up evidence, full risk and settlement integration, audited freeze/entitlement administration, independent export and digest custody, real cloud deployment, external key provisioning, and independently enforced regional fencing. The EF read-side extension requires separate restricted projection/principal setup. The benchmark and integration scenarios are proposed, not measured. .NET SDK, Docker and sqlcmd were unavailable; no C# compilation, SQL execution, cloud deployment, Redis verification, Mermaid rendering or runtime tests were performed. Structural checks do not establish security correctness.
