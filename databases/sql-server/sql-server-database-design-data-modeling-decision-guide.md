---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Database Design & Data Modeling — Decision Guide

**SQL Server Engineering Handbook | Guide 05**  
**Baseline:** SQL Server 2022, compatibility level 160  
**Audience:** database engineers, application developers, solution architects and technical reviewers  
**Status:** engineering reference; laboratory scripts statically reviewed, not executed against SQL Server.

> Design the business invariants first, the relational model second, and the physical access paths third. Optimize only against measured workloads.

## 01 — Core principles and mental models

### 1.1 Model facts, not screens

A database is a durable representation of business facts. An entity has an identity, a relationship represents an association, and a constraint defines a state that must never be accepted. Start with vocabulary, ownership, lifecycle and grain before choosing column types.

| Question | Banking example | Design consequence |
|---|---|---|
| What does one row mean? | One posting to one ledger account | Explicit posting grain |
| What identifies the fact? | Tenant and posting ID | Stable primary key |
| What makes it unique in the business? | External payment reference per tenant | Alternate key |
| What can change? | Customer display name | Separate identity from mutable attributes |
| What must not change? | Posted journal entries | Controlled append-only posting contract |
| Who owns it? | Ledger service | Single authoritative write boundary |
| When is it true? | Effective date versus recorded time | Separate business and system time |

### 1.2 Three modeling levels

| Level | Output | Avoid |
|---|---|---|
| Conceptual | Entities, vocabulary, cardinality, business rules | Premature SQL implementation |
| Logical | Attributes, candidate keys, dependencies, normalized relations | Index and filegroup assumptions |
| Physical | SQL types, constraints, indexes, partitions, permissions | Changing business semantics for convenience |

```mermaid
flowchart TD
    A[Domain vocabulary and invariants] --> B[Conceptual model]
    B --> C[Logical relations and dependencies]
    C --> D[Physical SQL Server schema]
    D --> E[Integrity and workload tests]
    E --> F[Deployment and observation]
    F -->|Measured feedback| D
    E -->|Incorrect semantics| C
```

### 1.3 Identity and cardinality

A candidate key is a minimal set of attributes that uniquely identifies a row. A primary key is the chosen candidate; alternate keys remain enforceable. A superkey may contain unnecessary attributes. A foreign key enforces a reference, not ownership or authorization. Mandatory relationships need NOT NULL in addition to the FK. A nullable unique foreign key models an optional one-to-one relationship only with appropriate null semantics (typically a filtered unique index for multiple absent values).

A many-to-many relationship becomes an association table. Give the association its own attributes when the business meaning requires them: account ownership role, effective dates and signing authority, for example. Define whether the pair is unique forever or only within an effective period.

## 02 — Architecture and internal mechanisms

### 2.1 Conceptual and logical banking models

```mermaid
erDiagram
    TENANT ||--o{ CUSTOMER : owns
    TENANT ||--o{ ACCOUNT : owns
    CUSTOMER ||--o{ ACCOUNT_OWNER : participates
    ACCOUNT ||--o{ ACCOUNT_OWNER : has
    TENANT ||--o{ JOURNAL : records
    JOURNAL ||--o{ POSTING : contains
    ACCOUNT ||--o{ POSTING : receives
    CURRENCY ||--o{ ACCOUNT : denominates
```

The journal is a business event; postings are its accounting effects. The diagram allows zero postings while a draft is being assembled; the posting operation requires at least two balanced postings before commit. Cardinality in a diagram does not automatically implement minimum child counts in SQL Server.

```mermaid
erDiagram
    CUSTOMER {
        int TenantId PK,FK
        bigint CustomerId PK
        nvarchar ExternalRef
        nvarchar DisplayName
    }
    ACCOUNT {
        int TenantId PK,FK
        bigint AccountId PK
        varchar AccountNo
        char CurrencyCode FK
    }
    ACCOUNT_OWNER {
        int TenantId PK,FK
        bigint AccountId PK,FK
        bigint CustomerId PK,FK
        varchar OwnerRole
    }
    JOURNAL {
        int TenantId PK,FK
        bigint JournalId PK
        uniqueidentifier RequestId
        date EffectiveDate
    }
    POSTING {
        int TenantId PK,FK
        bigint JournalId PK,FK
        smallint LineNo PK
        bigint AccountId FK
        decimal SignedAmount
    }
    CUSTOMER ||--o{ ACCOUNT_OWNER : owns
    ACCOUNT ||--o{ ACCOUNT_OWNER : belongs
    JOURNAL ||--o{ POSTING : contains
    ACCOUNT ||--o{ POSTING : receives
```

### 2.2 Normalization: functional, multivalued and join dependencies

A functional dependency X → Y means that any two valid tuples agreeing on X must agree on Y. Dependencies derive from business rules, not accidental sample-data uniqueness. A lossless decomposition reconstructs exactly the original valid relation; dependency preservation means constraints can be checked locally without reconstructing joins. These are separate properties.

| Form | Formal intuition | Typical remedy |
|---|---|---|
| 1NF | Values belong to scalar domains; no repeating groups | Separate repeating facts into rows |
| 2NF | Every nonprime attribute fully depends on every candidate key | Remove partial dependencies |
| 3NF | For every nontrivial FD X → A, X is a superkey or A is prime | Separate transitive dependencies |
| BCNF | Every determinant of a nontrivial FD is a superkey | Decompose overlapping candidate-key dependencies |
| 4NF | Every nontrivial multivalued dependency has a superkey determinant | Separate independent multivalued facts |
| 5NF | Every nontrivial join dependency is implied by candidate keys | Decompose genuine higher-order join dependencies |

Prime means belonging to at least one candidate key. 2NF presupposes 1NF; 3NF implies 2NF, BCNF implies 3NF, and 5NF implies 4NF under standard definitions.

#### 1NF: repeating attributes

Bad: `Customer(CustomerId, Phone1, Phone2, Phone3)` or comma-delimited phone lists queried as individual facts. Better: `CustomerPhone(CustomerId, PhoneNumber, PhoneType)`, key `(CustomerId, PhoneNumber)` if one number may occur only once for each customer. A JSON document can be a legitimate scalar domain when treated as an opaque document; it is not a substitute for relational integrity over independently managed facts.

