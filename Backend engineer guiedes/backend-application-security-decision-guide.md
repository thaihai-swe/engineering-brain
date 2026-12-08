# Guide 16 — Application Security Decision Guide

**Phase 02 · Backend Engineering Handbook** | ADR-BE-016 | Proposed baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis. Research date: 2026-12-07.

**Purpose:** select security controls by trust boundary, business invariant and failure mode, not by framework popularity. This guide uses synthetic banking data; it is not a regulatory certification or a production-ready bank. All experiments are for isolated systems you own. Pin supported dependency patches and verify platform-specific capabilities before deployment.

## 01. Core principles and mental models

Authentication establishes who or what is making a request; authorization establishes whether that principal may perform an action on a particular resource under current conditions. Accounting records what happened. A valid token proves neither ownership of an account nor that a payment is safe. Fraud screening assesses risk; it cannot replace entitlement checks or transactional controls.

| Principle | Engineering consequence | Banking example |
|---|---|---|
| Zero trust | Verify identity, device/workload and resource policy at each relevant boundary | Gateway authentication does not authorize ledger posting |
| Least privilege | Grant the minimum operations for a limited scope and duration | Worker executes settlement procedure, cannot alter roles |
| Defense in depth | Independent controls limit consequences of one failure | API authorization plus tenant keys plus restricted DB principal |
| Deny by default | New endpoints and resources start inaccessible | Explicit public catalog exception |
| Complete mediation | Check every protected operation, including retries and background jobs | Approval reevaluated against current state |
| Segregation of duties | Distinct people and privileges for conflicting actions | Maker cannot approve own payment |
| Secure defaults | Avoid opt-in protection that developers can forget | Fallback authorization policy, TLS, parameterized SQL |
| Minimize data | Collect, retain and disclose only necessary fields | Never put access tokens or account numbers in logs |
| Assume breach | Restrict blast radius, detect anomalies and rehearse recovery | Revoke workload grant and rotate keys without losing journal |
| Fail securely | Dependency failure does not grant access | Unavailable entitlement store blocks sensitive writes |

### Identity vocabulary

A principal is an authenticated subject; a claim is an assertion from a trusted issuer, not automatically a permission. A role groups capabilities; a scope expresses delegated API permission; a policy combines conditions; a resource is the object under protection. A tenant is a business isolation boundary, which may differ from an Entra directory tenant. Map `(issuer, subject)` or `(tid, oid)` to an internal immutable actor ID and approved business tenant membership. Never use email or a mutable display name as a durable identity.

### Threat versus vulnerability versus risk

A threat is a possible harmful event, a vulnerability is a weakness enabling it, and risk combines likelihood and impact in context. Track control owner, test evidence, residual risk and remediation deadline. CVSS alone does not describe bank-specific impact. A leaked read-only catalog token and a leaked settlement credential have different consequences.

## 02. Architecture and internal mechanisms

### 2.1 Trust boundaries

```mermaid
flowchart TD
    U[Customer or employee] --> IDP[Trusted identity provider]
    U --> EDGE[Gateway: TLS and admission]
    EDGE --> API[API: token validation and policies]
    API --> AUTH[Resource and tenant authorization]
    AUTH --> DOMAIN[Business invariants and risk controls]
    DOMAIN --> DB[(SQL Server: constrained procedures)]
    API --> CACHE[(Redis: derived data only)]
    API --> KV[Key Vault: workload identity]
    DB --> OUT[Transactional outbox]
    OUT --> W[Restricted worker]
    API --> AUD[Protected audit pipeline]
    W --> AUD
```

Treat browser, partner network, gateway, application, cache, database, secret store and broker as separate trust zones. Strip incoming identity headers at trusted proxies and set them only from authenticated infrastructure. Configure known proxies before trusting forwarded headers. Network reachability is not authorization. Workload identity establishes service identity, not the end user's delegated authority.

### 2.2 OAuth 2.0, OpenID Connect and PKCE

OAuth is delegated authorization; OIDC adds authentication and identity claims. An authorization server issues tokens; a resource server validates access tokens; a client obtains them. An ID token is for the client and is not an API access token. OAuth does not require JWT access tokens; opaque tokens may require introspection. Do not implement your own authorization server or token cryptography for ordinary applications.

```mermaid
sequenceDiagram
    participant B as Browser/client
    participant I as Identity provider
    participant A as API
    B->>I: Authorization request, state, nonce, PKCE challenge
    I->>B: Authenticate and consent; redirect with code
    B->>I: Code, verifier, client authentication if confidential
    I->>B: Access token and applicable ID/refresh tokens
    B->>A: Access token over TLS
    A->>A: Validate signature, issuer, audience, lifetime and permissions
    A-->>B: Authorized resource or safe error
```

PKCE uses a cryptographically random verifier and S256 challenge, binding code redemption to the initiating client. State correlates the authorization response and prevents request substitution; OIDC nonce binds the ID token to the login flow. Use the SDK to implement these checks and exact registered redirect URIs. PKCE does not replace TLS or confidential client authentication. Prefer authorization code with PKCE for interactive clients; avoid implicit and resource-owner password flows. Public clients cannot keep a client secret. Confidential web apps can use a backend-for-frontend with server-side tokens and secure cookies, plus CSRF protection.

| Flow | Identity | Typical use | Important limitation |
|---|---|---|---|
| Authorization code + PKCE | User delegated | Web, SPA, native app | Validate callback and token contract |
| Client credentials | Application | Batch/service API | App roles, not user scopes |
| On-behalf-of | Delegated user | API calls downstream API | Exchange for downstream audience, never forward arbitrary token |
| Device code | User delegated | Input-constrained trusted devices | Protect against social engineering; policy approval |
| Managed identity | Workload | Azure service accessing Key Vault/SQL | Resource role grants still required |

Access tokens are short-lived credentials for a resource; refresh tokens allow a client to obtain new access tokens under provider policy. Keep refresh tokens in a protected server-side token cache where possible, never in URLs or logs. Use provider revocation and rotation capabilities; detect token replay where supported. Revocation is not necessarily immediate for already-issued self-contained access tokens. High-risk operations need current entitlement and step-up checks. Logout does not guarantee immediate invalidation of every issued token. Use MSAL/Microsoft.Identity.Web for acquisition, refresh and consent.

### 2.3 JWT validation

A JWT commonly has base64url-encoded header, payload and signature; encoding is not encryption. Verify signature with trusted issuer metadata and approved algorithms, exact issuer/audience, expiry and not-before, and token purpose. Do not trust the token's own key URL or accept unsigned tokens. Cache trusted signing keys with bounded refresh and handle rollover. Reject wrong-audience tokens even if signed by the same issuer. Validate delegated `scp` or app `roles` according to the endpoint; avoid treating all tokens as interactive employees. Limit clock skew and monitor clock synchronization. Sender-constrained tokens/mTLS or DPoP can reduce replay where supported; not a default property of bearer tokens.

### 2.4 Entra ID, passwordless and ASP.NET Core Identity

Entra ID is a managed identity provider supporting workforce and application identities. Passkeys/FIDO2 and Windows Hello for Business can provide phishing-resistant authentication; enforce appropriate Conditional Access authentication strengths and enrollment/recovery controls. Managed identities remove application-managed credentials for supported Azure resources: system-assigned follows resource lifecycle, user-assigned is separately managed and reusable. Workload identity federation is useful for CI/CD and supported external workloads. None grants access without role assignment or resource permissions.

