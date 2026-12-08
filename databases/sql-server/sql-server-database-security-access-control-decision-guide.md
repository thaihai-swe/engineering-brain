---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Database Security & Access Control — Decision Guide

> SQL Server Engineering Handbook · Guide 07 · Proposed engineering standard
>
> Baseline: SQL Server 2022 (16.x), compatibility level 160. Validate edition, platform, driver, patch level and deployment-specific capabilities before adoption. Examples use fictitious data in an isolated lab, not a production financial system.

## 01. Core principles and mental models

Security is a property of the entire system, not a feature enabled on a database. Establish the threat model, identify assets and actors, define authorization boundaries, enforce them independently, and collect evidence that controls work. Default to denial of access through absence of grants; explicitly authorize the minimum operation, data scope and duration required.

| Principle | Engineering requirement | Evidence |
|---|---|---|
| Confidentiality | Only authorized identities see sensitive data | Negative access tests; encryption and key-access evidence |
| Integrity | Only authorized commands modify valid state | Constraints, scoped writes, approval workflow |
| Availability | Security controls must survive outages and recovery | Restore drills, audit failure tests, capacity tests |
| Least privilege | Grant capability, not administrative membership | Effective permission review |
| Separation of duties | Separate DBA, security, key custodian and auditor roles | Independent approvals and access reviews |
| Accountability | Attribute activity to a durable identity | Correlated database and application audit events |
| Defense in depth | No single control is assumed sufficient | Independent tests at each boundary |

### Threat model

| Actor or failure | Risk | Primary controls | Residual risk |
|---|---|---|---|
| Unauthenticated network client | Unauthorized connection | Network segmentation, authentication, TLS | Stolen identity |
| Compromised application | Excessive database access | Narrow role, procedures, RLS, rate limits | All actions permitted to that application |
| Tenant user | Cross-tenant access | Verified tenant binding, RLS, composite foreign keys | Side channels; compromised service |
| Privileged administrator | Sensitive plaintext access or policy alteration | Always Encrypted where suitable, separation of keys, external audit | Availability and metadata exposure |
| Stolen backup | Offline disclosure | TDE or backup encryption, separate key custody | Stolen keys |
| Malicious or accidental deployment | Permission expansion | Reviewed migrations, signatures, drift detection | Approved but incorrect change |

Authentication proves an identity; authorization decides what it can do. Encryption protects particular data paths; it does not replace authorization. Auditing records actions; it does not itself prevent them. A tenant ID supplied by a request is a selector, never proof of entitlement.

```mermaid
flowchart TD
    A[Identity provider and service identity] --> B[Network boundary and TLS]
    B --> C[SQL authentication and principal mapping]
    C --> D[Role and module permissions]
    D --> E[Row and column access controls]
    E --> F[Data and storage protection]
    C --> G[Audit and security monitoring]
    D --> G
    E --> G
    F --> H[Independent key custody and recovery]
```

## 02. Architecture and internal mechanisms

### 2.1 Authentication and principal mapping

Prefer centralized identities and managed service credentials where supported. Windows authentication uses Windows identities/groups; SQL authentication uses SQL Server-managed logins and requires mixed mode for ordinary SQL logins. Microsoft Entra authentication is available in supported SQL Server 2022 configurations (including Azure Arc-enabled deployments); verify the actual platform prerequisites rather than assuming Azure SQL Database behavior applies to a standalone instance. Contained database users may authenticate at database scope when containment and relevant settings are enabled. Users without login, certificate users and asymmetric-key users do not independently authenticate as ordinary client logins.

| Principal | Scope | Typical use |
|---|---|---|
| Login | Server | Connection identity |
| Server role | Server | Group of server-level capabilities |
| Database user | Database | Authorization identity mapped to login or contained identity |
| Database role | Database | Application capabilities |
| Certificate user | Database | Module signature permission augmentation |
| Schema owner | Database | Object ownership and chaining |
| public | Server/database | Baseline membership shared by principals; keep grants minimal |

Use dedicated workload identities, not shared human credentials. Avoid mapping application logins to dbo or granting sysadmin, db_owner or broad CONTROL permissions. Separate migration identity from runtime identity. Disable unused accounts, rotate credentials, revoke obsolete group membership, and manage emergency access as time-limited and auditable.

```mermaid
flowchart LR
    L[Login or external identity] --> U[Database user]
    U --> R[Custom database role]
    R --> P[Permission on securable]
    P --> S[Database / schema / object / column]
    U --> D[Direct permission where justified]
    D --> S
```