#### 2NF: partial dependency

`OrderLine(OrderId, LineNo, OrderDate, ProductId, Quantity)` has candidate key `(OrderId, LineNo)` and `OrderId → OrderDate`. Move OrderDate into Order; retain ProductId and Quantity on OrderLine. Otherwise changing an order date requires updating every line and deleting its last line loses the header fact.

#### 3NF: transitive dependency

`Account(AccountId, BranchId, BranchName)` has `AccountId → BranchId` and `BranchId → BranchName`. Move BranchName to Branch. A historical snapshot of a branch name on an immutable statement is a different fact and may intentionally be stored separately.

#### BCNF: overlapping candidate keys

Consider `Assignment(Student, Course, Instructor)` with dependencies `(Student, Course) → Instructor` and `Instructor → Course`. Candidate keys are `(Student, Course)` and `(Student, Instructor)`. All attributes are prime, so this can satisfy 3NF, but Instructor is not a superkey and BCNF fails. Decompose into `InstructorCourse(Instructor, Course)` and `StudentInstructor(Student, Instructor)`. The decomposition is lossless because the shared Instructor determines InstructorCourse. However, the original rule that a student has at most one instructor per course is not preserved locally. Retain a 3NF design or enforce that rule through a carefully serialized write operation if BCNF is required.

#### 4NF: independent multivalued facts

`CustomerPreference(Customer, Language, Channel)` assumes languages and channels are independent. With two languages and three channels, six combinations are required. Split into `CustomerLanguage(Customer, Language)` and `CustomerChannel(Customer, Channel)`. Joining restores all combinations only because independence is an explicit business rule. If a customer prefers email in English but SMS in Chinese, the relation expresses a real ternary fact and this decomposition loses information.

#### 5NF: genuine join dependencies

Suppose eligibility `SupplierPartProject(Supplier, Part, Project)` is defined exactly by three pairwise permissions: supplier supplies part, supplier serves project, project accepts part. Then the valid ternary relation equals the join of those three projections. Store `SupplierPart`, `SupplierProject`, and `ProjectPart` separately. If a triple requires separate approval, pairwise permissions do not imply eligibility; decomposition introduces false triples. Test the business rule rather than blindly joining three pairwise relations.

```mermaid
flowchart LR
    A[SupplierPart] --> D[Join on supplier and part]
    B[SupplierProject] --> D
    C[ProjectPart] --> D
    D --> E[Eligible triples only if pairwise rule holds]
```

### 2.3 Physical representation

SQL Server rowstore uses pages and B+ tree indexes; a clustered index determines the rowstore's logical key order, not a guarantee of output ordering. A primary key can be nonclustered. Nonclustered indexes carry row locators, so wide clustering keys can increase storage. Foreign keys do not automatically create supporting indexes. Choose clustered keys and secondary indexes against tenant distribution, joins, inserts and range queries. See Guide 02.

## 03 — Capability comparison matrices

### 3.1 Key strategy

| Key | Strength | Risk | Typical choice |
|---|---|---|---|
| Natural | Business-readable, no mapping | Mutable or sensitive, wide | Stable currency code |
| BIGINT IDENTITY | Compact, simple local allocation | Gaps, cross-system collisions | Local entity identity |
| SEQUENCE | Shared allocation, preallocation | Gaps, not transactional | Multiple tables needing shared numbering |
| UNIQUEIDENTIFIER | Distributed generation | 16 bytes; random keys fragment B-trees | External request identity |
| Composite | Enforces scoped relationships | Wider FKs and indexes | TenantId + entity ID |

IDENTITY and SEQUENCE are not gapless accounting numbers; neither proves uniqueness without a constraint. Never expose surrogate identifiers as authorization tokens. `NEWSEQUENTIALID()` can reduce random insert locality problems but does not provide secrecy or global chronological order.

### 3.2 Data types

| Meaning | Recommended starting point | Caveat |
|---|---|---|
| Entity ID | int or bigint | Estimate growth and downstream compatibility |
| Exact monetary amount | decimal(p,s) | Define rounding, currency and overflow policy |
| Scientific approximation | float | Not exact equality or ledger arithmetic |
| Currency | char(3) FK | Validate supported codes and minor units |
| Unicode name | nvarchar(n) | n counts UTF-16 code units, not necessarily characters |
| External code | varchar(n) or nvarchar(n) | Collation, encoding and case semantics |
| Business date | date | Calendar and jurisdiction |
| UTC event time | datetime2(7) | UTC is a convention, not encoded in the type |
| Offset-aware event | datetimeoffset(7) | Offset is not a timezone-rule identifier |
| Optimistic concurrency | rowversion | Binary token, not clock time |
| Boolean | bit NOT NULL | Nullable only if unknown is meaningful |
| Binary digest | binary(32) | Algorithm and canonicalization contract |
| Flexible document | nvarchar(max) + ISJSON | JSON validity does not enforce full schema |

SQL Server decimal precision is at most 38; arithmetic derives new precision and scale, potentially rounding or overflowing. Define rounding before casting and test boundary amounts. A scale of four in this guide is illustrative, not a universal banking rule. Avoid `money` where its fixed scale or arithmetic behavior conflicts with financial requirements.

### 3.3 Integrity mechanisms

| Mechanism | Enforces | Does not enforce |
|---|---|---|
| NOT NULL | Required value | Meaningful nonempty string |
| PRIMARY KEY | Unique non-null identity | Authorization |
| UNIQUE | Alternate identity | Arbitrary conditional uniqueness |
| FOREIGN KEY | Existing referenced key | Minimum number of children |
| CHECK | Row-local predicate | General cross-row sums |
| DEFAULT | Value when omitted | Explicit NULL rejection |
| Filtered unique index | Uniqueness within subset | General interval nonoverlap |
| Transactional procedure | Multi-row invariant | Safety if bypass writes are allowed |

