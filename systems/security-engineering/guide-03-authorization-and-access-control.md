# Enterprise Authorization & Access Control Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook | Guide 03 | ADR-SEC-003**

Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 compatibility 160, Redis. Edition: 2026-12-11. Proposed teaching architecture; not a production security certification. All experiments are confined to explicitly authorized disposable systems and synthetic SGD accounts.

Prerequisites: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Identity and authentication](guide-02-identity-and-authentication.md), [SQL security](../../databases/sql-server/database-security-access-control.md), [Database architecture](../../databases/sql-server/enterprise-database-architecture.md), [Backend security](../../system-design/decision-guides/application-security.md), [Backend capstone](../../system-design/decision-guides/enterprise-reference-architecture.md), [Distributed capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Workflow orchestration](../../system-design/distributed-systems/decision-guides/workflow-orchestration-and-state-machines.md), [Multi-region recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md). Reuse contracts, not incompatible database schemas.

## 01 — Core principles and mental models

Authentication establishes confidence in a principal; authorization answers whether the principal may perform an action on a resource under specified circumstances. A permission is an allowed operation; an entitlement is an assigned right with scope, provenance and lifecycle. An ACL records grants or restrictions attached to an object. Roles collect permissions; relationships connect subjects and resources; attributes describe facts used in decisions. A claim is an issuer assertion, not a fresh entitlement. A directory tenant is not a business tenant. Authorization must be performed for every protected resource, including collections, bulk operations, exports and asynchronous execution.

Define decision as `D(subject, action, resource, environment, policyVersion, attributeRevision) -> Permit | Deny | Indeterminate`. The PEP must treat Indeterminate as refusal for sensitive effects, not as Permit. A decision is only valid under its assumptions; obligations (mask fields, audit, obtain fresh assurance) must actually be enforced. For payments the SQL transaction is the final PEP, not the API gateway or external PDP.

| Invariant | Required property |
|---|---|
| I01 | Identity is mapped using trusted issuer and stable subject, not caller-supplied actor |
| I02 | Tenant and resource are authorized independently of token validity |
| I03 | Deny by default; missing attributes or evaluation errors cannot permit sensitive actions |
| I04 | Maker and checker are different internal people, including across aliases |
| I05 | Current portfolio and amount entitlement is checked at commit |
| I06 | Revocation and financial effects have a defined serialization point |
| I07 | Policy, instruction and approval evidence are version-bound |
| I08 | Exact postings and durable audit commit together |
| I09 | Cache, broker and routing failures cannot create authorization |
| I10 | Restore cannot silently resurrect revoked authority |
| I11 | Emergency access is scoped, expiring, attributable and never bypasses accounting invariants |
| I12 | Read, export, field and background access are explicitly modeled |

Least privilege minimizes rights, resource scope, lifetime and delegation. Separation of duties reduces unilateral control. Static SoD forbids incompatible assignments; dynamic SoD forbids incompatible actions within an instance (maker may be checker on another instruction). Two accounts controlled by the same human are not independent approvers. Dual approval does not prevent collusion; independent audit, risk checks and transaction limits remain necessary. Secure defaults refuse unspecified actions, constrain data fields and deny direct storage access. Security errors must not disclose object existence across tenants.

```mermaid
flowchart LR
 A[Verified principal] --> B[Resolve current entitlement]
 B --> C[Evaluate resource action context]
 C --> D{Permit and obligations met?}
 D -->|No| E[Deny safely]
 D -->|Yes| F[Resource transaction rechecks]
 F --> G[Commit effect and audit]
```

## 02 — Architecture and internal mechanisms

### 2.1 Access control models and composition

DAC: object owners delegate rights within system constraints; convenient collaboration, but uncontrolled transitive sharing is dangerous. MAC: centrally administered labels and clearance dominate owner discretion; model classification and compartments explicitly, not simply an administrator role. RBAC: subjects acquire permissions via roles, reducing per-user assignment cost. Role hierarchies form directed acyclic graphs; compute transitive closure, reject cycles, specify whether senior roles inherit all junior permissions and whether scoped roles can cross tenant boundaries (normally no). ABAC: evaluate subject/resource/action/environment attributes, including transaction amount, portfolio, time and assurance. ReBAC: authorize using typed relationships such as owner, member, parent or delegated viewer. PBAC: express rules in managed policies; may combine RBAC, ABAC and ReBAC. These are complementary, not mutually exclusive.

Example: role Checker grants candidate `Approve`; portfolio membership narrows resource set; ABAC checks amount and current business epoch; dynamic SoD rejects own payment; a global freeze explicitly denies. Granting Checker must not confer payment creation, policy administration or reconciliation privileges automatically. ACL inheritance from a folder or organization needs explicit propagation rules, relationship expiration, graph traversal limits and independent tenant constraints. Never use absence of a deny as evidence of allow. For an allow-list design, require every mandatory positive predicate and no applicable deny. Combining decisions across engines must have an explicit rule, e.g. intersection of all mandatory permits, with deny/error overriding. ASP.NET handlers for the same requirement may provide alternative success paths; use separate requirements for mandatory AND semantics and explicit `Fail()` for hard denials. Do not assume handler order.

### 2.2 Policy control plane and enforcement plane

```mermaid
flowchart TB
 PAP[Policy administration point] -->|Signed reviewed bundle| PDP[Policy decision point]
 PIP[Policy information point] -->|Versioned facts| PDP
 Client --> PEP[API policy enforcement point]
 PEP -->|Subject action resource context| PDP
 PDP -->|Decision obligations revision| PEP
 PEP --> SQL[Authoritative SQL enforcement]
 SQL --> Audit[Independent audit]
 PAP --> Audit
```

PAP owns policy lifecycle, author/reviewer separation, schema validation, signed distribution and rollback. PDP evaluates policy, PIP supplies trusted attributes, PEP intercepts and enforces. Central PDP simplifies governance but introduces latency and availability dependency. Local embedded PDP reduces network calls but requires verified bundles, version floors and distribution health. Hybrid: central administration, local evaluation for coarse decisions, authoritative SQL for financial invariants. Never forward untrusted client JSON as trusted attributes. The PIP must establish attribute provenance, freshness and resource identity. PEP checks decision schema, timeout, exact policy version, input binding and required obligations. A PDP timeout is not a negative answer; return service unavailable when no reliable decision exists. Denials and errors must remain distinguishable internally.

### 2.3 Resource, object and field authorization

Endpoint scope protects a class of operation; object authorization constrains a specific instance. For list endpoints filter in storage before pagination and count; otherwise metadata can leak inaccessible objects and pages become sparse. For mutations, use allow-listed request DTOs, reject unsupported fields and re-evaluate authorization in the write transaction. Field authorization projects only allowed columns; masking a serialized entity afterwards is fragile. For exports, apply the same row and column constraints, protect generated files, bind download access to current membership and expire access. For bulk commands authorize every item and choose atomic all-or-nothing or explicit per-item outcomes. Do not expose the existence of foreign resources through validation ordering, search suggestions, error differences or aggregate counts. Timing side channels require measurement rather than promises of constant time.

### 2.4 Microsoft Entra and application identities