### 2.2 Permission evaluation and ownership

Permissions can be inherited through roles and containing securables. GRANT adds authorization, DENY explicitly blocks authorization in ordinary permission checks, and REVOKE removes the specified explicit grant or deny; it does not cancel access inherited elsewhere. DENY generally prevails, but object owners and sysadmin are exceptions, and SQL Server retains the historical exception that a column-level GRANT can override a table-level DENY. Ownership chaining can bypass checks on referenced objects when applicable, so a denied direct table read does not necessarily prevent reading through an authorized module. Do not use DENY as a universal sandbox.

Keep role membership shallow and document indirect group memberships. Audit schema ownership: a principal allowed to create or alter modules in a schema sharing a sensitive object's owner may acquire unintended reach through ownership chains. Treat ALTER, CONTROL, IMPERSONATE, TAKE OWNERSHIP and permission delegation as privileged operations. Avoid WITH GRANT OPTION for runtime identities.

### 2.3 Module authorization

Static references inside a stored procedure or view can benefit from an unbroken ownership chain. Dynamic SQL generally requires its own permission checks. EXECUTE AS changes execution context; a certificate signature adds permissions from the certificate principal while retaining the caller's identity. Scope both tightly, especially when RLS depends on caller identity. ALTERing a signed module removes its signature; re-sign after every approved change. Signatures are not a blanket override of explicit denies, and nested calls require their own signature/countersignature design where applicable. Keep TRUSTWORTHY and cross-database ownership chaining off unless independently justified and reviewed.

### 2.4 Row-level security (RLS)

A schema-bound inline table-valued predicate function and security policy constrain row access. FILTER predicates hide rows for reads and applicable update/delete operations. BLOCK predicates reject prohibited writes at the configured before/after operation stage. An AFTER UPDATE predicate may be skipped when referenced columns are unchanged; protect all required invariants with the appropriate predicate and permissions. RLS applies even to dbo while a policy is enabled, but privileged users can change the policy. It is not a protection against administrators who control the engine.

Binding a tenant using SESSION_CONTEXT can work for a trusted middle tier that verifies identity, sets context correctly on each connection lease, and prevents arbitrary client SQL. Any ordinary user can set its own session context; read_only alone does not authenticate the value. Verify behavior with the chosen pool/driver, MARS settings and SQL Server servicing level. Prefer immutable principal-to-tenant mappings or stronger physical separation when users can connect directly. Use fail-closed behavior for missing mappings. Tenant-scoped foreign keys prevent cross-tenant references even if a write path bypasses filtering.

### 2.5 Encryption architecture

```mermaid
flowchart TD
    C[Client application] -->|TLS| E[SQL engine]
    E -->|TDE using DEK| F[Data and log files]
    F --> B[Encrypted database backups]
    K[Server certificate or EKM key] --> D[Database encryption key]
    D --> F
    A[Always Encrypted capable client driver] -->|Ciphertext| E
    M[External column master key store] --> A
    A --> N[Column encryption key in client memory]
```

TLS protects transport when encryption and certificate validation are enforced. TDE encrypts database pages on disk and corresponding backups, not queries or results. The engine decrypts data for authorized SQL operations. Always Encrypted ordinarily encrypts/decrypts selected columns in a capable client driver; the column master key (CMK) remains outside the database, while encrypted column encryption key (CEK) material is recorded in database metadata. Secure enclaves add controlled confidential computations and require platform/driver/configuration validation. Dynamic data masking modifies displayed results for users without UNMASK; it is not cryptographic protection and cannot safely protect secrets against arbitrary analytical queries.

### 2.6 Audit and accountability

SQL Server Audit routes selected server/database events to configured targets. Audit specifications define events, and the audit defines destination and failure behavior. SQL Audit does not reliably express all domain semantics (such as the reason for a transfer); persist independent business events and correlate them using stable request IDs. Treat audit files as sensitive: statement text and parameters may expose data. Export to independently controlled storage, monitor ingestion gaps and policy changes, and use retention and legal-hold controls.

## 03. Capability comparison matrices