CHECK accepts UNKNOWN, so combine it with NOT NULL where required. A single-column SQL Server UNIQUE constraint permits at most one NULL; use a filtered unique index for uniqueness only among non-NULL values. Cascading deletes are appropriate for genuinely dependent disposable data, not posted accounting records.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[New business fact] --> B{Independent lifecycle?}
    B -->|Yes| C[Separate entity]
    B -->|No| D{Repeating or many-to-many?}
    D -->|Yes| E[Child or association table]
    D -->|No| F[Attribute with explicit domain]
    C --> G[Candidate keys and dependencies]
    E --> G
    F --> G
    G --> H[Normalize and verify lossless joins]
    H --> I{Measured read bottleneck?}
    I -->|No| J[Keep normalized model]
    I -->|Yes| K[Evaluate indexes then projections]
    K --> L[Document freshness and repair contract]
```

```mermaid
flowchart TD
    A[Choose isolation topology] --> B{Dedicated restore or residency required?}
    B -->|Yes| C[Database per tenant or dedicated deployment]
    B -->|No| D{Shared schema acceptable?}
    D -->|Yes| E[Composite tenant keys plus authorization and RLS]
    D -->|No| F[Evaluate separate databases or schemas]
    E --> G[Test cross-tenant reads and writes]
    C --> G
    F --> G
```

Start at 3NF/BCNF for OLTP. Use 4NF/5NF where actual dependencies warrant them. For denormalization, first test indexing, query shape and caching. If duplication is still justified, specify source of truth, update mechanism, freshness SLO, repair and reconciliation, and ownership. A star schema is a deliberate analytical model with explicit fact grain and conformed dimensions, not a poorly normalized transactional schema.

## 05 — Practical implementation examples

### 5.1 Laboratory setup

Run in a disposable SQL Server 2022 database using SSMS or sqlcmd with GO batch support. Requires CREATE DATABASE and schema permissions. Run once against a fresh database. Do not execute against production. All sample identities and transactions are synthetic. Scripts below are ordered; expected outcomes are not measured results.

```sql
USE master;
GO
CREATE DATABASE DataModelDecisionLab;
GO
ALTER DATABASE DataModelDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DataModelDecisionLab;
GO
CREATE SCHEMA bank AUTHORIZATION dbo;
GO
CREATE SCHEMA security AUTHORIZATION dbo;
GO
CREATE TABLE bank.Tenant (
    TenantId int NOT NULL CONSTRAINT PK_Tenant PRIMARY KEY,
    TenantName nvarchar(100) NOT NULL
);
CREATE TABLE bank.Currency (
    CurrencyCode char(3) NOT NULL CONSTRAINT PK_Currency PRIMARY KEY,
    MinorUnits tinyint NOT NULL CHECK (MinorUnits BETWEEN 0 AND 4)
);
CREATE TABLE bank.Customer (
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    CustomerId bigint IDENTITY NOT NULL,
    ExternalRef nvarchar(64) NOT NULL,
    DisplayName nvarchar(200) NOT NULL,
    Email nvarchar(254) NULL,
    VersionToken rowversion NOT NULL,
    CONSTRAINT PK_Customer PRIMARY KEY (TenantId, CustomerId),
    CONSTRAINT UQ_Customer_Ref UNIQUE (TenantId, ExternalRef)
);
CREATE UNIQUE INDEX UX_Customer_Email
ON bank.Customer(TenantId, Email) WHERE Email IS NOT NULL;
CREATE TABLE bank.Account (
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    AccountId bigint IDENTITY NOT NULL,
    AccountNo varchar(40) NOT NULL,
    CurrencyCode char(3) NOT NULL REFERENCES bank.Currency(CurrencyCode),
    Status char(1) NOT NULL CHECK (Status IN ('A','C','F')),
    CONSTRAINT PK_Account PRIMARY KEY (TenantId, AccountId),
    CONSTRAINT UQ_Account_No UNIQUE (TenantId, AccountNo)
);
CREATE TABLE bank.AccountOwner (
    TenantId int NOT NULL,
    AccountId bigint NOT NULL,
    CustomerId bigint NOT NULL,
    OwnerRole varchar(12) NOT NULL CHECK (OwnerRole IN ('PRIMARY','JOINT')),
    CONSTRAINT PK_AccountOwner PRIMARY KEY (TenantId, AccountId, CustomerId),
    CONSTRAINT FK_Owner_Account FOREIGN KEY (TenantId, AccountId)
        REFERENCES bank.Account(TenantId, AccountId),
    CONSTRAINT FK_Owner_Customer FOREIGN KEY (TenantId, CustomerId)
        REFERENCES bank.Customer(TenantId, CustomerId)
);
CREATE INDEX IX_Owner_Customer ON bank.AccountOwner(TenantId, CustomerId);
CREATE UNIQUE INDEX UX_Owner_Primary ON bank.AccountOwner(TenantId, AccountId)
WHERE OwnerRole = 'PRIMARY';
CREATE TABLE bank.Journal (
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    JournalId bigint IDENTITY NOT NULL,
    RequestId uniqueidentifier NOT NULL,
    EffectiveDate date NOT NULL,
    RecordedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
    CONSTRAINT PK_Journal PRIMARY KEY (TenantId, JournalId),
    CONSTRAINT UQ_Journal_Request UNIQUE (TenantId, RequestId)
);
CREATE TABLE bank.Posting (
    TenantId int NOT NULL,
    JournalId bigint NOT NULL,
    LineNo smallint NOT NULL CHECK (LineNo > 0),
    AccountId bigint NOT NULL,
    SignedAmount decimal(19,4) NOT NULL CHECK (SignedAmount <> 0),
    CONSTRAINT PK_Posting PRIMARY KEY (TenantId, JournalId, LineNo),
    CONSTRAINT FK_Posting_Journal FOREIGN KEY (TenantId, JournalId)
        REFERENCES bank.Journal(TenantId, JournalId),
    CONSTRAINT FK_Posting_Account FOREIGN KEY (TenantId, AccountId)
        REFERENCES bank.Account(TenantId, AccountId)
);
CREATE INDEX IX_Posting_Account ON bank.Posting(TenantId, AccountId, JournalId)
INCLUDE (SignedAmount);
GO
INSERT bank.Tenant VALUES (1,N'Alpha Bank'),(2,N'Beta Bank');
INSERT bank.Currency VALUES ('SGD',2),('JPY',0);
INSERT bank.Customer(TenantId,ExternalRef,DisplayName)
VALUES (1,N'C001',N'Example One'),(2,N'C001',N'Example Two');
INSERT bank.Account(TenantId,AccountNo,CurrencyCode,Status)
VALUES (1,'A001','SGD','A'),(1,'A002','SGD','A'),(2,'A001','SGD','A');
INSERT bank.AccountOwner(TenantId,AccountId,CustomerId,OwnerRole)
SELECT a.TenantId,a.AccountId,c.CustomerId,'PRIMARY'
FROM bank.Account a JOIN bank.Customer c ON c.TenantId=a.TenantId;
GO
```

The primary-owner index enforces at most one, not at least one. A real account-opening procedure must enforce minimum ownership. The email uniqueness rule is illustrative; shared emails may be valid, and collation and canonicalization require explicit policy.

### 5.2 Balanced journal operation

This example models two same-currency postings with positive/negative signs, not a full banking ledger. It rejects duplicate requests via a unique constraint rather than replaying prior results. It does not implement available balances, FX, approvals, account-type debit/credit rules or regulated retention. Account currency must be immutable after creation in the service contract. The procedure owns its transaction and rejects ambient transactions.

```sql
CREATE OR ALTER PROCEDURE bank.PostPair
    @TenantId int, @RequestId uniqueidentifier,
    @FromAccount bigint, @ToAccount bigint,
    @Amount decimal(19,4), @EffectiveDate date
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT <> 0 THROW 50001, 'Ambient transaction not supported', 1;
    SET XACT_ABORT ON;
    IF @TenantId IS NULL OR @RequestId IS NULL OR @EffectiveDate IS NULL
       OR @Amount IS NULL OR @Amount <= 0 OR @FromAccount IS NULL
       OR @ToAccount IS NULL OR @FromAccount = @ToAccount
        THROW 50002, 'Invalid posting request', 1;
    DECLARE @First bigint = CASE WHEN @FromAccount < @ToAccount THEN @FromAccount ELSE @ToAccount END;
    DECLARE @Second bigint = CASE WHEN @FromAccount < @ToAccount THEN @ToAccount ELSE @FromAccount END;
    DECLARE @C1 char(3), @C2 char(3), @JournalId bigint, @Scale tinyint;
    BEGIN TRY
        BEGIN TRANSACTION;
        SELECT @C1=CurrencyCode FROM bank.Account WITH (UPDLOCK,HOLDLOCK)
        WHERE TenantId=@TenantId AND AccountId=@First AND Status='A';
        SELECT @C2=CurrencyCode FROM bank.Account WITH (UPDLOCK,HOLDLOCK)
        WHERE TenantId=@TenantId AND AccountId=@Second AND Status='A';
        IF @C1 IS NULL OR @C2 IS NULL OR @C1 <> @C2
            THROW 50003, 'Invalid account or currency mismatch', 1;
        SELECT @Scale=MinorUnits FROM bank.Currency WHERE CurrencyCode=@C1;
        IF @Amount <> ROUND(@Amount,@Scale,1)
            THROW 50004, 'Invalid currency precision', 1;
        INSERT bank.Journal(TenantId,RequestId,EffectiveDate)
        VALUES (@TenantId,@RequestId,@EffectiveDate);
        SET @JournalId=CONVERT(bigint,SCOPE_IDENTITY());
        INSERT bank.Posting(TenantId,JournalId,LineNo,AccountId,SignedAmount)
        VALUES (@TenantId,@JournalId,1,@FromAccount,-@Amount),
               (@TenantId,@JournalId,2,@ToAccount,@Amount);
        COMMIT TRANSACTION;
        SELECT @JournalId AS JournalId;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END;