ASP.NET Core Identity is a membership system for accounts, password hashing, lockout, recovery, MFA, cookies and related services. It is not by itself an enterprise OIDC authorization server. Prefer a managed identity provider for enterprise federation; use Identity when the application must own user lifecycle. Use the built-in password hasher (versioned PBKDF2 implementation), monitor cost and rehash on upgrade; never store plaintext, reversible passwords or fast unsalted hashes. Protect reset tokens, rate limit and avoid account enumeration. Use adaptive MFA and recovery governance; do not impose arbitrary periodic password changes in place of compromise detection.

### 2.5 Authorization models

| Model | Question | Example |
|---|---|---|
| Claims | Does a trusted identity assert required attribute? | Employee identity present |
| RBAC | Does principal hold required role? | Payment.Approver |
| ABAC | Do actor/resource/environment attributes satisfy policy? | Same tenant, amount under approval limit, active employment |
| Resource-based | May actor act on this object? | Account belongs to actor's authorized portfolio |
| Relationship-based | Is a relevant relationship present? | Delegated signing authority for corporate customer |
| Policy-based | Can requirements be composed and tested? | Scope AND active role AND maker differs from checker |

Do not equate role membership with object authorization. Perform a tenant-scoped lookup before exposing existence, then evaluate resource policy. Use a stable 404 policy for concealed resources; return 403 for known resources where disclosure is permitted. Revalidate mutable entitlements in the transaction for high-risk writes; token claims alone may be stale. Policy decisions cached in Redis are advisory unless the security contract explicitly tolerates revocation lag.

### 2.6 OWASP Web Top 10 (2025) and API Top 10 (2023)

These are awareness taxonomies, not exhaustive security checklists. The official OWASP projects currently identify these editions [R1–R2].

| Web 2025 category | Control and test focus |
|---|---|
| A01 Broken Access Control | Default deny, resource policies; cross-tenant negative tests |
| A02 Security Misconfiguration | Harden production flags, headers, proxies, admin interfaces |
| A03 Software Supply Chain Failures | Lock dependencies, SBOM, provenance, scan build pipeline |
| A04 Cryptographic Failures | TLS, approved algorithms, key lifecycle, recovery |
| A05 Injection | Parameterized SQL, contextual encoding, allowlisted interpreters |
| A06 Insecure Design | Threat modeling and invariant enforcement |
| A07 Authentication Failures | MFA, token validation, session security, rate limits |
| A08 Software or Data Integrity Failures | Signed artifacts, trusted update paths, verified messages |
| A09 Security Logging and Alerting Failures | Structured, redacted, protected audit and alerts |
| A10 Mishandling of Exceptional Conditions | Fail closed, rollback, bounded retries, safe errors |

| API 2023 category | Control and test focus |
|---|---|
| API1 Broken Object Level Authorization | Tenant/resource check for every ID |
| API2 Broken Authentication | Token lifetime, issuer, audience and login protections |
| API3 Broken Object Property Level Authorization | Allowlisted DTOs and response projections |
| API4 Unrestricted Resource Consumption | Request limits, bounded queues, query caps |
| API5 Broken Function Level Authorization | Policies on admin and approval actions |
| API6 Unrestricted Access to Sensitive Business Flows | Velocity, quotas, fraud signals, step-up |
| API7 Server Side Request Forgery | Destination allowlist and egress controls |
| API8 Security Misconfiguration | Secure defaults and drift checks |
| API9 Improper Inventory Management | Inventory versions and retire obsolete endpoints |
| API10 Unsafe Consumption of APIs | Validate upstream data, TLS, timeout and response bounds |

### 2.7 Attack classes and defenses

* SQL injection: parameterize all values, allowlist identifiers/order expressions that cannot be parameterized, use least-privilege DB principals. EF LINQ is normally parameterized; raw interpolated strings must use safe APIs. Never assume stored procedures are automatically safe if they concatenate dynamic SQL.
* XSS: context-specific output encoding (HTML, attribute, URL, JavaScript), avoid unsafe HTML APIs, sanitize approved rich text with a maintained library, use CSP as additional defense. JSON is not inherently safe when inserted into HTML. HttpOnly cookies reduce token theft but cannot prevent actions by injected scripts.
* CSRF: browser automatically sends cookies; require antiforgery token for state-changing cookie-authenticated requests, use Secure/HttpOnly/SameSite appropriately and validate origins as additional protection. GET must not mutate. Bearer tokens explicitly attached by client change the threat model; XSS still matters.
* SSRF: avoid arbitrary outbound URLs. Use configured destinations, strict schemes/hosts/ports, DNS and redirect controls, block private/link-local/metadata destinations where inappropriate, enforce network egress policy and bound responses. String validation alone cannot defeat DNS rebinding; validate resolved addresses at connection time or use controlled egress proxy. Test with local fake services only.
* CORS: browser cross-origin read policy, not authentication or CSRF protection. Explicit origins, methods and headers; never combine wildcard origin and credentials. Non-browser clients ignore CORS.
* Mass assignment: request DTO contains only editable fields; map explicitly. Tenant, owner, role, approval state and balance are server-controlled. Filter output properties too.
* BOLA: IDs are references, not capabilities. Every GET/PATCH/DELETE and batch ID requires resource authorization. GUID unpredictability is not a substitute.

### 2.8 Encryption, hashing and key lifecycle

| Mechanism | Protects | Does not protect |
|---|---|---|
| TLS 1.2/1.3 | Transport confidentiality/integrity | Compromised endpoints |
| mTLS | Both peers authenticated by certificates | Business-level authorization |
| SQL TDE | Database files/logs/backups at rest | Authorized SQL reads or compromised app |
| Always Encrypted | Selected column plaintext from database engine in supported scenarios | Compromised authorized client; some inference under deterministic mode |
| Data Protection | Application payloads/cookies with purpose isolation | General long-term archival key management |
| Hash | Integrity fingerprint | Confidentiality or authenticity by itself |
| HMAC | Integrity/authenticity with shared key | Nonrepudiation between parties sharing key |
| Password KDF | Slow verification of password guesses | Weak passwords or online abuse alone |
| Digital signature | Authenticity/integrity under key trust | Data secrecy |

Use vetted AEAD such as AES-GCM with unique nonce per key and associated context, only through reviewed libraries. Prefer managed envelope encryption (data key wrapped by Key Vault key). Separate secrets, encryption keys, signing keys and Data Protection ring. Inventory key IDs, usage, cryptoperiod, owners and recovery. Rotate writes to new key, retain old keys for authorized decrypt/verify until migration and retention allow retirement; revoke compromised keys through incident policy, not routine deletion. Test restore of historical ciphertext and backups. TDE certificate/key backup is essential for database restore. SQL Ledger offers tamper evidence with independent digest storage and verification; it is not proof that a transaction was legitimate [R7–R9].

```mermaid
flowchart LR
    P[Plaintext] --> E[AEAD with data key]
    E --> C[Ciphertext plus key ID and nonce]
    D[Data key] --> W[Wrap with Key Vault key]
    W --> C
    C --> R[Authorized decrypt with historical key]
```

Data Protection protects short-lived app payloads, authentication cookies and antiforgery tokens. Share key ring and application name among replicas of the same application; isolate unrelated apps. Persist keys durably and protect at rest explicitly when changing persistence provider. Redis eviction or loss of ring can invalidate cookies; prefer durable storage for keys, independent of disposable cache. Do not put plaintext refresh tokens in general shared caches.

### 2.9 STRIDE and secure SDLC