| Mechanism | Protects | Does not protect | Choose when |
|---|---|---|---|
| TLS | Network traffic | Data on disk or privileged endpoint | Every connection |
| TDE | Offline database/log/backup files | Authorized engine reads | Default at-rest control |
| Backup encryption | Backup media | Live database files | Explicit backup protection required |
| Always Encrypted | Selected columns from engine-side plaintext access | Client compromise, availability, all metadata | Key custody outside DBA trust boundary |
| DDM | Casual display exposure | Inference or privileged access | Restricted support UI |
| RLS | Row scope | Column secrecy or hostile policy administrators | Tenant/department access |
| Column permissions/views | Selected attributes | Privileged access, inference via other interfaces | Narrow disclosure |
| SQL Audit | Recorded database activity | Prevention | Accountability and detection |

| Module strategy | Identity | Permission behavior | Main trade-off |
|---|---|---|---|
| Caller + static same-owner chain | Caller | Referenced checks may be skipped | Simple; carefully control ownership |
| Caller + direct grants | Caller | Normal permission checks | Broad direct access may escape interface |
| EXECUTE AS limited user | Impersonated user | Checks under proxy identity | Context-sensitive predicates may change |
| Certificate signing | Caller plus signature permissions | Narrow extra capability during execution | Key and signature lifecycle |

| Isolation model | Boundary | Operational cost | Choose when |
|---|---|---|---|
| Shared tables | Roles, predicates, scoped keys | Low per tenant | Many similar tenants, trusted service |
| Schema per tenant | Separate namespaces and grants | Moderate | Limited customization; not hard compute isolation |
| Database per tenant | Database access and recovery boundary | Fleet management | Tenant-specific restore or stronger separation |
| Dedicated instance | Instance and infrastructure boundary | High | Stronger regulatory or threat separation |

SQL Server 2022 introduces granular UNMASK scope (database/schema/table/column) and VIEW SERVER SECURITY AUDIT for audit reading; RLS, DDM and Always Encrypted arrived in SQL Server 2016; secure enclaves arrived in SQL Server 2019. Check supported editions and enclave prerequisites before relying on any capability.

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Identify actor and operation] --> B{Needs direct SQL?}
    B -->|No| C[Grant EXECUTE on narrow API]
    B -->|Yes| D[Grant restricted views or scoped tables]
    C --> E{Extra permissions needed?}
    E -->|No| F[Caller context and static references]
    E -->|Yes| G[Evaluate certificate signing or limited proxy]
    D --> H{Tenant or department scope?}
    F --> H
    G --> H
    H -->|Yes| I[Verified tenant binding and RLS]
    H -->|No| J[Role scoped access]
    I --> K[Positive and negative tests]
    J --> K
```

```mermaid
flowchart TD
    A[Classify sensitive asset] --> B[Enforce TLS and least privilege]
    B --> C{Offline file threat?}
    C -->|Yes| D[TDE and backup key recovery]
    C -->|No| E[Document at-rest baseline]
    D --> F{Engine administrator outside trust boundary?}
    E --> F
    F -->|Yes| G[Evaluate Always Encrypted and external key store]
    F -->|No| H[Restrict query surface]
    G --> I[Validate driver and required queries]
    H --> J[Use masking only for display reduction]
    I --> K[Restore and key rotation tests]
    J --> K
```

Decision sequence: identify asset and adversary; choose identity and trust boundary; design minimal operation interface; enforce tenant and data invariants; choose encryption by threat; specify monitoring; test both allowed and forbidden operations; record residual risks and accountable owner.

## 05. Practical implementation examples

### Lab prerequisites and safety

Use SQL Server 2022 Developer edition on an isolated instance and SSMS/sqlcmd (GO is a client batch separator). Run setup as an authorized lab administrator. Never run on an existing production database. All identities below are database users WITHOUT LOGIN; impersonation tests exercise database permissions, not login or network authentication. Open a fresh connection after an interrupted impersonation test. Run setup once; if a same-named database exists, stop and choose a new name throughout. Use synthetic data only. Expected results are predictions, not measured output.

### Lab A — Database, principals and tenant integrity

```sql
USE master;
GO
-- Run only after confirming this database name is unused.
CREATE DATABASE SecurityDecisionLab;
GO
ALTER DATABASE SecurityDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE SecurityDecisionLab SET TRUSTWORTHY OFF;
ALTER DATABASE SecurityDecisionLab SET DB_CHAINING OFF;
GO
USE SecurityDecisionLab;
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