GO
DECLARE @A bigint=(SELECT AccountId FROM bank.Account WHERE TenantId=1 AND AccountNo='A001');
DECLARE @B bigint=(SELECT AccountId FROM bank.Account WHERE TenantId=1 AND AccountNo='A002');
EXEC bank.PostPair 1,'00000000-0000-0000-0000-000000000001',@A,@B,25.50,'20260101';
GO
```

Expected: one journal and two postings totaling zero. Production callers must be authorized for the tenant, and direct DML must be restricted. A decimal parameter can round incoming higher-scale values before the procedure sees them; validate the original amount representation at the API boundary as well. A stable account access order reduces but does not eliminate deadlocks.

### 5.3 Temporal history: system time versus valid time

```sql
CREATE TABLE bank.CustomerProfile (
    TenantId int NOT NULL,
    CustomerId bigint NOT NULL,
    RiskRating varchar(10) NOT NULL CHECK (RiskRating IN ('LOW','MEDIUM','HIGH')),
    SysStart datetime2(7) GENERATED ALWAYS AS ROW START NOT NULL,
    SysEnd datetime2(7) GENERATED ALWAYS AS ROW END NOT NULL,
    PERIOD FOR SYSTEM_TIME(SysStart,SysEnd),
    CONSTRAINT PK_Profile PRIMARY KEY(TenantId,CustomerId),
    CONSTRAINT FK_Profile_Customer FOREIGN KEY(TenantId,CustomerId)
        REFERENCES bank.Customer(TenantId,CustomerId)
) WITH (SYSTEM_VERSIONING=ON (HISTORY_TABLE=bank.CustomerProfileHistory));
GO
INSERT bank.CustomerProfile(TenantId,CustomerId,RiskRating)
SELECT TenantId,CustomerId,'LOW' FROM bank.Customer;
GO
UPDATE bank.CustomerProfile SET RiskRating='MEDIUM' WHERE TenantId=1;
GO
SELECT TenantId,CustomerId,RiskRating,SysStart,SysEnd
FROM bank.CustomerProfile FOR SYSTEM_TIME ALL WHERE TenantId=1
ORDER BY SysStart;
DECLARE @AsOf datetime2(7)=SYSUTCDATETIME();
SELECT * FROM bank.CustomerProfile FOR SYSTEM_TIME AS OF @AsOf WHERE TenantId=1;
GO
```

System time tracks database row versions using transaction-begin UTC timestamps, not business-effective time or guaranteed commit order. Multiple changes in one transaction may produce zero-duration versions excluded by temporal queries. History tables cannot have PK/FK/check constraints. Temporal history is not tamper-proof audit and does not automatically identify the actor or reason.

### 5.4 Valid-time modeling

```sql
CREATE TABLE bank.AccountRate (
    TenantId int NOT NULL,
    AccountId bigint NOT NULL,
    ValidFrom date NOT NULL,
    ValidTo date NOT NULL,
    AnnualRate decimal(9,6) NOT NULL,
    PRIMARY KEY(TenantId,AccountId,ValidFrom),
    FOREIGN KEY(TenantId,AccountId) REFERENCES bank.Account(TenantId,AccountId),
    CHECK (ValidFrom < ValidTo)
);
GO
```

Use half-open intervals [ValidFrom, ValidTo). The PK does not prevent overlaps. In a controlled write procedure, lock the parent account with UPDLOCK,HOLDLOCK inside a transaction, then reject any existing row where `ValidFrom < @NewTo AND ValidTo > @NewFrom` before inserting. All writers, including interval updates, must follow the same guard protocol. A bitemporal model combines this business interval with system versioning when both dimensions are required. Define corrections versus retroactive changes explicitly.

### 5.5 Tenant authorization and row-level security

Use tenant-aware FKs as integrity controls and RLS as defense in depth. This teaching example maps distinct database principals to tenants; it avoids trusting a freely writable session-context value as identity. In real deployments, shared application identities require a separate trusted authentication and authorization boundary.

```sql
CREATE USER LabTenantOne WITHOUT LOGIN;
CREATE USER LabTenantTwo WITHOUT LOGIN;
CREATE TABLE security.PrincipalTenant (
    PrincipalName sysname NOT NULL PRIMARY KEY,
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId)
);
INSERT security.PrincipalTenant VALUES ('LabTenantOne',1),('LabTenantTwo',2);
GO
CREATE FUNCTION security.fnTenantAccess(@TenantId int)
RETURNS TABLE WITH SCHEMABINDING
AS RETURN SELECT 1 AS Allowed
WHERE USER_NAME() = N'dbo' OR EXISTS (
    SELECT 1 FROM security.PrincipalTenant AS p
    WHERE p.PrincipalName=USER_NAME() AND p.TenantId=@TenantId
);
GO
CREATE SECURITY POLICY security.CustomerTenantPolicy
ADD FILTER PREDICATE security.fnTenantAccess(TenantId) ON bank.Customer,
ADD BLOCK PREDICATE security.fnTenantAccess(TenantId) ON bank.Customer AFTER INSERT,
ADD BLOCK PREDICATE security.fnTenantAccess(TenantId) ON bank.Customer AFTER UPDATE
WITH (STATE=ON);
GO
GRANT SELECT ON bank.Customer TO LabTenantOne, LabTenantTwo;
EXECUTE AS USER='LabTenantOne';
SELECT TenantId,ExternalRef FROM bank.Customer;
REVERT;
GO
```

Expected: only tenant 1 rows. This policy intentionally covers Customer only, with an explicit dbo bypass for lab administration. Do not call this a secure multi-tenant deployment: protect every exposed tenant table, history table, procedure, export and reporting path; control policy modification and mapping privileges. Do not grant direct DML to tenant users. If using SESSION_CONTEXT with pooled connections, authenticate tenant claims, set/reset context safely and test connection reuse; session context alone is not authentication.

### 5.6 Auditing and optimistic concurrency

```sql
CREATE TABLE bank.BusinessAudit (
    AuditId bigint IDENTITY PRIMARY KEY,
    TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    ActorRef nvarchar(128) NOT NULL,
    ActionCode varchar(40) NOT NULL,
    CorrelationId uniqueidentifier NOT NULL,
    Reason nvarchar(300) NOT NULL,
    RecordedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME()
);
GO
DECLARE @Id bigint, @Token binary(8);
SELECT @Id=CustomerId,@Token=VersionToken FROM bank.Customer
WHERE TenantId=1 AND ExternalRef=N'C001';
UPDATE bank.Customer SET DisplayName=N'Updated Example'
WHERE TenantId=1 AND CustomerId=@Id AND VersionToken=@Token;
IF @@ROWCOUNT <> 1 THROW 50005, 'Concurrent modification or missing row', 1;
GO
```

A production write procedure should record business audit information atomically with its change and obtain actor identity from trusted context. The audit table above is a schema example, not automatic audit capture. SQL Server Audit records configured engine activity; store audit output with separate access and retention controls. SQL Server 2022 ledger tables can provide cryptographic tamper evidence with independently protected digests; they do not replace authorization or external verification.

## 06 — Enterprise scenarios and architectural trade-offs

### 6.1 Banking: ledger versus operational balance

Keep posted journal entries and postings as the authoritative accounting facts. Derive booked balance by summing postings for an account, including opening balance entries. Available balance is a separate concept involving holds, credit limits, settlement and business rules. Do not infer it from the sample ledger alone. Corrections should be represented as reversing and replacement journals, not silent modifications to posted lines. A real ledger must validate balance per currency, legal entity and accounting book, not only globally.

```sql
CREATE OR ALTER VIEW bank.vBookedBalance AS
SELECT a.TenantId,a.AccountId,a.CurrencyCode,
       COALESCE(SUM(p.SignedAmount),CONVERT(decimal(38,4),0)) AS BookedBalance