```mermaid
flowchart LR
    A[Identify assets and actors] --> B[Draw data flow and trust boundaries]
    B --> C[STRIDE per flow and store]
    C --> D[Rank business impact and likelihood]
    D --> E[Assign controls and owners]
    E --> F[Verify tests and evidence]
    F --> G[Review changes and incidents]
    G --> B
```

| STRIDE | Example threat | Control | Evidence |
|---|---|---|---|
| Spoofing | Impersonated approver | Trusted token + MFA policy | Invalid issuer tests |
| Tampering | Modified amount after approval | Immutable instruction, version-bound approval | Mutation rejected |
| Repudiation | Operator denies approval | Durable actor audit, protected sink | Reconcile audit/receipt |
| Information disclosure | Tenant A reads tenant B | Resource check and composite keys | Negative access tests |
| Denial of service | Excessive statement requests | Rate limits, bounded query cost | Load test and 429 |
| Elevation of privilege | Maker grants own checker role | Restricted role administration and dual control | Role change audit |

SDLC: threat model at design, security acceptance criteria, peer review, SAST/SCA/secret scans, SBOM and signed artifacts, CI identity federation, IaC policy checks, isolated DAST, migration privilege review, release approvals, runtime monitoring and incident exercises. Treat scanner findings as inputs to triage, not certification. Maintain vulnerability response SLA by severity and exposure, emergency patch process, and dependency inventory.

## 03. Capability comparison matrices

| Identity mechanism | Best fit | Secret handling | Avoid when |
|---|---|---|---|
| OIDC + cookie | Server-rendered web/BFF | Server token cache, protected cookie | Native service RPC |
| OAuth bearer access token | APIs and native clients | Client acquires token via SDK | Used as a persistent session record |
| Managed identity | Azure workload | Platform manages credential | Unsupported resource/platform |
| Federated workload identity | CI and external workloads | Short-lived assertion exchange | Untrusted federation subject |
| Client certificate | Partner/workload authentication | Private key protected and rotated | Certificate lifecycle unavailable |
| ASP.NET Core Identity | Local account lifecycle | KDF hashes, protected recovery | Federation alone meets need |
| API key | Narrow machine integration, legacy | Secret vault, rotation | User authentication or broad financial access |

| Control | Scope | Revocation/failure behavior | Cost |
|---|---|---|---|
| JWT validation | Per request | Cached signing keys; token lifetime | Local signature CPU |
| Resource policy | Per object | Policy freshness required | DB/authorization lookup |
| Transactional entitlement check | Sensitive mutation | Serialized against revocation | Locks and transaction time |
| RLS | Database rows | Policy evaluated in SQL | Predicate selectivity and complexity |
| Composite FK | Referential tenant isolation | Atomic constraint | Index/write overhead |
| Redis throttling | Cross-replica admission | Explicit outage policy | Network and memory |
| Audit sink | Evidence | Buffered durable delivery or fail closed per policy | Storage and ingestion |

| Data protection choice | Use | Recovery prerequisite |
|---|---|---|
| TDE | Media and backup theft | Restore certificate/key and database |
| Always Encrypted randomized | Sensitive exact values not queried ordinarily | Client driver and key access |
| Always Encrypted deterministic | Equality search if leakage accepted | Key access and documented inference risk |
| Secure enclaves | Approved richer protected operations | Supported platform, attestation as applicable |
| RLS | Row filtering/blocking | Correct trusted identity context |
| Dynamic Data Masking | Reduce accidental display | Not a substitute for encryption/permissions |
| Ledger | Tamper evidence | Independent digests and verification |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Identify caller] --> B{Human or workload?}
    B -->|Human| C[OIDC authorization code plus PKCE]
    B -->|Workload| D{Supported managed identity?}
    D -->|Yes| E[Managed identity plus resource grant]
    D -->|No| F[Federation or certificate credential]
    C --> G[Validate token or protected session]
    E --> G
    F --> G
    G --> H{Access to specific resource?}
    H -->|Yes| I[Resource and tenant policy]
    H -->|No| J[Endpoint permission policy]
    I --> K{Sensitive mutation?}
    J --> K
    K -->|Yes| L[Recheck current entitlement and invariant in transaction]
    K -->|No| M[Return authorized minimized DTO]
    L --> N[Audit durable result]
```

Decision sequence: classify data and effect; identify trust boundary; select identity flow; verify tenant and resource ownership; decide revocation freshness; choose transactional controls; document residual risk and tests. Use a separate decision record when introducing custom cryptography, cross-tenant support impersonation, public financial APIs or authorization caching. A security boundary must remain valid even when the gateway, cache or UI is bypassed.

Example scoring (illustrative, 1–5): managed IdP vs custom password/token service for an employee banking portal. Weight phishing resistance 30%, lifecycle 25%, integration 20%, operational cost 15%, portability 10%. Managed scores 5/5/4/4/3 => 4.45; custom scores 2/2/3/1/4 => 2.25. Recalculate with actual evidence; mandatory controls override score.

## 05. Practical implementation examples and laboratories

### Lab A — Environment, trust and identity setup

Use a disposable SQL Server 2022 instance, Redis with ACL/TLS for remote environments, .NET 10 SDK and a dedicated test Entra tenant/app registration. Never use live customer data. Install packages from approved sources, lock resolved versions and restore in locked mode in CI.

```bash
dotnet new web -n SecurityLab -f net10.0
cd SecurityLab
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.0.*'
dotnet restore --use-lock-file
```

Floating patches above are bootstrap examples only; review resolved versions and commit packages.lock.json, then use `dotnet restore --locked-mode`. Configure Entra API app registration with delegated scope `Payments.Access`, v2 access tokens, and a separate public test client with registered redirect URI and delegated consent. Restrict the API to the approved directory; obtain tokens using MSAL authorization code + PKCE, not self-generated tokens in production. Set `Auth__Authority`, `Auth__Audience`, `Auth__DirectoryId`, `ConnectionStrings__Bank` using secure configuration. Audience must match the actual API token contract. Local SQL connection may use a development certificate trusted by client; never normalize `TrustServerCertificate=True` for production. Use HTTPS development certificate for loopback.

### Lab B — Database boundary and maker-checker transaction

Synthetic internal transfer in SGD minor units, fixed account universe. Maker creates immutable instruction; separate checker approves and posts it atomically. Membership row lock serializes permission revocation with sensitive writes; account locks are acquired in ascending ID order. All role changes and other account writers must follow compatible protocols. Application authenticates the caller; database receives trusted mapped actor ID, not arbitrary HTTP body data. A compromised application principal can impersonate actors at this boundary: consider per-user delegation or signed requests and independent controls for stronger threat models.

```sql
CREATE DATABASE SecurityDecisionLab;
GO
ALTER DATABASE SecurityDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE SecurityDecisionLab;
GO
CREATE TABLE dbo.Member(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 CanMake bit NOT NULL, CanCheck bit NOT NULL, Active bit NOT NULL,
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
 Action varchar(20) NOT NULL, OccurredUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL, PRIMARY KEY(TenantId,PaymentId,EventType));
-- Replace the first two UUIDs with test users' approved internal IDs.
INSERT dbo.Member VALUES
 (1,'11111111-1111-1111-1111-111111111111',1,1,1),
 (1,'22222222-2222-2222-2222-222222222222',0,1,1),
 (2,'33333333-3333-3333-3333-333333333333',1,1,1);
INSERT dbo.Account VALUES
 (1,1,100000,'11111111-1111-1111-1111-111111111111'),
 (1,2,50000,'22222222-2222-2222-2222-222222222222'),
 (2,1,90000,'33333333-3333-3333-3333-333333333333');