Validate access tokens using approved issuer, audience, signature, expiry and token contract. Delegated permissions (`scp`) describe granted API scopes on behalf of a user; app roles (`roles`) describe assignments and can occur in user or app-only tokens. Do not treat the presence of roles as proof of a human. Separate delegated endpoints from workload endpoints with explicit policies and token-type checks appropriate to the issuer. `oid` plus verified directory identity identifies an Entra object; map to internal actor and business membership. OIDC `sub` is issuer/client-scoped. Directory roles and Azure resource RBAC differ from application permissions. Group overage and eventual membership changes mean group claims may be incomplete or stale. Consent is not resource authorization. Managed identities and federated workloads should receive only required data-plane permissions. Downstream APIs independently validate their audience; on-behalf-of delegation must not amplify user rights. A workload token cannot act as the independent human checker.

### 2.5 Financial approval and revocation serialization

```mermaid
sequenceDiagram
 participant C as Checker
 participant A as API PEP
 participant P as PDP
 participant S as SQL final PEP
 C->>A: Approve original payment and version
 A->>P: Trusted resource attributes
 P-->>A: Candidate permit
 A->>S: Actor, payment, expected version
 S->>S: Lock entitlement and policy row
 S->>S: Recheck portfolio, limit, distinct actor, funds
 S->>S: Commit postings, approval, audit, outbox
 S-->>A: Durable outcome
```

The candidate decision does not survive arbitrary state changes. SQL locks current entitlement and policy rows until commit, checks expected instruction rowversion and ownership and validates exact amount. Revocation uses compatible row locks. If approval wins serialization it may commit before revocation; if revocation commits first approval must fail. Request arrival time is not the serialization point. Global deny controls use a versioned gate; the lab locks it shared until commit, so policy changes serialize without forcing unrelated approvals to take exclusive locks. Per-payment limits differ from daily aggregate limits; the latter require a locked counter keyed by actor, currency and approved business date, updated in the same transaction. Never use a Redis increment alone as statutory limit enforcement. A limit in SGD minor units is not comparable to USD without approved FX evidence. A risk result is bound to exact payment revision, evidence authority and expiry. Guide 02's single-use step-up proof belongs inside the same financial transaction, not consumed in another database before posting. This guide's core lab implements amount and portfolio limits, not the full step-up or risk integration.

### 2.6 RLS and EF Core

SQL row-level security (RLS) filter predicates hide rows; block predicates prevent forbidden writes at specified stages. Use schemabound inline table-valued functions; evaluate performance with actual plans. RLS is defense in depth, not a shield from all privileged principals who can alter the policy. `SESSION_CONTEXT` is only trusted if the connection setup is controlled and callers cannot issue arbitrary SQL; a shared service principal that sets arbitrary tenant context is a trust boundary. Pooling and context initialization must be tested; prefer database principal mapping or per-tenant databases for stronger isolation. EF Core global filters provide query defaults, not a complete authorization boundary; raw SQL, IgnoreQueryFilters and other clients may bypass them. EF Core 10 named filters permit selective disabling. Keep tenant filter active when disabling soft delete, and avoid pooled DbContext capturing scoped identity. Required navigation plus query filter can remove parent rows via inner join; test query shapes and navigation loading. Composite tenant foreign keys prevent cross-tenant relationships, but do not alone authorize reads.

### 2.7 Distributed authorization, revisions and cache coherence

```mermaid
sequenceDiagram
 participant A as Node A
 participant R as Entitlement authority
 participant B as Node B cache
 A->>R: Revoke checker and increment epoch
 R->>R: Commit entitlement and invalidation intent
 R-->>B: Invalidation may arrive later
 B->>R: Sensitive action with cached permit
 R-->>B: Reject revoked entitlement
```

Use policy version, subject entitlement revision, resource revision, action, tenant, assurance class and environment class in a cache key; never use only role or user ID. Cache only decisions with bounded validity and complete input binding. TTL is an upper bound on configured residence, not a proof of freshness after failover, restoration or stale fill. Negative caching can delay new grants; positive caching can retain revoked rights. Invalidation outbox reduces stale duration but is asynchronous. For high-risk effects recheck authoritative facts under the resource transaction; cached denies may be acceptable for optional reads subject to recovery. Redis is derived state, not a grant authority. On policy service outage use explicit fail-closed behavior for sensitive actions, bounded retries and reserved capacity for receipt verification. Read-your-writes consistency in an authorization graph prevents some stale decisions after relationship changes; a Zanzibar-style consistency token is not the same as a SQL transaction lock. OpenFGA higher-consistency requests do not provide atomicity with external payment SQL. For new object creation followed by ACL mutation, avoid the new-enemy problem by binding object version to a sufficiently fresh authorization snapshot or withholding visibility until relationship propagation. Restore entitlement and policy history from independent verified sources before financial reopening.

### 2.8 Privileged access and entitlement lifecycle

Joiner: approved role and portfolio, start/end times, business owner. Mover: remove incompatible roles before enabling new ones, update revisions and sessions. Leaver: revoke at authority, invalidate caches, remove delegated grants and recover accepted obligations via scoped workers. Periodic access reviews examine actual use and orphaned permissions. PAM/JIT grants are time-limited, approved, MFA-protected and audited. Entra PIM manages supported roles and activation; app roles and licensing vary, so verify deployment capability. Emergency accounts are independent of normal identity outages, strongly protected, monitored and periodically exercised. Break-glass administration is not blanket payment permission; separate recovery roles from checker, and require post-event review. Policy administration is distinct from enforcement and entitlement issuance. No runtime principal may assign itself roles. Treat policy changes as security releases with independent review, signed artifacts, canary evaluation, version pinning and rollback protection.

```mermaid
stateDiagram-v2
 [*] --> Requested
 Requested --> Approved
 Approved --> Active
 Active --> Expired
 Active --> Revoked
 Expired --> Reviewed
 Revoked --> Reviewed
 Reviewed --> [*]
```

## 03 — Capability comparison matrices

| Model | Primary input | Strength | Limitation | Banking use |
|---|---|---|---|---|
| DAC | Owner ACL | Collaboration | Delegation sprawl | Shared draft documents |
| MAC | Labels and clearance | Central constraints | Inflexibility | Classified evidence |
| RBAC | Role assignments | Manageability | Role explosion | Maker/checker candidate rights |
| ABAC | Typed attributes | Context sensitivity | Attribute freshness | Amount and portfolio limits |
| ReBAC | Relationship graph | Hierarchical sharing | Graph consistency | Organization/account access |
| PBAC | Managed rules | Central governance | Policy lifecycle complexity | Unified decision contracts |

| Implementation | Decision location | Benefit | Boundary |
|---|---|---|---|
| ASP.NET policies | API process | Native framework | Does not serialize SQL updates |
| SQL procedures | Database | Atomic domain checks | DB-specific logic |
| SQL RLS | Query engine | Row filtering/blocking | Privileged bypass and context trust |
| EF filters | ORM | Convenient scoping | Not independent enforcement |
| OPA/Rego | Local or remote PDP | General structured policies | Input and bundle freshness |
| Cedar | Embedded or service PDP | Typed resource/action rules, forbid override | Entity provenance and evaluation errors |
| OpenFGA | Relationship service | Graph authorization | External effects not atomic |
| Redis | Cache | Low latency | Stale grants and failover loss |

| Operation | Required policy | Failure response |
|---|---|---|
| View own payment | Tenant + ownership + current membership | 404 for hidden resource |
| Approve payment | Checker + portfolio + amount + SoD + current policy | 403 or safe conflict |
| Export | Row scope + field scope + job and download authority | Deny or defer |
| Reconcile | Scoped independent read access | No mutation grant |
| Recover region | Verified recovery role and fencing | Keep financial writes disabled |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Protected operation] --> B{Financial effect?}
 B -->|Yes| C[Authoritative transactional guard]
 B -->|No| D{Object sharing graph?}
 D -->|Yes| E[ReBAC plus tenant restriction]
 D -->|No| F{Contextual attributes?}
 F -->|Yes| G[ABAC or managed policy]
 F -->|No| H[Scoped RBAC or ACL]
 C --> I[Audit and verify]
 E --> I
 G --> I
 H --> I