### Lab B — GRANT, DENY, REVOKE and effective permissions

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
-- USE SecurityDecisionLab;
-- CREATE USER [CONTOSO\BankRuntime] FOR LOGIN [CONTOSO\BankRuntime];
-- ALTER ROLE TenantReader ADD MEMBER [CONTOSO\BankRuntime];
```

Do not grant tenant access to a group without a verified mapping model; a shared group may represent many individuals. Prefer separate capability and tenant entitlement assignments.

### Lab C — Row filtering and block predicates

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

### Lab D — Same-owner stored procedure and restricted columns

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

### Lab E — EXECUTE AS limited proxy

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

### Lab F — Certificate-signed module with independent ownership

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
    WITH SUBJECT = 'SecurityDecisionLab module signing only';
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

### Lab G — Dynamic data masking and column access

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

### Lab H — SQL injection prevention and safe dynamic SQL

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

### Lab I — TDE and recoverable encryption keys (optional instance-level lab)

Run only on a dedicated disposable instance. Create an approved writable certificate backup folder outside the database files; paths below are Windows examples on the SQL Server host, not the client. Replace passwords with securely injected unique secrets. If master already has a database master key, do not create or replace it; consult its custodian. Enabling TDE may encrypt tempdb for the instance and incur scan/CPU overhead. Do not casually disable it or drop its protector.

```sql
USE master;
GO
-- Only if master has no database master key, and with custodian approval:
-- CREATE MASTER KEY ENCRYPTION BY PASSWORD = 'REPLACE_MASTER_KEY_SECRET!';
-- If needed, open the existing master key using the authorized procedure.
CREATE CERTIFICATE SecurityLabTdeCert
    WITH SUBJECT = 'SecurityDecisionLab TDE protector';
GO
BACKUP CERTIFICATE SecurityLabTdeCert
TO FILE = 'D:\LabKeys\SecurityLabTdeCert.cer'
WITH PRIVATE KEY (
    FILE = 'D:\LabKeys\SecurityLabTdeCert.pvk',
    ENCRYPTION BY PASSWORD = 'REPLACE_BACKUP_KEY_SECRET!'
);
GO
USE SecurityDecisionLab;
GO
CREATE DATABASE ENCRYPTION KEY
WITH ALGORITHM = AES_256
ENCRYPTION BY SERVER CERTIFICATE SecurityLabTdeCert;
GO
ALTER DATABASE SecurityDecisionLab SET ENCRYPTION ON;
GO
SELECT DB_NAME(database_id) AS DatabaseName,
       encryption_state, percent_complete, key_algorithm, key_length
FROM sys.dm_database_encryption_keys
WHERE database_id = DB_ID(N'SecurityDecisionLab');
```

Expected: encryption_state eventually reaches 3 (encrypted). Monitor completion before asserting protection. Back up the database to an approved destination; restore on a separate test instance after importing the certificate and private key into master under its own master key. A certificate file alone cannot restore a TDE database; protect the private key and backup password independently. Retain historical protectors until all dependent backups and log chains expire. Rehearse recovery before rotating a protector. Verify recovery of replicas, log shipping targets and DR environments. Do not delete keys merely because the active database no longer uses them.

### Lab J — Always Encrypted and key custody (driver-assisted lab)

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

### Lab K — SQL Server Audit (optional instance-level lab)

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
USE SecurityDecisionLab;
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
WHERE database_name = N'SecurityDecisionLab'
ORDER BY event_time DESC;
```

Expected: recorded access and permission events matching configured audit actions. A successful audited access need not mean any rows were returned. SQL Server 2022 audit readers require VIEW SERVER SECURITY AUDIT (or appropriate higher authority); restrict audit file access and avoid granting CONTROL SERVER solely for reading logs. Configure separate server audit specifications for login and server-level security changes where required. Test audit failure only on a disposable instance; alert on delivery gaps, not just engine error events.

### Lab cleanup and repeatability

Revert all impersonation contexts. Revoke temporary grants, archive synthetic test evidence, disable/drop the lab database audit specification before disabling/dropping its server audit if created. Drop the lab database only after verifying the instance and database name, and after all lab sessions are closed. Remove only explicitly lab-owned files, identities and certificates after confirming there are no dependent databases, replicas or retained backups. Do not remove the master key or any existing shared infrastructure. For repeat tests, recreate in a fresh disposable database rather than weakening production controls.

## 06. Enterprise scenarios

### Banking capability design

