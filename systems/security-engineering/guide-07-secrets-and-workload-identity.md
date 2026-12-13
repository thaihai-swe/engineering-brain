# Guide 07 — Enterprise Secrets & Workload Identity Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook | ADR-SEC-007 | 2026-12-12**

Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 compatibility 160, Azure SQL, Redis, Azure Service Bus. Examples use synthetic banking data and isolated authorized environments. The local core is a workload-fencing experiment; cloud integration snippets require provisioned resources and approved identities. No runtime, cloud deployment or benchmark results are claimed. Package versions must be resolved to compatible supported releases and locked before execution.

## 01 — Core principles and mental models

### 1.1 The security boundary

A secret is confidential authentication or cryptographic material, not every configuration value. A client ID, tenant ID, vault URI and key identifier normally identify resources rather than grant access. An access token, refresh token, private key, database password, signing secret, recovery code, SAS token and session cookie can confer authority and must be protected. A certificate's public portion is not a secret; its private key is. Hashing a random token may support verification but cannot make a recoverable outbound credential usable. Never treat Base64 as encryption.

Secretless architecture means the application does not manage long-lived shared credentials. It still relies on sensitive short-lived tokens or private keys, an issuer, a bootstrap trust relationship and resource authorization. A compromised workload can use its legitimately available authority even without stealing a static password. Reduce both lifetime and scope; isolate processes, protect token endpoints, and constrain network egress.

| Property | Question | Banking implication |
|---|---|---|
| Identity | Which workload is calling? | Payment API differs from settlement relay |
| Authentication | How is that identity proven? | Managed token or mutually authenticated certificate |
| Authorization | What is it allowed to do? | Relay can publish, not debit accounts |
| Credential | What evidence confers access? | Short-lived audience-bound access token |
| Lifecycle | When does evidence stop working? | Expiry, revocation, connection termination |
| Authority | What business state is current? | SQL checks current ownership epoch |
| Evidence | How can the action be investigated? | Durable actor and receipt, not raw token |

### 1.2 Classification and inventory

| Class | Examples | Handling | Owner |
|---|---|---|---|
| Public metadata | Client ID, issuer, public CA bundle | Integrity-controlled configuration | Platform |
| Internal configuration | Private endpoint names, routing | Restricted read, change control | Service owner |
| Runtime credential | Access token, leased database password | Memory only when practical, short lifetime | Workload owner |
| Long-lived secret | Legacy provider API key | Vault, versioning, audited rotation | Integration owner |
| High-impact key | Financial signing private key, KEK | Non-exportable custody where supported | Cryptography team |
| Recovery authority | Break-glass credential, unseal material | Independent custody, quorum procedures | Security operations |

Inventory metadata: immutable credential identifier (not value), owner, workload, issuer, audience, privileges, environment, regions, target resource, creation time, expiry, current version, dependencies, rotation method, emergency revocation method, last verified recovery, evidence reference. Treat inventory as restricted metadata because it reveals infrastructure topology. Do not export actual secret values to an inventory spreadsheet.

Secret sprawl comes from copied configuration, build artifacts, developer machines, old releases, tickets, backup exports, crash dumps and unmanaged integrations. Scan authorized repositories and artifact stores with approved secret scanners; alert on matches without printing values. A finding is an exposure candidate, not proof of exploitation. Revoke or rotate before repository history cleanup; old clones, mirrors and logs can survive cleanup. Assign owner, impact, containment status and closure evidence.

### 1.3 Secret zero and trust bootstrap

Every identity system needs a root of trust. Moving a password to a vault without addressing vault authentication moves the problem. Managed identity binds an Azure workload to an identity supplied by the hosting platform. OIDC federation trusts an issuer and a restricted subject/audience, allowing exchange of a short-lived assertion. SPIRE attests nodes and workloads before issuing identity documents. Vault auto-unseal delegates protection to a trusted KMS/HSM; recovery material and operator authority still require protection. Bootstrap is a privileged lifecycle, not a magic exemption from authentication.

### 1.4 Security invariants

1. No long-lived production credentials in source, images, manifests, build logs or application settings committed to source.
2. Separate deployment, runtime, security administration, rotation and reconciliation principals.
3. Validate identity, audience and resource permissions; never infer business tenant from directory tenant alone.
4. Use narrowly scoped credentials per environment and workload; never share an unrestricted identity across cells.
5. Rotation creates new work under the new generation; old connections are accounted for explicitly.
6. Credential expiry or revocation does not prove existing sessions or in-flight operations stopped.
7. Financial writes require current resource ownership, stable operation identity and atomic postings.
8. Unknown outcomes are resolved through original receipts, not a second payment.
9. Secret retrieval failure never downgrades to anonymous access or a development identity.
10. Protect secret values from logs, traces, exceptions, metrics and diagnostics.
11. Recovery must restore identity and cryptographic dependencies as well as data; epochs cannot regress.
12. Privilege removal, emergency access and credential retirement require independently verified evidence.

Related foundations: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Identity](guide-02-identity-and-authentication.md), [Authorization](guide-03-authorization-and-access-control.md), [OAuth/OIDC](guide-04-oauth2-and-openid-connect.md), [Web/API protection](guide-05-api-and-web-application-security.md), [Cryptography](guide-06-cryptography-and-key-management.md), [Distributed capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Regional recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md).

## 02 — Architecture and internal mechanisms

### 2.1 Target banking identity topology

```mermaid
flowchart TD
    Dev[Developer or CI identity] -->|OIDC exchange| Entra[Microsoft Entra ID]
    Dev -->|Scoped deployment role| Deploy[Deployment control plane]
    Deploy --> Api[Payment API identity]
    Deploy --> Relay[Outbox relay identity]
    Deploy --> Recon[Reconciliation identity]
    Api -->|Resource token| Entra
    Relay -->|Resource token| Entra
    Recon -->|Resource token| Entra
    Api -->|Execute payment procedures| SQL[(Authoritative SQL)]
    Api -->|Derived cache only| Redis[(Redis)]
    Relay -->|Scoped send| Bus[Service Bus]
    Relay -->|Read and mark outbox| SQL
    Recon -->|Read evidence| SQL
    Api -->|Legacy secret retrieval only| Vault[Key Vault or Vault]
    Sec[Independent security operators] --> Vault
    Sec --> Gate[Rotation and recovery authority]
    Gate --> SQL
```

Control plane rights to attach identities, edit federation, modify pod specs or deploy code can become indirect data-plane access. Protect these rights as carefully as direct secret retrieval. A user who can deploy arbitrary code under a powerful runtime identity can exercise that identity. Separate build from deployment, use reviewed artifacts, scoped deployment targets, independent approval and admission policy. Identity assignment is a security-sensitive change, not ordinary metadata.

### 2.2 Lifecycle and static versus dynamic secrets

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Provisioned: approved scope
    Provisioned --> Verified: test candidate
    Verified --> Active: guarded activation
    Active --> Draining: replacement active
    Draining --> Revoked: old work accounted for
    Active --> Contained: compromise
    Draining --> Contained: compromise
    Contained --> Revoked: emergency isolation
    Revoked --> Retired: verify target and sessions
    Retired --> [*]
```

A static credential is reused until replaced. A versioned static secret stored in Key Vault does not automatically change the corresponding password at the resource. A rotation controller must coordinate the target, vault version and consumers. Two independent accounts or dual keys allow overlap; a resource with only one password may require a maintenance window or a more complex coordinated change. Dynamic credentials are generated on demand with lease metadata, often as separate database accounts. Lease renewal extends permitted lifetime only within policy; maximum TTL can force replacement. A renewable lease is not an unlimited credential. Revocation is a control operation that may fail if the target is unreachable. Verify at the target and track overdue revocations.

OAuth access tokens are not necessarily Vault leases: they may be self-contained and valid until expiry unless the resource implements revocation or continuous evaluation. Client credential token acquisition typically obtains a new access token rather than using a user refresh token. Never apply human session renewal assumptions to workload identities.

### 2.3 Rotation protocol and failure windows

```mermaid
sequenceDiagram
    participant R as Rotation controller
    participant T as Target resource
    participant V as Secret authority
    participant A as Application fleet
    participant G as Financial write gate
    R->>T: Provision candidate credential or principal
    R->>V: Store candidate version if needed
    R->>T: Verify least privilege and connectivity
    R->>A: Prepare candidate generation
    R->>G: Advance authoritative epoch and activate candidate
    R->>A: Route new work to candidate
    A->>A: Drain obsolete sessions and pools
    R->>T: Revoke obsolete credential and terminate sessions as needed
    R->>V: Retire obsolete secret version
    R->>G: Record verification and reconcile
```

Activation and target change are not one atomic cross-service transaction. Persist a rotation ID, expected current generation, candidate identity/version, stage, attempt, lease/fence, timestamps and sanitized evidence. Retry each stage with the same identity; inspect target state before repeating ambiguous provisioning. If activation commits but acknowledgment is lost, read the authoritative gate; do not blindly activate a third generation. Rollback before activation is deletion of the unused candidate after verification; after activation use a new approved generation (never decrement an epoch). For compromise, containment takes precedence over graceful overlap; block financial writes and verify outstanding effects before reopening.

| Failure window | Safe action |
|---|---|
| Candidate provisioned but vault write failed | Keep old active; reconcile candidate and revoke unused authority |
| Candidate stored but target rejected | Do not activate; retain evidence and clean up |
| Some pods prepared, others not | Keep candidate inactive or accept controlled unavailability after gate switch |
| Gate switched, reply lost | Read current epoch and activation receipt |
| Old session remains alive | Gate denies old principal; terminate connection separately |
| Revocation failed at target | Contain network and permissions, retry with incident owner |
| Recovery restored old configuration | Keep writes disabled until independent epoch and identity history verified |

### 2.4 Microsoft Entra workload identity

Application registration describes an application; service principal is its representation in a directory. Managed identities are special service principals whose credentials are managed by Azure. System-assigned identity follows the Azure resource lifecycle, reducing accidental reuse but requiring new grants when the resource is recreated. User-assigned identity has an independent lifecycle, allowing controlled reuse across replicas or replacement hosts; broad reuse increases blast radius. Use one identity per logical privilege boundary, not necessarily one per replica. A client ID selects an identity; object/principal ID is commonly used for RBAC assignment. Do not confuse these identifiers.

Federated identity credentials bind issuer, subject and audience to a target identity. An OIDC assertion issued by a trusted workload platform is exchanged for an Entra access token scoped to an Azure resource. Restrict exact subject, environment and repository/service-account identity. An issuer alone is insufficient. Protect who may create federation mappings, change GitHub environments or modify Kubernetes service accounts. Token exchange does not make every claim a business entitlement.

```mermaid
sequenceDiagram
    participant P as AKS pod
    participant K as Kubernetes issuer
    participant E as Entra token endpoint
    participant S as Azure SQL
    K-->>P: Projected short-lived service-account assertion
    P->>E: Exchange assertion for SQL audience
    E->>E: Validate issuer subject audience and federation
    E-->>P: Resource-specific access token
    P->>S: TLS and token authentication
    S->>S: Evaluate database principal and permission