```

Choose simple native policies when one service owns a small permission model. Externalize policy when independently deployed services genuinely share decisions or governance requires centralized rule authoring. Use graph authorization for resource relationship complexity rather than encoding millions of relationships in JWTs. Use a central authoritative SQL guard when policy depends on mutable financial facts. Introduce separate databases for strong tenant isolation where shared-principal risk, residency or workload independence demands it. Evaluate policy latency, failure behavior, bundle update guarantees, attribute trust, operational ownership, audit, portability and licensing before adopting a new PDP. Never distribute the ledger's safety invariants across eventually consistent policy calls.

## 05 — Practical implementation examples and integrated laboratories

Core track: adapted from Backend Guide 16. Two synthetic tenants, internal transfers, current entitlement row, one scoped source-account grant per seeded tenant-1 checker, global freeze and policy revision. This is not a complete GL or external settlement. All SQL administration and fault switches below are for a disposable lab only. Do not expose them in API contracts. The API uses one approved directory and fixed tenant 1 with fixture OID mapping; tenant 2 isolation is exercised in SQL and read-side tests. Real identity mapping from Guide 02 and transaction-bound proof issuance must be integrated before deployment.

### Lab A — Environment, trust and identity setup

Use a disposable SQL Server 2022 instance, Redis with ACL/TLS for remote environments, .NET 10 SDK and a dedicated test Entra tenant/app registration. Never use live customer data. Install packages from approved sources, lock resolved versions and restore in locked mode in CI.

```bash
dotnet new web -n AuthorizationLab -f net10.0
cd AuthorizationLab
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.0.*'
dotnet restore --use-lock-file
```

Floating patches above are bootstrap examples only; review resolved versions and commit packages.lock.json, then use `dotnet restore --locked-mode`. Configure Entra API app registration with delegated scope `Payments.Access`, v2 access tokens, and a separate public test client with registered redirect URI and delegated consent. Restrict the API to the approved directory; obtain tokens using MSAL authorization code + PKCE, not self-generated tokens in production. Set `Auth__Authority`, `Auth__Audience`, `Auth__DirectoryId`, `ConnectionStrings__Bank` using secure configuration. Audience must match the actual API token contract. Local SQL connection may use a development certificate trusted by client; never normalize `TrustServerCertificate=True` for production. Use HTTPS development certificate for loopback.

### Lab B — Database boundary and maker-checker transaction

Synthetic internal transfer in SGD minor units, fixed account universe. Maker creates immutable instruction; separate checker approves and posts it atomically. Membership row lock serializes permission revocation with sensitive writes; account locks are acquired in ascending ID order. All role changes and other account writers must follow compatible protocols. Application authenticates the caller; database receives trusted mapped actor ID, not arbitrary HTTP body data. A compromised application principal can impersonate actors at this boundary: consider per-user delegation or signed requests and independent controls for stronger threat models.

```sql
CREATE DATABASE AuthorizationDecisionLab;
GO
ALTER DATABASE AuthorizationDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE AuthorizationDecisionLab;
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
USE AuthorizationDecisionLab;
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

### Lab F — Row-level security and field-level projections

Run in a separate disposable database to avoid changing the procedure-based core lab. Demonstrate a principal-bound read policy without trusting an HTTP tenant header or a shared connection's session context.

```sql
CREATE DATABASE AuthorizationRlsLab;
GO
USE AuthorizationRlsLab;
GO
CREATE USER tenant_one WITHOUT LOGIN;
CREATE USER tenant_two WITHOUT LOGIN;
CREATE SCHEMA sec AUTHORIZATION dbo;
GO
CREATE TABLE sec.PrincipalTenant(PrincipalId int NOT NULL, TenantId int NOT NULL,
 PRIMARY KEY(PrincipalId,TenantId));
INSERT sec.PrincipalTenant VALUES(USER_ID('tenant_one'),1),(USER_ID('tenant_two'),2);
CREATE TABLE dbo.Statement(TenantId int NOT NULL, StatementId int NOT NULL,
 AmountMinor bigint NOT NULL, InternalRiskNote nvarchar(200) NOT NULL,
 PRIMARY KEY(TenantId,StatementId));
INSERT dbo.Statement VALUES(1,1,12500,N'Synthetic private note A'),(2,1,25000,N'Synthetic private note B');
GO
CREATE FUNCTION sec.TenantPredicate(@TenantId int)
RETURNS TABLE WITH SCHEMABINDING AS RETURN
 SELECT 1 AS permitted FROM sec.PrincipalTenant
 WHERE PrincipalId=USER_ID() AND TenantId=@TenantId;
GO
CREATE SECURITY POLICY sec.StatementPolicy
 ADD FILTER PREDICATE sec.TenantPredicate(TenantId) ON dbo.Statement,
 ADD BLOCK PREDICATE sec.TenantPredicate(TenantId) ON dbo.Statement AFTER INSERT,
 ADD BLOCK PREDICATE sec.TenantPredicate(TenantId) ON dbo.Statement AFTER UPDATE
 WITH (STATE=ON);
GO
CREATE VIEW dbo.StatementPublic AS SELECT TenantId,StatementId,AmountMinor FROM dbo.Statement;
GO
GRANT SELECT ON dbo.StatementPublic TO tenant_one,tenant_two;
EXECUTE AS USER='tenant_one';
SELECT * FROM dbo.StatementPublic; -- only tenant 1, no risk note
REVERT;
EXECUTE AS USER='tenant_two';
SELECT * FROM dbo.StatementPublic; -- only tenant 2
REVERT;
```

Test direct base table read denial and policy behavior using controlled lab grants. Principal IDs can be reused after deletion; remove mappings transactionally before dropping principals and audit the lifecycle. The mapping table and policy must not be editable by the tenant principals. This example is read-oriented; a production write policy must cover all authorized mutation operations (including BEFORE DELETE/UPDATE when appropriate), column permissions, immutable tenant keys and domain checks. RLS under impersonation, owner context, connection pooling and cross-database access needs integration testing. Do not turn off security policies to simplify business queries.

EF Core: retain `TenantIsolation` and use safe projected DTOs. Add a separate `SoftDeletion` named filter to entities with deletion semantics and selectively call `IgnoreQueryFilters(["SoftDeletion"])` only in approved recovery adapters. Never use parameterless IgnoreQueryFilters for tenant data. Bind the DbContext to an immutable scoped tenant; do not mutate its identity midway through a request. Include tenant in lookup and relationship keys, and run queries with a constrained database principal. A query filter alone is not proof of tenant isolation.

### Lab G — Open Policy Agent and Rego

OPA evaluates structured input; use a local disposable OPA 1.x CLI, pin the approved version and use `opa test . -v`. The following Rego policy treats every mandatory fact as an affirmative check. Missing facts cause refusal. Do not accept these facts from a caller's request body; an authenticated PIP must obtain them from authoritative sources. This is a candidate decision only; SQL still checks live state.