| Workload | Allowed capabilities | Prohibited by design | Evidence |
|---|---|---|---|
| Teller | Scoped customer/account read, submit command | Direct balance writes, bulk export | Role tests and request audit |
| Payment service | Execute approved posting procedure | Direct ledger mutations, role changes | Idempotent request ID and postings |
| Approver | Approve pending instruction | Approve own instruction | Distinct identity and invariant test |
| Reconciliation worker | Read scoped journal and discrepancies | Modify historical postings | Signed reconciliation output |
| Support analyst | Minimal masked customer view | Full sensitive identifiers | UNMASK review and negative tests |
| DBA | Managed operations | Unapproved key access | Separate key store and privileged audit |
| Security auditor | Read approved audit feed | Modify audit policy or business data | Independent storage ACLs |

For a transfer, validate the authenticated actor, account scope, amount/currency, authorization limits and request idempotency inside the command contract. Debit and credit atomically, enforce immutable or append-only journal policy as appropriate, and persist business audit and outbox events in the same transaction. The identity approving an instruction must be distinct from its maker; enforce this within the state transition, not only in the UI. For external systems, use stable correlation IDs and reconcile uncertain outcomes. SQL Server Audit supplements, rather than replaces, the business ledger and business audit.

```mermaid
sequenceDiagram
    participant U as Authenticated user
    participant S as Banking service
    participant D as SQL command API
    participant L as Ledger and business audit
    participant A as Independent audit collector
    U->>S: Request with stable ID
    S->>S: Verify entitlement and approval
    S->>D: Typed authorized command
    D->>D: Validate scope and invariants
    D->>L: Atomic postings and audit event
    D-->>S: Durable result
    D-->>A: Database audit events
    S-->>U: Outcome
```

### Multi-tenant service identity options

A separate database principal per tenant can simplify database-side binding but increases provisioning overhead; a shared service principal can scale better, but requires a trustworthy authorization gateway. If using SESSION_CONTEXT, the gateway must set context from verified identity, not request parameters, on every leased connection before any query. Test two consecutive tenant requests on the same physical connection, cancellation, retries and failed initialization. Do not let untrusted callers submit arbitrary SQL under this shared identity. A read-only context is not proof that the initial value was legitimate. For tenant-specific recovery, stronger isolation or independent encryption custody, evaluate database-per-tenant or dedicated infrastructure.

### Analytics and nonproduction

Use separate service identities and curated datasets for reporting. Cross-tenant analytics requires explicit authorization, purpose limitation, aggregation and export controls. For nonproduction, use synthetic or properly de-identified data; masking a production query or copying a TDE database to a development server does not anonymize it. Protect caches, exports, replicas, diagnostic dumps, ETL staging and message queues, not just primary tables.

## 07. Performance, security and operations

### Inventory and drift detection

Run catalog checks with an authorized review identity. Metadata visibility is limited by permissions; catalog output does not prove absence of access. Combine database grants, server grants, directory membership, fixed-role semantics, ownership, signatures and actual impersonation/connection tests.

```sql
USE SecurityDecisionLab;
SELECT p.name AS PrincipalName,p.type_desc,r.name AS RoleName
FROM sys.database_role_members AS m
JOIN sys.database_principals AS p ON p.principal_id=m.member_principal_id
JOIN sys.database_principals AS r ON r.principal_id=m.role_principal_id;
SELECT p.name AS Grantee,d.state_desc,d.permission_name,d.class_desc,
       d.major_id,d.minor_id
FROM sys.database_permissions AS d
JOIN sys.database_principals AS p ON p.principal_id=d.grantee_principal_id;
SELECT name,is_enabled,is_schema_bound FROM sys.security_policies;
SELECT OBJECT_SCHEMA_NAME(object_id) AS SchemaName,
       OBJECT_NAME(object_id) AS TableName,name,masking_function
FROM sys.masked_columns WHERE is_masked=1;
SELECT OBJECT_SCHEMA_NAME(cp.major_id) AS SchemaName,
       OBJECT_NAME(cp.major_id) AS ModuleName,c.name AS CertificateName
FROM sys.crypt_properties AS cp
JOIN sys.certificates AS c ON c.thumbprint=cp.thumbprint
WHERE cp.class=1;
```

Track changes as reviewed migrations. Record expected owners, permissions, role memberships, policy state, signatures and encryption protectors as desired state. Alert on unexpected role elevation, new impersonation grants, untrusted database settings, disabled security policies, failed logins and audit interruption. For restored databases, validate user/login SID mapping, ownership, signing identities and policies before allowing traffic.

### Key lifecycle and secrets