```

AKS workload identity requires OIDC issuer and workload identity features, a federated identity mapping, service-account annotation and pod label for webhook injection. The projected token file is sensitive; do not mount it into unrelated containers. Node identity and kubelet identity are not substitutes for a per-workload identity. A pod with excessive Kubernetes permissions or host access can undermine identity isolation. Resource permissions must be assigned separately.

### 2.5 Key Vault, Vault and secret delivery

Azure Key Vault stores versioned secrets, keys and certificates with distinct operations; Managed HSM focuses on keys, not general application secret storage. Configure private connectivity where appropriate, RBAC data-plane scopes, soft delete, purge protection, diagnostic audit and independent backup/recovery procedures. A secret reader does not need secret management rights. A secret version is not a validity assertion about an external provider. Use versionless retrieval only where automatic adoption is safe; otherwise retrieve approved version explicitly. A versioned reference permits controlled rollout, not indefinite use of a compromised secret.

HashiCorp Vault provides authentication methods, policy paths, secret engines, token and lease management. The database engine supports dynamic roles and static password rotation. The Vault database management credential itself requires restricted privileges and rotation. Use TLS and supported auth (Kubernetes/JWT/cloud methods), not a root token in applications. Protect storage, unseal/recovery procedures, audit sinks and HA. A lease may be revoked asynchronously at the external database; confirm the database's actual account/session semantics.

Kubernetes Secrets are API objects; values commonly encoded in Base64, not encrypted by that encoding. Restrict RBAC, enable encryption at rest for etcd where applicable, protect backups and nodes. Environment-variable injection is easy but cannot update an already-running process. Mounted Secret volumes eventually update (subject to kubelet behavior); subPath mounts do not receive automated updates. The application must reread and validate. External Secrets Operator reconciles provider values into Kubernetes Secret objects, expanding the copies and access surface. Secrets Store CSI Driver mounts external secret material as files, optionally syncing to Kubernetes Secrets. Rotation requires configured support and application reload behavior. Avoid syncing if only a volume is needed. Neither mechanism makes the application instantly adopt a rotated credential.

```mermaid
flowchart LR
    Authority[External secret authority] --> ESO[External Secrets Operator]
    ESO --> K[(Kubernetes Secret)]
    K --> Env[Environment snapshot]
    K --> Volume[Secret volume]
    Authority --> CSI[Secrets Store CSI Driver]
    CSI --> Mount[Mounted files]
    Authority --> SDK[Application SDK]
    SDK --> Memory[Bounded memory cache]
    Env --> Restart[Controlled restart]
    Volume --> Reload[Validated reload]
    Mount --> Reload
    Memory --> Reload
```

### 2.6 SPIFFE, SPIRE and mutual TLS

SPIFFE defines workload identity names (e.g. `spiffe://bank.example/payments/relay`) and identity documents (SVIDs). SPIRE implements issuance via node and workload attestation. X.509-SVIDs support mTLS; JWT-SVIDs serve audience-specific token use cases. Workload API delivers identity material and trust bundles; restrict socket access to intended workloads. Trust domains express administrative trust boundaries; federation distributes trusted bundles explicitly. mTLS authenticates both ends of a connection, but authorization still checks exact SPIFFE identity and permitted action. Certificate rotation must reload private key and certificate together; validate chains and identity against approved trust bundles. Overlapping trust bundles allow CA rotation; remove old trust only after migration or emergency containment. Existing TLS connections need draining or termination when trust changes; new handshakes alone do not revoke them.

### 2.7 CI/CD federation

GitHub Actions OIDC provides short-lived assertions; restrict federated subject to protected environment or approved branch, require review, pin actions to reviewed full commit SHAs, and restrict workflow permissions. `id-token: write` allows token acquisition, not resource access by itself; target grants define authority. Untrusted pull request code must never execute in a privileged deployment context. Azure DevOps workload identity federation uses federated service connections; authorize specific pipelines and environments, avoid granting all pipelines access. Separate deployment subscription scopes from data-plane operations. Restrict who can edit service connection and federation mapping. Build artifacts should be immutable and signed according to supply-chain policy.

### 2.8 Caching, reload and connection pools

Azure SDK clients and TokenCredential instances should be reused to benefit from token caching and connection reuse. Explicit production credential selection avoids accidental fallback to developer or environment identities. DefaultAzureCredential is useful in development with constrained chain and explicit environment; production choose ManagedIdentityCredential or WorkloadIdentityCredential according to host. Use AzureCliCredential only for authorized local testing. Never implement custom refresh loops for SDK-managed tokens unless documented.

Secret caching is different from token caching. Use a bounded hard validity deadline based on target validity, lease and policy. Refresh ahead with jitter, single-flight per key, retain previous credential only when still valid and explicitly allowed, and fail closed on expiry. No unbounded stale-if-error for credentials. Configuration reload via IOptionsMonitor may update values but not automatically recreate existing clients. Create a candidate client, validate it, swap atomically, track active users, drain and dispose. Avoid creating a new connection multiplexer or EF DbContext pool for every request. EF Core DbContext pooling and SqlClient physical connection pooling are different. An authenticated SQL connection can outlive token or password validity; revocation must include target-level authorization and session control. `ClearPool` affects the matching pool, not all hosts; checked-out connections are discarded when returned, not forcibly interrupted. Use stable AccessTokenCallback delegate instance to avoid pool fragmentation. Avoid placing changing access token text directly into connection pool keys.

```mermaid
flowchart LR
    G1[Generation 1 client] --> Old[Existing work]
    G2[Generation 2 candidate] --> Probe[Verify candidate]
    Probe --> Switch[Atomic routing swap]
    Switch --> New[New work uses generation 2]
    Old --> Drain[Drain or contain]
    Drain --> Revoke[Revoke at target]
    Switch --> Fence[Current resource epoch]
    Fence --> Deny[Reject obsolete generation]
```

## 03 — Capability comparison matrices

| Mechanism | Long-lived app secret | Renewal owner | Appropriate use | Main caveat |
|---|---|---|---|---|
| System-assigned managed identity | No | Azure | Single resource lifecycle | Recreated resource identity changes |
| User-assigned managed identity | No | Azure | Controlled replicas and deployment stamps | Shared blast radius |
| Service principal certificate | Private key | Application/operator | Legacy external workload | Key custody and rotation |
| OIDC federation | No static client secret | Issuer and Entra | AKS, CI, external platforms | Trust subject and issuer governance |
| Vault dynamic database account | Short-lived password | Vault and consumer | Legacy database connection | Lease and session revocation |
| Key Vault static secret | Yes, at runtime | Rotation controller | External legacy API | Target password not auto-updated |
| SPIFFE X.509-SVID | Short-lived private key | SPIRE agent | Service mesh/workload mTLS | Attestation and trust bundle |
| Kubernetes Secret | Usually yes | External operator | Compatibility injection | Additional stored copy |

| Delivery | Adoption | Exposure | Suitable choice |
|---|---|---|---|
| Direct SDK | On request or bounded cache | Process memory | App controls version and errors |
| Key Vault configuration provider | Polling if configured | Configuration object graph | Low-frequency compatibility settings |
| CSI file | Files rotate if enabled | Mounted file | Legacy file-based client |
| ESO sync | Reconciliation interval | etcd and consumers | Kubernetes-native compatibility |
| Environment | Restart required | Process environment | Startup-only configuration |

| Resource | Preferred authentication | Authorization boundary | Rotation consequence |
|---|---|---|---|
| Azure SQL | Entra managed/workload identity | Database contained principal, GRANT EXECUTE | Reuse stable token callback; revoke sessions separately |
| SQL Server on-premises | Kerberos/Windows integrated where supported | SQL login/user/role | Domain lifecycle; not universally Entra-capable |
| SQL Server legacy | Vault-leased credential or controlled password | Dedicated least-privilege login | New pools, revoke old sessions |
| Azure Managed Redis | Entra with supported client refresh | Cache data access policy | Refresh and reconnect as documented |
| Self-hosted Redis | ACL user, TLS, rotated secret | Commands and key patterns | Existing authenticated clients need review |
| Azure Service Bus | Entra TokenCredential | Sender/Receiver scoped RBAC | SDK renewal; permissions propagation |
| External rail | Provider-specific identity | Provider scope plus local workflow | Stable provider reference survives rotation |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[Workload needs resource access] --> B{Native federated or managed identity?}
    B -->|Yes| C{Azure hosted?}
    C -->|Yes| D[Explicit managed or workload credential]
    C -->|No| E[Restricted OIDC federation or workload PKI]
    B -->|No| F{Dynamic credentials supported?}
    F -->|Yes| G[Lease with bounded renewal and revocation]
    F -->|No| H[Versioned static secret with rotation controller]
    D --> I[Resource-specific least privilege]
    E --> I
    G --> I
    H --> I
    I --> J{Financial mutation?}
    J -->|Yes| K[Current principal and epoch plus atomic business guards]
    J -->|No| L[Scoped read or integration policy]