FROM bank.Account AS a LEFT JOIN bank.Posting AS p
ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.CurrencyCode;
GO
SELECT * FROM bank.vBookedBalance WHERE TenantId=1;
GO
```

This view is for authorized internal use only; the lab does not grant tenant access to it. For high-volume systems, consider a maintained balance projection updated atomically with postings. Reconcile the projection against the ledger regularly, establish a consistent reconciliation watermark, and rebuild the projection from the source if needed. Do not use a mutable balance cache as the sole accounting record.

```mermaid
flowchart LR
    A[Authorized payment command] --> B[Validate and post transaction]
    B --> C[Authoritative journal and postings]
    B --> D[Transactional outbox]
    C --> E[Balance projection]
    D --> F[Idempotent downstream consumer]
    C --> G[Independent reconciliation]
    E --> G
```

### 6.2 Multi-tenant topology

| Topology | Advantages | Costs / risks | Fit |
|---|---|---|---|
| Shared database and schema | Low cost, uniform migrations | Blast radius, noisy neighbors, difficult per-tenant restore | Many small tenants |
| Schema per tenant | Namespace separation | Migration fan-out, not a security boundary by itself | Limited tenant count and strong permission model |
| Database per tenant | Independent backup/restore, isolation | Fleet management, cross-tenant analytics | Contractual isolation requirements |
| Dedicated instance | Resource and administrative separation | Highest operating cost | Strict regulatory or workload requirements |

For shared models, include TenantId in every tenant-scoped candidate key and foreign key. A globally unique surrogate ID alone does not prove that two associated objects belong to the same tenant. Define tenant-scoped uniqueness deliberately, including externally supplied references and idempotency keys. Apply resource quotas and monitor skew. A tenant migration must transfer all dependent records consistently and preserve identity mappings; do not reuse an identifier to represent another legal entity.

### 6.3 Analytical and denormalized models

| Pattern | Source of truth | Freshness | Failure strategy |
|---|---|---|---|
| Covering index | Base table | Transactional | Engine-maintained |
| Indexed view | Base tables | Transactional | Respect SQL Server restrictions and write overhead |
| Transactional summary table | Journal | Same transaction | Roll back on failure; reconcile |
| Asynchronous read model | Journal/outbox | Eventual | Replay idempotently; track lag |
| Warehouse star schema | Governed source systems | Batch/stream SLA | Reprocess affected partitions |

An analytical posting fact contains one accounting line; a daily balance fact contains one account/currency/day. These are different grains and should not be joined as though interchangeable. Balance is semi-additive over time; summing daily balances over dates is generally meaningless. Slowly changing dimension type 1 overwrites attributes, type 2 preserves dated versions, and type 3 stores limited prior values. Choose based on reporting semantics, not fashion. Surrogate dimension keys allow facts to reference the appropriate historical version.

### 6.4 Other enterprise scenarios

| Scenario | Recommended model | Critical invariant |
|---|---|---|
| KYC identity and documents | Customer, identity evidence, restricted document store | Purpose-based access and retention |
| Loan rate changes | Effective-dated rate intervals | No overlaps per loan/rate type |
| Payment integration | Scoped request key and immutable journal | No duplicate posting |
| Card authorization | Separate hold lifecycle and settlement reference | Holds released or captured exactly once logically |
| SaaS subscription | Tenant, plan, subscription period | One eligible active plan when required |
| Regulatory reports | Immutable report snapshot and lineage | Reproducible as-of population and rules |

## 07 — Performance, security and operational considerations

### 7.1 Physical design and lifecycle

- Measure row width, expected growth, index size, write amplification and page splits; avoid indiscriminate covering indexes.
- Choose collation for business identity explicitly. Case and accent sensitivity change uniqueness and joins; trailing-space comparison can surprise identifiers. Normalize external codes according to business rules, not arbitrary lowercase conversion.
- Use aligned FK types and lengths to avoid implicit conversions. Verify execution plans for tenant-scoped access paths and range predicates.
- Partition large history or fact tables only when retention or access patterns justify it. Unique aligned partitioned indexes generally need the partition column in their key; do not accidentally weaken global uniqueness.
- Plan backup, restore and retention for history and audit independently. Deleting a current temporal row creates history rather than erasing its prior values.

### 7.2 Temporal, audit and event history comparison

| Mechanism | Answers | Limitations |
|---|---|---|
| Temporal tables | What row version existed at system time? | Actor/reason not automatic; privileged changes possible |
| Valid-time intervals | When was a business fact effective? | Overlap constraints require explicit enforcement |
| Business audit | Who requested what and why? | Requires trusted capture and controlled writes |
| SQL Server Audit | Which configured engine actions occurred? | Not a complete business-event model |
| CDC | What changes are available for consumers? | Retention and consumer checkpointing |
| Ledger tables | Can recorded data changes be verified cryptographically? | Requires trusted digest storage and verification |
| Event sourcing | Which domain events reconstruct state? | Replay, evolution and operational complexity |

Temporal tables are available from SQL Server 2016; SQL Server ledger from 2022. The lab uses temporal tables but not ledger tables. On temporal tables, RLS on the current table is not automatically replicated to the history table: design and test both. Minimize sensitive historical attributes and enforce legally approved retention and deletion workflows; no generic retention duration is assumed.

### 7.3 Schema evolution: expand, migrate, contract

```mermaid
flowchart LR
    A[Add compatible schema] --> B[Deploy compatible readers and writers]
    B --> C[Backfill in bounded batches]
    C --> D[Validate counts and constraints]
    D --> E[Switch reads and writes]
    E --> F[Retire old schema after rollback window]