| Stage | Required control |
|---|---|
| Generation | Approved key store, cryptographic policy and owner |
| Provisioning | Separate authentication, minimal key permissions, no repo secrets |
| Use | Restrict operation-specific access; protect application memory and logs |
| Rotation | Inventory dependencies, stage dual access where applicable, verify reads/writes |
| Recovery | Restore keys and backups under independent authorization |
| Retirement | Retain required historical keys; destroy only after dependency and retention review |
| Incident | Contain compromised identity, preserve evidence, assess exposure, rotate affected keys |

SQL Server encryption hierarchy commonly uses the service master key and database master keys to protect other key material; TDE's DEK protector and Always Encrypted's external CMK serve distinct roles. Do not assume rotating a login password rotates data keys. Use approved secret stores and managed identities where supported. TLS clients should explicitly require encryption and certificate validation (for example `Encrypt=True;TrustServerCertificate=False` with appropriate driver support), trust the issuing CA and validate hostname; use strict encryption where supported and tested. Do not bypass certificate errors in production.

### Performance and availability

Benchmark RLS with representative tenant skew and query patterns, index tenant keys and entitlement lookup keys, keep predicates simple and sargable, and compare plans and logical reads. TDE can add CPU and scan overhead; Always Encrypted adds driver and key-store dependencies and limits query shapes; audit volume can increase IO and storage. Set explicit budgets for p95/p99 latency, CPU, throughput, key-store errors and audit backlog. Monitor backup/restore time and certificate expiration. Test failover and key access on every replica. Apply cumulative updates and supported driver versions; review platform-specific feature restrictions.

### Incident runbook

1. Identify affected identity, tenant, data class and time range; preserve audit and request evidence.
2. Contain using approved revocation, session termination or network controls. Existing pooled sessions may persist; verify actual containment.
3. Assess unauthorized reads/writes, key exposure, policy changes and downstream copies. Reconcile financial state separately from access state.
4. Restore known-good permissions and policy, rotate affected credentials/keys, test recovery and obtain independent approval before resuming service.
5. Document residual exposure, notification obligations with responsible compliance teams, and regression tests. Avoid logging secrets in incident tickets.

## 08. Best practices and anti-patterns

| Anti-pattern | Why it fails | Preferred design |
|---|---|---|
| Application runs as sysadmin | Eliminates meaningful database authorization | Narrow runtime role |
| Grant db_owner to migration and runtime alike | Runtime can alter controls | Separate deployment identity |
| Shared human credentials | Poor attribution | Named identities and MFA at identity provider where supported |
| Broad db_datareader for tenant apps | Exposes unintended tables | Explicit API/view grants |
| Trust a tenant ID from HTTP | Caller-controlled selector | Verified identity mapping |
| Treat SESSION_CONTEXT as authentication | Session owner can initialize it | Trusted gateway or principal binding |
| Filter rows only in UI | Other access paths bypass filter | RLS plus scoped API and keys |
| RLS without write protection | Unauthorized writes can persist | Block predicates and narrow grants |
| Tenant FK omits TenantId | Cross-tenant references | Composite scoped FK |
| Masking treated as encryption | Data remains present and inferable | Restrict access or Always Encrypted |
| TDE treated as DBA protection | Engine can decrypt pages | Separate external keys where required |
| TrustServerCertificate=True everywhere | Certificate validation bypass | Trusted CA and hostname validation |
| Concatenate SQL values | Changes executable syntax | Typed parameters |
| Use sp_executesql with concatenated fragments | Parameterization is incomplete | Allowlisted identifiers and bound values |
| Enable TRUSTWORTHY to fix access | Expands trust boundary | Explicit scoped delegation |
| Sign arbitrary dynamic SQL module | Delegates unintended capabilities | Narrow reviewed module |
| Forget to re-sign after ALTER | Signature lost | Verify signature in release pipeline |
| Grant UNMASK without purpose | Expands sensitive disclosure | Column-scoped access and review |
| Audit only successful logins | Misses data and policy events | Risk-based audit plan |
| Store backup and keys together | Offline theft defeats protection | Independent key custody |
| Test only with dbo | Hides permission errors | Actual workload identity tests |
| Use real customer data in lab | Unnecessary exposure | Synthetic fixtures |

## 09. Testing and validation

### Security test matrix

Each test records identity, operation, expected result, actual result, timestamp, server/driver version and evidence reference. A test is not successful merely because it raises an arbitrary exception: distinguish expected access denial from broken schema, missing object, connection failure or syntax error.