```rego
package banking.approval
import rego.v1

default allow := false
allow if {
    input.action == "approve"
    input.subject.active == true
    input.subject.can_check == true
    input.subject.tenant == input.resource.tenant
    input.subject.id != input.resource.maker
    input.resource.source in input.subject.sources
    input.resource.amount_minor > 0
    input.resource.amount_minor <= input.subject.limit_minor
    input.resource.state == "Pending"
    input.policy.frozen == false
    input.policy.version == input.required_policy_version
}
```

```rego
package banking.approval_test
import rego.v1
import data.banking.approval.allow

fixture := {
 "action":"approve",
 "subject":{"id":"checker","active":true,"can_check":true,"tenant":1,"sources":[1],"limit_minor":50000},
 "resource":{"tenant":1,"maker":"maker","source":1,"amount_minor":12500,"state":"Pending"},
 "policy":{"frozen":false,"version":7}, "required_policy_version":7
}
test_valid if { allow with input as fixture }
test_missing if { not allow with input as {} }
test_freeze if { not allow with input as fixture with input.policy.frozen as true }
test_self if { not allow with input as fixture with input.subject.id as "maker" }
test_limit if { not allow with input as fixture with input.resource.amount_minor as 50001 }
```

Save as `approval.rego` and `approval_test.rego`; execute tests and evaluate a trusted fixture with `opa eval -d approval.rego -i input.json 'data.banking.approval.allow'`. In a service deployment use authenticated transport, restricted management APIs, signed bundles, revision health checks and bounded decision logging. A false, undefined, malformed or timed-out result is never a permit. Rego does not impose a universal deny-combining algorithm; implement explicit positive requirements and deny handling. Do not add an unconditional alternate allow rule.

### Lab H — Cedar and relationship authorization

Cedar example, with a schema and entity data to be assembled using the official CLI/SDK. The decision is default deny; a satisfied forbid overrides a permit. Evaluation errors require explicit handling at the PEP: a malformed forbid must not silently enable a sensitive operation. Use schema validation and reject decisions with evaluation errors in this application.

```cedar
permit(principal is User, action == Action::"approve", resource is Payment)
when {
 principal.active && principal.canCheck &&
 principal.tenant == resource.tenant &&
 principal != resource.maker &&
 principal.sources.contains(resource.source) &&
 resource.amountMinor > 0 && resource.amountMinor <= principal.limitMinor &&
 resource.state == "Pending" && context.frozen == false &&
 context.policyVersion == context.requiredPolicyVersion
};
forbid(principal, action == Action::"approve", resource is Payment)
when { principal == resource.maker || context.frozen == true };
```

Define User attributes active/canCheck as Bool, tenant as Long, sources as Set<Long>, limitMinor as Long; Payment attributes tenant/source/amountMinor as Long, maker as User entity reference, state as String; approve action applies to User and Payment with typed context. Validate the policy with the schema, then supply both principal and maker entities. Test missing attributes, self approval, freeze, above limit, wrong action and wrong tenant. Cedar policy authoring and engine errors are separate from business denials. Do not treat the example as a substitute for live entitlement serialization.

OpenFGA example: model portfolio membership and account inheritance, scoped by tenant in the object provisioning service. Use immutable model IDs in production checks. Do not let arbitrary users write tuples. Validate tuple types, tenant ownership and relationship provenance in the provisioning transaction; use an outbox and reconciliation for propagation.

```fga
model
  schema 1.1
type user
type portfolio
  relations
    define checker: [user]
type account
  relations
    define parent: [portfolio]
    define owner: [user]
    define can_view: owner or checker from parent
    define can_check: checker from parent
```

Example tuples: `user:checker` checker `portfolio:t1-p1`; `portfolio:t1-p1` parent `account:t1-a1`; `user:maker` owner `account:t1-a1`. Check `user:checker can_check account:t1-a1` => true, and the same user against `account:t2-a1` => false absent other tuples. Object name prefixes are not themselves tenant enforcement. A compromised tuple writer can create cross-tenant grants; maintain a trusted mapping, separate stores when appropriate and validate both sides before writing. OpenFGA is relationship-oriented; combine with current SQL amount, maker-checker, instruction state and funds constraints. For recently changed relationships use supported higher-consistency checks where appropriate; test version and cache semantics. Zanzibar's external consistency design is a research reference, not a guarantee automatically inherited by every graph engine.

### Lab I — Redis authorization caching and policy revisions

For optional low-risk read policy decisions only, use a typed cache key. Do not cache financial approval permits. Read the revision from a trusted source, not a caller or an unverified Redis value. The cache can save expensive policy evaluation but not the authoritative revision check. Local L1 and remote L2 invalidation are separate responsibilities.

```csharp
using System.Security.Cryptography;
using System.Text.Json;
using StackExchange.Redis;
public sealed record DecisionInput(int Tenant, Guid Actor, string Action,
    Guid Resource, long ResourceVersion, long EntitlementVersion,
    long PolicyVersion, string AssuranceClass, string EnvironmentClass);
public static class DecisionCache
{
    public static string Key(DecisionInput input) => "authz:v1:" +
        Convert.ToHexString(SHA256.HashData(JsonSerializer.SerializeToUtf8Bytes(input)));
    public static async Task<bool?> Read(IDatabase db, DecisionInput input,
        CancellationToken ct)
    {
        var value = await db.StringGetAsync(Key(input)).WaitAsync(ct);
        return value.IsNull ? null : value.ToString() switch
        { "permit" => true, "deny" => false, _ => null };
    }
    public static async Task Write(IDatabase db, DecisionInput input, bool permit,
        CancellationToken ct)
    {
        await db.StringSetAsync(Key(input), permit ? "permit" : "deny",
            TimeSpan.FromSeconds(5)).WaitAsync(ct);
    }
}
```

Illustrative separate library; add approved StackExchange.Redis package and share ConnectionMultiplexer. Restrict key prefix and commands using Redis ACL; avoid logging raw decision data or using unique resource identifiers as metric labels. `WaitAsync` bounds caller waiting but does not cancel the already-issued Redis operation. Limit outstanding commands separately. If cache fails, bounded authoritative evaluation or refuse. If a decision depends on time, include a valid-until bound and shorten TTL accordingly; do not cache a grant past expiry. Never store Indeterminate as Permit. Serialization stability is version-scoped; change namespace when key contract changes. Revoke then increment the authoritative revision in the same transaction; invalidate old keys asynchronously. A lost revision or restored database requires quarantine/rebuild, not trusting a stale version. Demonstrate with two API nodes and a stopped Redis instance; an old cache entry must not affect approval SQL.

### Lab J — Concurrency, fault injection and reconciliation

Use administrator-only SQL fixture inspection. For each independent case reset the disposable DB or use new stable IDs and appropriate opening funds. Check current fixture grant (50000 minor units; source 1 only). Maker and checker both have checker flag, so self-approval test proves dynamic SoD independently of role.

```sql
USE AuthorizationDecisionLab;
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

### Lab K — Pure policy rules, tests and performance baseline

A portable C# model provides a test oracle for candidate approval. SQL remains the final guard. Use a separate class library and reference it from xUnit and BenchmarkDotNet projects. Do not mistake an in-memory benchmark for distributed authorization latency.

```csharp
public sealed record ApprovalFacts(int Tenant, Guid Actor, bool Active, bool CanCheck,
    long Limit, IReadOnlySet<int> Sources, long EntitlementRevision);
public sealed record Instruction(int Tenant, Guid Maker, int Source, long Amount,
    bool Pending, long Revision);