```

For example, adding a required customer classification to a large existing table: first add a nullable column; deploy writers that supply it; backfill deterministically in bounded batches; check for NULLs; then make it NOT NULL in a controlled deployment. Evaluate locking and log growth for each step. A rollback after irreversible data transformation may require a forward fix or restoration; document actual recovery mechanics rather than assuming down migrations always work.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Better design |
|---|---|---|
| One table for an entire application | Mixed grain and update anomalies | Separate business entities |
| EAV for all attributes | Weak typing and difficult joins | Typed columns; bounded extension model |
| Comma-separated IDs | No referential integrity | Association table |
| Surrogate key without alternate uniqueness | Duplicate business objects | Enforce natural candidate key too |
| Using IDENTITY for gapless business numbers | Rollback and cache gaps | Separate controlled numbering policy |
| Foreign key without tenant scope | Cross-tenant relationships | Composite referenced key |
| FLOAT for money | Approximation and equality surprises | Exact decimal and rounding rules |
| NULL for every attribute | Ambiguous meaning | Explicit optionality |
| CHECK without NOT NULL | UNKNOWN may pass | Combine required-value and domain constraints |
| CHECK using a UDF to sum other rows | Concurrency and revalidation problems | Serialized transaction and restricted writes |
| Cascading delete on financial records | Loss of history | Restrict deletion; reverse posted entries |
| Temporal history treated as immutable audit | Missing attribution and tamper evidence | Separate audit and protected retention |
| Universal soft delete flag | Hidden rows, uniqueness confusion | Explicit lifecycle and filtered uniqueness if appropriate |
| Unmeasured denormalization | Divergent copies | Measured projection with reconciliation |
| Disabling constraints permanently for ETL | Untrusted or invalid data | Stage, validate and re-enable with CHECK CHECK |
| Assuming ER diagrams enforce every rule | Missing minimum cardinality | Explicit transactional invariants |

## 09 — Testing and validation strategies

Run after Section 05. Use an administrative database user for setup and integrity assertions. Expected outcomes are specifications, not executed test results.

### 9.1 Positive and negative integrity tests

```sql
-- Positive: the same external reference exists independently in two tenants.
IF (SELECT COUNT(*) FROM bank.Customer WHERE ExternalRef=N'C001') <> 2
    THROW 51000,'Tenant-scoped uniqueness test failed',1;