| ID | Verification | Expected result |
|---|---|---|
| S01 | TenantA reads account view | Only tenant 1 row |
| S02 | TenantB reads account view | Only tenant 2 row |
| S03 | Unmapped user reads view | Empty result |
| S04 | TenantA direct table SELECT | Error 229 (ordinary permission denial) |
| S05 | TenantA executes scoped procedure for tenant 2 ID | Empty result |
| S06 | Cross-tenant insert with temporary INSERT grant | RLS block error (typically 33504) |
| S07 | Cross-tenant FK using admin fixture before policy setup or mapped maintenance user | FK violation 547 |
| S08 | DENY then REVOKE with inherited grant | 0 then 1 |
| S09 | TenantB calls fixed tenant proxy report | Permission denial |
| S10 | Unsigned module before signing | Permission denial |
| S11 | Signed module after signing | Expected service status; no direct table read |
| S12 | ALTER signed module in disposable clone | Signature absent; call fails until re-signed |
| S13 | Masked email before/after scoped UNMASK | Masked then full then masked after revoke |
| S14 | Unsupported dynamic sort choice | 51002; no SQL execution for invalid choice |
| S15 | Unauthorized directory identity connects | Connection or database access rejected |
| S16 | Pooled connection switches tenant | No stale tenant exposure |
| S17 | TLS untrusted certificate or hostname mismatch | Connection rejected |
| S18 | TDE restore without/with protector | Failure then successful authorized restore |
| S19 | Always Encrypted driver without key permission | No plaintext; decryption fails |
| S20 | Audit destination unavailable in isolated lab | Configured failure behavior and alert |
| S21 | Privilege drift after deployment | Pipeline blocks unexpected effective access |
| S22 | Failover and restore | Policy, keys, permissions and audit validated |

### Executable assertions for baseline lab

Run as administrator after Labs A–H and after temporary grants have been revoked. Each assertion restores execution context before throwing. Use a clean connection if any unexpected error interrupts an impersonation block.

```sql
USE SecurityDecisionLab;
DECLARE @Total int,@WrongTenant int,@Direct int;
EXECUTE AS USER = 'TenantA';
SELECT @Total=COUNT(*) FROM api.AccountSummary;
SELECT @WrongTenant=COUNT(*) FROM api.AccountSummary WHERE TenantId<>1;
SELECT @Direct=HAS_PERMS_BY_NAME('bank.Account','OBJECT','SELECT');
REVERT;
IF @Total<>1 OR @WrongTenant<>0 OR ISNULL(@Direct,-1)<>0
    THROW 51100,'TenantA access assertion failed.',1;
GO
DECLARE @Total int,@WrongTenant int;
EXECUTE AS USER = 'TenantB';
SELECT @Total=COUNT(*) FROM api.AccountSummary;
SELECT @WrongTenant=COUNT(*) FROM api.AccountSummary WHERE TenantId<>2;
REVERT;
IF @Total<>1 OR @WrongTenant<>0
    THROW 51101,'TenantB access assertion failed.',1;
GO
DECLARE @Total int;
EXECUTE AS USER = 'UnmappedUser';
SELECT @Total=COUNT(*) FROM api.AccountSummary;
REVERT;
IF @Total<>0 THROW 51102,'Unmapped principal was not isolated.',1;
GO
DECLARE @Error int=0;
EXECUTE AS USER = 'TenantA';
BEGIN TRY
    SELECT * FROM bank.Account;
END TRY
BEGIN CATCH
    SET @Error=ERROR_NUMBER();
END CATCH;
REVERT;
IF @Error<>229 THROW 51103,'Expected direct access denial.',1;
GO
SELECT 'Baseline assertions passed' AS Result;
```

### Release testing strategy

Use integration tests against the target SQL Server build and actual login types; database impersonation is not a substitute for TLS, directory membership, driver key access or pool testing. Include concurrency and connection reuse, migration rollback, certificate rotation, restore to a new instance and audit backpressure. Test error handling without exposing sensitive error details to unauthorized users. Use isolated test identities and synthetic fixtures; avoid destructive tests against production. Assess query-plan and throughput impact at representative tenant distribution and production-like concurrency.

Example acceptance targets (illustrative, not universal): zero unauthorized successful operations in approved negative suite; all expected business results unchanged; zero missing expected audit events in controlled test window; successful restore within agreed RTO; no key material in logs; p95 latency within workload-specific SLO and approved overhead budget. Define exact thresholds with application, security and operations owners.

## 10. Production readiness checklist