```

Use native resource identity first if the hosting platform and target support it and operational recovery is tested. Use dynamic secrets for legacy systems where provisioning and revocation are reliable. Use static secrets only when target capabilities require them, and document owner, validity, rotation and fallback. Prefer direct SDK acquisition if application can handle retries and client replacement. Select CSI or ESO for compatibility, not as proof of secretlessness. Choose SPIFFE for cross-platform workload authentication when trust-domain administration and certificate lifecycle are operationally justified. Avoid deploying two independent identity systems solely for theoretical redundancy; ensure recovery can actually use each without weakening trust.

Approval checklist for each dependency: accepted issuer, resource audience, principal, exact permissions, host bootstrap, token/lease lifetime, cache limits, target revocation, pool drain, network policy, audit, disaster recovery and accountable owner. Reject designs that cannot identify which identity actually authenticated. A production identity mismatch is a security incident, not a reason to broaden credential chains.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment, identity contract and boundaries

Create a disposable SQL Server database and a .NET 10 solution. Use an authorized administrator for provisioning only. The core lab simulates replacement workload identities with SQL users without login and `EXECUTE AS USER` in administrator-controlled sessions; it does not simulate Entra token issuance. Cloud labs are separate. Never run the teardown or permission changes on shared or production databases.

```bash
mkdir SecretsLab && cd SecretsLab
dotnet new sln -n SecretsLab
dotnet new classlib -n Core -f net10.0
dotnet new web -n Api -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Core/Core.csproj Api/Api.csproj Tests/Tests.csproj
dotnet add Api reference Core
dotnet add Tests reference Core
dotnet add Api package Azure.Identity
dotnet add Api package Azure.Security.KeyVault.Secrets
dotnet add Api package Microsoft.Data.SqlClient
dotnet add Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Api package Azure.Messaging.ServiceBus
dotnet add Api package Microsoft.Azure.StackExchangeRedis
dotnet restore --use-lock-file
```

Resolve and review actual package versions, use a lock file and locked restore in CI. Configure resource names, client identifiers and approved endpoints as nonsecret settings; use platform identity for Azure. Developer secrets tooling is local only and is not an encrypted production vault. Never print effective configuration. Define identity inventory for the example:

| Identity | Allowed | Prohibited |
|---|---|---|
| payment-api-g1/g2 | Execute guarded transfer | DDL, grants, epoch activation |
| rotation-controller | Provision candidate via constrained administration | Payment execution |
| recovery-approver | Activate approved generation | Payment execution, secret export |
| settlement-relay | Read/mark outbox through dedicated procedures, send to topic | Account update |
| reconciliation-reader | Read consistent evidence | Change payments |
| gateway | Route, validate tokens, quota | Database credentials |

The two payment identities are distinct, even when their application code is identical. The lab models internal transfers after upstream maker-checker authorization; do not expose the lab procedure as a production customer endpoint. Upstream business authorization is a separate mandatory control (Guide 03), not implemented by a workload credential.

### Lab B — SQL resource fencing and atomic financial effects

Create `SecretsDecisionLab`. Run the following once in a fresh database. The protected resource derives caller identity from SQL execution context, not a supplied string. An exclusive row lock serializes epoch changes against financial commits. This deliberately limits concurrency to demonstrate a clear linearization point. A production implementation should use narrower per-cell or per-shard gates and measure contention. `Epoch` is monotonic within the resource; restore from an older backup requires independent authority and fencing before any writes.

```sql
CREATE DATABASE SecretsDecisionLab;
GO
ALTER DATABASE SecretsDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE SecretsDecisionLab;
GO
CREATE USER [payment-g1] WITHOUT LOGIN;
CREATE USER [payment-g2] WITHOUT LOGIN;
CREATE USER [recovery-approver] WITHOUT LOGIN;
CREATE ROLE payment_executor;
ALTER ROLE payment_executor ADD MEMBER [payment-g1];
ALTER ROLE payment_executor ADD MEMBER [payment-g2];
CREATE TABLE dbo.WorkloadGate(
  CellId int PRIMARY KEY,
  Epoch bigint NOT NULL CHECK(Epoch>0),
  PrincipalName sysname NOT NULL,
  Enabled bit NOT NULL
);
CREATE TABLE dbo.Account(
  TenantId int NOT NULL, AccountId int NOT NULL,
  OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
  BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
  PRIMARY KEY(TenantId,AccountId)
);
CREATE TABLE dbo.Receipt(
  TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
  SourceId int NOT NULL, DestinationId int NOT NULL,
  AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
  Epoch bigint NOT NULL, Writer sysname NOT NULL,
  EventId uniqueidentifier NOT NULL UNIQUE,
  CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
  PRIMARY KEY(TenantId,RequestId),
  CHECK(SourceId<>DestinationId),
  FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account,
  FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account
);
CREATE TABLE dbo.Posting(
  TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
  Leg tinyint NOT NULL CHECK(Leg IN (1,2)), AccountId int NOT NULL,
  DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
  PRIMARY KEY(TenantId,RequestId,Leg),
  FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt,
  FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account
);
CREATE TABLE dbo.Outbox(
  EventId uniqueidentifier PRIMARY KEY,
  TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
  CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
  UNIQUE(TenantId,RequestId),
  FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt
);
CREATE TABLE dbo.RotationAudit(
  RotationId uniqueidentifier PRIMARY KEY,
  CellId int NOT NULL, PreviousEpoch bigint NOT NULL,
  NewEpoch bigint NOT NULL, NewPrincipal sysname NOT NULL,
  Actor sysname NOT NULL, CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
  UNIQUE(CellId,NewEpoch)
);
INSERT dbo.WorkloadGate VALUES(1,1,N'payment-g1',1);
INSERT dbo.Account VALUES(1,1,100000,100000),(1,2,50000,50000);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @RequestId uniqueidentifier, @ExpectedEpoch bigint,
 @SourceId int, @DestinationId int, @AmountMinor bigint,
 @FailAfterDebit bit=0 -- disposable lab only; remove in production
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)<>0 THROW 51000,'Ambient transaction forbidden',1;
 IF @RequestId IS NULL OR @ExpectedEpoch IS NULL OR @ExpectedEpoch<=0
    OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId
    OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 1000000
    THROW 51001,'Invalid instruction',1;
 DECLARE @actor sysname=USER_NAME(), @epoch bigint, @owner sysname, @enabled bit,
         @event uniqueidentifier, @oldS int, @oldD int, @oldA bigint;
 BEGIN TRY
 BEGIN TRAN;
 SELECT @epoch=Epoch,@owner=PrincipalName,@enabled=Enabled
 FROM dbo.WorkloadGate WITH(UPDLOCK,HOLDLOCK) WHERE CellId=1;
 IF @epoch IS NULL OR @enabled<>1 OR @epoch<>@ExpectedEpoch OR @owner<>@actor
   THROW 51002,'Workload authority denied',1;
 SELECT @event=EventId,@oldS=SourceId,@oldD=DestinationId,@oldA=AmountMinor
 FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@RequestId;
 IF @event IS NOT NULL
 BEGIN
   IF @oldS<>@SourceId OR @oldD<>@DestinationId OR @oldA<>@AmountMinor
      THROW 51003,'Instruction conflict',1;
   COMMIT;
   SELECT @event AS EventId,CAST(1 AS bit) AS Replay;
   RETURN;
 END;
 -- This one-cell gate serializes transfers; no other writer is granted table UPDATE.
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor
 WHERE TenantId=1 AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
 IF @@ROWCOUNT<>1 THROW 51004,'Debit unavailable',1;
 IF @FailAfterDebit=1 THROW 51005,'Synthetic failure',1;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor
 WHERE TenantId=1 AND AccountId=@DestinationId;
 IF @@ROWCOUNT<>1 THROW 51006,'Credit unavailable',1;
 SET @event=NEWID();
 INSERT dbo.Receipt(TenantId,RequestId,SourceId,DestinationId,AmountMinor,Epoch,Writer,EventId)
 VALUES(1,@RequestId,@SourceId,@DestinationId,@AmountMinor,@epoch,@actor,@event);
 INSERT dbo.Posting VALUES(1,@RequestId,1,@SourceId,-@AmountMinor),
                          (1,@RequestId,2,@DestinationId,@AmountMinor);
 INSERT dbo.Outbox(EventId,TenantId,RequestId) VALUES(@event,1,@RequestId);
 COMMIT;
 SELECT @event AS EventId,CAST(0 AS bit) AS Replay;
 END TRY
 BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ActivateGeneration
 @RotationId uniqueidentifier,@ExpectedEpoch bigint,@Candidate sysname
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)<>0 THROW 51000,'Ambient transaction forbidden',1;
 IF @RotationId IS NULL OR @ExpectedEpoch IS NULL OR @ExpectedEpoch<1
 OR @Candidate IS NULL OR @Candidate NOT IN(N'payment-g1',N'payment-g2')
 THROW 51010,'Invalid activation',1;
 DECLARE @old bigint,@prior bigint,@new bigint,@name sysname;
 BEGIN TRY
 BEGIN TRAN;
 SELECT @old=Epoch FROM dbo.WorkloadGate WITH(UPDLOCK,HOLDLOCK) WHERE CellId=1;
 SELECT @prior=PreviousEpoch,@new=NewEpoch,@name=NewPrincipal
 FROM dbo.RotationAudit WHERE RotationId=@RotationId;
 IF @new IS NOT NULL
 BEGIN
   IF @prior<>@ExpectedEpoch OR @name<>@Candidate THROW 51011,'Rotation conflict',1;
   COMMIT; SELECT @new AS RecordedEpoch; RETURN;
 END;
 IF @old IS NULL OR @old<>@ExpectedEpoch THROW 51012,'Stale rotation',1;
 IF NOT EXISTS(SELECT 1 FROM sys.database_principals WHERE name=@Candidate)
   THROW 51013,'Candidate absent',1;
 UPDATE dbo.WorkloadGate SET Epoch=Epoch+1,PrincipalName=@Candidate,Enabled=1 WHERE CellId=1;
 INSERT dbo.RotationAudit(RotationId,CellId,PreviousEpoch,NewEpoch,NewPrincipal,Actor)
 VALUES(@RotationId,1,@old,@old+1,@Candidate,USER_NAME());
 COMMIT; SELECT @old+1 AS RecordedEpoch;
 END TRY
 BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadReceipt @RequestId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 -- Single-tenant lab: current financial read identity only; production also scopes human actor.
 SELECT r.RequestId,r.EventId,r.AmountMinor,r.Epoch
 FROM dbo.Receipt r JOIN dbo.WorkloadGate g ON g.CellId=1
 WHERE r.TenantId=1 AND r.RequestId=@RequestId
 AND g.Enabled=1 AND g.PrincipalName=USER_NAME();
END;
GO
GRANT EXECUTE ON dbo.PostTransfer TO payment_executor;
GRANT EXECUTE ON dbo.ReadReceipt TO payment_executor;
GRANT EXECUTE ON dbo.ActivateGeneration TO [recovery-approver];
GO
```

SQL Server's ownership chaining permits these static procedures to access same-owner tables without granting callers direct table writes. Do not set `EXECUTE AS OWNER` on `PostTransfer`: it would change the caller identity used by the gate. Database owners and administrators are outside this limited application guard; separation of duties, auditing and infrastructure fencing remain necessary. The activation procedure is a teaching primitive and assumes candidate verification and independent approval have already happened. It does not implement full dual approval or emergency freeze; an authorized administrator can disable the gate in a controlled incident exercise. A stored rotation receipt confirms an earlier activation, not necessarily current ownership.

### Lab C — SQL rotation, concurrency and unknown outcomes

In an administrator session, impersonate the lab users only. Execute one payment, activate the replacement and replay under the new current identity. Revert context after each block; after an expected exception use `TRY/CATCH` so `REVERT` runs. Example identities and amounts are synthetic.

```sql
DECLARE @id uniqueidentifier='10000000-0000-0000-0000-000000000001';
EXECUTE AS USER='payment-g1';
EXEC dbo.PostTransfer @id,1,1,2,12500;
REVERT;
EXECUTE AS USER='recovery-approver';
EXEC dbo.ActivateGeneration '20000000-0000-0000-0000-000000000001',1,N'payment-g2';
REVERT;
EXECUTE AS USER='payment-g1';
BEGIN TRY
 EXEC dbo.PostTransfer '10000000-0000-0000-0000-000000000002',1,1,2,100;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS Expected51002; END CATCH;