public static class ApprovalRule
{
    public static bool Permit(ApprovalFacts? a, Instruction? p, bool frozen,
        long policyVersion, long requiredVersion, long expectedRevision) =>
        a is not null && p is not null && !frozen && policyVersion == requiredVersion &&
        a.Active && a.CanCheck && a.Tenant == p.Tenant && a.Actor != p.Maker &&
        a.Sources.Contains(p.Source) && p.Pending && p.Revision == expectedRevision &&
        p.Amount > 0 && p.Amount <= a.Limit;
}
```

```csharp
using Xunit;
public class ApprovalRuleTests
{
    private static readonly Guid Maker = Guid.Parse("11111111-1111-1111-1111-111111111111");
    private static readonly Guid Checker = Guid.Parse("22222222-2222-2222-2222-222222222222");
    private static ApprovalFacts Facts => new(1,Checker,true,true,50000,new HashSet<int>{1},1);
    private static Instruction Payment => new(1,Maker,1,12500,true,1);
    [Theory]
    [InlineData(1,12500,true)]
    [InlineData(2,12500,false)]
    [InlineData(1,50001,false)]
    [InlineData(1,0,false)]
    public void ScopeAndLimit(int tenant,long amount,bool expected) =>
        Assert.Equal(expected, ApprovalRule.Permit(Facts,Payment with {Tenant=tenant,Amount=amount},false,7,7,1));
    [Fact] public void SelfApprovalDenied() => Assert.False(ApprovalRule.Permit(Facts with {Actor=Maker},Payment,false,7,7,1));
    [Fact] public void FreezeDenied() => Assert.False(ApprovalRule.Permit(Facts,Payment,true,7,7,1));
    [Fact] public void StaleRevisionDenied() => Assert.False(ApprovalRule.Permit(Facts,Payment,false,7,7,2));
    [Fact] public void RevocationDenied() => Assert.False(ApprovalRule.Permit(Facts with {Active=false},Payment,false,7,7,1));
}
```

The pure candidate oracle intentionally omits funds and risk evidence; add tests for those in the transactional layer. For mutation testing negate each conjunct and ensure a negative case fails. Run differential tests comparing Rego, Cedar and C# for the same agreed candidate input domain, with explicit exceptions for revision and engine error semantics. Add generated cases near limits, invalid attributes and arbitrary role/relationship combinations. For architecture tests inspect dependency references: Domain must not reference ASP.NET, SQL client, EF or Redis; Infrastructure owns PDP clients. Inspect endpoint metadata, ensure no unexpected AllowAnonymous, and require resource authorization on all object operations. The single-project API in Lab C must be split to establish these architectural boundaries.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<PolicyBench>();
[MemoryDiagnoser]
public class PolicyBench
{
    private readonly Guid maker=Guid.NewGuid();
    private readonly Guid checker=Guid.NewGuid();
    private ApprovalFacts facts=null!;
    private Instruction payment=null!;
    [GlobalSetup] public void Setup()
    {
        facts=new(1,checker,true,true,50000,new HashSet<int>{1,2,3},7);
        payment=new(1,maker,1,12500,true,1);
    }
    [Benchmark] public bool Permit() => ApprovalRule.Permit(facts,payment,false,7,7,1);
    [Benchmark] public bool Deny() => ApprovalRule.Permit(facts,payment,true,7,7,1);
}
```

Record release build, CPU, runtime, allocated bytes, policy size and observed p50/p95/p99 for the separate network benchmark. Compare identical security semantics, not a bypass. Use bounded open-loop arrival rates with approved short-lived test credentials, mixed tenants and authorized/denied fixtures. Measure goodput, SQL lock waits, PDP queue age, cache hit rate, revocation lag and safe error classification. No measured results are supplied.

### Lab L — Distributed policy integration and recovery

Build on the Phase 03 capstone using a versioned policy envelope: internal actor, tenant, action, resource ID and revision, policy version, entitlement revision, evidence reference, decision expiry and mandatory obligations. Authenticate service identity and verify provenance. Persist immutable risk and authorization evidence with the financial transition; a broker message carrying `approved=true` is not authority. Service Bus sender/receiver principals have distinct roles; Kafka ACLs separate topics and consumer groups. Consumers validate event type, schema, tenant, identity and producer trust, then commit inbox and authorized effect atomically. A worker may recover an already accepted obligation without impersonating the original human, but must use a dedicated scoped service role and fenced workflow transition. A new approval is not an already accepted obligation.

Chaos exercises: stop the PDP, delay an invalidation, revoke a checker while a cached candidate permit exists, stop Redis, block the SQL primary, attempt old policy bundle deployment in a test environment, restore an older database to an isolated target. Verify no new unauthorized financial effect, independent audit survives exporter loss, and recover accepted instructions without expanding authority. Before regional promotion verify external fencing, entitlement revocation history and non-regressing recovery epoch. Do not simply restore an old allow-list and resume writes. These are integration specifications, not deployed infrastructure in the core lab.

## 06 — Enterprise banking scenarios

| Scenario | Required authorization boundary | Recovery and evidence |
|---|---|---|
| Retail payment | Customer ownership, current membership, exact beneficiary, transaction consent | Original receipt; no new ID on timeout |
| Corporate payment | Organization relationship, portfolio scope, amount tier, independent checker | Approval history and exact postings |
| High-value payment | Multiple distinct approvers, each current, approved aggregate limits | Persist approval set and final execution guard |
| Delegated treasury | Time-limited grant, nontransitive delegation, currency scope | Revocation and expiry history |
| Customer support | Scoped case access, masked fields, no posting rights | Case ID and access audit |
| Fraud investigation | Read only approved cases and necessary data | Separate investigator and settlement authority |
| Reporting export | Tenant-scoped rows, approved fields and download entitlement | Expiring artifact and export audit |
| Settlement worker | Dedicated workload principal, verified provider outcome and fence | Durable workflow evidence and receipt |
| Regional recovery | Independent recovery role, verified authority, current entitlement history | Recovery journal and reconciliation |
| Emergency access | Expiring scoped admin privilege, independent monitoring | Never bypass financial invariants |

For corporate dual approvals above S$50,000, do not model two approvers as a counter increment alone. Store unique actor identities, instruction revision and assurance evidence; verify distinct eligible actors and threshold at the same authoritative execution point. Changing beneficiary or amount invalidates the approval set. For daily spend control, determine business date using approved market calendar, lock a usage row, check remaining budget and update with the posting. For transfers across shards, retain owner-specific checks at each effect and coordinate obligations through the durable Saga; never assume a remote approval result protects a different resource owner. For financial correctness, check the exact expected debit/credit, currency and provider reference, not only zero-sum totals. Refunds are new authorized operations, not deletions of audit history.

## 07 — Performance, security and operations

### Worked calculations (illustrative, not benchmark measurements)