GO
CREATE OR ALTER PROCEDURE dbo.CreatePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Caller transaction not supported',1;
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
 IF @@TRANCOUNT<>0 THROW 51000,'Caller transaction not supported',1;
 DECLARE @maker uniqueidentifier,@checker uniqueidentifier,@state varchar(12),
  @version binary(8),@src int,@dst int,@amount bigint,@lo int,@hi int,@dummy bigint;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
     WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanCheck=1)
     THROW 51002,'Not authorized',1;
  SELECT @maker=MakerId,@checker=CheckerId,@state=State,@version=Version,
    @src=SourceId,@dst=DestinationId,@amount=AmountMinor
  FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @maker IS NULL THROW 51004,'Not found',1;
  IF @maker=@ActorId THROW 51002,'Not authorized',1;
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
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action)
    VALUES(@TenantId,@PaymentId,@ActorId,'Approved');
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
 AND ((m.CanMake=1 AND p.MakerId=@ActorId) OR m.CanCheck=1);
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

Ownership chaining lets same-owner static procedures access underlying tables without granting direct DML to the caller. Do not grant db_owner or broad schema execute. For production, split maker/checker workload principals when warranted, add portfolio/amount limits and approval expiry, explicit risk decisions, revocation of maker authorization at posting if required by policy, and immutable external audit. Lab checker entitlement is tenant-wide; this is intentionally simplified. Lab lock order reduces common deadlocks but does not eliminate them (create locks account before payment; approval locks payment before account). Treat deadlock as bounded whole-operation retry with original ID. The receipt here is the immutable payment identity and posted state; preserve it across retries. Unknown outcomes are verified from primary, not cache. Denied attempts are logged separately from rolled-back transactions; success audit is atomic with business effects.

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

The example returns broad 503 for unclassified SQL errors conservatively; production must log safe diagnostic category, classify permanent faults versus transient/unknown outcomes, add bounded retries and trace IDs, and avoid exposing internal messages. No custom tokens, secrets, or bypass endpoints are included. Use an authorized test client to POST a stable GUID and then GET the returned base64 version. Maker attempts approve => 403. Checker approves using version => 204; repeated identical approval by same checker => 204 with no additional posting. Third actor without membership => no access. Wrong issuer/audience, expired or tampered token => 401; valid token missing scope => 403. Request body cannot grant role or change tenant. Add strict unknown JSON member handling if contract requires rejection rather than ignoring extras. Use server rate limits and request-size bounds before deployment.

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

### Lab E — Browser, API and outbound protections

For a separate cookie-authenticated UI/BFF, use OIDC middleware or Microsoft.Identity.Web and configure cookies Secure, HttpOnly and suitable SameSite; keep state/nonce handling in middleware. Register `AddAntiforgery` and use antiforgery middleware for supported endpoints, MVC `[ValidateAntiForgeryToken]` or global auto-validation filter, and explicit `IAntiforgery.ValidateRequestAsync` for custom JSON handlers where needed. Never assume all Minimal API JSON posts automatically validate antiforgery. Render through Razor encoding; use restrictive CSP with nonce for required scripts. CORS example for a bearer API: `AddCors(o => o.AddPolicy("ui", p => p.WithOrigins("https://ui.example.invalid").WithMethods("GET","POST").WithHeaders("Authorization","Content-Type")))`; call UseCors before authorization (after routing). Do not enable credentials unless intentionally needed. Cookie UI needs separate policy and CSRF tests.

For outbound fraud queries, configure a fixed typed HttpClient base address; reject untrusted path segments containing separators and use approved identifier format. Disable automatic redirects or verify each hop, enforce TLS and egress allowlist, bound response size, set a deadline. Test with a local mock that attempts to redirect to another local service, confirm egress blocks it. No internet targets are necessary. Parameterize SQL using SqlParameter or EF `FromSql` interpolation (not concatenated FromSqlRaw). Test names with apostrophes as ordinary input; verify exact matching and no unexpected command effects.

### Lab F — Azure Key Vault, workload identity and key rotation

For Azure hosting, assign managed identity and minimum Key Vault roles (secret reader if reading secrets, crypto user only if wrap/unwrap needed). Set SQL authentication to supported Entra managed identity for Azure SQL; on-prem SQL Server 2022 requires its own supported identity configuration, not an assumed managed identity connection string. Use local developer identity only for dev. Never log connection strings. In production prefer explicit ManagedIdentityCredential; DefaultAzureCredential is convenient locally but its credential chain must be constrained in deployed environments.

```csharp
// Separate Azure deployment extension; packages Azure.Identity and Azure.Security.KeyVault.Secrets.
using Azure.Identity;
using Azure.Security.KeyVault.Secrets;
var credential = new ManagedIdentityCredential(); // system-assigned identity
var vault = new SecretClient(new Uri("https://approved-vault.vault.azure.net/"),credential);
var secret = await vault.GetSecretAsync("partner-api-key", cancellationToken: ct);
// Use secret.Value.Value only in the authorized client; never print it.
```

The vault name is a placeholder. Grant network connectivity/private endpoint DNS as applicable. Prefer direct token credentials instead of secrets when supported. Test rotation by introducing version B, updating writers, verifying A/B readers, monitoring old-key use then retiring A after approved retention. Test vault unavailable: do not fall back to embedded credentials. Cache secrets only for approved bounded duration and handle revocation; rotate dependent connections safely. For Data Protection, use `AddDataProtection().SetApplicationName("BankPortal")` plus durable Blob key persistence and Key Vault key protection (packages Azure.Extensions.AspNetCore.DataProtection.Blobs/Keys). Use versionless Key Vault key URI for rotation and retain old versions. Validate replica A cookie decrypts on B and after restart; separate app name cannot decrypt. Redis key-ring provider is available but requires durable, non-evicting protected storage; do not share disposable cache.

### Lab G — Redis and admission control

Redis is for derived reference data and advisory velocity counters, not authorization or authoritative funds. Use ACLs per workload, TLS, private network, bounded TTL, separate environments, tenant-scoped keys and no raw PII. Do not share key prefixes as the only access boundary; Redis ACL/key patterns or dedicated instances enforce real separation. Use fixed-window limiter only as a simple baseline; sliding/token bucket reduces boundary bursts. ASP.NET Core rate limiting can protect each replica independently; cluster-wide limits require coordinated admission or gateway.

```csharp
// Example independent local admission policy, register before Build.
using System.Threading.RateLimiting;
b.Services.AddRateLimiter(o =>
{
    o.RejectionStatusCode=429;
    o.AddPolicy("payment",ctx=>RateLimitPartition.GetFixedWindowLimiter(
        ctx.User.FindFirst("oid")?.Value ?? "anonymous", _=>new FixedWindowRateLimiterOptions
        {PermitLimit=10,Window=TimeSpan.FromMinutes(1),QueueLimit=0,AutoReplenishment=true}));
});
// After routing and authentication: app.UseRateLimiter();
// Apply .RequireRateLimiting("payment") to sensitive endpoints.
```

Distributed Redis example using StackExchange.Redis: single-key Lua script increments counter and sets expiry on first increment atomically; use approved fixed key namespace derived from verified actor. TTL anchored to first request. Script atomic on one primary, but failover can lose updates. Do not claim strict global compliance limits from this alone.

```lua
local n = redis.call('INCR', KEYS[1])
if n == 1 then redis.call('PEXPIRE', KEYS[1], ARGV[1]) end
return n
```