-- Positive: the sample journal contains two balanced postings.
IF EXISTS (
    SELECT j.TenantId,j.JournalId
    FROM bank.Journal AS j LEFT JOIN bank.Posting AS p
      ON p.TenantId=j.TenantId AND p.JournalId=j.JournalId
    GROUP BY j.TenantId,j.JournalId
    HAVING COUNT(p.LineNo)<2 OR COALESCE(SUM(p.SignedAmount),0)<>0
) THROW 51001,'Journal invariant failed',1;
IF (SELECT COUNT(*) FROM bank.Journal WHERE TenantId=1)<>1
    THROW 51002,'Unexpected journal count',1;
GO
-- Negative: duplicate reference within a tenant must fail.
BEGIN TRY
    INSERT bank.Customer(TenantId,ExternalRef,DisplayName)
    VALUES(1,N'C001',N'Duplicate');
    THROW 51003,'Duplicate incorrectly accepted',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER() NOT IN (2601,2627) THROW;
    PRINT 'PASS: duplicate rejected';
END CATCH;
GO
-- Negative: cross-tenant ownership must fail.
DECLARE @Account bigint=(SELECT AccountId FROM bank.Account WHERE TenantId=1 AND AccountNo='A001');
DECLARE @OtherCustomer bigint=(SELECT CustomerId FROM bank.Customer WHERE TenantId=2 AND ExternalRef=N'C001');
BEGIN TRY
    INSERT bank.AccountOwner(TenantId,AccountId,CustomerId,OwnerRole)
    VALUES(1,@Account,@OtherCustomer,'JOINT');
    THROW 51004,'Cross-tenant relation incorrectly accepted',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>547 THROW;
    PRINT 'PASS: composite foreign key rejected cross-tenant link';
END CATCH;
GO
-- Negative: invalid domain value must fail.
BEGIN TRY
    INSERT bank.Account(TenantId,AccountNo,CurrencyCode,Status)
    VALUES(1,'INVALID','SGD','Z');
    THROW 51005,'Invalid status incorrectly accepted',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>547 THROW;
    PRINT 'PASS: invalid status rejected';
END CATCH;
GO
-- Negative: duplicate request must not create a second journal.
DECLARE @A bigint=(SELECT AccountId FROM bank.Account WHERE TenantId=1 AND AccountNo='A001');
DECLARE @B bigint=(SELECT AccountId FROM bank.Account WHERE TenantId=1 AND AccountNo='A002');
BEGIN TRY
    EXEC bank.PostPair 1,'00000000-0000-0000-0000-000000000001',@A,@B,25.50,'20260101';
    THROW 51006,'Duplicate posting incorrectly accepted',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER() NOT IN (2601,2627) THROW;
    PRINT 'PASS: duplicate request rejected';
END CATCH;
IF (SELECT COUNT(*) FROM bank.Journal WHERE TenantId=1)<>1
    THROW 51007,'Duplicate journal persisted',1;
GO
-- Security test: tenant principal sees its own rows only.
DECLARE @Visible int,@Other int;
EXECUTE AS USER='LabTenantOne';
SELECT @Visible=COUNT(*) FROM bank.Customer;
SELECT @Other=COUNT(*) FROM bank.Customer WHERE TenantId<>1;
REVERT;
IF @Visible<>1 OR @Other<>0 THROW 51008,'RLS visibility failed',1;
GO
-- Temporal history: prior risk rating should remain queryable.
IF NOT EXISTS (SELECT 1 FROM bank.CustomerProfile FOR SYSTEM_TIME ALL
               WHERE TenantId=1 AND RiskRating='LOW')
    THROW 51009,'Expected historical version missing',1;