| Case | Calculation | Engineering consequence |
|---|---|---|
| PDP arrival | 2,000 requests/s × 3 checks = 6,000 checks/s | Batch only if semantics identical |
| Occupancy | 6,000/s × 8 ms = 48 concurrent calls | Size bounded concurrency |
| Headroom | 48 / 0.7 = 69 permits rounded up | Validate tail latency |
| Serial latency | 4 × 8 ms = 32 ms | Co-locate or batch independent checks |
| Parallel latency | max(8,12,5) = 12 ms ideal | Include join overhead |
| Cache origin | 6,000 × (1-0.9) = 600 eval/s | Revision checks may still be 6,000/s |
| Cache outage | 6,000 / 600 = 10× evaluation load | Protect authoritative capacity |
| Revocation exposure | 5 s × 20 reads/s = 100 potentially stale reads | No cached financial permits |
| Cache key memory | 1M × 250 B = 250 MB raw | Account for Redis overhead |
| Audit volume | 2,000/s × 400 B × 86400 = 69.12 GB/day | Protect and retain appropriately |
| Audit retention | 69.12 × 30 = 2,073.6 GB raw | Independent immutable archive |
| Role explosion | 10 regions × 20 portfolios × 5 roles = 1,000 role combinations | Prefer scoped attributes |
| Tuple count | 50k users × 8 memberships = 400k direct tuples | Include relationship indexes |
| Graph expansion | fan-out 4, depth 5: 1+4+16+64+256+1024=1365 nodes worst tree | Bound graph complexity |
| Serial lock limit | 10 ms actor lock ⇒ at most 100 approvals/s for one actor | Avoid unnecessary shared exclusive locks |
| Daily approval budget | 100000 - 85000 = 15000 minor units left | Check within transaction |
| Retry amplification | 2 attempts at each of 3 layers = 8 worst-case attempts (2^3) | One retry owner |
| Bundle propagation | 500 nodes × 2 MB = 1 GB total | Stage rollout, verify versions |
| Regional recovery | 60+120+180+240 = 600 s sequential | Include entitlement verification in RTO |
| False denial | 50 / 100000 = 0.05% | Investigate without relaxing security |
| Alert burn | 0.5% errors / 0.1% budget = 5× | Separate availability from integrity |
| Cache invalidation backlog | 12000 / (500-300) = 60 s | Ensure authoritative guard remains correct |
| Connection budget | 8 nodes × 32 max connections = 256 | Compare SQL capacity |
| Policy version overlap | 4 h × 200 nodes = 800 node-hours | Bound compatibility window |

### Security telemetry contract

Emit bounded counters `authz_decisions_total` by action family, outcome and reason category, histogram `authz_duration_seconds` by engine, gauge policy age/version mismatch count, grant queue age and review backlog. Do not label metrics with actor IDs, tokens, account IDs, policy input payloads or payment IDs. Trace external PDP latency and SQL checks, with sanitized event categories. Audit accepted sensitive actions durably with actor, tenant, resource reference, policy and entitlement revision, decision reason, event time and independent evidence custody. Denied attempts use a separate protected security log; successful audit inside rolled-back transaction must not be mistaken for denied-attempt audit. Access to audit is itself authorized and monitored. Do not log raw JWTs or secrets. Alert immediately on proven cross-tenant disclosure or invalid posting; these are integrity incidents, not ordinary SLO errors. Alert on sustained unavailable PDP, stale policy bundles, revocation lag and unexplained deny spikes. Verify independently when telemetry is missing.

```promql
sum by (action, outcome) (rate(authz_decisions_total[5m]))
histogram_quantile(0.99, sum by (le, engine) (rate(authz_duration_seconds_bucket[5m])))
```

Metric names are proposed contract names; instrument and verify the actual exporter naming. SQL Query Store and DMVs can isolate policy lock contention; measure read scope indexes, predicate plans, transaction duration and deadlock graph. Monitor audit exporter availability independently of the financial transaction.

### Operational runbooks

| Signal | Containment | Verification before reopening |
|---|---|---|
| Unexpected permit | Disable affected action, preserve audit and policy artifacts | Reproduce with exact policy/input versions; reconcile affected effects |
| Cross-tenant read | Stop affected route/export; contain artifacts | Verify row/field filters and assess exposure |
| Revocation backlog | Suspend sensitive actions relying on stale facts | Compare authoritative revisions and invalidate caches |
| PDP outage | Refuse sensitive operations, reserve receipt capacity | Validate known policy and schema; gradually restore |
| Bad policy rollout | Stop rollout, use approved compatible version with higher deployment epoch | Differential tests and audit |
| Redis outage | Bound origin fallback | Verify no cached financial authority |
| Privilege escalation alert | Revoke unauthorized grants and isolate admin credentials | Review grant journal and dependent effects |
| Maker-checker violation | Freeze posting, preserve exact evidence | Verify stable human identity mapping and approval history |
| Regional restore | Keep writer disabled | Verify revocation history and exclusive authority |
| Audit pipeline loss | Preserve durable local evidence; fail closed if required evidence unavailable | Recover backlog and check completeness |
| Entitlement lock contention | Shed optional reads; investigate lock order | Verify transaction invariants and latency |
| Emergency grant expiry | Remove rights and active sessions | Independent review and signed closeout |

## 08 — Best practices and anti-patterns

| Anti-pattern | Corrective decision |
|---|---|
| Authenticate and assume all resources accessible | Separate resource authorization |
| Trust request tenant header | Resolve business membership independently |
| Use email as stable actor ID | Trusted issuer and stable subject |
| Use role name as tenant | Scope roles explicitly |
| Treat token scope as object permission | Check object ownership and grant |
| Treat app-only token as human checker | Separate authentication policies |
| Allow maker to approve own instruction | Dynamic SoD using internal actor |
| Check amount in UI only | Transactional amount guard |
| Use Redis for strict financial limits | Durable usage counter |
| Cache positive approval decisions | Recheck live facts at commit |
| Trust stale policy bundle | Verified version floor |
| Fail open when PDP times out | Refuse sensitive operations |
| Use absent deny as allow | Require explicit positive proof |
| Combine handlers without defined semantics | Separate mandatory requirements |
| Grant schema-wide execute | Narrow procedure roles |
| Use db_owner for runtime | Separate deployment and app principals |
| Trust SESSION_CONTEXT from arbitrary SQL | Controlled connection or principal policy |
| Treat EF filter as hard boundary | Database enforcement and tests |
| Serialize complete entity | Project allowed DTO fields |
| Filter inaccessible items after pagination | Apply scope in storage |
| Bulk authorize first item only | Authorize each item |
| Write arbitrary graph tuples | Govern relationship provisioning |
| Assume graph token serializes SQL | Authoritative transactional guard |
| Ignore Cedar evaluation errors | Reject invalid decision |
| Accept untrusted Rego input facts | Trusted PIP and validation |
| Roll back policy version number | Higher deployment epoch |
| Restore old entitlements blindly | Recover revocation history |
| Reuse request ID with changed payload | Immutable binding |
| Delete approved posting on refund | New authorized compensation |
| Audit only via sampled traces | Durable independent evidence |
| Log tokens and sensitive input | Sanitized categories |
| Allow permanent emergency privilege | Scoped expiry and review |
| Use static checker role as full authority | Current portfolio and limit |
| Treat denied retry as original rollback | Verify original receipt |
| Use unbounded PDP retries | Deadline and retry budget |
| Give broker consumer arbitrary SQL writes | Narrow workload procedure role |
| Accept event flag as authorization | Verify provenance and local policy |
| Ignore grant expiration during execution | Check at defined serialization point |
| Treat all risk scores as absolute guarantees | Version-bound evidence and review |
| Claim tested security from design alone | Require independent verification |

## 09 — Testing and validation

All tests below are proposed, not observed results. Run in isolated systems with written scope, synthetic data and bounded load. Record fixture ID, policy version, entitlement revision, expected decision, actual decision and financial evidence. Use test-only authentication replacement only in isolated WebApplicationFactory hosts; real JWT integration requires configured test issuer. Negative testing must assert zero unauthorized side effects, not merely HTTP status.