Call via `IDatabase.ScriptEvaluateAsync` with one RedisKey and TTL argument; compare result to threshold. Bound cardinality, TTL and Redis timeout. On Redis failure, sensitive writes use authoritative SQL limits or reject; low-risk public reads may use bounded local fallback. Never silently bypass an essential fraud or authorization policy. Do not store bearer or refresh tokens in shared general cache. For financial fraud detection, use velocity, device risk, beneficiary change and unusual amount signals, but require human review for ambiguous cases and measure false positives; don't automatically infer wrongdoing from a single score.

### Lab H — Multi-session financial and authorization tests

Run as a lab administrator to seed and inspect, then repeat API procedure calls under the constrained user. Each scenario starts from a fresh disposable fixture or uses a new payment ID with sufficient opening funds. Do not reset a real ledger. The UUIDs below refer to Lab B fixture values.

```sql
USE SecurityDecisionLab;
DECLARE @id uniqueidentifier='aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa';
EXEC dbo.CreatePayment 1,'11111111-1111-1111-1111-111111111111',@id,1,2,12500;
SELECT PaymentId,State,Version FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id;
-- Maker also has CanCheck=1, so distinct-person control is tested independently.
DECLARE @v binary(8)=(SELECT Version FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id);
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'11111111-1111-1111-1111-111111111111',@id,@v;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS Expected51002; END CATCH;
-- Inject failure after debit, prove no partial effects.
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v,1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS Expected51006; END CATCH;
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
-- Expect 100000 and 50000, payment still Pending.
EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v;
EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v;
-- Expect 87500 and 62500, two postings, one Approved audit and one outbox event.
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
SELECT * FROM dbo.Posting WHERE TenantId=1 AND PaymentId=@id;
```

**Concurrent duplicate approval:** create a fresh pending payment, copy its version from a trusted lab connection, start two sessions with same checker and same version. Both may return success but exactly one journal effect commits. To make blocking visible, session A begins an administrator transaction and acquires an UPDLOCK on the target payment row, session B calls ApprovePayment, then A rolls back to release. Do not wrap the procedure itself in A's transaction because it rejects ambient transactions. Check `sys.dm_exec_requests.blocking_session_id` from a third authorized diagnostic session. Repeat with two distinct authorized checkers (seed a new approved member): one posts, other gets 51003. Verify no self approval even if roles overlap.

**Revocation:** session A begins a transaction, updates checker Active=0, waits for session B to call ApprovePayment; B should block on membership row. Commit A; B should reject. Restore membership through lab admin for next scenario. Reverse ordering: approval may commit first if it obtained membership lock before revocation; this is the documented serialization boundary, not instantaneous revocation at request arrival.

**Competing payments:** create two pending payments each 80000 against source balance 100000, use two sessions for approval. At most one may post; the other fails funds check or may encounter a deadlock and require bounded replay. Keep identities stable; never generate new ID on uncertain outcome. Verify source nonnegative and destination movement exact. Simulate lost acknowledgement by discarding a successful response in a test client; read authorized receipt and repeat original request, verify counts unchanged. For real transport fault injection use an isolated proxy or connection termination at controlled checkpoints, not production traffic.

**Reconciliation:** totals alone cannot prove correctness. Check per payment posting directions, count, amount, distinct approver, audit and outbox. The following queries must return zero rows after successful tests.

```sql
SELECT p.TenantId,p.PaymentId
FROM dbo.Payment p LEFT JOIN dbo.Posting j
 ON j.TenantId=p.TenantId AND j.PaymentId=p.PaymentId
GROUP BY p.TenantId,p.PaymentId,p.State,p.SourceId,p.DestinationId,p.AmountMinor
HAVING (p.State='Posted' AND (COUNT(j.AccountId)<>2 OR SUM(j.DeltaMinor)<>0
 OR SUM(CASE WHEN j.AccountId=p.SourceId AND j.DeltaMinor=-p.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN j.AccountId=p.DestinationId AND j.DeltaMinor=p.AmountMinor THEN 1 ELSE 0 END)<>1))
 OR (p.State='Pending' AND COUNT(j.AccountId)<>0);
SELECT p.TenantId,p.PaymentId FROM dbo.Payment p WHERE p.State='Posted' AND
 (p.CheckerId=p.MakerId OR NOT EXISTS(SELECT 1 FROM dbo.SecurityAudit a WHERE a.TenantId=p.TenantId
 AND a.PaymentId=p.PaymentId AND a.ActorId=p.CheckerId AND a.Action='Approved') OR
 NOT EXISTS(SELECT 1 FROM dbo.Outbox o WHERE o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId AND o.EventType='PaymentPosted'));
```

Reconcile each account against opening balance plus signed postings, and reconcile against independent external confirmations for real settlement. The lab implements internal posting only, not external payment-rail settlement.

### Lab I — Security test automation and architecture enforcement

Use xUnit and WebApplicationFactory with real SQL Server integration tests (disposable test database); replace authentication only in isolated test host to generate deterministic principals. Separate tests against actual configured Entra tokens for signature, issuer, audience and expiry. A fake authentication handler does not test JWT validation. Never include a production header-to-principal bypass. Run the app with the constrained database principal and verify direct table access fails while procedure execution succeeds.

```csharp
// Unit test in an xUnit project referencing the application.
using Xunit;
using System.Security.Claims;
using Microsoft.AspNetCore.Authorization;
public class ResourceTests
{
    [Fact] public async Task CrossTenantOwnershipDoesNotGrantAccess()
    {
        var actor=Guid.NewGuid();
        var tenant=new TenantContext(1,actor);
        var resource=new AccountRow{TenantId=2,AccountId=1,OwnerId=actor};
        var req=new OwnAccount();
        var principal=new ClaimsPrincipal(new ClaimsIdentity(
            new[]{new Claim("oid",actor.ToString())},"Test"));
        var context=new AuthorizationHandlerContext(new[]{req},principal,resource);
        await new OwnAccountHandler(tenant).HandleAsync(context);
        Assert.False(context.HasSucceeded);
    }
}
```

Production solution structure: Domain has no ASP.NET, EF, Redis, SQL or Azure dependencies; Application owns policy interfaces and typed actor context; Infrastructure implements SQL/Redis/Key Vault adapters; API is composition root and maps external DTOs. Enforce dependency direction via project references and assembly tests. For example, in a split solution assert `typeof(PaymentAggregate).Assembly.GetReferencedAssemblies()` contains none of Microsoft.EntityFrameworkCore, Microsoft.AspNetCore, StackExchange.Redis, Microsoft.Data.SqlClient; also enforce transitive dependencies and source analyzers. The single-project lab does not prove those boundaries; split it as the exercise. CI tests inspect endpoint metadata for explicit anonymous exceptions, prohibit IgnoreQueryFilters outside reviewed admin adapters, scan for raw SQL interpolation, require approved authorization on all mutation routes and validate migrations do not expand grants.

### Lab J — Failure injection and benchmarking

Use isolated test environment with synthetic data. Establish baseline then vary one dependency at a time: identity discovery temporarily unavailable (known cached keys may still validate until configured limits; unknown keys fail closed); Key Vault access revoked; Redis stopped; SQL connection dropped; entitlement revoked during approval; audit exporter down; process terminated after commit. Record hypothesis, start/end, telemetry, expected control, observed result, rollback plan and owner. Use fault proxy or test doubles to exercise failure modes; never disrupt shared production infrastructure. A valid response alone is insufficient: verify durable effects and security invariants after recovery.