- [ ] Threat model, data classification, tenancy boundary and residual risk approved.
- [ ] Authentication method, supported driver and certificate validation verified.
- [ ] Runtime, migration, support, auditor and key custodian identities separated.
- [ ] No unjustified sysadmin, db_owner, CONTROL or impersonation grants.
- [ ] Effective permissions tested through actual principals, groups and modules.
- [ ] Tenant entitlements fail closed; all relevant tables and write paths protected.
- [ ] Tenant-scoped unique keys and foreign keys prevent cross-tenant references.
- [ ] Context switching, connection pooling and cancellation tested.
- [ ] Ownership chain, schema owners and module signatures reviewed.
- [ ] Dynamic SQL allowlists and typed parameters reviewed.
- [ ] Sensitive column projection and UNMASK permissions minimized.
- [ ] TLS, TDE/backup encryption and any Always Encrypted configuration verified.
- [ ] Key recovery and rotation rehearsed on independent test infrastructure.
- [ ] Audit actions, failure mode, retention, collection and monitoring approved.
- [ ] No secrets or unnecessary personal data in logs, exports or test fixtures.
- [ ] Negative security tests, performance and failover tests pass.
- [ ] Deployment ordering, rollback and signature verification automated.
- [ ] Privileged access review and incident response ownership established.

## 11. Architecture Decision Record (ADR)

### ADR-007 — Defense-in-depth access model for tenant-scoped banking services

**Status:** Proposed; requires security, architecture, compliance and operations approval.

**Context:** A transactional banking service handles sensitive customer records, accounts and postings across tenants. Runtime identities must not administer the database. Support staff need restricted visibility, security staff need independent audit evidence, and backup recovery must remain possible after infrastructure loss.

**Decision:** Use centrally managed workload identities where supported, custom database roles and narrowly authorized command/read modules. Enforce tenant-scoped keys and RLS with verified identity binding. Prefer caller-context static modules; use certificate signing only for reviewed extra permissions and explicitly scoped impersonation where its context semantics are required. Require TLS with certificate validation and at-rest encryption. Evaluate Always Encrypted for fields whose plaintext must not be exposed to engine administrators. Use masking only to reduce casual disclosure, not as a standalone security boundary. Collect independent audit evidence and business events with separate access and retention controls.

**Alternatives:** Broad table grants (rejected: unnecessary access); application-only filtering (rejected: weak independent boundary); unconditional EXECUTE AS OWNER (rejected: excessive delegation); database-per-tenant (retained for stronger isolation or restore requirements); encrypt every column using Always Encrypted (rejected as universal default: query and operational trade-offs).

**Consequences:** Higher provisioning/testing complexity, policy and signature lifecycle, independent key recovery obligations, potential performance overhead, and limited encrypted-column queries. Shared service compromise remains a residual risk. Privileged engine administrators can change RLS and disrupt availability. Physical isolation remains necessary when threat or compliance requirements exceed logical separation.

**Verification:** S01–S22 plus approved workload SLOs, independent key restore, audit continuity and security review. No release on failed negative tests or missing key recovery evidence.

**Rollback:** Restore the prior approved module and re-sign as necessary; restore known-good roles/policies without opening tenant access. If control integrity is uncertain, fail closed or stop affected traffic. Retain prior encryption protectors until recovery dependencies expire. Reconcile business state and audit continuity after rollback.

**Review triggers:** New tenant isolation requirement, regulatory change, new privileged identity, engine/driver upgrade, significant performance regression, key compromise, audit failure or new data classification.

### Reusable ADR template

```markdown
# ADR-NNN — Security control decision
- Status / date / owners:
- Assets and threat model:
- Identity and trust boundaries:
- Business and regulatory requirements:
- Decision and permission contract:
- Alternatives and trade-offs:
- Key custody and audit policy:
- Residual risks and compensating controls:
- Verification evidence / acceptance criteria:
- Migration / rollback / recovery:
- Review triggers:
```

## 12. Official Microsoft references

Primary references consulted for permissions, module delegation, RLS, encryption, audit and injection prevention. Links use the SQL Server 2022 documentation view where available; some current-view pages also describe newer or cloud-specific features that must not be assumed available on 2022.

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

**Validation status:** Static educational examples and predicted outcomes, not live SQL Server test results. Instance-level encryption and audit examples require local paths, permissions, key provisioning and secrets; Always Encrypted requires a compatible driver and externally provisioned key metadata. Mermaid source is supplied but not render-tested. No jurisdiction-specific compliance certification is implied. Use this guide with Handbook Guides 04–06 for transaction correctness, schema integrity and failure recovery.