REVERT;
EXECUTE AS USER='payment-g2';
EXEC dbo.PostTransfer @id,2,1,2,12500;
EXEC dbo.ReadReceipt @id;
REVERT;
SELECT AccountId,BalanceMinor FROM dbo.Account ORDER BY AccountId;
```

Expected: balances 87500 and 62500 minor units, one receipt, two postings, one outbox record. An old credential may still authenticate but cannot commit another financial action. A replay under the new identity returns the same event. Changed payload with the same ID returns 51003; no mutation. To demonstrate rollback, call a fresh request with `@FailAfterDebit=1` under current owner and verify no receipt or balance difference. Remove the fault switch in production. To test serialization, use two independent connections and a test-only lock hold on the gate in a separate administrator transaction; start an activation and a transfer concurrently and verify outcomes are consistent with actual lock acquisition order. Do not assume which wins. If the transfer wins, it commits before activation; if activation wins, the obsolete transfer is rejected. Repeat with two competing activations of the same expected epoch; only one new rotation may succeed, while exact replay of the winning rotation ID returns its historical receipt. A canceled request or SQL timeout is an unknown outcome until a durable receipt is verified; never create another request ID to compensate for an ambiguous response.

### Lab D — Explicit Azure credentials and secretless Azure SQL

The following cloud adapter uses a stable credential and callback for a single configured Azure SQL authority. Configure managed identity on a supported host, an Entra administrator on Azure SQL for provisioning, then a database principal with only the required permissions. SQL Server 2022 on a local VM is not automatically an Entra-enabled database; use the supported target configuration or Windows integrated authentication. Avoid password fallback.

```csharp
using Azure.Core;
using Azure.Identity;
using Microsoft.Data.SqlClient;

public sealed class AzureSqlFactory
{
    private readonly string _connectionString;
    private readonly Func<SqlAuthenticationParameters, CancellationToken,
        Task<SqlAuthenticationToken>> _callback;

    public AzureSqlFactory(string connectionString, TokenCredential credential)
    {
        _connectionString = connectionString;
        _callback = async (parameters, ct) =>
        {
            // Public Azure SQL only; do not accept arbitrary audience from callers.
            if (parameters.Resource.TrimEnd('/') != "https://database.windows.net")
                throw new InvalidOperationException("Unexpected SQL resource");
            AccessToken token = await credential.GetTokenAsync(
                new TokenRequestContext(["https://database.windows.net/.default"]), ct);
            return new SqlAuthenticationToken(token.Token, token.ExpiresOn);
        };
    }
    public SqlConnection Create() => new(_connectionString) { AccessTokenCallback = _callback };
    public void ClearIdlePool()
    {
        using var connection = Create();
        SqlConnection.ClearPool(connection);
    }
}
```

Use `Server=tcp:<approved-server>.database.windows.net,1433;Database=<approved-db>;Encrypt=True;TrustServerCertificate=False;Connect Timeout=5;Max Pool Size=32;Min Pool Size=0;` with callback (no conflicting authentication mode or password). Alternatively use SqlClient's supported `Authentication=Active Directory Managed Identity;User ID=<user-assigned-client-id>`; check dependency requirements for selected driver version. Do not combine these two approaches. Reuse the factory and credential for each identity and pool boundary. Token callback is part of pool identity; creating a fresh closure on each connection fragments pools. Existing physical connections can remain authenticated beyond token expiry. ClearPool discards idle connections and marks active connections to be discarded on return; it is not a forceful remote session termination. In an emergency, revoke resource grants, isolate workloads, terminate sessions under authorized operations, and verify.

```csharp
// Program.cs registration for a user-assigned managed identity on an approved Azure host.
using Azure.Core;
using Azure.Identity;
using Microsoft.EntityFrameworkCore;

var builder = WebApplication.CreateBuilder(args);
var clientId = builder.Configuration["Identity:ClientId"]
    ?? throw new InvalidOperationException("Identity not configured");
var connectionString = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("SQL endpoint not configured");
builder.Services.AddSingleton<TokenCredential>(
    new ManagedIdentityCredential(ManagedIdentityId.FromUserAssignedClientId(clientId)));
builder.Services.AddSingleton(sp => new AzureSqlFactory(connectionString,
    sp.GetRequiredService<TokenCredential>()));
builder.Services.AddDbContext<BankReadDb>((sp, options) =>
    options.UseSqlServer(sp.GetRequiredService<AzureSqlFactory>().Create(),
        contextOwnsConnection: true));
var app = builder.Build();
app.MapGet("/health/live", () => Results.Ok());
app.Run();
```

```csharp
public sealed class BankReadDb(DbContextOptions<BankReadDb> options) : DbContext(options)
{
    public DbSet<ReceiptRow> Receipts => Set<ReceiptRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        b.Entity<ReceiptRow>().ToTable("Receipt");
        b.Entity<ReceiptRow>().HasKey(x => new { x.TenantId, x.RequestId });
    }
}
public sealed class ReceiptRow
{
    public int TenantId { get; set; }
    public Guid RequestId { get; set; }
    public Guid EventId { get; set; }
    public long AmountMinor { get; set; }
}
```

This EF model is a read-side extension requiring a separate approved principal and filtered view or RLS; it is not granted direct receipt table access by the core SQL lab. Prefer calling `ReadReceipt` for core procedure-only permissions. Do not expose receipt data on anonymous health routes. Use scoped DbContexts, avoid pooling across identity generations unless the mapping and lifetime are proven safe. For AKS replace the credential registration with `new WorkloadIdentityCredential()` after validating deployment configuration; for a system-assigned identity use `ManagedIdentityId.SystemAssigned`. Development may use explicitly authorized `AzureCliCredential` or a constrained DefaultAzureCredential in a separate development configuration. Never choose a developer credential because a production identity call failed.

For actual procedure invocation, use a dedicated adapter; never let user input determine the epoch or SQL identity. Upstream authenticated and authorized handler supplies a validated instruction and immutable request ID. The epoch comes from trusted deployment/recovery configuration and is checked by SQL.

```csharp
using System.Data;
using Microsoft.Data.SqlClient;

public sealed class TransferStore(AzureSqlFactory factory, long epoch)
{
    public async Task<Guid> PostAsync(Guid id, int source, int destination,
        long minor, CancellationToken ct)
    {
        await using var connection = factory.Create();
        await connection.OpenAsync(ct);
        await using var cmd = new SqlCommand("dbo.PostTransfer", connection)
        { CommandType = CommandType.StoredProcedure, CommandTimeout = 5 };
        cmd.Parameters.Add("@RequestId", SqlDbType.UniqueIdentifier).Value = id;
        cmd.Parameters.Add("@ExpectedEpoch", SqlDbType.BigInt).Value = epoch;
        cmd.Parameters.Add("@SourceId", SqlDbType.Int).Value = source;
        cmd.Parameters.Add("@DestinationId", SqlDbType.Int).Value = destination;
        cmd.Parameters.Add("@AmountMinor", SqlDbType.BigInt).Value = minor;
        await using var reader = await cmd.ExecuteReaderAsync(ct);
        if (!await reader.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return reader.GetGuid(0);
    }
}
```

Handle 51002 as authority unavailable (no automatic alternate identity); 51003 as instruction conflict; known rolled-back business rejections explicitly; timeouts, transport errors and cancellation after dispatch as potentially unknown. API-level error mapping and mandatory human authorization must use Guide 03/05. The sample cloud factory is not wired to the impersonation lab; provision distinct Entra principals and update the gate to their actual database principal names for cloud integration, using a reviewed activation allowlist. No real Azure resources or tokens are included.

### Lab E — Key Vault and bounded secret retrieval

For a provider that cannot support federation, retrieve only an approved version. Use SDK client reuse and a narrow data-plane role. The example returns a secret to the provider client in memory; callers must not log the return value or serialize it. Version selection comes from trusted configuration, not an HTTP request.

```csharp
using Azure.Core;
using Azure.Security.KeyVault.Secrets;

public sealed class LegacyProviderSecret(SecretClient client, TimeProvider time)
{
    private readonly SemaphoreSlim _lock = new(1, 1);
    private string? _value;
    private DateTimeOffset _hardExpiry;
    private string? _version;