Measure JWT validation CPU and metadata refresh separately, policy lookup latency, Redis throttler latency, SQL procedure reads/locks, end-to-end p50/p95/p99, 401/403/429 rates, audit queue lag and false rejection. Compare identical secure semantics: never benchmark a bypass and declare it a deployable optimization. Use load generator with bounded concurrency and pre-acquired test tokens; separate token acquisition load from API load. Use `SET STATISTICS IO,TIME ON`, actual execution plans, Query Store and application traces. Record hardware, versions, cardinality, cache warmness, TLS configuration and concurrency. No measured values are supplied.

## 06. Enterprise scenarios

| Scenario | Required design | Failure response |
|---|---|---|
| Retail account inquiry | Delegated identity, object ownership, no-store DTO | Deny unknown entitlement; no cached sensitive fallback |
| Corporate dual approval | Separate actor identity, approval bound to immutable instruction | Revoke pending approval when policy or instruction changes |
| High-value transfer | Step-up authentication, risk review, daily guard row, atomic posting | Hold or reject, not bypass screening |
| Partner API | Client credentials/certificates, app roles, per-partner limits | Isolate credential, revoke and reconcile |
| Background settlement | Workload identity, scoped procedure grants, durable receipts | Retry safely; unknown rail outcome reconciled |
| Support access | Just-in-time role, case ID, explicit purpose, read-only mask | Audit and automatically expire grant |
| Tenant onboarding | Approved directory mapping, composite keys, separate config | Fail closed until mapping established |
| Fraud review | Risk features, human review, documented thresholds | Investigate anomalous signals, measure false positives |
| Key compromise | Inventory, revoke, rotate and verify dependent systems | Incident playbook and historical decrypt policy |
| Data subject request | Retention classification and governed deletion | Preserve legally required records, minimize identity linkage |

```mermaid
stateDiagram-v2
    [*] --> Pending: Maker submits
    Pending --> Pending: Invalid checker or transient failure
    Pending --> Posted: Distinct checker and atomic controls pass
    Posted --> Posted: Idempotent replay
    Posted --> [*]
```

Production lifecycle extends Pending with ReviewRequired, Rejected, Expired, Cancelled, SubmittedToRail, OutcomeUnknown and Settled. Immutable instruction version, approval timestamp, policy version, amount/currency and beneficiary must be bound to approval. Changing any material term creates a new approval obligation. Distinguish actual settlement confirmation from local debit. Compensating transactions require their own authority, evidence and durable identity. Do not edit prior journal entries to hide mistakes. Maker-checker must apply to administrator and role changes too; separate deployer, DB admin, key custodian and auditor. Emergency access requires break-glass controls, limited duration, monitoring and post-event review.

## 07. Performance, security and operations

### Capacity calculations (illustrative only)