| ID | Category | Proposed verification |
|---|---|---|
| V01 | Identity and API | Missing token returns 401 |
| V02 | Identity and API | Wrong issuer refused |
| V03 | Identity and API | Wrong audience refused |
| V04 | Identity and API | Expired token refused |
| V05 | Identity and API | Missing delegated scope refused |
| V06 | Identity and API | App-only token cannot approve |
| V07 | Identity and API | External alias maps to same internal actor |
| V08 | Identity and API | Unprovisioned actor denied |
| V09 | Tenant and object | Cross-tenant direct lookup hidden |
| V10 | Tenant and object | Cross-tenant source creation denied |
| V11 | Tenant and object | Cross-tenant destination rejected |
| V12 | Tenant and object | Wrong portfolio checker denied |
| V13 | Tenant and object | Owner read allowed |
| V14 | Tenant and object | Non-owner read hidden |
| V15 | Tenant and object | List count excludes foreign rows |
| V16 | Tenant and object | Field projection omits restricted data |
| V17 | Financial guards | Valid checker within limit posts once |
| V18 | Financial guards | Self approval denied despite checker role |
| V19 | Financial guards | Amount equal to limit accepted |
| V20 | Financial guards | Amount one unit above limit denied |
| V21 | Financial guards | Missing scope denied |
| V22 | Financial guards | Old rowversion refused |
| V23 | Financial guards | Insufficient funds refused |
| V24 | Financial guards | Frozen policy refuses approval |
| V25 | Concurrency | Duplicate same checker yields one effect |
| V26 | Concurrency | Two different checkers race yields one approval |
| V27 | Concurrency | Two competing debits preserve nonnegative funds |
| V28 | Concurrency | Revocation commits first then approve denied |
| V29 | Concurrency | Approval commits first then revocation allowed |
| V30 | Concurrency | Scope deletion serialized with approval |
| V31 | Concurrency | Limit reduction serialized with approval |
| V32 | Concurrency | Freeze serialized with posting |
| V33 | Database and ORM | Runtime direct DML denied |
| V34 | Database and ORM | Runtime cannot manage grants |
| V35 | Database and ORM | RLS tenant one sees only own statement |
| V36 | Database and ORM | RLS tenant two sees only own statement |
| V37 | Database and ORM | Base table risk note unavailable |
| V38 | Database and ORM | EF tenant filter remains active |
| V39 | Database and ORM | Pooled connections never carry foreign context |
| V40 | Database and ORM | Composite FK rejects cross-tenant relation |
| V41 | Policy engines | OPA missing attribute denied |
| V42 | Policy engines | OPA freeze denied |
| V43 | Policy engines | OPA self approval denied |
| V44 | Policy engines | Cedar forbid overrides permit |
| V45 | Policy engines | Cedar evaluation error refused |
| V46 | Policy engines | OpenFGA scoped relationship permits |
| V47 | Policy engines | OpenFGA unrelated account denied |
| V48 | Policy engines | Cross-engine agreed fixture differential test |
| V49 | Distributed and cache | Stale cached allow cannot post |
| V50 | Distributed and cache | Redis failure bounded fallback |
| V51 | Distributed and cache | PDP timeout no permit |
| V52 | Distributed and cache | Malformed decision rejected |
| V53 | Distributed and cache | Old bundle rejected |
| V54 | Distributed and cache | Lost response resolved with original identity |
| V55 | Distributed and cache | Duplicate outbox consumer effect suppressed |
| V56 | Distributed and cache | Restored old entitlement state blocks promotion |
| V57 | Audit and recovery | Rollback leaves no financial postings |
| V58 | Audit and recovery | Exact posting reconciliation detects wrong direction |
| V59 | Audit and recovery | Approval audit includes revisions |
| V60 | Audit and recovery | Denied attempt audit sanitized |
| V61 | Audit and recovery | Telemetry outage does not invent authorization |
| V62 | Audit and recovery | Emergency grant expiry removes rights |
| V63 | Audit and recovery | Regional stale owner rejected |
| V64 | Audit and recovery | Independent accepted manifest detects missing history |
| V65 | Architecture and operations | No production fake authentication handler |
| V66 | Architecture and operations | No unexpected anonymous mutation endpoint |
| V67 | Architecture and operations | Domain has no infrastructure dependency |
| V68 | Architecture and operations | IgnoreQueryFilters restricted by analyzer |
| V69 | Architecture and operations | PDP management endpoint inaccessible to runtime |
| V70 | Architecture and operations | Metric dimensions bounded |
| V71 | Architecture and operations | Load test preserves protected payment capacity |
| V72 | Architecture and operations | Benchmark reports actual measured results only |

Tests V01–V72 cover core and extension contracts; external engine, broker, recovery, field-export and full identity mapping tests require their own configured harnesses. For each fault, define abort criteria, restoration and reconciliation. Do not run uncontrolled traffic against production. Use approved disposable Testcontainers SQL/Redis fixtures, actual SQL transactions and separate real issuer integration tests.

## 10 — Production readiness checklist

### Identity and access

- [ ] Approved issuer and audience. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Stable actor mapping. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Business tenant provisioning. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Human and workload separation. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Current entitlement checks. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Explicit deny defaults. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Resource-level policy. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Field-level projections. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Bulk/list/export authorization. Evidence: test or approved control artifact; owner assigned before release.
- [ ] No uncontrolled anonymous endpoints. Evidence: test or approved control artifact; owner assigned before release.

### Financial integrity

- [ ] Maker-checker independence. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Immutable intent revision. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Per-transaction amount limits. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Daily aggregate limit design. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Currency and business date policy. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Atomic funds guard. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Single-use assurance evidence integration. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Current risk evidence integration. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Exact postings reconciliation. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Durable receipt recovery. Evidence: test or approved control artifact; owner assigned before release.

### Storage

- [ ] Composite tenant keys. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Narrow procedure grants. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Separate administration role. Evidence: test or approved control artifact; owner assigned before release.
- [ ] RLS policy and tests where selected. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Safe EF filters. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Pool reset verification. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Restricted direct DML. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Protected audit custody. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Grant history retention. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Verified backup restoration. Evidence: test or approved control artifact; owner assigned before release.

### Distributed policy

- [ ] PDP input provenance. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Explicit decision combining. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Versioned policy artifacts. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Bundle signature verification. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Policy version floor. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Bounded evaluation timeout. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Revocation propagation. Evidence: test or approved control artifact; owner assigned before release.
- [ ] No cached financial permits. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Redis ACL and TLS. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Broker workload grants. Evidence: test or approved control artifact; owner assigned before release.

### Operations and assurance

- [ ] JIT activation. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Emergency access review. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Independent admin approvals. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Entitlement expiration. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Periodic access reviews. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Security telemetry redaction. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Bounded metric cardinality. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Integrity alerting. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Documented incident response. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Regional fencing and recovery history. Evidence: test or approved control artifact; owner assigned before release.

### Release gates

- [ ] Real issuer integration tests. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Real SQL concurrency tests. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Policy-engine negative tests. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Architecture dependency tests. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Cross-tenant verification. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Rollback and unknown outcome tests. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Fault injection evidence. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Measured performance baseline. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Approved residual risk. Evidence: test or approved control artifact; owner assigned before release.
- [ ] Independent release approval. Evidence: test or approved control artifact; owner assigned before release.

## 11 — Architecture Decision Record — ADR-SEC-003