    public async Task<string> GetAsync(string approvedVersion,
        DateTimeOffset targetValidUntil, CancellationToken ct)
    {
        if (string.IsNullOrWhiteSpace(approvedVersion))
            throw new ArgumentException("Explicit version required");
        await _lock.WaitAsync(ct);
        try
        {
            var now = time.GetUtcNow();
            if (targetValidUntil <= now) throw new InvalidOperationException("Credential expired");
            if (_value is not null && _version == approvedVersion &&
                now < _hardExpiry && now < targetValidUntil)
                return _value;
            _value = null; _version = null;
            var s = (await client.GetSecretAsync("rail-credential", approvedVersion, ct)).Value;
            now = time.GetUtcNow();
            var end = now.AddSeconds(30);
            if (targetValidUntil < end) end = targetValidUntil;
            if (s.Properties.ExpiresOn is { } expiry && expiry < end) end = expiry;
            if (s.Properties.Enabled == false ||
                s.Properties.NotBefore is { } start && start > now || end <= now)
                throw new InvalidOperationException("Credential not valid");
            _value = s.Value; _version = approvedVersion; _hardExpiry = end;
            return _value;
        }
        finally { _lock.Release(); }
    }
}
```

This intentionally simple cache has one entry and serialized fetches, not a full refresh-ahead implementation. A caller that retains the returned string can exceed the cache lifetime: enforce target validity and generation on actual use. Immutable managed strings cannot reliably be zeroized; minimize copies and lifetime and protect dumps. Add bounded admission before semaphore acquisition to avoid unlimited waiting, timeouts and classified backoff, and independently invalidate on compromise. Use monotonic elapsed-time tracking for local TTL and conservatively bound absolute target expiry with clock uncertainty. No stale-if-error after hard expiry. A Key Vault secret's own expiry metadata is not proof that the external target accepts or has revoked it.

Register `SecretClient(new Uri(approvedVaultUri), credential)` as singleton. In a deployment extension, `Azure.Extensions.AspNetCore.Configuration.Secrets` can load approved settings via `AddAzureKeyVault` with a `ReloadInterval`; it enumerates accessible secrets and creates configuration copies. Prefer direct retrieval for narrowly scoped high-value credentials. `IOptionsMonitor.OnChange` is notification only: validate and prepare candidate clients outside callback, serialize rotations, maintain a durable activation state, and never log configuration diff values. For static target credentials, use two independently scoped accounts if supported. Configure the new account first, then vault version, then candidate connectivity, then activation and drain. Retire old credential at the target before deleting dependent vault versions. For rollback, use a new generation with a still-approved candidate.

### Lab F — Vault dynamic leases and Kubernetes delivery

Use a dedicated nonproduction Vault cluster with TLS and an approved administrator. Configure the database secrets engine using the official database plugin for your target, a restricted management identity, and a role granting only approved procedure execution. Do not paste management passwords in shell history. Example policy for a single workload:

```hcl
path "database/creds/payment-reader" {
  capabilities = ["read"]
}
path "sys/leases/renew" {
  capabilities = ["update"]
}
```

Review actual lease-renew permission scope and Vault token policies with the security owner; renewal endpoint access must not grant unrelated lease administration. Use a supported workload authentication method and bound role. Verify issuance gives distinct usernames, configured default/max TTL and lease ID. Keep lease IDs restricted; never log credential response. Establish new pool before lease expiry, perform a benign scoped query, then drain old pool and revoke lease. Test with target unreachable: mark revocation unverified until database evidence is available. Do not assume Vault revocation terminates already authenticated database sessions. Verify account privileges and session controls separately. Avoid deleting evidence required for incident review. Static roles rotate existing accounts; dynamic roles generate new credentials. Configure target-specific creation and revocation statements through the documented plugin, reviewed by DBA; no universal SQL template is safe across all plugins.

AKS extension: create dedicated service account and federated identity mapping via approved IaC. Configure AKS OIDC issuer, workload identity, identity permissions and private networking first. The following manifests are illustrative, with placeholders that must be replaced.

```yaml
apiVersion: v1
kind: ServiceAccount
metadata:
  name: payments
  namespace: bank-lab
  annotations:
    azure.workload.identity/client-id: "<approved-user-assigned-client-id>"
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: payments
  namespace: bank-lab
spec:
  replicas: 2
  selector:
    matchLabels: {app: payments}
  template:
    metadata:
      labels:
        app: payments
        azure.workload.identity/use: "true"
    spec:
      serviceAccountName: payments
      containers:
      - name: api
        image: example.invalid/bank/payments@sha256:<approved-digest>
        securityContext:
          allowPrivilegeEscalation: false
          runAsNonRoot: true
          readOnlyRootFilesystem: true
          capabilities:
            drop: [ALL]
```

Federation subject must equal `system:serviceaccount:bank-lab:payments`, issuer must be the exact cluster OIDC issuer, audience `api://AzureADTokenExchange` for the normal Entra federation scenario. Assign target roles separately. Do not grant node-wide identity simply to make a pod work. Use a deployment with compatible image user and writable temporary volumes where required. The image is a placeholder, not deployable as written.

ESO extension: use a namespace-scoped SecretStore with supported workload identity and restrict target Secret access. Map only required remote keys through `ExternalSecret.spec.data`; avoid broad `dataFrom` where possible. Review refresh policy, deletion behavior and provider authentication for selected operator version. CSI extension: use Azure Key Vault provider and SecretProviderClass, bind workload identity, mount as read-only files, enable documented auto-rotation and test file replacement notification behavior. Avoid `subPath` for rotated files; avoid syncing to Kubernetes Secret unless a consumer requires it. Validate reload using generation markers, not by displaying secret content. Test pod deletion, mount failure, issuer outage and stale volume; fail readiness for operations that cannot acquire required credentials without turning liveness into a restart storm.

### Lab G — Redis and Azure Service Bus workload authentication

Azure Managed Redis supports Microsoft Entra authentication using the Microsoft.Azure.StackExchangeRedis extension. Provision a narrow Redis data access policy for the workload, use TLS and private access, and verify command/key permissions. Example after registering TokenCredential:

```csharp
using Azure.Core;
using StackExchange.Redis;
using Azure.Messaging.ServiceBus;

static async Task<ConnectionMultiplexer> ConnectCacheAsync(
    string approvedEndpoint, TokenCredential credential)
{
    var options = ConfigurationOptions.Parse(approvedEndpoint);
    options.Ssl = true;
    await options.ConfigureForAzureWithTokenCredentialAsync(credential);
    return await ConnectionMultiplexer.ConnectAsync(options);
}

static ServiceBusClient CreateBus(string approvedNamespace, TokenCredential credential)
    => new(approvedNamespace, credential);
```

Use the SDK's token-refresh support and singleton connections; verify exact package API for the selected release. Do not put access token text in Redis configuration. For Azure Service Bus, assign Azure Service Bus Data Sender or Data Receiver at the narrowest supported scope, not namespace management permissions. Use separate identities for send and receive. Sender publishes the immutable outbox event identity as MessageId; receiver commits inbox and local effect before completion. Broker permissions do not authorize financial state transitions. If send acknowledgment is lost, retain outbox and retry same event ID. Receiver must deduplicate even outside broker duplicate-detection window. Example sender adapter (caller owns durable outbox claim and fenced mark):

```csharp
static async Task PublishAsync(ServiceBusSender sender, Guid eventId,
    BinaryData immutableBody, CancellationToken ct)
{
    var message = new ServiceBusMessage(immutableBody)
    {
        MessageId = eventId.ToString("D"),
        ContentType = "application/json",
        Subject = "PaymentPosted.v1"
    };
    await sender.SendMessageAsync(message, ct);
}
```

For self-hosted Redis, use ACLs restricting command categories and key patterns, TLS, named users and distinct credentials. Rotating a password or disabling a user must be accompanied by testing existing client connection behavior and targeted termination as needed. Cache loss should not admit unauthorized transfers; optional catalog reads may degrade with bounded SQL fallback. Redis is never the source of financial authority, secret escrow or regional fencing. Disabling access-key authentication on Azure Managed Redis can disconnect clients: stage deployment and verify reconnect capacity. Do not use cache keys as a credential registry.

### Lab H — SPIFFE workload authentication and CI federation

Deploy SPIRE server and agents according to platform documentation in an isolated environment. Register distinct workload entries using trusted selectors and approved SPIFFE IDs. Use supported Workload API client or Envoy SDS integration; do not hand-roll SVID issuance or trust-bundle processing. For mTLS, require valid chain and exact URI SAN identity authorized for the requested action; a trusted CA alone does not grant access. Test wrong trust domain, wrong service identity, certificate expiry, overlapping trust bundles and connection draining. Use ASP.NET Core certificate authentication middleware when using conventional approved client certificates; configure server-side certificate requirements at TLS listener, validation rules, revocation policy and mapping. Behind a proxy, forwarded certificate metadata must originate from a trusted proxy with authenticated transport and stripped external headers. A client-provided header is not certificate evidence.

GitHub Actions example configuration (illustrative, not executable until a reviewed action commit and environment are supplied):

```yaml
name: deploy-lab
on: workflow_dispatch
permissions:
  contents: read
  id-token: write
jobs:
  deploy:
    environment: bank-lab
    runs-on: ubuntu-latest
    steps:
    - uses: azure/login@<reviewed-full-commit-sha>
      with:
        client-id: ${{ vars.AZURE_CLIENT_ID }}
        tenant-id: ${{ vars.AZURE_TENANT_ID }}
        subscription-id: ${{ vars.AZURE_SUBSCRIPTION_ID }}
    - name: Verify scoped deployment context
      run: az account show --query '{tenant:tenantId,subscription:id}' -o json
```

Configure exact protected environment subject, issuer `https://token.actions.githubusercontent.com` and approved audience. Restrict environment deployment branches and reviewers, protect workflow changes, avoid running untrusted PR code in the deployment job. The shown query prints only identifiers, not tokens. Use deployment identity for infrastructure changes, not direct payment or secret access. Azure DevOps: create an Azure Resource Manager service connection using workload identity federation, authorize only intended pipeline, use environment checks/approvals, restrict service connection administrators, and verify assigned Azure role scopes. Do not convert to a broad static service principal on federation errors.

### Lab I — Rotation coordinator and connection generation model

The following pure state machine captures sequencing, not external side effects. In production persist stage and compare-and-set revision, stable rotation ID, verified target evidence, approvals and worker fence. Each transition should be idempotent through a command receipt, not by silently accepting arbitrary repeated input.

```csharp
namespace Core;
public enum Stage { Requested, Provisioned, Verified, Activated, Drained, Revoked, Retired }
public sealed record Rotation(Guid Id, long OldEpoch, long NewEpoch, Stage Stage)
{
    public Rotation Advance(Stage next, bool evidenceVerified)
    {
        if (!evidenceVerified || (int)next != (int)Stage + 1 ||
            !Enum.IsDefined(next) || NewEpoch != checked(OldEpoch + 1))
            throw new InvalidOperationException("Illegal rotation transition");
        return this with { Stage = next };
    }
}
```

A production client-generation holder needs reference-counted leases: acquire under the same synchronization boundary as swap, refuse new leases on draining generation, decrement when operation completes, dispose only when count reaches zero; impose bounded drain deadline and isolate stuck work. A simple `Interlocked.Exchange` followed by immediate `Dispose` is unsafe because another request can still be using the old client. For asynchronous disposal, enqueue retired clients to a bounded supervisor. On timeout do not pretend all work stopped: enforce resource gate, record unknown outcomes, terminate sessions if required, reconcile and retry with original IDs. Treat candidate validation as a separate bounded resource pool so rotation cannot starve settlement. Maintain an emergency containment path independent of the normal controller. Do not reuse the old epoch when rolling back application binaries.

```mermaid
sequenceDiagram
    participant A as Request A
    participant H as Generation holder
    participant R as Rotation worker
    participant S as SQL gate
    A->>H: Acquire generation 1 lease
    R->>R: Verify generation 2 candidate
    R->>S: Activate epoch 2
    R->>H: Publish generation 2
    A->>S: Attempt epoch 1 commit
    S-->>A: Denied if activation won
    A->>H: Release generation 1 lease
    H->>H: Dispose drained generation
```

### Lab J — Reconciliation and evidence-driven recovery

Run independent checks from an authorized read-only verification session against a stable snapshot or quiesced disposable database. Zero-sum alone is inadequate: both legs could be wrong but cancel each other. Check exact account, sign, amount, identity and event mapping.

```sql
SELECT r.RequestId
FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.Leg)<>2
 OR SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.DeltaMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.DeltaMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor+COALESCE(SUM(p.DeltaMinor),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>a.OpeningMinor+COALESCE(SUM(p.DeltaMinor),0);
SELECT r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
 ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId AND o.EventId=r.EventId
WHERE o.EventId IS NULL;
SELECT o.EventId FROM dbo.Outbox o JOIN dbo.Receipt r
 ON r.TenantId=o.TenantId AND r.RequestId=o.RequestId WHERE r.EventId<>o.EventId;
SELECT * FROM dbo.RotationAudit ORDER BY NewEpoch;
```

First four queries should return no rows for the intact lab. Compare receipt identities to an independent accepted-instruction manifest: an internally consistent database can still be missing accepted history after asynchronous failover. Compare settlement provider evidence separately; this lab only performs internal SGD transfers and does not model external clearing. During a recovery exercise keep the candidate fenced, verify credential inventory, data restoration, identity bindings, signing keys, provider references and current epoch from independent evidence. Verify old owner cannot access authoritative resource, then allocate a higher epoch and reconcile before enabling traffic. A shared SQL gate is not a substitute for infrastructure-level cross-region fencing.

### Lab K — Security tests and fault injection

```csharp
using Core;
using Xunit;
public sealed class RotationTests
{
    [Fact]
    public void CannotActivateBeforeVerification()
    {
        var r = new Rotation(Guid.NewGuid(), 1, 2, Stage.Requested);
        Assert.Throws<InvalidOperationException>(() => r.Advance(Stage.Activated, true));
    }
    [Fact]
    public void EvidenceRequired()
    {
        var r = new Rotation(Guid.NewGuid(), 1, 2, Stage.Provisioned);
        Assert.Throws<InvalidOperationException>(() => r.Advance(Stage.Verified, false));
    }
    [Fact]
    public void NormalSequencePreservesIdentity()
    {
        var r = new Rotation(Guid.NewGuid(), 5, 6, Stage.Requested);
        var original = r.Id;
        foreach (var s in Enum.GetValues<Stage>().Skip(1)) r = r.Advance(s, true);
        Assert.Equal(Stage.Retired, r.Stage);
        Assert.Equal(original, r.Id);
        Assert.Equal(6L, r.NewEpoch);
    }
}
```

Architecture tests should inspect project references and DI registrations: Core must not depend on Azure.Identity, SqlClient or ASP.NET; only infrastructure adapters may acquire secret material; no controller may directly call SecretClient or return raw configuration. Enforce through Roslyn analyzer or architecture test package and code review (assembly reference checks alone miss reflection and indirect access). Integration tests use actual SQL provider and isolated users, not EF InMemory; cloud tests require approved test subscription and identity, with no production data. Capture expected negative outcomes and verify no financial effect. Simulate provider outage by stopping a disposable dependency or using a test proxy with bounded delay; no traffic to third-party targets. Avoid destructive production tests without approved change, blast-radius limits and recovery owner.

### Lab L — Benchmarking and security observability

Measure token acquisition cold/warm, authenticated SQL open versus pooled checkout, Redis reconnect, Key Vault refresh hit/miss, rotation drain duration and provider timeout. Use BenchmarkDotNet for pure state transition and local allocation, not as a substitute for distributed load testing. Example benchmark class in separate console project with Core reference and BenchmarkDotNet package:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Core;
BenchmarkRunner.Run<RotationBench>();
[MemoryDiagnoser]
public class RotationBench
{
    private readonly Rotation _r = new(Guid.Empty, 1, 2, Stage.Requested);
    [Benchmark] public Rotation Advance() => _r.Advance(Stage.Provisioned, true);
}
```

Run Release, record runtime, OS, CPU, GC mode and package lock. For service load use k6 constant-arrival-rate against an approved local test service (authenticated test credentials injected from protected runner, never embedded). Separate read-only probes from financial writes; writes require unique fixture request IDs and independent expected manifest. Record offered load, successful goodput, p50/p95/p99, errors, allocations, pool count, SQL sessions, token issuer calls, secret fetches, throttles, rotation lag and financial reconciliation. Compare steady state, refresh boundary, credential switch, cache failure, authority outage and recovery. Stop if invariant violation, unexpected egress, unbounded queue or resource saturation exceeds approved thresholds.

| Experiment | Baseline | Candidate | Acceptance |
|---|---|---|---|
| Cold token acquisition | TBD | TBD | Within explicit dependency deadline |
| Warm cached acquisition | TBD | TBD | No unnecessary issuer storm |
| Pool switch | TBD | TBD | Bounded drain; no obsolete commit |
| Vault unavailable | TBD | TBD | No fallback identity; hard expiry honored |
| Rotation with load | TBD | TBD | Zero duplicate/missing accepted effects |
| Regional recovery | TBD | TBD | RPO/RTO and exclusive authority verified |

No results are measured in this document. Record raw evidence before interpreting differences.

## 06 — Enterprise banking scenarios

### 6.1 Payment API versus settlement relay

Payment APIs authenticate customers through the identity architecture in Guides 02–04. The API workload authenticates to SQL separately; the customer's access token must never be used as a SQL password. The SQL resource validates the workload identity and current epoch, and the production transaction also checks business actor, current entitlements, distinct maker/checker, approval limits and exact intent. The settlement relay has only outbox claim/mark rights and broker sender rights. A compromise of relay identity must not grant debit authority. The consumer has receiver rights and inbox/projection permissions; it cannot administer a topic or alter source financial history. Use distinct accounts for reconciliation and administrative recovery. Runbook: revoke affected workload rights, isolate its cell, verify outstanding receipts and broker events, provision and validate new scoped identity, activate higher epoch, reconcile before resuming.

### 6.2 Legacy payment rail with static API key

Store the provider credential in an approved vault. Use two provider credentials with identical minimum scopes if provider supports overlap. The new credential authenticates the same business account; the provider idempotency key must remain independent of credential generation. Verify that provider deduplication scope actually survives credential changes; if not, suspend automated replay of unknown outcomes until provider evidence resolves them. Persist dispatch intent before network calls, reserve funds until definitive confirmation or refusal, verify signature and provider reference. Never automatically release a hold because the credential expired. Schedule rotation outside settlement peaks when possible; reserve capacity to complete existing obligations. If compromise is suspected, revoke immediately even if it interrupts availability, and route pending operations into governed recovery.

### 6.3 Regional cell recovery

Each cell has distinct workload identities, network restrictions, data ownership and approved vault access. Recovery region must have independently provisioned credentials and tested private endpoints; copying an active production credential to a recovery region defeats isolation. Validate issuer availability, DNS, token audience, identity bindings, key versions and permissions. Before enabling financial writes, independently fence previous owner and verify accepted history. A recovered SQL backup may contain an older gate epoch; compare with independent recovery journal and use a new epoch. Cache warmup and credential refresh must be staggered. If identity provider unavailable, allow only explicitly permitted operations with still-valid credentials; no bypass or unbounded cached authorization. Recovery time includes control-plane and permission propagation delays, not only database restore.

### 6.4 Privileged identity management and emergency access

PIM supports time-bounded activation for supported human roles. It is not a runtime token refresh engine or substitute for workload privilege boundaries. Require independent approval for attaching powerful identities, changing federation, granting data-plane roles, accessing recovery material and activating financial authority. Design emergency access according to approved identity-provider guidance: separate protected accounts, independent authenticators, monitoring and periodic tests; do not use them for routine development or allow them to automatically sign customer payments. Emergency access must be narrowly governed and auditable, with post-incident review. Role activation expiry does not guarantee all sessions end immediately. Review target-side permissions, effective sessions and propagation.

### 6.5 Credential compromise response

Declare severity from reachable assets, privileges and evidence, not merely secret age. Stop affected financial authority if integrity is uncertain. Preserve logs, deployment identifiers, credential version identifiers, provider references and immutable receipts (not raw secret values). Disable compromised federation or credential, remove grants, contain network access and terminate applicable sessions. Rotate dependent credentials if exposure crossed trust boundaries. Do not delete the only recovery key or destroy evidence during containment. Establish new identity with reviewed scope and higher epoch; verify no obsolete workload can commit; reconcile expected payments, ledger and provider evidence; restore traffic in stages. Investigate how the credential became exposed and remediate the bootstrap or deployment path. A successful new login is not proof the old identity has stopped working.

## 07 — Performance, security and operations

### 7.1 Quantitative engineering models

All values below are hypothetical, decimal units unless stated. Measure actual service quotas, token lifetime, network latency, target session behavior and concurrency before production sizing.

| # | Model | Worked example and interpretation |
|---|---|---|
| 1 | Even renewal demand N/T | 600 replicas / 1800 s = 0.33 renewals/s, assuming one independent token cache each |
| 2 | Synchronized burst N/W | 600 / 10 s = 60/s; 180x model amplification |
| 3 | Multiple audiences | 600 replicas x 4 independent audiences / 1800 s = 1.33/s |
| 4 | Cold startup | 200 pods x 3 calls / 20 s = 30 calls/s |
| 5 | Secret cache hits | 1000 requests/s x 1% misses = 10 vault calls/s if no coalescing |
| 6 | Cache outage amplification | 1000/10 = 100x; bound origin calls |
| 7 | Single-flight upper demand | 300 independent processes x one refresh per 30 s = 10/s averaged |
| 8 | Little's Law | 40 acquisitions/s x 0.2 s = 8 mean concurrent acquisitions |
| 9 | Capacity headroom | 8/0.7 = 11.43, round up to 12 permits under idealized assumptions |
| 10 | Lease renewal margin | TTL 900 s, renew at 600 s, 30 s uncertainty and 60 s retry allowance leaves 210 s |
| 11 | Cache validity | min(30 s local TTL, 12 s remaining target validity) = 12 s, subtract safety margin |
| 12 | Pool cardinality | 40 pods x 2 identities x 32 max pool connections = 2560 possible sessions |
| 13 | Pool rotation peak | 40 pods x 32 old + 40 x 32 new = 2560, versus 1280 steady |
| 14 | Pool occupancy | 600 SQL calls/s x 25 ms = 15 mean concurrent operations |
| 15 | Serialized gate throughput | 4 ms gate hold => at most 250/s idealized per gate; 8 gates up to 2000/s if independent |
| 16 | Drain deadline | max in-flight 5 s + 2 s cleanup + 3 s margin = 10 s target; actual hangs require containment |
| 17 | Rotation rate | 1200 workloads / 60 updates/s = 20 s ideal provisioning time |
| 18 | Rotation reserve | 100 operations/s capacity minus 70 foreground = 30/s for rotation |
| 19 | Retry amplification | 3 layers x 3 attempts each multiplicatively = 27 leaf attempts, not 9 |
| 20 | Backoff | 100, 200, 400 ms bounds; full jitter expected total wait 350 ms, excludes execution |
| 21 | Revocation exposure | 20 operations/s x 45 s = 900 potentially affected attempts, not confirmed unauthorized effects |
| 22 | Financial exposure | 900 x SGD 125 = SGD 112,500 gross modeled exposure, not loss |
| 23 | Certificate renewal | 9000 workloads / 3600 s = 2.5 renewals/s if uniformly spread |
| 24 | Audit storage | 100 events/s x 500 B x 86400 = 4.32 GB/day raw |
| 25 | Retention | 4.32 GB/day x 90 days x 3 copies = 1166.4 GB raw |
| 26 | Recovery backlog | 300 obligations/s x 600 s = 180,000 obligations |
| 27 | Catch-up | capacity 500/s minus arrivals 300/s = 200/s spare; 180000/200 = 900 s |
| 28 | Recovery critical path | detect 30 s + fence 60 s + max(restore 180 s, identity verification 90 s) + reconcile 120 s + route 30 s = 420 s |
| 29 | Regional reserve | 2 cells x 1000/s each, one lost => 1000/s surviving; at 70% target 700/s safe modeled demand |
| 30 | Availability budget | 99.9% of 30 days permits 43.2 minutes time-based unavailability; financial integrity has no error budget |

### 7.2 Telemetry and audit design

Emit bounded metrics such as `credential_acquisition_total{provider,result}`, `credential_acquisition_duration_seconds`, `secret_refresh_total{result}`, `rotation_stage_age_seconds`, `pool_generation_draining`, `workload_authority_denied_total`, `revocation_overdue_total`. Use finite provider/result/stage labels, never secret name if unbounded, token, lease ID, request ID or customer identifier as metric label. A structured security event may include approved principal identifier, resource class, policy revision, rotation ID, stage, outcome, timestamp and correlation reference in restricted storage. No `Authorization` header, connection string, secret value, JWT payload, exception response body or config dump. Hashing low-entropy secrets is not safe redaction. Disable sensitive-data logging in EF Core; audit SDK diagnostics and HTTP logging configuration. Audit retrieval is itself privileged. Security logs are not the ledger; protect durable financial receipts separately. Alert on unexpected production credential type, repeated permission denials, expired leases, unsuccessful revocation, abnormal token endpoint load, identity assignment change and new federation mapping. Use independent audit sink and monitor its availability; loss of required audit for a privileged change should block that change.

Example PromQL (metric names correspond to proposed instrumentation, not automatically emitted SDK metrics):

```promql
sum by (provider) (rate(credential_acquisition_total{result="error"}[5m]))
max(rotation_stage_age_seconds{stage="draining"}) > 120
sum(increase(workload_authority_denied_total[5m])) > 0
```

Avoid alerting on every expected denied test in production-like environments; distinguish verified synthetic tests by bounded environment labels. Alert thresholds require workload baselines. Treat secret acquisition latency as dependency SLI, not the entire banking SLO. Report unknown outcomes and oldest pending obligations as business indicators.

### 7.3 Operational runbooks

| Incident | Immediate containment | Diagnosis and recovery evidence |
|---|---|---|
| Secret scanner finding | Restrict exposure, rotate affected credential | Verify target revocation, history cleanup and downstream access audit |
| Managed identity token failure | Fail closed for protected operations | Check intended identity, host attachment, issuer, audience and resource availability |
| Permission denied after deployment | Keep least privilege | Check principal ID, resource scope, database grant and propagation; no broad Contributor workaround |
| Vault throttle | Bound refresh and admission | Reuse clients, stagger refresh, respect documented retry guidance |
| Lease renewal failed | Stop new work before hard expiry | Verify target lease state; issue new candidate via authorized path |
| Rotation stuck before activation | Keep existing valid authority | Inspect target candidate, vault version and verification receipt |
| Activation reply lost | Do not issue new rotation blindly | Read durable rotation receipt and current gate |
| Old connections survive | Gate old principal, terminate as required | Inventory sessions, drain checked-out work, verify target denies |
| Federation trust changed | Pause affected deployment/workloads | Review issuer, subject, audience and authorized change evidence |
| SPIFFE CA rotation failure | Stop unauthorized handshakes | Verify bundles, SVID renewal, service identity and existing channels |
| Redis authentication outage | Disable optional cache path, bound fallback | Verify token refresh, ACL and reconnect capacity |
| Regional recovery mismatch | Keep financial writes fenced | Verify independent epoch, accepted history, identity mapping and key recovery |
| Suspected workload compromise | Isolate workload and revoke scoped rights | Preserve evidence, verify target/session revocation, reconcile financial outcomes |
| Telemetry exposure | Restrict log access and stop unsafe logging | Rotate exposed credentials, remove copies under approved retention process |

## 08 — Best practices and anti-patterns

| Anti-pattern | Safer engineering choice |
|---|---|
| Secrets in Git | Vault and federated bootstrap |
| Base64 treated as encryption | Encryption at rest plus RBAC |
| One identity for every service | Per privilege boundary identities |
| One shared identity across regions | Regional scoped identities and fencing |
| Production developer credential fallback | Explicit production TokenCredential |
| Client ID treated as secret | Classify identifier separately |
| Client ID confused with principal ID | Document identifier semantics |
| Directory tenant equals business tenant | Trusted mapping and membership |
| Token accepted for wrong audience | Resource-specific validation |
| Runtime identity has Contributor | Scoped data-plane permissions |
| Deployment identity can read all secrets | Separate deployment and runtime rights |
| CI trust based only on issuer | Exact subject/audience and environment protection |
| Untrusted code runs in deployment job | Isolate untrusted builds |
| Long-lived Vault root token | Narrow workload auth and policy |
| Vault expiry assumed target revocation | Verify target account and sessions |
| Key Vault version assumed target rotation | Coordinate target change |
| Delete old credential before candidate verification | Staged activation unless emergency containment |
| Emergency rotation waits for graceful drain | Contain immediately when required |
| Reuse old epoch on rollback | Advance monotonic epoch |
| New epoch supplied by HTTP caller | Trusted control plane and resource gate |
| Password change assumed session termination | Explicit pool/session controls |
| ClearPool treated as remote kill | Verify checked-out and server sessions |
| New token string in every pool key | Stable AccessTokenCallback or driver auth |
| New SDK client every request | Reuse approved clients |
| New Redis multiplexer every request | Long-lived connection with refresh |
| Unlimited secret cache fallback | Hard expiry and bounded retry |
| Unlimited waiters behind single-flight | Admission control and deadlines |
| Secret reload mutates live client | Prepare, validate, swap and drain |
| Dispose old client immediately | Reference-counted drain |
| CSI mount assumed instant reload | Verify application adoption |
| ESO sync every provider secret | Explicit minimal mapping |
| Environment variable expected to rotate live | Restart or file/SDK reload |
| Certificate chain alone grants permission | Exact workload identity authorization |
| mTLS assumed business authorization | Current resource checks |
| Log token or connection string | Allowlisted structured events |
| Secret version used as business operation ID | Stable independent operation identity |
| Retry unknown payment with new key | Receipt/provider verification |
| Restore backup enables writes immediately | Independent history and epoch check |
| Break-glass identity used routinely | Governed emergency-only access |
| PIM replaces workload identity | Separate human and machine lifecycle |
| Successful new login proves old revoked | Negative verification at target |
| Cache outage bypasses authorization | Fail closed and bound optional fallback |

## 09 — Testing and validation

Each test below is proposed, not executed. Use synthetic accounts, isolated test identities, approved subscription and explicit destructive-test authorization. Maintain test ID, configuration hash, expected result, observed result, artifacts and reviewer. A negative test must verify absence of unauthorized durable effects, not merely an HTTP status.

| ID | Test | Expected evidence |
|---|---|---|
| V01 | Inventory secret classification | Every credential has owner and target |
| V02 | Repository scan synthetic fixture | Finding without value disclosure |
| V03 | Image and artifact scan | No embedded runtime credential |
| V04 | Production credential selection | Explicit managed/workload identity |
| V05 | Missing configured identity | Startup/readiness or protected request fails closed |
| V06 | Wrong audience | Target refuses authentication |
| V07 | Wrong principal | Resource denies operation |
| V08 | Wrong business tenant | No data or financial effects |
| V09 | Relay tries financial procedure | Permission denied |
| V10 | Payment principal activates generation | Permission denied |
| V11 | Administrator role separation | No routine payment grants |
| V12 | Direct table update as runtime | Permission denied |
| V13 | G1 transfer before activation | One receipt and exact legs |
| V14 | G1 transfer after activation | 51002, unchanged accounts |
| V15 | G2 with stale epoch | 51002 |
| V16 | G2 with correct epoch | One permitted effect |
| V17 | Duplicate request after rotation | Existing event ID |
| V18 | Changed payload same request | 51003, no mutation |
| V19 | Failure after debit | Full rollback |
| V20 | Concurrent activation and transfer | Valid serialization order |
| V21 | Concurrent competing activations | Only one new epoch |
| V22 | Exact activation replay | Same historical receipt |
| V23 | Changed activation payload | Conflict |
| V24 | Lost transfer reply | Verify original receipt |
| V25 | Lost activation reply | Verify gate and audit |
| V26 | Insufficient funds | No financial effect |
| V27 | Missing destination | Debit rolled back |
| V28 | Ambient transaction | Refused |
| V29 | Old session remains alive | Resource gate still denies |
| V30 | Restored stale epoch | External recovery blocks reopening |
| V31 | Key Vault wrong role | Retrieval refused |
| V32 | Disabled candidate secret | Not adopted |
| V33 | Expired target validity | No secret returned |
| V34 | Vault network outage | No unbounded stale credential |
| V35 | Simultaneous refresh | Bounded fetch and waiters |
| V36 | Lease max TTL reached | Replace, not renew indefinitely |
| V37 | Target unreachable during revoke | Mark unverified; contain |
| V38 | Candidate target verification failure | No activation |
| V39 | Pool callback identity | Stable pool count under refresh |
| V40 | Checked-out pool connection | Drain accounted for |
| V41 | Identity generation overlap | No unauthorized new work |
| V42 | AKS incorrect subject | Exchange rejected |
| V43 | AKS wrong namespace/service account | Exchange rejected |
| V44 | Pod token injection absent | No fallback identity |
| V45 | ESO unnecessary key | Not synchronized |
| V46 | CSI file rotation | Adoption verified without value logging |
| V47 | Environment injection rotation | Restart required and verified |
| V48 | SPIFFE wrong trust domain | Connection/authorization denied |
| V49 | SPIFFE wrong service identity | Resource denied |
| V50 | CA bundle transition | Approved overlap only |
| V51 | Expired certificate | New handshake rejected |
| V52 | Existing mTLS connection after revoke | Containment verified |
| V53 | CI unapproved environment | Federation denied |
| V54 | CI deployment scope | Cannot read production secrets |
| V55 | DevOps unrelated pipeline | Service connection not authorized |
| V56 | Redis command outside ACL | Denied |
| V57 | Redis token renewal | Connection recovery measured |
| V58 | Redis outage | Bounded fallback, no financial bypass |
| V59 | Service Bus sender attempts receive | Permission denied |
| V60 | Duplicate broker delivery | One consumer effect |
| V61 | Provider credential changes | Same business reference preserved |
| V62 | Unknown settlement during rotation | Holds retained pending evidence |
| V63 | Audit sink outage | Privileged changes blocked by policy |
| V64 | Exception redaction | No credentials in logs or response |
| V65 | Metric cardinality | Bounded series under many identities |
| V66 | Rotation benchmark under load | Goodput and drain within budget |
| V67 | Regional issuer outage | No anonymous/developer fallback |
| V68 | Recovery replica missing receipt | Independent manifest detects gap |
| V69 | Emergency access exercise | Scoped approval and independent audit |
| V70 | Architecture dependency rule | Domain does not depend on credential SDK |
| V71 | Retirement with outstanding sessions | Retirement blocked or incident-contained |
| V72 | Reconciliation after chaos | Exact legs, balances, event and independent accepted history |

## 10 — Production readiness checklist

All unchecked until evidence is independently reviewed. Financial integrity and unauthorized access are hard release gates.

### Inventory and governance

- [ ] Credential inventory complete.
- [ ] Owner and rotation policy assigned.
- [ ] Secret classification approved.
- [ ] Repository and artifact scans enforced.
- [ ] No raw values in evidence.
- [ ] Deployment and runtime identities separated.
- [ ] Independent approval for identity attachment.
- [ ] PIM and emergency access tested.
- [ ] Privilege review cadence approved.
- [ ] Threat model updated.

### Identity and authorization

- [ ] Explicit production credential configured.
- [ ] Approved issuer and audience verified.
- [ ] Exact federation subject verified.
- [ ] Managed identity scope minimized.
- [ ] Business tenant mapping independent.
- [ ] Runtime data-plane grants reviewed.
- [ ] Database procedure-only permission verified.
- [ ] Broker sender and receiver separated.
- [ ] Redis ACL and TLS verified.
- [ ] SPIFFE trust domains and service policies reviewed.

### Lifecycle and recovery

- [ ] Candidate verification before activation.
- [ ] Stable rotation identity and durable state.
- [ ] Monotonic workload epoch enforced.
- [ ] Old credentials revoked at target.
- [ ] Existing sessions drained or terminated.
- [ ] Hard validity deadlines enforced.
- [ ] Refresh concurrency and retry bounded.
- [ ] No developer fallback.
- [ ] Pool generation switch verified.
- [ ] Emergency containment tested.

### Platform integration

- [ ] Vault private connectivity tested.
- [ ] Vault backup and recovery verified.
- [ ] Soft delete and purge policy approved.
- [ ] Vault dynamic lease policy tested.
- [ ] Kubernetes Secret encryption and RBAC reviewed.
- [ ] ESO minimal mapping verified.
- [ ] CSI rotation and application reload tested.
- [ ] AKS workload federation verified.
- [ ] GitHub environment and action pinning approved.
- [ ] Azure DevOps connection authorization reviewed.

### Financial and distributed integrity

- [ ] Maker-checker enforced in actual payment transaction.
- [ ] Stable business identities survive rotation.
- [ ] Exact posting reconciliation verified.
- [ ] Independent accepted manifest reconciled.
- [ ] Unknown outcome recovery tested.
- [ ] Outbox and inbox identities durable.
- [ ] Regional infrastructure fencing verified.
- [ ] Recovery epoch cannot regress.
- [ ] External provider idempotency scope verified.
- [ ] Settlement capacity protected.

### Assurance and operations

- [ ] Token and secret metrics bounded.
- [ ] Sensitive-data redaction tested.
- [ ] Security audit independently retained.
- [ ] Revocation overdue alerts tested.
- [ ] Dependency outage experiments passed.
- [ ] Concurrency and rollback tests passed.
- [ ] Benchmark baselines recorded.
- [ ] RPO and RTO exercised.
- [ ] Residual risks approved by owners.
- [ ] Production release evidence signed off.

## 11 — Architecture Decision Record — ADR-SEC-007

**Status:** Proposed. **Decision owners:** Security architecture, platform engineering, database security, payments engineering and operations. **Scope:** Phase 04 banking reference architecture.

**Context:** Earlier guides establish explicit identity, authorization, OAuth/OIDC, application protection and cryptographic custody. Distributed workloads now need resource access without persistent shared credentials, and rotations must not create conflicting financial authority or lost obligations. The platform must support cloud-native and legacy integrations, recover from identity outages and prove target-side revocation.

**Decision:** Prefer platform-managed or federated workload identities. Use distinct scoped principals for each privilege boundary and environment. Select explicit production credentials, reuse SDK clients, and verify resource-specific grants. Use dynamic leased credentials when native federation is unavailable and target lifecycle supports it; retain versioned static secrets only for justified compatibility. Protect bootstrap, deployment and recovery authority independently. Implement staged rotation with durable command identity, verified candidate, monotonic resource epoch, bounded client-generation draining and target-side revocation. Preserve business operation identity and provider references across credential changes. Keep financial authorization and effects in the authoritative transaction; Redis and remote policy caches cannot grant financial authority. Reconcile before regional promotion and after compromise containment.

**Alternatives considered:** shared static credentials (low initial effort, excessive blast radius); universal DefaultAzureCredential production chain (convenient but ambiguous identity selection); one central identity for every workload (simplifies provisioning but weakens boundaries); vault-only secret version rotation (does not rotate target or pools); mTLS-only authorization (does not establish business entitlement); immediate disposal of old clients (interrupts in-flight operations); active-active financial writers using cached leases (unsafe without proven authoritative coordination).

**Consequences:** More identities and lifecycle automation, independent approvals, temporary overlap capacity, explicit recovery evidence and potentially reduced availability during authority uncertainty. Benefits include reduced standing credentials, smaller blast radius, clearer audit, controlled recovery and financial correctness. The SQL teaching gate serializes one cell; production must evaluate finer partitioning and supported independent fencing. No guarantee of instantaneous revocation is assumed.

**Verification:** V01–V72 and the 60 readiness gates; evidence from actual target permission tests, pool/session inventory, cloud identity configuration, exact reconciliation, regional recovery and benchmark runs. Review on new resource types, new federation issuer, platform migration, privilege expansion, incident, provider contract change or observed rotation failures.

**Reusable ADR template:** title and status; context and assets; threat/requirement IDs; chosen trust bootstrap; issuer/subject/audience; target permissions; credential/lease lifecycle; rotation and revocation semantics; failure and recovery behavior; alternatives; consequences and capacity; test evidence; residual risk owner; review trigger and expiry.

## 12 — Official technical references

Selected Azure Identity, SqlClient, Azure Managed Redis, Vault database engine and SPIFFE documentation was checked for this guide. Remaining links are authoritative further-reading starting points; not individually verified in this session. Verify product versions, service capabilities, quotas and supported platforms before deployment.

1. [Azure Identity best practices](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/best-practices)
2. [Azure credential chains](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/credential-chains)
3. [Azure Identity library](https://learn.microsoft.com/en-us/dotnet/api/overview/azure/identity-readme)
4. [Managed identities overview](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
5. [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation)
6. [Application and service principals](https://learn.microsoft.com/en-us/entra/identity-platform/app-objects-and-service-principals)
7. [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview)
8. [AKS workload identity deployment](https://learn.microsoft.com/en-us/azure/aks/workload-identity-deploy-cluster)
9. [AKS Secrets Store CSI Driver](https://learn.microsoft.com/en-us/azure/aks/csi-secrets-store-driver)
10. [CSI configuration and rotation](https://learn.microsoft.com/en-us/azure/aks/csi-secrets-store-configuration-options)
11. [Key Vault overview](https://learn.microsoft.com/en-us/azure/key-vault/general/overview)
12. [Key Vault RBAC](https://learn.microsoft.com/en-us/azure/key-vault/general/rbac-guide)
13. [Key Vault security](https://learn.microsoft.com/en-us/azure/key-vault/general/security-features)
14. [Key Vault soft delete](https://learn.microsoft.com/en-us/azure/key-vault/general/soft-delete-overview)
15. [Key Vault secret rotation](https://learn.microsoft.com/en-us/azure/key-vault/secrets/tutorial-rotation-dual)
16. [Key Vault secrets SDK](https://learn.microsoft.com/en-us/dotnet/api/overview/azure/security.keyvault.secrets-readme)
17. [ASP.NET Core Key Vault configuration](https://learn.microsoft.com/en-us/aspnet/core/security/key-vault-configuration)
18. [ASP.NET Core safe app secrets](https://learn.microsoft.com/en-us/aspnet/core/security/app-secrets)
19. [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication)
20. [SqlClient AccessTokenCallback](https://learn.microsoft.com/en-us/dotnet/api/microsoft.data.sqlclient.sqlconnection.accesstokencallback)
21. [SQL connection pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling)
22. [Azure SQL Entra configuration](https://learn.microsoft.com/en-us/azure/azure-sql/database/authentication-aad-configure)
23. [EF Core performance and pooling](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics)
24. [SQL permissions](https://learn.microsoft.com/en-us/sql/relational-databases/security/permissions-database-engine)
25. [Azure Managed Redis Entra authentication](https://learn.microsoft.com/en-us/azure/redis/entra-for-authentication)
26. [Azure Managed Redis .NET](https://learn.microsoft.com/en-us/azure/redis/dotnet)
27. [Azure Managed Redis security](https://learn.microsoft.com/en-us/azure/redis/secure-azure-managed-redis)
28. [Service Bus Entra authentication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/authenticate-application)
29. [Service Bus managed identity](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-managed-service-identity)
30. [Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
31. [Azure DevOps workload federation](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/configure-workload-identity)
32. [Entra PIM](https://learn.microsoft.com/en-us/entra/id-governance/privileged-identity-management/pim-configure)
33. [Emergency access accounts](https://learn.microsoft.com/en-us/entra/identity/role-based-access-control/security-emergency-access)
34. [ASP.NET Core certificate authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/certauth)
35. [Vault database engine](https://developer.hashicorp.com/vault/docs/secrets/databases)
36. [Vault leases](https://developer.hashicorp.com/vault/docs/concepts/lease)
37. [Vault policies](https://developer.hashicorp.com/vault/docs/concepts/policies)
38. [Vault Kubernetes auth](https://developer.hashicorp.com/vault/docs/auth/kubernetes)
39. [Vault JWT auth](https://developer.hashicorp.com/vault/docs/auth/jwt)
40. [Vault seal](https://developer.hashicorp.com/vault/docs/concepts/seal)
41. [Kubernetes Secrets](https://kubernetes.io/docs/concepts/configuration/secret/)
42. [Kubernetes Secret good practices](https://kubernetes.io/docs/concepts/security/secrets-good-practices/)
43. [Kubernetes service accounts](https://kubernetes.io/docs/concepts/security/service-accounts/)
44. [External Secrets Operator](https://external-secrets.io/latest/)
45. [Secrets Store CSI Driver](https://secrets-store-csi-driver.sigs.k8s.io/)
46. [SPIFFE concepts](https://spiffe.io/docs/latest/spiffe-about/spiffe-concepts/)
47. [SPIFFE Workload API](https://spiffe.io/docs/latest/spiffe-specs/spiffe_workload_api/)
48. [SPIFFE SVIDs](https://spiffe.io/docs/latest/deploying/svids/)
49. [SPIRE overview](https://spiffe.io/docs/latest/spire-about/)
50. [GitHub OIDC with Azure](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure)
51. [Redis ACL](https://redis.io/docs/latest/operate/oss_and_stack/management/security/acl/)
52. [Redis TLS](https://redis.io/docs/latest/operate/oss_and_stack/management/security/encryption/)
53. [OWASP Secrets Management](https://cheatsheetseries.owasp.org/cheatsheets/Secrets_Management_Cheat_Sheet.html)
54. [OWASP Logging](https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html)
55. [NIST Zero Trust](https://csrc.nist.gov/pubs/sp/800/207/final)
56. [NIST Key Management](https://csrc.nist.gov/pubs/sp/800/57/pt1/r5/final)
57. [OAuth security BCP](https://www.rfc-editor.org/rfc/rfc9700)
58. [OAuth token exchange](https://www.rfc-editor.org/rfc/rfc8693)
59. [OAuth mTLS](https://www.rfc-editor.org/rfc/rfc8705)
60. [OpenTelemetry](https://opentelemetry.io/docs/)
61. [BenchmarkDotNet](https://benchmarkdotnet.org/)
62. [k6 documentation](https://grafana.com/docs/k6/latest/)

---
**Completion note:** Authoring complete; implementation and assurance remain pending. Next: Phase 04 Guide 08 — Database & Data Security.