GO
-- Find disabled/untrusted constraints.
SELECT name,is_disabled,is_not_trusted FROM sys.foreign_keys
WHERE is_disabled=1 OR is_not_trusted=1;
SELECT name,is_disabled,is_not_trusted FROM sys.check_constraints
WHERE is_disabled=1 OR is_not_trusted=1;
DBCC CHECKCONSTRAINTS WITH ALL_CONSTRAINTS;
GO
```

The negative tests deliberately fail if an invalid insert succeeds. Run in a disposable database because such a failure could leave a bad row behind. The temporal assertion assumes separate transactions and nonzero elapsed system time between the insert and update; if a very fast environment produces equal timestamps, introduce a small delay between those statements and repeat in a fresh lab.

### 9.2 Dependency and concurrency testing

For each proposed decomposition, build fixtures for duplicate determinants, optional relationships and forbidden combinations. Compare the original valid facts with the reconstructed join in both directions using EXCEPT; separately check row multiplicity where the source is not a set. Verify dependency preservation with counterexamples (the BCNF example deliberately loses local enforcement of one FD). Do not mistake finite fixture success for a mathematical proof of losslessness.

Two-session tests: execute the same request ID concurrently with identical accounts; one commit and one duplicate rejection are expected. Execute opposite-direction postings with different request IDs and verify both balance independently; record and retry any deadlock at the transaction boundary with a bounded policy. For effective-dated rates, implement the parent-lock protocol described in 5.4, then submit overlapping intervals concurrently and verify at most one succeeds. The latter is a test design, not a supplied executable rate-writing procedure.

### 9.3 Acceptance matrix

| Test | Acceptance criterion | Evidence |
|---|---|---|
| Key integrity | Zero invalid duplicates accepted | Negative tests |
| Referential integrity | Zero cross-tenant associations | Composite FK tests |
| Financial conservation | Every posted journal balanced in each currency/book | Reconciliation query |
| Idempotency | No extra postings under concurrent retries | Multi-session test and request log |
| Tenant security | No unauthorized reads/writes/history exposure | Role and endpoint test suite |
| History | Expected as-of versions and effective-date semantics | Timestamped fixtures |
| Migration | No unexplained row loss or inconsistent references | Before/after counts, checksums, invariant checks |
| Performance | Meets approved latency and throughput SLO | Representative workload benchmark |
| Restore | Meets approved RPO/RTO | Restore drill |

No numerical latency target is prescribed without workload evidence. Capture representative tenant skew, data volume, concurrent writers, execution plans, logical reads, CPU, log growth and storage. Validate recovery and retention policies with security and domain owners.

## 10 — Production readiness checklist

### Design gate
- [ ] Business glossary, ownership, row grain and lifecycle documented.
- [ ] Candidate keys, functional dependencies and relationship cardinalities reviewed.
- [ ] Normalization exceptions have measured justification and reconciliation contracts.
- [ ] Data types, precision, rounding, currency, collation and UTC conventions approved.
- [ ] Every invariant assigned to a constraint or a controlled transaction.

### Security and compliance gate
- [ ] Tenant isolation enforced through key design and authorization, not UI filters.
- [ ] Direct writes to posted accounting facts restricted; privileged access audited.
- [ ] RLS coverage includes relevant history, reporting and export paths.
- [ ] Sensitive data classification, encryption, retention and deletion policy approved.
- [ ] Audit actor provenance and external storage protections tested.

### Delivery and operational gate
- [ ] Schema migrations rehearsed with production-scale synthetic data.
- [ ] FK and CHECK constraints enabled and trusted.
- [ ] Positive, negative, concurrency and tenant-isolation tests pass on target engine.
- [ ] Query performance, write cost and history growth measured.
- [ ] Reconciliation, alerting, recovery, rollback and operational ownership established.
- [ ] Backups restored successfully; recovery objectives confirmed.

## 11 — Architecture Decision Record (ADR)

### ADR-005 — Tenant-scoped normalized relational core

**Status:** Proposed; pending real workload and security validation.

**Context:** A shared SQL Server OLTP database supports multiple banking tenants. Accounting history must remain attributable and reproducible. Queries span customers, accounts and postings; duplicate external requests and cross-tenant associations are unacceptable.

**Decision:** Use a normalized relational core, tenant-scoped composite primary and foreign keys, scoped alternate business keys, exact decimal monetary values and explicit currency references. Use controlled posting transactions and retain immutable posted facts by access policy. Maintain separate system-time profile history and business audit. Introduce projections only after benchmarking and specify repair and freshness contracts.

**Alternatives considered:** globally unique entity IDs without composite relationships (insufficient tenant referential integrity); fully denormalized account table (mixed grain and inconsistent copies); event sourcing as sole store (higher replay and operational complexity); database per tenant (stronger isolation but more fleet overhead). Revisit separate databases where contractual or regulatory isolation demands them.

**Consequences:** Wider keys increase index and FK overhead. Application and migration code must propagate tenant identity consistently. Additional work is required for full authorization, journal immutability, FX, audit integrity and per-tenant restore. In exchange, local constraints prevent a class of cross-tenant data corruption and business duplicates.

**Acceptance:** All Section 09 tests plus production-specific permission, concurrency, reconciliation and recovery tests pass; performance and compliance stakeholders sign off.

**Review triggers:** new jurisdiction, dedicated restore requirement, materially changed tenant distribution, sustained SLO breach, or new ledger and audit requirements.

### Reusable ADR template

```text
ADR ID / title:
Status / date / owners:
Business context and row grain:
Invariants and dependencies:
Alternatives and trade-offs:
Decision and rationale:
Data types, keys, constraints and isolation:
Security, history and retention:
Migration and rollback:
Evidence and acceptance criteria:
Operational ownership and review triggers:
```

## 12 — Official Microsoft references and further reading

Microsoft Learn documentation anchors SQL Server-specific implementation details; the normalization definitions above are standard relational theory, illustrated with original examples. The references are not a claim that Microsoft provides the specific banking architecture in this guide.

1. [Relational concepts and normalization](https://learn.microsoft.com/en-us/shows/dbfundamentals/02)
2. [CREATE TABLE (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-table-transact-sql?view=sql-server-ver16)
3. [Primary and foreign key constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/primary-and-foreign-key-constraints?view=sql-server-ver16)
4. [Unique and check constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/unique-constraints-and-check-constraints?view=sql-server-ver16)
5. [Data types](https://learn.microsoft.com/en-us/sql/t-sql/data-types/data-types-transact-sql?view=sql-server-ver16)
6. [Decimal and numeric](https://learn.microsoft.com/en-us/sql/t-sql/data-types/decimal-and-numeric-transact-sql?view=sql-server-ver16)
7. [Precision, scale and length](https://learn.microsoft.com/en-us/sql/t-sql/data-types/precision-scale-and-length-transact-sql?view=sql-server-ver16)
8. [rowversion](https://learn.microsoft.com/en-us/sql/t-sql/data-types/rowversion-transact-sql?view=sql-server-ver16)
9. [Index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?view=sql-server-ver16)
10. [Temporal tables](https://learn.microsoft.com/en-us/sql/relational-databases/tables/temporal-tables?view=sql-server-ver16)
11. [Temporal table limitations](https://learn.microsoft.com/en-us/sql/relational-databases/tables/temporal-table-considerations-and-limitations?view=sql-server-ver16)
12. [Temporal table usage scenarios](https://learn.microsoft.com/en-us/sql/relational-databases/tables/temporal-table-usage-scenarios?view=sql-server-ver16)
13. [Row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security?view=sql-server-ver16)
14. [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine?view=sql-server-ver16)
15. [Ledger overview](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview?view=sql-server-ver16)
16. [ALTER TABLE](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-table-transact-sql?view=sql-server-ver16)
17. [Transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16)

**Handbook continuity:** Guide 01 covers programmability objects; Guide 02 covers indexing; Guide 03 covers optimization; Guide 04 covers transactions and concurrency. Guide 06 should cover error handling, transaction ownership, failure contracts and retry safety in greater depth.

**Validation boundary:** This guide is a standalone engineering teaching reference. No live SQL Server execution, Mermaid rendering, production benchmark, formal regulatory review or complete authorization deployment was performed. The supplied schema intentionally omits many production banking concerns. Run the scripts and acceptance tests against your target SQL Server version before adoption.