**Status:** Proposed. **Context:** Banking cells need tenant isolation, granular entitlements, independently authorized financial approval, distributed policy governance and revocation without making the ledger dependent on stale caches. **Decision:** Use scoped RBAC for candidate rights, ABAC for resource/amount/context constraints and selective ReBAC for complex relationships. Centralize policy administration and versioning, use native ASP.NET resource policies or supported PDP where justified, and keep final financial authorization in the local SQL transaction. SQL locks current grants, policy version and instruction state before committing effects. Deny missing or indeterminate decisions. Use Redis only for bounded derived authorization acceleration, not financial authority. Separate privilege issuance, runtime enforcement, recovery and audit. Adopt governed JIT privileges and emergency access with explicit expiry and review.

**Alternatives rejected:** role-only authorization (insufficient scope), centralized PDP as sole transaction authority (race with mutable state), arbitrary client-supplied tenant claims (trust violation), Redis as strict grant authority (loss/staleness), immediate microservice separation of ledger and approval (unnecessary distributed invariant), custom graph engine without proven need (operational and correctness cost).

**Consequences:** duplicate guard logic needs contract/differential tests; SQL locks impose latency and contention; policy version governance adds operational work; strict revocation may reduce availability. Benefits include explicit serialization, measurable control evidence, safe recovery and independently auditable financial authorization. **Acceptance:** all applicable checklist items and invariant tests pass; production identity mapping, proof issuance, risk gate, audit retention, policy deployment and regional authority are verified. **Review triggers:** new tenancy model, changed approval policy, new partner federation, new PDP, regional migration, incident, regulatory change or measured contention. **Owner:** designated security architect and payment domain owner; risk sign-off independent of implementer.

Reusable ADR template: ID / status / date / context / assets and threats / options / decision / consistency and revocation contract / consequences / test evidence / rollout and rollback / accountable owner / review triggers.

## 12 — Official technical references

Selected Microsoft ASP.NET resource/policy authorization, OPA, Cedar, OpenFGA and Entra PIM documentation checked during authoring. Additional links below are reading references; not all were individually verified. Pin applicable versions and verify product capabilities and licensing before deployment.

1. [ASP.NET Core resource authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
2. [ASP.NET Core policy authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/policies?view=aspnetcore-10.0)
3. [ASP.NET secure data](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/secure-data?view=aspnetcore-10.0)
4. [ASP.NET claims authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/claims?view=aspnetcore-10.0)
5. [ASP.NET role authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/roles?view=aspnetcore-10.0)
6. [JWT bearer configuration](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
7. [EF Core query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
8. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
9. [EF Core multi-tenancy](https://learn.microsoft.com/en-us/ef/core/miscellaneous/multitenancy)
10. [SQL Server RLS](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security)
11. [SQL security permissions](https://learn.microsoft.com/en-us/sql/relational-databases/security/permissions-database-engine)
12. [SQL SESSION_CONTEXT](https://learn.microsoft.com/en-us/sql/t-sql/functions/session-context-transact-sql)
13. [SQL transaction locking](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
14. [SQL database roles](https://learn.microsoft.com/en-us/sql/relational-databases/security/authentication-access/database-level-roles)
15. [SQL Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
16. [Entra app roles](https://learn.microsoft.com/en-us/entra/identity-platform/howto-add-app-roles-in-apps)
17. [Entra access token claims](https://learn.microsoft.com/en-us/entra/identity-platform/access-token-claims-reference)
18. [Entra permissions and consent](https://learn.microsoft.com/en-us/entra/identity-platform/permissions-consent-overview)
19. [Entra PIM](https://learn.microsoft.com/en-us/entra/id-governance/privileged-identity-management/pim-configure)
20. [Entra least privileged roles](https://learn.microsoft.com/en-us/entra/identity/role-based-access-control/delegate-by-task)
21. [Entra emergency access](https://learn.microsoft.com/en-us/entra/identity/role-based-access-control/security-emergency-access)
22. [Entra access reviews](https://learn.microsoft.com/en-us/entra/id-governance/access-reviews-overview)
23. [Managed identities](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
24. [Azure Service Bus authentication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-authentication-and-authorization)
25. [Azure architecture multitenancy](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/overview)
26. [Azure Zero Trust](https://learn.microsoft.com/en-us/security/zero-trust/)
27. [OPA policy language](https://www.openpolicyagent.org/docs/policy-language)
28. [OPA default keyword](https://www.openpolicyagent.org/docs/policy-reference/keywords/default)
29. [OPA policy testing](https://www.openpolicyagent.org/docs/policy-testing)
30. [OPA bundles](https://www.openpolicyagent.org/docs/management-bundles)
31. [OPA decision logs](https://www.openpolicyagent.org/docs/management-decision-logs)
32. [Cedar authorization](https://docs.cedarpolicy.com/auth/authorization.html)
33. [Cedar security](https://docs.cedarpolicy.com/other/security.html)
34. [Cedar policy examples](https://docs.cedarpolicy.com/policies/policy-examples.html)
35. [OpenFGA project](https://openfga.dev/project)
36. [OpenFGA documentation](https://openfga.dev/docs)
37. [OpenFGA consistency](https://openfga.dev/docs/interacting/consistency)
38. [Zanzibar paper](https://research.google/pubs/zanzibar-googles-consistent-global-authorization-system/)
39. [NIST ABAC](https://csrc.nist.gov/pubs/sp/800/162/upd2/final)
40. [NIST Zero Trust](https://csrc.nist.gov/pubs/sp/800/207/final)
41. [NIST security controls](https://csrc.nist.gov/pubs/sp/800/53/r5/upd1/final)
42. [OWASP authorization](https://cheatsheetseries.owasp.org/cheatsheets/Authorization_Cheat_Sheet.html)
43. [OWASP multi-tenant security](https://cheatsheetseries.owasp.org/cheatsheets/Multi_Tenant_Security_Cheat_Sheet.html)
44. [OWASP transaction authorization](https://cheatsheetseries.owasp.org/cheatsheets/Transaction_Authorization_Cheat_Sheet.html)
45. [OWASP API Security](https://owasp.org/API-Security/)
46. [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
47. [Redis ACL](https://redis.io/docs/latest/operate/oss_and_stack/management/security/acl/)
48. [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
49. [StackExchange.Redis](https://stackexchange.github.io/StackExchange.Redis/)
50. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
51. [BenchmarkDotNet](https://benchmarkdotnet.org/)
52. [Testcontainers .NET](https://dotnet.testcontainers.org/)
53. [xUnit](https://xunit.net/)
54. [k6](https://grafana.com/docs/k6/latest/)
55. [Kafka security](https://kafka.apache.org/documentation/#security)
56. [RFC 9110](https://www.rfc-editor.org/rfc/rfc9110)
57. [RFC 6749](https://www.rfc-editor.org/rfc/rfc6749)
58. [RFC 9700 OAuth security BCP](https://www.rfc-editor.org/rfc/rfc9700)

### Validation status and continuation

This Markdown was structurally inspected; examples are authored teaching code, not executed or certified. The environment lacks .NET SDK, Docker and sqlcmd. OPA/Cedar/OpenFGA, RLS, Redis, Mermaid rendering, cloud identity and benchmark execution are not verified. Core API uses fixed tenant and fixture actor mapping; step-up proof integration, fully historical entitlements, distributed policy deployment, risk decisions, aggregate limits, independent regional fencing and actual external settlement remain extensions. Phase 04 Guide 03 completes authoring of 3/15 security guides; next: Guide 04 OAuth 2.0 & OpenID Connect.