At 2,000 requests/s, signature validation costing 0.15 ms CPU/request consumes 0.30 CPU cores on average. A 2 ms authorization lookup occupies about 4 concurrent connections (Little's Law), excluding query queues. If 20% of requests mutate and hold a transaction for 30 ms, average write connections occupied = 2,000 × 0.2 × 0.030 = 12. Size against p99, peaks, pool fragmentation and database capacity rather than averages alone.

For Redis per-actor limiter with 100,000 active actors, measured 160 bytes per entry, fragmentation 1.2 and target utilization 70%, modeled primary allocation = 100,000 × 160 × 1.2 / 0.7 = 27.43 MB decimal, before buffers, persistence, replication and failover overhead. A million attacker-generated keys can defeat this assumption: authenticate first, bound namespace/cardinality and rate limit anonymous sources separately. Do not partition by arbitrary untrusted strings.

Audit sizing: 500 events/s × 600 bytes × 86,400 = 25.92 GB/day raw; 90 days = 2.3328 TB before indexes, copies, compression and retention tiers. Separate business audit retention from diagnostic logs. Never sample required audit events; traces may be sampled under policy. Include actor internal ID, tenant, action, resource reference, decision, reason category, timestamp, policy version, trace ID and outcome certainty. Use structured fields; do not record tokens, passwords, full payloads, raw SQL parameters, sensitive balances or unapproved personal data. Sanitize untrusted log strings and bound lengths. Protect logs from tampering, restrict reader roles, monitor ingestion gaps and export independent digests if using ledger.

### Benchmark worksheet

| Experiment | Measure | Acceptance evidence |
|---|---|---|
| JWT signature validation warm/cold | CPU, allocations, metadata calls | Invalid tokens never accepted |
| RBAC vs resource lookup | p95, SQL reads | Equivalent entitlement semantics |
| EF tenant predicate index | Actual rows/read counts | No cross-tenant leak |
| Maker-checker contention | TPS, locks, deadlocks | Exactly one posted effect |
| Redis rate limiter | latency, key count, failover | Bounded load and documented loss behavior |
| TLS/mTLS | handshake and reused connection latency | Correct trust validation |
| Key rotation | errors, old/new decrypt success | No unintended session/data loss |
| Audit throughput | durable lag, storage, dropped events | Required events complete |
| Dependency outage | rejection/recovery, pool usage | No fail-open or duplicate posting |

Fill baseline, changed design, p50/p95/p99, TPS, CPU, allocations, DB reads, errors and invariant violations from actual runs. Define SLOs from business requirements; example target p95 under 200 ms for read API is an assumption, not a measured result. Security must not be disabled to meet latency objectives.

### Runtime monitoring and runbooks

| Incident | Detection | Response and recovery evidence |
|---|---|---|
| Token validation failures spike | 401 by reason category | Check clock, issuer/audience config, trusted metadata rollover; do not disable checks |
| Cross-tenant access suspected | Denied object requests or audit alert | Restrict affected principal, preserve evidence, assess scope, verify isolated reads |
| Credential leaked | Secret scan or abnormal use | Revoke, rotate, inspect historical use, verify dependent workloads |
| Key Vault unavailable | Secret/token acquisition errors | Use only approved bounded cached material or fail closed; restore identity/network |
| Redis outage | latency, errors, eviction | Bounded admission fallback or reject; reconcile authoritative limits |
| Maker-checker conflict | 403/409, audit anomaly | Inspect actors and instruction version; never override via direct DML |
| Unknown payment outcome | timeout after possible commit | Query primary receipt; same identity replay; reconcile journal and external rail |
| Audit sink unavailable | ingestion lag/gaps | Preserve durable audit; restrict operations when required evidence unavailable |
| Supply chain compromise | provenance or vulnerability alert | Quarantine artifact, revoke CI credentials, rebuild trusted version |
| TLS/certificate expiry | expiry and handshake metrics | Rotate certificate/chain; validate client trust; never bypass validation |

Correlate ASP.NET Core traces with SQL command spans and outbox IDs; avoid high-cardinality metric labels (actor IDs belong in restricted audit, not metric dimensions). Security event monitoring should distinguish normal rejected requests from attack patterns and operational failure. Maintain on-call escalation, incident timeline, evidence handling, and tested backup/restore of keys and data.

## 08. Best practices and anti-patterns

| Anti-pattern | Corrective action |
|---|---|
| Trusting decoded JWT | Validate signature and contract |
| Accepting ID token as API token | Require intended access token audience |
| Accepting any issuer from same cloud | Exact approved issuer validation |
| Using email as identity | Immutable mapped principal |
| Treating directory tenant as business tenant | Explicit membership mapping |
| Role alone for object access | Resource policy and tenant predicate |
| Gateway-only authorization | Independent application boundary |
| Client-supplied tenant/owner | Derive from verified principal |
| GUID secrecy as access control | Authorize every ID |
| Mass assignment entity binding | Allowlisted DTOs |
| Returning entire entity | Minimized DTO |
| Query filter as only isolation | Database and resource controls |
| Pooled context captures tenant | Explicit reset or nonpooled scoped context |
| Concatenated dynamic SQL | Parameters and identifier allowlist |
| Direct broad table grants | Restricted procedures/views |
| db_owner application account | Least privilege |
| Maker approves own payment | Distinct actor transaction check |
| Approval not bound to amount | Immutable version-bound instruction |
| Cached permission for critical debit | Recheck authoritative entitlement |
| Fraud score equals authorization | Independent controls |
| Stale balance used for funds | Conditional transactional DML |
| Retrying unknown payment with new ID | Verify/replay original identity |
| Logging raw bearer tokens | Redacted structured events |
| Plaintext passwords or SHA-256 alone | Versioned password KDF |
| Custom crypto | Vetted libraries and review |
| Disabling TLS certificate checks | Trusted chain and hostname validation |
| Assuming mTLS grants permissions | Map workload to explicit policy |
| TDE as row authorization | Layered controls |
| DDM as encryption | Permissions and encryption |
| Hard-coded secrets | Managed identity/vault |
| Deleting old key before migration | Retain until verified retirement |
| Evictable key ring | Durable protected persistence |
| Wildcard credentialed CORS | Explicit origins |
| CORS treated as CSRF defense | Antiforgery for cookie writes |
| Unbounded outbound URL fetching | Controlled egress and allowlist |
| Raw HTML from user data | Contextual encoding/sanitization |
| Unbounded per-user cache keys | Admission and TTL |
| Fail-open fraud/entitlement outage | Documented fail-secure behavior |
| Shared CI long-lived administrator key | Federated scoped identity |
| Security scanner equals compliance | Threat model and verification evidence |
| Audit deletion by app principal | Restricted append and protected sink |
| Treating successful job as settled payment | Independent reconciliation |

## 09. Testing and validation

The following is a test plan with expected outcomes, not completed test results. Use independent fixtures and log sanitized evidence. Security tests run only against authorized lab systems. Include both positive and negative controls so accidental denial of every request cannot be mistaken for security success.

| ID | Test | Expected result |
|---|---|---|
| S01 | No token | 401 and challenge |
| S02 | Expired access token | 401 |
| S03 | Wrong issuer | 401 |
| S04 | Wrong audience | 401 |
| S05 | Invalid signature | 401 |
| S06 | Valid token missing delegated scope | 403 |
| S07 | App-only token at human endpoint | 403 |
| S08 | Approved user and valid scope | Authorized endpoint reached |
| S09 | Unmapped actor | Resource denied |
| S10 | Cross-tenant GET | No data disclosed |
| S11 | Cross-tenant approve | No mutation |
| S12 | Mixed-tenant batch IDs | Each item authorized or whole request rejected |
| S13 | Body includes privileged property | Ignored or rejected, never assigned |
| S14 | Response DTO excludes restricted fields | No sensitive fields |
| S15 | Maker also has checker role | Self approval rejected |
| S16 | Distinct approved checker | Exactly one posted effect |
| S17 | Checker revoked before approval | Denied |
| S18 | Concurrent revocation | Serializable documented outcome |
| S19 | Stale approval version | Conflict |
| S20 | Duplicate approval same actor | One effect |
| S21 | Duplicate create changed amount | Conflict |
| S22 | Two competing debits | No negative balance |
| S23 | Failure after debit | Full rollback |
| S24 | Lost response after commit | Original receipt resolved |
| S25 | Direct SQL update as API principal | Permission denied |
| S26 | Procedure execute as API principal | Allowed subject to policy |
| S27 | Composite FK cross-tenant relation | Rejected |
| S28 | Pooled connection/context reuse | No tenant leakage |
| S29 | Parameterized apostrophe input | Exact data, no command injection |
| S30 | Untrusted markup rendered | Encoded, no script execution |
| S31 | Cookie write without antiforgery | Rejected |
| S32 | Unapproved CORS origin | No browser read permission |
| S33 | Local fake outbound redirect | Rejected by configured egress policy |
| S34 | Oversized payload | Bounded rejection |
| S35 | Rate limit exceeded | 429 |
| S36 | Redis outage | Approved fallback or denial |
| S37 | Key Vault access revoked | No embedded secret fallback |
| S38 | Signing key rollover | Valid trusted new key accepted, wrong key denied |
| S39 | Historical ciphertext after rotation | Authorized decrypt succeeds |
| S40 | Replica restart with shared key ring | Protected cookie continuity |
| S41 | Unrelated app key purpose | Decrypt denied |
| S42 | Logs under fault | No credentials or raw sensitive payload |
| S43 | Audit pipeline outage | Required evidence retained or writes blocked |
| S44 | Dependency vulnerability policy | Build blocked for disallowed risk |
| S45 | Architecture dependency rules | Unauthorized dependencies rejected |
| S46 | Anonymous endpoint inventory | Only reviewed public endpoints |
| S47 | Restore and reconciliation | Per-account and payment checks pass |
| S48 | Concurrent token/role revocation | Documented authorization freshness upheld |

Property-based extensions: generate valid and invalid tenant/actor/resource combinations and assert access iff policy holds; generate payment sequences with duplicate IDs, competing amounts and failure locations, assert conservation, no duplicate posting and distinct approver; generate strings including Unicode, apostrophes and length boundaries and assert safe serialization and parameter binding. Record seed and minimized counterexample. Use integration tests for actual SQL Server behavior, not EF InMemory for relational constraints. Conduct controlled DAST with test credentials and safe request budgets; security review includes manual logic tests not covered by automated scans.

## 10. Production readiness checklist

- [ ] Trust boundaries and asset classification approved.
- [ ] Threat model includes STRIDE and abuse cases.
- [ ] Identity provider and token audiences approved.
- [ ] OAuth/OIDC flows and PKCE tested.
- [ ] Phishing-resistant MFA/step-up policy documented.
- [ ] User and workload identities separated.
- [ ] Immutable actor and tenant mapping enforced.
- [ ] Default-deny authorization and anonymous inventory reviewed.
- [ ] Object, property and function authorization tested.
- [ ] Current entitlements rechecked for sensitive mutations.
- [ ] Maker-checker and segregation of duties enforced atomically.
- [ ] Approval tied to immutable instruction and policy version.
- [ ] Financial limits and funds enforced transactionally.
- [ ] Idempotent receipts and unknown outcome recovery tested.
- [ ] Composite keys, FKs and constraints protect tenant relations.
- [ ] Application DB principal has minimum grants.
- [ ] RLS/session context or alternate isolation reviewed where applicable.
- [ ] Parameterized SQL and allowlisted dynamic identifiers.
- [ ] DTO allowlists and response minimization.
- [ ] XSS encoding/CSP and CSRF protections tested.
- [ ] CORS explicit and reviewed.
- [ ] Outbound destination and egress controls tested.
- [ ] Payload limits, throttling and bounded concurrency configured.
- [ ] Redis TLS, ACLs, TTL and outage policy approved.
- [ ] Secrets absent from source, images and logs.
- [ ] Managed identity/federation and Key Vault grants verified.
- [ ] TLS/mTLS certificate lifecycle and trust checked.
- [ ] Encryption at rest and sensitive-column controls approved.
- [ ] Password hashing and recovery controls reviewed if applicable.
- [ ] Data Protection key ring durable, shared and protected.
- [ ] Key rotation and historical decrypt/restore rehearsed.
- [ ] Audit evidence durable, redacted and independently protected.
- [ ] Security monitoring and alert escalation verified.
- [ ] SAST/SCA/secret scans, SBOM and artifact provenance enforced.
- [ ] Multi-session, negative authorization and fault tests passed.
- [ ] Performance evidence preserves security semantics.
- [ ] DR restore, financial reconciliation and incident runbooks tested.
- [ ] Residual risks accepted by accountable owners.

## 11. Architecture Decision Record — ADR-BE-016

**Status:** Proposed; requires architecture, security, risk and operations review.

**Context:** Banking backend uses .NET 10 and SQL Server for authoritative financial effects, Redis for derived state. It needs employee and workload identity, isolation across tenants, and independent approval of sensitive instructions. The application must remain safe under concurrent requests, role revocation, dependency outage and uncertain commit outcomes.

**Decision:** Use trusted OIDC/OAuth provider, authorization code + PKCE for interactive clients, managed/federated identities for workloads where supported; validate token contracts and map internal actors. Default deny, combine scopes/roles with resource policies and current transactional entitlement checks. Use explicit tenant keys and least-privilege SQL procedures for posting. Enforce immutable maker-checker instructions and durable audit/receipts. Keep Redis advisory and derived. Protect transport, secrets and keys with approved infrastructure. Prefer built-in cryptography and identity SDKs; adopt secure SDLC and independent reconciliation.

**Alternatives:** (1) custom identity/token service: rejected by default due to lifecycle/security burden; (2) gateway-only security: rejected because object access and business invariants need local enforcement; (3) per-tenant database: viable for stronger isolation, higher cost/operations; (4) RLS-only shared database: insufficient alone, useful as defense in depth; (5) cached permission for all operations: rejected for sensitive writes due to revocation lag; (6) direct table updates: rejected for critical posting; (7) fully synchronous external fraud/rail transaction: rejected if it prolongs locks or assumes external atomicity; use durable workflows.

**Consequences:** Additional policy queries, transaction locks, audit storage, identity operations and key lifecycle complexity. Some outages intentionally reduce availability to preserve financial and security correctness. Shared database and application identity remain trust dependencies. Requires independent security review, production actor mapping, portfolio permissions, real fraud policy, durable broker and audit infrastructure, recovery testing and operational ownership. Revisit when tenancy model, identity provider, threat model, regulation or transaction scale changes.

**Reusable ADR template:** Title; status/date/owner; scope and assets; actors/trust boundaries; requirements and threat model; options and trade-offs; chosen control and failure semantics; residual risks; implementation/tests; monitoring and rollback; approval and review triggers. Attach evidence, not just diagrams.

## 12. Official references and handbook connections

Research anchors R1–R9 surfaced during this turn; further reading links below are official documentation starting points, not individually runtime-validated. Version selectors should match target platform. Consult current vendor support and regulatory owners before production.

1. [R1 OWASP Web Top 10:2025](https://top10.owasp.org/2025/0x00_2025-Introduction/)
2. [R2 OWASP API Security Project (2023 edition)](https://owasp.org/projects/api-security-project/)
3. [R3 Microsoft identity platform authorization code flow](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-auth-code-flow)
4. [R4 JWT bearer authentication in ASP.NET Core 10](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
5. [R5 ASP.NET Core Data Protection overview](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/introduction?view=aspnetcore-10.0)
6. [R6 Data Protection key storage providers](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/implementation/key-storage-providers?view=aspnetcore-10.0)
7. [R7 SQL Server security best practices](https://learn.microsoft.com/en-us/sql/relational-databases/security/sql-server-security-best-practices)
8. [R8 Transparent Data Encryption](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/transparent-data-encryption)
9. [R9 SQL Server Ledger overview](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview)
10. [Microsoft identity platform app types](https://learn.microsoft.com/en-us/entra/identity-platform/v2-app-types)
11. [MSAL authentication flows](https://learn.microsoft.com/en-us/entra/msal/msal-authentication-flows)
12. [Microsoft identity platform access tokens](https://learn.microsoft.com/en-us/entra/identity-platform/access-tokens)
13. [Microsoft identity platform refresh tokens](https://learn.microsoft.com/en-us/entra/identity-platform/refresh-tokens)
14. [Managed identities overview](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
15. [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation)
16. [Passwordless authentication](https://learn.microsoft.com/en-us/entra/identity/authentication/concept-authentication-passwordless)
17. [Conditional Access authentication strengths](https://learn.microsoft.com/en-us/entra/identity/authentication/concept-authentication-strengths)
18. [ASP.NET Core Identity introduction](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/identity?view=aspnetcore-10.0)
19. [ASP.NET Core policy authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/policies?view=aspnetcore-10.0)
20. [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
21. [Claims authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/claims?view=aspnetcore-10.0)
22. [Role authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/roles?view=aspnetcore-10.0)
23. [Antiforgery](https://learn.microsoft.com/en-us/aspnet/core/security/anti-request-forgery?view=aspnetcore-10.0)
24. [CORS](https://learn.microsoft.com/en-us/aspnet/core/security/cors?view=aspnetcore-10.0)
25. [Prevent XSS](https://learn.microsoft.com/en-us/aspnet/core/security/cross-site-scripting?view=aspnetcore-10.0)
26. [Certificate authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/certauth?view=aspnetcore-10.0)
27. [HTTPS enforcement](https://learn.microsoft.com/en-us/aspnet/core/security/enforcing-ssl?view=aspnetcore-10.0)
28. [Rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
29. [Key Vault overview](https://learn.microsoft.com/en-us/azure/key-vault/general/overview)
30. [Key Vault RBAC](https://learn.microsoft.com/en-us/azure/key-vault/general/rbac-guide)
31. [Azure Identity credential chains](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/credential-chains)
32. [Data Protection configuration](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/configuration/overview?view=aspnetcore-10.0)
33. [EF Core global query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
34. [EF Core SQL queries](https://learn.microsoft.com/en-us/ef/core/querying/sql-queries)
35. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
36. [SQL Server row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security)
37. [Always Encrypted](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/always-encrypted-database-engine)
38. [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine)
39. [Zero Trust](https://learn.microsoft.com/en-us/security/zero-trust/)
40. [Microsoft Security Development Lifecycle](https://www.microsoft.com/en-us/securityengineering/sdl/)
41. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
42. [Redis ACL](https://redis.io/docs/latest/operate/oss_and_stack/management/security/acl/)
43. [Redis TLS](https://redis.io/docs/latest/operate/oss_and_stack/management/security/encryption/)
44. [OAuth 2.0 Security Best Current Practice RFC 9700](https://www.rfc-editor.org/rfc/rfc9700)
45. [PKCE RFC 7636](https://www.rfc-editor.org/rfc/rfc7636)

Handbook connections: Guide 05 DI and scopes; Guide 06 API contracts; Guide 07 data access; Guide 08 transactions; Guide 09 CQRS; Guide 10 event contracts; Guide 11 validation; Guide 12 error handling; Guide 13 cache isolation; Guide 14 concurrency; Guide 15 durable workers; SQL Server Engineering Handbook security, transaction and observability guides. Next: Guide 17 Application Observability.

**Verification status:** Educational code and SQL examples authored but not compiled or executed. Mermaid diagrams not rendered. No Azure identity tenant, Redis, SQL instance, security scanner or benchmark results are claimed. The lab's fixed tenant mapping, tenant-wide checker permission, single-project code and internal transfers intentionally simplify production. Failure switch, broad diagnostic mapping and sample role configuration must be hardened before deployment. Real identity mapping, account/portfolio-level checker entitlements, audit sink protection, fraud screening, external settlement, key rotation infrastructure and distributed limits are extensions, not completed deployments.
