# Enterprise Identity & Authentication Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook | Guide 02 | ADR-SEC-002**

Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis. Edition: 2026-12-11. Audience: senior backend, platform and security engineers. Status: proposed teaching architecture, not production certification. All examples use synthetic identities, disposable infrastructure and explicitly authorized tests. No real credentials or customer data.

Prerequisites: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Database reference architecture](../../databases/sql-server/enterprise-database-architecture.md), [Backend reference architecture](../../system-design/decision-guides/enterprise-reference-architecture.md), [Distributed reference architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Application security](../../system-design/decision-guides/application-security.md), [Idempotency](../../system-design/distributed-systems/decision-guides/idempotency-deduplication-and-retries.md), [Workflow orchestration](../../system-design/distributed-systems/decision-guides/workflow-orchestration-and-state-machines.md). Reuse their invariant contracts, not incompatible database schemas. This guide distinguishes human identity assurance from service identity and financial authorization; Guide 03 develops authorization further and Guide 04 develops OAuth/OIDC protocol flows.

## 01 — Core principles and mental models

Identity is a durable representation of an entity within a trust domain. A subject is the entity represented by an assertion; a principal is the security entity acting in a particular execution context. A credential binds evidence to a subject; an authenticator demonstrates control of that evidence. Claims are assertions from a specific issuer, not universally true attributes. Authentication establishes confidence in the claimant; authorization evaluates whether that principal may perform a particular action on a particular resource. A successful login is neither proof of legal identity nor consent to a payment.

| Concept | Example | Boundary |
|---|---|---|
| Identity proofing | Verify a customer's evidence at enrollment | Establish identity, not current control |
| Enrollment | Bind approved authenticator | Protect against unauthorized binding |
| Authentication | Verify WebAuthn assertion | Current control of credential |
| Federation | Rely on trusted issuer's assertion | Explicit issuer, audience and assurance |
| Session | RP maintains authenticated continuity | Independent idle/absolute expiry |
| Authorization | Checker may approve tenant payment | Current entitlement and resource |
| Transaction authorization | Approve exact beneficiary and amount | Fresh, single-use, revision-bound evidence |
| Accountability | Durable actor and evidence reference | Protected audit, not merely logs |

### Security invariants

I1: identities are keyed by trusted issuer plus stable subject; email, UPN and display names are not stable keys. I2: tenant membership is independently provisioned and current; directory tenant is not automatically a business tenant. I3: human and workload identities use separate policies. I4: authentication failures never become anonymous access to protected resources. I5: high-risk actions require approved fresh assurance, explicit intent and independent resource authorization. I6: revocation and approval have a defined serialization point. I7: maker and checker are distinct internal actors even if either has multiple external identities. I8: no credential, session secret or raw token enters logs, traces or business events. I9: recovery cannot silently downgrade assurance. I10: loss of identity infrastructure cannot authorize new financial writes. I11: existing committed obligations remain recoverable through scoped workload identities. I12: restored identity state cannot resurrect revoked principals or used approval evidence.

```mermaid
flowchart LR
 U[Claimant] --> P[Identity proofing]
 P --> E[Authenticator enrollment]
 E --> A[Authentication]
 A --> S[RP session]
 S --> Z[Resource authorization]
 Z --> T[Transaction-bound approval]
 T --> F[Authoritative SQL effect]
 E --> R[Rotation and recovery]
 S --> R
 R --> X[Revocation and termination]
```

### Assurance: IAL, AAL and FAL

NIST SP 800-63-4 separates identity proofing assurance (IAL), authenticator assurance (AAL) and federation assurance (FAL). Select independently based on impact and threat model. AAL1 permits single-factor authentication; AAL2 requires two distinct factors and an available phishing-resistant option; AAL3 requires phishing-resistant public-key authentication with a non-exportable key and two factors. Synced passkeys may meet AAL2 when configured appropriately; do not label all passkeys AAL3. Assurance is a property of an evaluated end-to-end deployment, not a product label or an `amr=mfa` string. FAL concerns protecting federated assertions; it does not upgrade identity proofing. See [NIST AAL](https://pages.nist.gov/800-63-4/sp800-63b/aal/) and [NIST federation](https://pages.nist.gov/800-63-4/sp800-63c.html).

Factors: knowledge (password/PIN), possession (security key/device), inherence (biometric). Two passwords are one factor type. Biometrics typically unlock a local authenticator, not a reusable server secret. Recovery codes are credentials; protect and revoke accordingly. An authenticator activation PIN is not the same as an online account password.

### Lifecycle ownership

Joiner: proof identity, approve membership, enroll approved factors, record issuer mapping, issue minimum permissions. Mover: re-evaluate entitlements and sessions, preserve immutable actor identity. Leaver: disable membership, revoke sessions and workload grants, remove credentials, reconcile remaining jobs. Rehire: verify identity anew; do not automatically restore historical entitlements. Contractor expiry must be enforced by time-bound membership, not a spreadsheet reminder. Service identity inventory includes owner, environment, workload, token audience, grant scope, rotation policy, last use and retirement date. Human recovery and service credential rotation require different playbooks.

## 02 — Architecture and internal mechanisms

### 2.1 Trust boundaries and identity planes

```mermaid
flowchart TB
 subgraph External
 H[Human browser]
 W[Workload]
 end
 subgraph Identity_plane
 IDP[Entra or approved IdP]
 CA[Conditional Access]
 MAP[Approved issuer and subject mapping]
 end
 subgraph Banking_cell
 GW[Gateway]
 API[API authentication]
 POL[Resource policy]
 S[(SQL membership and sessions)]
 F[(Payment and ledger)]
 end
 H --> IDP
 CA --> IDP
 IDP --> H
 H --> GW --> API --> MAP --> POL --> F
 POL --> S
 W --> IDP
 W --> API
```

Identity provider (IdP) handles authentication and credential lifecycle; directory stores identity objects and group information; relying party (RP) validates assertions and manages its own session. Directory group claims may be truncated, stale or contain indirect membership; query approved entitlement authority when needed. A gateway strips spoofable identity headers, authenticates requests as appropriate and forwards only supported tokens or authenticated internal assertions. Downstream validates its own audience and resource policy. Private networking is not proof of identity. Admin plane uses separate identities, privileged access management and emergency access, audited independently. Service Bus sender and receiver identities differ; Kafka ACLs restrict topics and consumer groups; SQL procedure roles restrict effects; Redis ACLs restrict keys/commands; recovery principals cannot automatically approve payments.

### 2.2 Active Directory, LDAP and Kerberos

AD DS is a directory/domain service; LDAP is a directory access protocol (RFC 4511), not inherently a secure authentication architecture. Use TLS with certificate validation or approved SASL mechanisms, signed/sealed binds where applicable, restricted service accounts, no anonymous directory writes, and avoid forwarding user passwords. LDAP search filters must be escaped by supported library APIs; never concatenate user input. Directory outages must have explicit fail-closed behavior for sensitive actions. Kerberos uses a KDC: authentication service issues a ticket-granting ticket (TGT); ticket-granting service issues a service ticket for the SPN; service validates it. Ticket lifetime, time synchronization, SPN ownership, delegation constraints and key rotation matter. Kerberos SSO is not automatically internet federation. Prefer constrained delegation only when needed; avoid unconstrained delegation. On Linux/macOS, use supported GSSAPI/Negotiate integration rather than implementing ticket parsing. AD DS and Entra ID are distinct products with different protocol surfaces; synchronization/federation requires explicit trust and lifecycle controls.

```mermaid
sequenceDiagram
 participant C as Client
 participant K as KDC
 participant S as Service
 C->>K: Authentication service request
 K-->>C: Ticket-granting ticket
 C->>K: Service ticket request for SPN
 K-->>C: Service ticket
 C->>S: Authenticate using service ticket
 S-->>C: Authenticated response
```

### 2.3 Federation and SSO

SAML 2.0 exchanges XML assertions between IdP and service provider. Validate signature using trusted metadata and correct signed element, issuer, audience, destination/recipient, time conditions, request correlation and replay policy. Use vetted middleware; do not implement XML signature validation yourself. Prefer SP-initiated flow where request binding is required. Metadata rollover is a planned trust update, not acceptance of arbitrary embedded certificates. OIDC adds authentication to OAuth 2.0 via ID tokens; OAuth access tokens authorize API access and are not ID tokens. Use authorization code + PKCE for public clients and supported confidential-client flows; validate state and nonce via libraries. SSO reduces repeated credentials but concentrates trust and increases session blast radius. IdP logout, RP logout and access-token revocation are independent; front/back-channel logout support varies. Federation between organizations requires issuer allowlists, provisioning, assurance mapping, lifecycle SLAs, key rollover and incident contacts. Do not merge accounts merely because emails match.

```mermaid
sequenceDiagram
 participant B as Browser
 participant R as Relying party
 participant I as Identity provider
 B->>R: Start sign-in
 R-->>B: Redirect with correlation and PKCE
 B->>I: Authenticate and satisfy policy
 I-->>B: Return authorization code
 B->>R: Callback
 R->>I: Redeem code with verifier
 I-->>R: Validated token response
 R-->>B: Secure application session cookie
```

### 2.4 Password lifecycle and storage

Prefer federated identity and phishing-resistant authenticators rather than operating a new password store. For necessary local accounts, NIST SP 800-63B-4 specifies minimum 15 characters for single-factor passwords, and permits minimum 8 when used as part of MFA; support at least 64 characters, check commonly used/compromised values, avoid arbitrary composition and periodic rotation absent compromise, allow paste/password managers and enforce rate limiting. Do not truncate silently. Unicode handling and normalization must be consistent with the selected standard/library. Passwords are not replay-resistant. No reversible encryption as a replacement for verification hashes.

Salt: random, per credential, stored alongside hash; defeats shared precomputation. Pepper: independent secret/key in a protected vault/HSM, not stored alongside hash; adds defense against database-only disclosure, but creates key availability and rotation complexity. Never invent a custom scheme; use a vetted library and versioned format including algorithm and work parameters. Rotate pepper by rehash on successful authentication or governed reset when necessary; unavailable pepper fails closed. OWASP password storage starting points (not universal compliance guarantees): Argon2id 19 MiB, 2 iterations, parallelism 1; bcrypt cost >=10 for legacy (72-byte input limit); PBKDF2-HMAC-SHA256 600,000 iterations for relevant FIPS-oriented deployments, with validated implementation where required. Benchmark locally; ASP.NET Core Identity uses a versioned PBKDF2 format, not Argon2id by default. Migration: verify using stored version, upgrade after successful verification, protect concurrent credential changes using optimistic concurrency, and never downgrade on rehash. Reject unknown algorithms. Use `IPasswordHasher<T>` or vetted library; don't directly compare hashes with ordinary string equality. Password verification is deliberately expensive: bound concurrent hashes and use generic failure responses, equivalent handling of nonexistent accounts and calibrated admission controls. Account-specific rate limits must not enable persistent attacker-induced lockout; combine IP/device/account/global policy, progressive throttling and recovery.

### 2.5 MFA and passkeys

TOTP (RFC 6238) uses a shared secret and time step; default step often 30 seconds. Enroll over authenticated protected session, verify possession before activation, encrypt seed at rest, keep small accepted drift window, atomically prevent accepted code/time-step replay and rate-limit attempts. A TOTP factor is susceptible to real-time phishing; SMS has additional SIM-swap and delivery risks. Push approval requires fatigue-resistant controls; never approve generic prompts for unknown transactions. Recovery codes should be randomly generated, single-use and hashed; protect enrollment and display once. Passkeys use WebAuthn public-key credentials. Registration binds a credential to the RP; authentication verifies a challenge signature with the registered public key. The RP verifies challenge freshness, expected origin and RP ID, user presence and required user verification, credential association and algorithm, using a maintained implementation. Attestation is a deployment policy, not always required. Synced passkeys improve recovery/usability but differ from device-bound keys in exportability and assurance. Signature counters are risk signals, not reliable universal clone detectors. Never trust a client-provided 'MFA completed' boolean. .NET 10 ASP.NET Core Identity supports passkeys; use the supported template and documented APIs, not hand-written WebAuthn validation. See [Microsoft passkeys](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/passkeys?view=aspnetcore-10.0) and [W3C WebAuthn](https://www.w3.org/TR/webauthn-3/).

```mermaid
sequenceDiagram
 participant R as RP
 participant B as Browser
 participant A as Authenticator
 R-->>B: Fresh challenge and RP options
 B->>A: Request assertion for RP
 A->>A: Verify user locally
 A-->>B: Signed assertion
 B->>R: Assertion and credential ID
 R->>R: Verify binding, challenge, signature and policy
 R-->>B: Session or refusal
```

### 2.6 Conditional Access, step-up and transaction binding

Microsoft Entra Conditional Access can use risk, device, location and authentication strength to demand additional authentication. Sensitive actions can request a configured authentication context via claims challenge; API checks the trusted context (`acrs`) according to tenant policy, not a client-supplied header. Licensing, supported clients and policies must be verified. `amr`, `acr`, `acrs`, `auth_time` have issuer-specific availability and semantics; `iat` is token issue time, not necessarily interactive authentication time. Do not infer freshness from token renewal. Step-up proves fresh assurance; a separate transaction confirmation binds exact payment ID, revision, beneficiary, currency, amount and actor. Display trusted details, require explicit confirmation, expire evidence, enforce single use inside transaction. FIDO origin binding does not automatically prove consent to arbitrary financial details. Avoid claiming legal non-repudiation from login or audit alone. High-value operations require maker-checker separation, independent entitlements, current risk checks and provider settlement evidence. A checker may have several external identities but must resolve to one durable internal actor.

### 2.7 Workload identities and certificates

Application registration describes an app; service principal represents its identity in a tenant. Managed identity is an Azure-managed service principal: system-assigned follows resource lifecycle; user-assigned has independent lifecycle and may be shared (larger blast radius). Workload identity federation exchanges an assertion from a configured external issuer, exact subject and audience for a short-lived token; e.g. AKS service account or CI runner. Avoid broad trust of repository branches/environments. Use a dedicated identity per workload and environment, least-privilege Azure RBAC/data-plane grants, explicit audience and no implicit developer credential fallback in production. Client certificates demonstrate private key control; mTLS authenticates both transport peers using trusted chains and identity mappings. Validate SAN/name, validity, usage, issuer and revocation policy; rotate with overlap and protect private keys in approved hardware/store. TLS termination changes trust boundary; never accept untrusted forwarded certificate headers. mTLS is not per-object authorization; OAuth mTLS-bound access tokens (RFC 8705) are a separate mechanism. Certificate expiry and trust-bundle changes require tests before deployment.

### 2.8 Sessions, tokens and revocation

Cookie sessions: secure, HttpOnly, appropriate SameSite, host-only cookie where possible, anti-CSRF on unsafe requests, session rotation after login/privilege change, idle and absolute bounds, server-side ticket state for targeted invalidation. ASP.NET Core Data Protection keys must be shared among replicas of the same trust application, protected at rest and isolated across apps/environments. Redis session store is ephemeral unless a durability contract is designed; missing state means reauthentication, not bypass. Session state is not financial workflow state. JWT access tokens: validate signature, algorithm allowlist, issuer, audience, expiry/not-before, token kind and required permissions. Use provider discovery/JWKS via supported middleware; never fetch arbitrary key URLs from untrusted token fields. Keep claims minimal. Refresh tokens only at authorized client/backend; rotation and reuse detection where supported by issuer; never log. Self-contained access tokens cannot be universally revoked instantly; short TTL, provider revocation/CAE where supported, local current membership/session checks for sensitive operations. Signing-key rollover is not credential revocation. Maintain independent absolute RP session expiry even when sliding refresh is enabled.

```mermaid
stateDiagram-v2
 [*] --> Active: authenticated and provisioned
 Active --> SteppedUp: fresh approved assurance
 SteppedUp --> Active: assurance expires
 Active --> Revoked: revoke or disable
 SteppedUp --> Revoked: revoke or disable
 Active --> Expired: idle or absolute timeout
 SteppedUp --> Expired: absolute timeout
 Revoked --> [*]
 Expired --> [*]
```

Recovery: treat recovery as high-risk authenticator binding. Verify recovery evidence under approved policy; notify established channels, revoke affected sessions/credentials, impose appropriate high-risk transaction hold and independent review. Helpdesk cannot bypass maker-checker. Protect emergency accounts separately, monitor every use and rehearse access without weakening ordinary policy. Regional DR: restore key rings and mappings with integrity checks; compare revocation history and epoch against independent evidence before enabling writes. Old cookies and tokens must not become valid because a database was rolled back.

## 03 — Capability comparison matrices

| Credential | Phishing resistance | Server-held secret | Best fit | Limitation |
|---|---|---|---|---|
| Password | No | Verification hash | Legacy | Reuse and recovery risk |
| Password + TOTP | No | Hash and TOTP seed | Transitional MFA | Real-time relay possible |
| SMS OTP | No | Provider channel | Restricted fallback | SIM and delivery risk |
| Synced passkey | Yes when correctly deployed | Public key | Broad human sign-in | Sync/recovery assurance |
| Device-bound FIDO2 key | Yes | Public key | Privileged users | Enrollment/replacement |
| Client certificate | Depends on binding | Public trust material | Workload transport | PKI lifecycle |
| Managed identity | Not human factor | Platform-managed | Azure services | Platform dependency |
| Federated workload assertion | Issuer-dependent | Trust configuration | CI and AKS | Subject/audience trust |

| Mechanism | Primary role | State | Decision |
|---|---|---|---|
| AD DS + Kerberos | Enterprise internal login | Tickets, directory | Existing domain workloads |
| LDAP over protected channel | Directory lookup | Directory entries | Restricted integration |
| SAML | Browser federation | Assertions and RP session | Established enterprise SSO |
| OIDC | Application authentication | Tokens and RP session | Modern web/mobile |
| JWT bearer | API credential validation | Mostly token-local | APIs with issuer contracts |
| Cookie + server ticket | Browser session | Server state | BFF/web applications |
| ASP.NET Core Identity | Local account lifecycle | EF store | When owning credentials justified |
| Entra ID | Managed directory/IdP | Provider-owned | Enterprise workforce |

| Hash | Strength model | Migration issue |
|---|---|---|
| Argon2id | Memory-hard and configurable | Memory pressure per concurrent request |
| bcrypt | Adaptive CPU cost | 72-byte limitation; legacy compatibility |
| PBKDF2 | Iteration-based KDF | CPU cost; tune PRF and iterations |
| SHA-256 alone | Fast digest | Not suitable password storage |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A{Human or workload?} -->|Human| B{Existing approved IdP?}
 B -->|Yes| C[Federate with supported middleware]
 B -->|No| D[Evaluate managed CIAM or Identity]
 C --> E{High impact action?}
 D --> E
 E -->|Yes| F[Fresh assurance and transaction binding]
 E -->|No| G[Standard scoped session]
 A -->|Workload| H{Azure resource?}
 H -->|Yes| I[Managed identity]
 H -->|No| J[Federated workload or managed PKI]
 F --> K[Current resource authorization]
 G --> K
 I --> K
 J --> K
```

Decision gates: (1) establish threat model and assurance requirements; (2) choose human/workload separation; (3) prefer provider-owned credentials; (4) prove stable mapping and provisioning; (5) select token/session contract and explicit revocation bound; (6) require transaction binding for high impact; (7) assess recovery and availability; (8) define evidence and negative tests. Reject a design that relies on email equality, caller-chosen tenant, unverified MFA flag or cache-authoritative financial approval. For authentication dependency outage, ordinary existing low-risk sessions may continue within documented validity; new logins and high-risk reauthentication fail closed. Do not disable token signature validation to restore availability. Accepted settlement work continues under separately scoped workload authority if permitted by recovery policy.

## 05 — Practical implementation examples and integrated laboratories

All labs are authored examples, not executed. Use a disposable tenant and database; no production credentials. Lab A–D build one identity/approval evidence boundary; Lab E–L are complementary exercises, not a fully wired production application. SQL Server is authoritative. The core proof exercise demonstrates atomic approval-evidence consumption and a durable approval receipt, not funds transfer; integrate with the prior capstone using the same transaction, never a separate pre-consumption call.

### Lab A — Environment and identity contract

```bash
mkdir IdentityLab && cd IdentityLab
dotnet new web -n Api -f net10.0
dotnet new classlib -n Rules -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet add Tests reference Rules
dotnet add Api reference Rules
dotnet add Api package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add Api package Microsoft.Data.SqlClient
dotnet add Api package StackExchange.Redis
```

Resolve and pin approved exact versions, restore lock files and scan dependencies before release; floating versions above are bootstrap only. Configure a test Entra app registration with v2 delegated API scope `Payments.Approve`, exact audience from actual access-token contract, test tenant GUID and configured authentication context `c1`. Add two distinct test principals via governed provisioning. Set connection string via local secret tooling, not source control. Use HTTPS development certificate (`dotnet dev-certs https --trust` where supported). No production fallback login. The example accepts only delegated human tokens from one approved directory, not application-only tokens. Test separate workload API policies later.

### Lab B — SQL identity mapping, revocation and single-use approval evidence

```sql
CREATE DATABASE IdentityDecisionLab;
GO
USE IdentityDecisionLab;
GO
CREATE TABLE dbo.Actor(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 Active bit NOT NULL, CanCheck bit NOT NULL,
 SecurityEpoch bigint NOT NULL CHECK(SecurityEpoch>0),
 PRIMARY KEY(TenantId,ActorId));
CREATE TABLE dbo.ExternalIdentity(
 DirectoryId uniqueidentifier NOT NULL, ObjectId uniqueidentifier NOT NULL,
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 PRIMARY KEY(DirectoryId,ObjectId,TenantId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Actor(TenantId,ActorId));
CREATE TABLE dbo.Payment(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 MakerId uniqueidentifier NOT NULL, BeneficiaryId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 Revision bigint NOT NULL CHECK(Revision>0),
 ApprovedBy uniqueidentifier NULL,
 PRIMARY KEY(TenantId,PaymentId),
 FOREIGN KEY(TenantId,MakerId) REFERENCES dbo.Actor(TenantId,ActorId),
 FOREIGN KEY(TenantId,ApprovedBy) REFERENCES dbo.Actor(TenantId,ActorId),
 CHECK(ApprovedBy IS NULL OR ApprovedBy<>MakerId));
CREATE TABLE dbo.ApprovalProof(
 TenantId int NOT NULL, ProofId uniqueidentifier NOT NULL,
 ActorId uniqueidentifier NOT NULL, PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL, SecurityEpoch bigint NOT NULL,
 ExpiresUtc datetime2 NOT NULL, UsedUtc datetime2 NULL,
 PRIMARY KEY(TenantId,ProofId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Actor(TenantId,ActorId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId));
CREATE TABLE dbo.ApprovalReceipt(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL, ActorId uniqueidentifier NOT NULL,
 ProofId uniqueidentifier NOT NULL, ApprovedUtc datetime2 NOT NULL,
 PRIMARY KEY(TenantId,PaymentId), UNIQUE(TenantId,ProofId));
GO
CREATE OR ALTER PROCEDURE dbo.RevokeActor
 @TenantId int,@ActorId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 UPDATE dbo.Actor SET Active=0,SecurityEpoch=SecurityEpoch+1
 WHERE TenantId=@TenantId AND ActorId=@ActorId;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ConsumeApproval
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,
 @PaymentId uniqueidentifier,@Revision bigint,@ProofId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Unsupported transaction owner',1;
 DECLARE @actor uniqueidentifier,@epoch bigint,@maker uniqueidentifier,
 @approved uniqueidentifier,@actual bigint,@now datetime2;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @actor=ActorId FROM dbo.ExternalIdentity WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND DirectoryId=@DirectoryId AND ObjectId=@ObjectId;
  SELECT @epoch=SecurityEpoch FROM dbo.Actor WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND ActorId=@actor AND Active=1 AND CanCheck=1;
  IF @epoch IS NULL THROW 51001,'Denied',1;
  SELECT @maker=MakerId,@actual=Revision,@approved=ApprovedBy
   FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @maker IS NULL OR @maker=@actor OR @Revision IS NULL OR @actual<>@Revision
   THROW 51001,'Denied',1;
  -- Return an existing exact receipt to a currently authorized actor.
  IF EXISTS(SELECT 1 FROM dbo.ApprovalReceipt WHERE TenantId=@TenantId
     AND PaymentId=@PaymentId AND ActorId=@actor AND Revision=@Revision AND ProofId=@ProofId)
  BEGIN COMMIT; SELECT 'AlreadyApproved' AS Outcome; RETURN; END;
  IF @approved IS NOT NULL THROW 51002,'Conflict',1;
  SET @now=SYSUTCDATETIME();
  UPDATE dbo.ApprovalProof SET UsedUtc=@now WHERE TenantId=@TenantId
   AND ProofId=@ProofId AND ActorId=@actor AND PaymentId=@PaymentId
   AND Revision=@Revision AND SecurityEpoch=@epoch AND UsedUtc IS NULL AND ExpiresUtc>@now;
  IF @@ROWCOUNT<>1 THROW 51001,'Denied',1;
  UPDATE dbo.Payment SET ApprovedBy=@actor WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  INSERT dbo.ApprovalReceipt VALUES(@TenantId,@PaymentId,@Revision,@actor,@ProofId,@now);
  COMMIT; SELECT 'Approved' AS Outcome;
 END TRY
 BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE ROLE approval_api;
GRANT EXECUTE ON dbo.ConsumeApproval TO approval_api;
-- Map an independently provisioned database user to approval_api.
-- Do not grant runtime INSERT/UPDATE on Actor, ExternalIdentity, Payment or ApprovalProof.
```

Proof issuance is a distinct trusted component: only after actual verified step-up and display/confirmation of immutable payment details. It must transactionally re-read current actor epoch and payment revision, create a cryptographically random proof ID with short expiry, bind actor and tenant, and audit evidence reference. For this lab a DBA seeds synthetic proofs; no public proof-mint endpoint is provided. A proof ID is not a standalone bearer credential. `Revision` must change for any permitted instruction mutation; prefer immutable payment fields and create a new identity for changed intent. Use restricted procedures for membership and payment mutations; document lock order mapping → actor → payment → proof. Revocation linearizes at actor update: an approval already holding the actor lock may commit before revocation, not after it. Restores require independently verified epoch history. For true settlement, add the reservation, ledger and outbox effects to the same guarded transaction from the distributed capstone; don't treat this approval receipt as money movement.

Seed in an isolated DBA session (substitute the test directory and checker object ID in the mapping):

```sql
DECLARE @maker uniqueidentifier='11111111-1111-1111-1111-111111111111',
 @checker uniqueidentifier='22222222-2222-2222-2222-222222222222',
 @pay uniqueidentifier='aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa',
 @proof uniqueidentifier='bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbbb';
INSERT dbo.Actor VALUES(1,@maker,1,1,1),(1,@checker,1,1,1);
INSERT dbo.Payment VALUES(1,@pay,@maker,2,12500,1,NULL);
INSERT dbo.ApprovalProof VALUES(1,@proof,@checker,@pay,1,1,DATEADD(minute,5,SYSUTCDATETIME()),NULL);
-- INSERT dbo.ExternalIdentity VALUES('<directory-guid>','<checker-object-guid>',1,@checker);
```

### Lab C — ASP.NET Core JWT bearer and current identity mapping

Use configuration `Auth:Directory`, `Auth:Audience` and `ConnectionStrings:Bank`. Exact v2 issuer is configured; authority metadata uses HTTPS. `oid` plus `tid` is Entra-specific; generic OIDC should use validated issuer + subject. Restrict tenant route to lab tenant 1. The API does not mint approval proofs. `acrs=c1` is necessary in this example but insufficient to establish transaction consent; the proof independently enforces expiry and binding. In production implement issuer-specific claims challenge (see references), fresh authentication evidence and secure confirmation UI. Do not substitute `iat` for authentication time.

```csharp
using System.Data;
using System.Security.Claims;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;
var b = WebApplication.CreateBuilder(args);
var directory = Guid.Parse(b.Configuration["Auth:Directory"]!);
var issuer = $"https://login.microsoftonline.com/{directory:D}/v2.0";
var audience = b.Configuration["Auth:Audience"] ?? throw new InvalidOperationException();
var connection = b.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException();
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o => {
 o.Authority=issuer; o.Audience=audience; o.MapInboundClaims=false;
 o.RequireHttpsMetadata=true;
 o.TokenValidationParameters=new TokenValidationParameters {
  ValidateIssuer=true,ValidIssuer=issuer,ValidateAudience=true,ValidAudience=audience,
  ValidateLifetime=true,RequireExpirationTime=true,RequireSignedTokens=true,
  ValidateIssuerSigningKey=true,ClockSkew=TimeSpan.FromSeconds(30),
  ValidAlgorithms=[SecurityAlgorithms.RsaSha256]
 };
});
b.Services.AddAuthorization(o=>o.AddPolicy("Approve", p=>p.RequireAuthenticatedUser()
 .RequireAssertion(c=>c.User.FindFirst("tid")?.Value==directory.ToString("D")
  && c.User.FindFirst("scp")?.Value.Split(' ',StringSplitOptions.RemoveEmptyEntries).Contains("Payments.Approve")==true
  && c.User.FindAll("acrs").Any(x=>x.Value=="c1")
  && Guid.TryParse(c.User.FindFirst("oid")?.Value,out _))));
var app=b.Build();
app.UseHttpsRedirection();
app.UseAuthentication(); app.UseAuthorization();
app.MapPost("/payments/{id:guid}/approve",async (Guid id,ApproveBody body,ClaimsPrincipal user,CancellationToken ct)=> {
 if(body.Revision<=0 || body.ProofId==Guid.Empty) return Results.BadRequest();
 await using var db=new SqlConnection(connection);
 try {
  await db.OpenAsync(ct);
  await using var cmd=new SqlCommand("dbo.ConsumeApproval",db){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
  cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
  cmd.Parameters.Add("@DirectoryId",SqlDbType.UniqueIdentifier).Value=directory;
  cmd.Parameters.Add("@ObjectId",SqlDbType.UniqueIdentifier).Value=Guid.Parse(user.FindFirst("oid")!.Value);
  cmd.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
  cmd.Parameters.Add("@Revision",SqlDbType.BigInt).Value=body.Revision;
  cmd.Parameters.Add("@ProofId",SqlDbType.UniqueIdentifier).Value=body.ProofId;
  var outcome=(string?)await cmd.ExecuteScalarAsync(ct);
  return Results.Ok(new { outcome });
 } catch(SqlException e) when(e.Number==51001) { return Results.Forbid(); }
 catch(SqlException e) when(e.Number==51002) { return Results.Conflict(); }
 catch(SqlException) { return Results.StatusCode(503); } // unknown: recover same identity
}).RequireAuthorization("Approve");
app.Run();
record ApproveBody(long Revision,Guid ProofId);
```

Verify actual issuer, algorithm and claim representation against the test provider; some providers represent arrays differently. No `AllowAnonymous` on approval. Access-token signature validation does not authenticate upstream arbitrary headers. Production requires endpoint admission, uniform error contract, no-store, a scoped receipt lookup, complete audit and issuer key rollover tests. The database login is a trusted application boundary; a compromised API could supply arbitrary object IDs to its allowed procedure, so identity proof issuance and least-privilege workload isolation are essential. Avoid claiming end-to-end cryptographic non-repudiation. A 503 or cancellation may occur after commit; retry same proof/identity only within authorization contract, never new intent.

### Lab D — EF Core mapping and concurrency checks

Use EF for read projections and administrative state with optimistic concurrency; the approval path uses SQL procedure transaction ownership. Example separate session model (create migration in a dedicated test context, not against the procedure-owned schema):

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class SessionRow {
 public Guid Id {get;set;}
 public int TenantId {get;set;}
 public Guid ActorId {get;set;}
 public long Epoch {get;set;}
 public DateTimeOffset AbsoluteExpiry {get;set;}
 public DateTimeOffset IdleExpiry {get;set;}
 public bool Revoked {get;set;}
 public byte[] Version {get;set;}=[];
}
public sealed class SessionDb(DbContextOptions<SessionDb> options):DbContext(options) {
 public DbSet<SessionRow> Sessions=>Set<SessionRow>();
 protected override void OnModelCreating(ModelBuilder m) {
  m.Entity<SessionRow>().HasKey(x=>new{x.TenantId,x.Id});
  m.Entity<SessionRow>().Property(x=>x.Version).IsRowVersion();
  m.Entity<SessionRow>().HasIndex(x=>new{x.TenantId,x.ActorId});
 }
}
```

Use trusted tenant/actor predicates on every query, compare epoch with authoritative actor state, use no-tracking projections, never expose the session ID in logs. On `DbUpdateConcurrencyException`, reload and refuse resurrection of a revoked session; only retry an allowed transition. A prior successful read does not guarantee current authorization at a later write. Session check and financial commit must share an appropriate serialization mechanism for critical actions. Do not use a global filter as the only isolation boundary; administrative queries and raw SQL need their own checks.

### Lab E — Local ASP.NET Core Identity, password and passkey enrollment

Separate app; use supported .NET 10 template with individual authentication (`dotnet new blazor -au Individual -f net10.0 -n LocalIdentity`). Follow Microsoft passkey documentation for template version, supported browser, HTTPS, RP configuration and registration UI. Do not implement challenge signatures. Configure password policy explicitly (not a complete NIST policy; add breached-password validator and rate controls):

```csharp
builder.Services.Configure<Microsoft.AspNetCore.Identity.IdentityOptions>(o=> {
 o.Password.RequiredLength=15;
 o.Password.RequireDigit=false; o.Password.RequireLowercase=false;
 o.Password.RequireUppercase=false; o.Password.RequireNonAlphanumeric=false;
 o.Password.RequiredUniqueChars=1;
 o.Lockout.AllowedForNewUsers=true;
 o.Lockout.MaxFailedAccessAttempts=5;
 o.Lockout.DefaultLockoutTimeSpan=TimeSpan.FromMinutes(5);
 o.SignIn.RequireConfirmedAccount=true;
});
```

Identity's versioned PBKDF2 hasher supports upgrade via `SuccessRehashNeeded`; use `UserManager`/`SignInManager` to preserve security stamps, concurrency and lockout semantics. Configure work factor after benchmarking, not by replacing hashing with SHA-256. A blocklist validator must reject compromised choices without sending plaintext to a third party. Add password maximum supporting at least 64 characters with request-size protection; never silently truncate. For Argon2id use an approved maintained library, parameter/version serialization, memory limits and migration tests; bcrypt only for compatible legacy hashes. Enroll passkeys while authenticated with approved assurance, verify user, enforce RP/origin policy, notify established channel, protect removal/recovery. Test real browser registration and authentication on localhost with synthetic user. A synced authenticator and device-bound key have different assurance policies. Enable TOTP with supported Identity UI and test replay protection separately; do not assume framework defaults satisfy a bank's exact single-use requirement. No TOTP seeds or recovery codes in logs.

### Lab F — Browser BFF, cookie lifecycle and Redis session store

Separate browser host: use OIDC authorization-code middleware and confidential client credentials from vault, server-side token cache, cookie authentication and anti-forgery. Configure cookie security:

```csharp
builder.Services.ConfigureApplicationCookie(o=> {
 o.Cookie.Name="__Host-bank-session";
 o.Cookie.Path="/";
 o.Cookie.HttpOnly=true;
 o.Cookie.SecurePolicy=Microsoft.AspNetCore.Http.CookieSecurePolicy.Always;
 o.Cookie.SameSite=Microsoft.AspNetCore.Http.SameSiteMode.Lax;
 o.ExpireTimeSpan=TimeSpan.FromMinutes(15);
 o.SlidingExpiration=true;
});
```

This config is for Identity application cookie, not arbitrary OIDC schemes. Enforce absolute expiry in server-side validation, rotate session on authentication/privilege change, revoke on logout or security stamp change. Shared key ring: persist Data Protection keys to approved durable storage, protect with Key Vault or certificate, configure same application discriminator only across replicas of the same application. Redis `ITicketStore` adapter design: store encrypted/protected ticket under random opaque key with TTL bounded by absolute expiry; renew via CAS only if active and epoch unchanged; on missing key or unavailable Redis require reauthentication or safe unavailable response. Never renew after revoke. Redis is not authoritative for bank entitlements; separate SQL current actor checks. This is adapter design, not an implemented ITicketStore. For CSRF validate tokens on unsafe cookie-authenticated endpoints; SameSite alone not sufficient. External login correlation cookies may require different settings; use framework defaults and tested provider configuration.

### Lab G — Workload identity and mTLS

Install `Azure.Identity`, `Azure.Messaging.ServiceBus` in a separate worker. Production Azure example:

```csharp
using Azure.Identity;
using Azure.Messaging.ServiceBus;
var credential=new ManagedIdentityCredential(); // system-assigned Azure resource
await using var bus=new ServiceBusClient("<namespace>.servicebus.windows.net",credential);
await using var sender=bus.CreateSender("payment-events");
// event body from durable outbox; stable MessageId; no human token
await sender.SendMessageAsync(new ServiceBusMessage("{\"type\":\"LabNotice\"}") {MessageId="lab-event-001"});
```

Grant sender only Azure Service Bus Data Sender on required scope; consumer gets receiver scope. Use `WorkloadIdentityCredential` for configured AKS federation, exact issuer/subject/audience and service account. Local developer credential path is explicitly separate. SQL Azure managed identity connection strings differ from local SQL Server; do not assume SQL Server on-prem supports managed identity identically. Kafka use supported SASL/OAUTHBEARER or mTLS with ACLs per topic/group; Redis TLS/ACLs and scoped commands. For ASP.NET Core certificate authentication use `Microsoft.AspNetCore.Authentication.Certificate` with trusted chain, revocation and certificate-to-principal mapping; configure Kestrel or trusted proxy certificate forwarding per deployment. Test expired/revoked/wrong identity certificates and key rotation using disposable PKI. Never disable TLS verification. Verify managed identity token acquisition and data-plane permission independently.

### Lab H — Step-up proof and financial integration design

```mermaid
sequenceDiagram
 participant C as Checker
 participant I as IdP
 participant P as Proof issuer
 participant S as SQL authority
 C->>I: Fresh approved authentication context
 I-->>C: Trusted assurance assertion
 C->>P: Confirm displayed immutable instruction
 P->>S: Bind proof to actor, revision, epoch and expiry
 S-->>P: Durable proof identity
 C->>S: Via API: approve with proof
 S->>S: Check current actor, separation, revision, consume proof and commit
 S-->>C: Durable receipt
```

Proof issuer must bind fresh assurance event to the confirmation session using a supported provider mechanism and a server-owned nonce, not accept a reusable arbitrary token as transaction evidence. User sees beneficiary/amount/currency sourced from authoritative row; explicitly confirms. Use proof issuance procedure with locks and uniqueness, rate limits, audit and short expiry; proof consumption and financial effect share transaction. Implement this as an extension to Lab B and Guide 14 workflow; no external provider call inside SQL transaction. Approval evidence should remain durable after proof expiry; a repeated successful approval returns existing receipt only to currently authorized actor. A revoked actor cannot use existing proof even if token signature still valid. Maker-checker uses internal actor, not external login alias. Test proof expiry, two checkers racing, self-approval through second identity mapped to maker, changed revision, revocation during approval and lost acknowledgement. No automatic release of uncertain settlement funds.

### Lab I — Authorized concurrency and fault injection

Use two SQL sessions and synthetic proof IDs. Hold `UPDLOCK,HOLDLOCK` on checker actor in session A within transaction. In session B invoke `ConsumeApproval`; observe waiting, then rollback A. For revocation-first case, update Active and epoch in A, commit, then B must deny. For approval-first case, let approval commit before revocation; historical receipt must remain. Reset disposable DB between cases. Submit two concurrent same-proof calls: expected one approval, one existing receipt; different proof for same payment: conflict. Verify no partial proof use after injected rollback (add test-only THROW after proof update inside transaction, remove in production). Check `ApprovalReceipt` count, exact actor/revision/proof, used state and `Payment.ApprovedBy`; not merely HTTP status. Revoke actor after proof issuance and before consumption: no new approval. Restore old snapshot in isolated database: never expose to traffic; compare external revocation journal and bump recovery epoch before enabling financial effects. Simulate IdP metadata/JWKS unavailability via lab proxy or controlled mock; validate existing trusted key behavior and no unknown-key fail-open. Simulate Redis outage: session cannot be resurrected or used as entitlement truth. Limit load and abort on host saturation.

### Lab J — Architecture tests, deterministic clock and policy tests

```csharp
// Rules/ApprovalRules.cs — pure defense-in-depth predicate, not authority
public static class ApprovalRules {
 public static bool CanApprove(Guid maker,Guid actor,bool active,bool checker,
 long expected,long actual,long proofEpoch,long currentEpoch,DateTimeOffset expiry,TimeProvider clock)
 => maker!=actor && active && checker && expected==actual && proofEpoch==currentEpoch
 && expiry>clock.GetUtcNow();
}
```

```csharp
// Tests/ApprovalTests.cs
using Xunit;
public sealed class ApprovalTests {
 [Fact] public void AliasCannotSelfApprove(){
  var id=Guid.NewGuid();
  Assert.False(ApprovalRules.CanApprove(id,id,true,true,1,1,1,1,
   DateTimeOffset.UtcNow.AddHours(1),TimeProvider.System));
 }
 [Fact] public void OldEpochCannotApprove(){
  Assert.False(ApprovalRules.CanApprove(Guid.NewGuid(),Guid.NewGuid(),true,true,1,1,1,2,
   DateTimeOffset.UtcNow.AddHours(1),TimeProvider.System));
 }
}
```

Extend with FakeTimeProvider from Microsoft.Extensions.TimeProvider.Testing; test exact expiration boundary and no wall-clock sleeps. Real SQL provider integration required; EF InMemory cannot prove locking or constraints. WebApplicationFactory test-only issuer with synthetic signing key, explicit audience and claims; do not ship test auth handler. Validate actual JWT middleware negative cases independently from fake principal tests. Architecture rules: domain does not reference web identity types; infrastructure maps verified identities; endpoints never accept actor/tenant as authoritative request body; proof issuer separate privileged adapter; no unapproved direct table writes; no secrets in telemetry dimensions. Use dependency graph tests and source/config review, plus real database permission tests. Test app-only credentials cannot hit human approval endpoint.

### Lab K — Security observability and benchmarking

Capture bounded outcome categories: `authn_result`, `scheme`, `reason_class`, `region`, `authz_policy`, `proof_result`; never label metrics by user, session, token or payment ID. Log protected internal actor reference only under access-controlled audit policy; security logs separate from public diagnostics. Monitor sign-in failures, step-up challenge rate, enrollment/removal, password reset, recovery, token validation errors, key refresh age, session revocation lag, proof consumption conflict and maker-checker denials. IdP sign-in logs and SQL audit correlate by approved business identifiers; trace IDs are diagnostic, not authority. Alert on missing evidence and ingestion loss; sample diagnostics, never mandatory financial approval audit. Use OpenTelemetry Meter counters and histograms; export to approved backend with redaction and retention.

BenchmarkDotNet separate console project with `Microsoft.Extensions.Identity.Core` and `BenchmarkDotNet`:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Microsoft.AspNetCore.Identity;
BenchmarkRunner.Run<HashBench>();
[MemoryDiagnoser]
public class HashBench {
 private readonly PasswordHasher<object> h=new();
 private readonly object user=new();
 private const string Synthetic="only-a-synthetic-benchmark-password";
 private string stored="";
 [GlobalSetup] public void Setup()=>stored=h.HashPassword(user,Synthetic);
 [Benchmark] public PasswordVerificationResult Verify()=>h.VerifyHashedPassword(user,stored,Synthetic);
 [Benchmark] public string Hash()=>h.HashPassword(user,Synthetic);
}
```

Compare approved work factors using separate runs, record CPU, allocations, p50/p95/p99 and concurrent verification goodput under bounded admission. BDN microbenchmark is not HTTP capacity proof. Use k6 constant-arrival rate against local synthetic read/authentication endpoint only with written authorization; measure rejected/admitted goodput, DB occupancy and queue age. Do not load-test a live IdP without explicit permission. Benchmark results blank until executed. Never optimize by weakening hash policy below approved floor.

### Lab L — Federation, recovery and regional tabletop

Create isolated SAML test RP using maintained library, metadata allowlist and signed assertion validation; verify wrong issuer/audience, expired assertion, incorrect recipient, correlation mismatch and replay rejection with generated test fixtures. Do not create forged assertions for real services. For Kerberos use approved lab AD DS and SPN, validate ticket expiry and constrained delegation policy; test time drift via controlled lab configuration, not production clock changes. Simulate recovery after loss of authenticators: independent proofing, dual-approved enrollment, notify old channels, revoke old sessions, verify high-risk hold and audit. Restore identity DB in disconnected environment, compare expected revocations with independent journal, rotate compromised signing or protection keys using supported mechanism and reconcile membership. Do not use DR to bypass policy.

## 06 — Enterprise banking scenarios

### 6.1 Retail account access

Use customer identity provider with appropriate proofing and verified recovery channels. Prefer passkeys, offer accessible approved alternatives, distinguish enrollment from account entitlement. Balance viewing requires current customer/account mapping; do not infer ownership from a successfully authenticated email. For high-risk beneficiary changes, show exact new beneficiary and require fresh assurance plus separate transaction confirmation. A change to recovery phone must not immediately authorize a high-value transfer; apply risk-based restrictions, notify existing trusted channels and escalate unusual combinations. Preserve privacy: risk signals and device fingerprints need defined collection and retention policies. Financial status remains SQL-authoritative; outage of a personalization cache cannot grant access.

### 6.2 Corporate maker-checker

Maker submits immutable SGD instruction, checker signs in independently under approved authentication strength, RP resolves both to internal actors, displays authoritative instruction revision and obtains fresh confirmation. Authority checks current membership, proof epoch, payment revision and distinct actor inside local transaction. Two external accounts linked to one person are still one actor. A delegated corporate checker must have resource/portfolio scope, not blanket tenant-wide privilege; Lab B deliberately uses tenant-wide synthetic checkers. Multiple approval thresholds require distinct role-qualified actors and durable threshold evaluation; do not count multiple factors as multiple people. If authorization changes while approval is in progress, serialize with the same membership authority; record whether approval or revocation won. Once payment accepted, revoke future human actions but preserve durable obligations for separately authorized workers.

### 6.3 Partner federation and merger

Each partner has explicit issuer, audience, signing trust, provisioning rules and contract expiry. Bind external identities to existing internal actor only through verified account linking, independent review and audit. Multiple directories can use identical object IDs; composite issuer/directory and subject keys prevent collision. If partner changes identity provider, migrate mappings with dual approval and prove historical attribution remains intact. Test cross-issuer subject collisions, stale metadata, unsupported assurance and partner deprovisioning. No automatic account merging by email or domain suffix.

### 6.4 Settlement workers and service identity

Settlement worker uses dedicated managed identity and scoped queue receive/SQL procedure permissions; no employee token persisted in durable job. Carry original maker/checker references as audit facts, not impersonation credentials. Workload claims are checked against service audience and permission, separate from delegated human endpoints. Provider mTLS keys have independent rotation and trust schedule. On credential expiry, stop unsafe dispatch, preserve jobs, recover original provider reference after rotation. A retry uses same business operation identity, not same expired bearer token. Message authenticity requires trusted broker scope and schema validation; application-level sender authorization may be necessary where multiple publishers share broker access.

### 6.5 Regional failover and identity control plane outage

A secondary region needs reachable approved IdP endpoints, replicated protected key ring, independent entitlement/revocation evidence and current financial ownership epoch. A cached token validated using a previously trusted key may remain valid until policy expiry; no new trust in unknown issuer/key. Define degraded read policy explicitly. Unknown membership or step-up evidence blocks high-risk approval. Failover cannot reset account disablement, proof expiry, session epoch or replay history. Use immutable backup evidence, independently verified recovery authority and staged traffic restoration. Restore exercises include time skew, certificate rollover and IdP outage together; shared IdP is a correlated failure domain. Reconciliation is independent of sampled telemetry.

### 6.6 Account recovery and insider support

Recovery operator verifies identity according to approved proofing process, obtains independent authorization for privileged resets, records reason and evidence, notifies old channels, revokes prior credentials and sessions, and grants only limited recovery capability. Do not request recovery code or password through support chat. Protect support identities with phishing-resistant MFA and just-in-time access. A recovery operation must not simultaneously grant payment approval. High-risk changes and fraud review have separate duties, auditable exception process and finite time windows. User self-service recovery must not expose account existence through response body or timing differences beyond documented tolerance.

## 07 — Performance, security and operations

### 7.1 Worked engineering calculations (illustrative, not measured)

| ID | Model and input | Result and design consequence |
|---|---|---|
| P01 | PBKDF2 verification 80 ms CPU, 8 cores, target 65% | 8×0.65/0.08 = 65 verifications/s ideal; reserve CPU for API |
| P02 | Argon2id 19 MiB × 64 concurrent hashes | 1,216 MiB working memory before runtime overhead; cap permits |
| P03 | 400 logins/s × 120 ms elapsed | 48 mean active logins (Little's Law); not a tail bound |
| P04 | 32 hash permits × 100 ms service time | 320/s ideal ceiling; CPU may be lower |
| P05 | Offered 500/s, sustained 320/s, queue 900 | fills in 5 s; shed before excessive wait |
| P06 | 12 replicas × 20 DB connections reserved for identity | 240 possible connections; include other workloads |
| P07 | 6 replicas each 100/s, lose 2 | 400/s remaining; 280/s at 70% target |
| P08 | 600/s across 3 zones, 250/s per zone | 500/s survives one zone, insufficient; preprovision |
| P09 | 15 min access token + 30 s accepted clock skew | up to about 930 s validity after issue if no other checks; not instant revocation |
| P10 | membership cache TTL 20 s + propagation 5 s | illustrative 25 s exposure only if delivery bound holds; critical actions use current SQL |
| P11 | idle 15 min, absolute 8 h, activity every 10 min | idle never expires while active; absolute bound still 8 h |
| P12 | TOTP 30 s step and ±1 accepted step | up to 3 candidate steps; replay ledger required |
| P13 | 6-digit OTP, 5 attempts, up to 3 distinct accepted codes | union-bound probability ≤15/1,000,000 per controlled attempt budget; not total account compromise probability |
| P14 | 100,000 active sessions × 2 KiB ticket | ~195.3 MiB payload; index/Redis overhead separate |
| P15 | 4,000 session validations/s × 2 ms | 8 mean simultaneous validations; p99 and pool limits separately |
| P16 | 2,000 token validations/s × 0.3 ms CPU | 0.6 CPU core ideal signature cost; JSON and policy extra |
| P17 | 20 approval proofs/s × 300 s TTL | 6,000 live proofs steady state; used evidence retention separate |
| P18 | 80 approvals/s × 500 B audit × 86,400 s | 3.456 GB/day raw; 90 days = 311.04 GB |
| P19 | 60 s outage × 200 jobs/s | 12,000 backlog; with 300/s recovery vs 200/s ingress, 120 s drain |
| P20 | 99.9% request availability over 2 million eligible calls | 2,000 bad calls budget; integrity failures are hard gates |
| P21 | 0.5% bad ratio / 0.1% allowed | 5× burn rate; validate multi-window signal |
| P22 | 3 retrying layers × 3 attempts per layer | 27 deepest attempts per original; use one retry owner |
| P23 | 20 s possible replication loss × 50 revocations/s | up to 1,000 affected revocation identities; independently compare actual history |
| P24 | DR detect 30 + fence 60 + restore 180 + verify 240 + cutover 30 s | 540 s = 9 min modeled sequential RTO; measure actual critical path |
| P25 | 5 outcome labels × 4 schemes × 3 regions × 10 routes | 600 possible series before histogram buckets; exclude actor IDs |
| P26 | 50 ms IdP call, 20 ms SQL mapping, 10 ms local policy sequential | 80 ms modeled critical path; parallelize only independent reads |

### 7.2 Observability and audit contract

Use structured categories, stable event IDs and explicit source clocks. Audit enrollment, credential removal, reset, role provisioning, revocation, proof issuance, proof consumption, denial, admin override, trust/key rollover and recovery. Capture actor, target, operation identity, policy version, timestamp, reason and outcome under access control; never raw tokens, passwords, session cookies, OTP, recovery secret, assertion XML or private key. Authentication logs may contain personal information and need restricted access and approved retention. An audit event is not proof of successful financial commit unless correlated with durable receipt. Keep a durable transaction audit independent of exporter availability. Use tamper-evident or immutable storage and independent custody where required; hash chaining alone cannot prevent deletion of the entire history.

Illustrative PromQL (metric names are application-defined, confirm actual exported names):

```promql
sum(rate(bank_auth_attempts_total{result="denied"}[5m]))
/
clamp_min(sum(rate(bank_auth_attempts_total[5m])), 0.001)
```

Alert separately on missing metrics; low traffic makes ratios noisy. Track latency histogram by scheme, metadata refresh failures, proof expiry/epoch denials, actor revocation propagation lag, session store errors, queue age and pending settlement obligations. KQL example for Entra diagnostic export (schema and licensing vary):

```kusto
SigninLogs
| where TimeGenerated > ago(1h)
| summarize Attempts=count(), Failures=countif(ResultType != "0")
    by bin(TimeGenerated, 5m), AppDisplayName
```

Avoid displaying individual account details in shared dashboards. Inspect IdP audit, API trace, SQL receipt, revocation ledger and provider evidence in an authorized incident workspace. Separate diagnostic correlation from business authority. Use RED for authentication endpoints, USE for KDF CPU/memory and database pool. SLOs: availability of eligible sign-in requests, approval latency, revocation freshness, recovery completion and proof issuer availability; define denominator and exclusions. Security invariants remain hard gates independent of error budgets.

### 7.3 Operational runbooks

| Incident | Containment | Verification and recovery |
|---|---|---|
| Suspected account compromise | Disable affected actor and revoke sessions; preserve accepted obligations | Compare audit and financial receipts, reproof recovery, rotate authenticators |
| Credential stuffing indicators | Bound global/account admission; avoid mass lockout | Verify generic failures, monitor legitimate goodput and risk signals |
| MFA factor loss | Restrict high-risk actions, start approved recovery | Notify old channels; prove old factor/session revoked |
| Signing key rollover failure | Keep only configured trusted keys within policy; fail closed on unknown key | Verify provider metadata and overlapping keys in sandbox |
| IdP outage | Stop new high-risk approvals; protect existing authorized settlement work | Restore provider path; check freshness and no bypass |
| Redis ticket store outage | Reject missing sessions; protect origin | Restore protected state or force reauthentication; no resurrection |
| SQL membership unavailable | Block new sensitive actions | Verify recovery epoch and membership before reopening |
| Suspicious checker approval | Contain actor and instruction, preserve evidence | Compare exact proof, maker/checker, receipt and provider status |
| Workload identity failure | Stop unsafe dispatch; keep durable jobs | Restore scoped credential, replay stable event/provider identity |
| Certificate nearing expiry | Stage approved replacement and trust overlap | Verify both directions, retire old credential, monitor handshake failures |
| Recovery region stale | Fence financial writes | Reconcile revocations and proofs against independent journal |
| Audit pipeline missing | Preserve local durable evidence and alert independent channel | Re-export from durable source, verify completeness |

### 7.4 Benchmark record template

Record exact SDK/package versions, CPU/memory, OS, database configuration, KDF algorithm and parameters, payload size, concurrency and traffic mix; compare baseline/changed p50/p95/p99, goodput, rejection ratio, CPU, allocated bytes, GC, SQL waits, and correctness. Include warmup, duration, repeats, confidence ranges and independent receipt checks. All measurements in this guide are modeled or TBD, not empirical. Stop a test on unexpected real traffic, resource saturation or invariant failure.

## 08 — Best practices and anti-patterns

| Anti-pattern | Corrective engineering decision |
|---|---|
| Email as primary identity | Issuer + stable subject mapping |
| Directory tenant equals business tenant | Explicit approved membership |
| Trust gateway identity header from internet | Validate supported credential at boundary |
| Accept ID token as API access token | Enforce audience and token contract |
| Ignore audience | Validate exact configured API audience |
| Accept arbitrary issuer | Allowlist trusted issuer and metadata |
| Accept arbitrary algorithm/key URL | Pin supported algorithms and trusted discovery |
| Treat token iat as fresh MFA | Use verified assurance evidence |
| Treat amr as universal assurance | Map issuer-specific policy |
| Treat MFA as transaction consent | Bind exact payment revision |
| Self-approval via alternate login | Resolve durable internal actor |
| Role cached indefinitely | Current resource authorization |
| Password stored encrypted for recovery | Salted verification hash |
| Fast SHA hash for passwords | Approved adaptive KDF |
| Shared static salt | Random per credential salt |
| Pepper in same database | Separate protected key custody |
| Silent bcrypt truncation | Explicit compatible migration |
| Arbitrary periodic password changes | Change on compromise and policy grounds |
| Unlimited password hashing tasks | Bounded concurrency and admission |
| Raw OTP seeds in diagnostics | Protected secret storage |
| TOTP replay assumed impossible | Atomic replay protection |
| All passkeys labeled AAL3 | Evaluate exportability and assurance |
| Recovery via weaker unreviewed channel | Governed recovery and revocation |
| Generic push prompts for transactions | Explicit intent confirmation |
| Cookie without anti-CSRF | Anti-forgery on unsafe actions |
| JWT in browser localStorage | BFF and protected cookie where appropriate |
| Sliding expiry only | Independent absolute expiry |
| Logout assumed instant JWT revocation | Document token and session boundaries |
| Redis authoritative entitlements | Current SQL resource checks |
| Redis loss recreates session | Missing state requires reauthentication |
| Shared key ring across unrelated apps | Application discriminator and isolated custody |
| Runtime uses deployment admin identity | Separate scoped principals |
| Long-lived client secret in repo | Managed/federated identity or vault |
| Disable certificate validation to fix outage | Repair trust and rotation |
| Forward employee tokens into jobs | Workload credential plus audit identity |
| Replay after DR from stale database | Independent epoch/history verification |
| Telemetry success is financial proof | Durable approval/ledger receipts |
| Direct SQL writes by API | Restricted stored procedures |
| Test auth in production | Separate test host and gated builds |
| Global fail-open on IdP outage | Explicit degraded policy and fail closed |
| Unbounded metric cardinality | Bounded safe dimensions |
| Risk scores replace hard gates | Verify mandatory invariants |
| Trust account linking by same email | Verified linking and review |

## 09 — Testing and validation

Tests below are proposed, not executed. Use authorized synthetic accounts, sandbox issuer and real SQL provider; no production identity traffic. Each test includes expected behavior and evidence. Keep separate test-only signing keys; never export or reuse production signing material.

| ID | Scenario | Expected evidence |
|---|---|---|
| V01 | Valid issuer and audience | authenticated principal mapped correctly |
| V02 | Wrong issuer | 401, no SQL approval |
| V03 | Wrong audience | 401 |
| V04 | Expired access token | 401 outside configured skew |
| V05 | Future not-before | 401 outside skew |
| V06 | Unsupported algorithm | 401 |
| V07 | Unknown signing key | refusal unless trusted rollover succeeds |
| V08 | Invalid signature | 401 |
| V09 | Missing delegated scope | 403 |
| V10 | App-only identity at approval | 403 |
| V11 | Missing authentication context | refusal/challenge according to contract |
| V12 | Untrusted MFA header | no effect |
| V13 | Token renewal without fresh login | no fresh assurance inferred |
| V14 | Same object ID in other directory | no unauthorized mapping |
| V15 | Changed email | stable actor unchanged |
| V16 | Unprovisioned actor | no approval |
| V17 | Disabled membership | no approval |
| V18 | Missing checker role | no approval |
| V19 | Cross-tenant object | no disclosure/effect |
| V20 | Alternate external identity of maker | self-approval denied |
| V21 | Valid independent checker | exactly one receipt |
| V22 | Expired proof | no consumption |
| V23 | Wrong proof epoch | no consumption |
| V24 | Wrong proof actor | no consumption |
| V25 | Wrong proof payment | no consumption |
| V26 | Wrong revision | no consumption |
| V27 | Same proof concurrent duplicate | one receipt and stable replay |
| V28 | Two different proofs race | one approval, conflict |
| V29 | Revocation commits first | approval denied |
| V30 | Approval commits first | historical receipt retained |
| V31 | Failure after proof update | rollback leaves proof unused |
| V32 | Lost approval response | original receipt recovered under current policy |
| V33 | Runtime direct table update | database permission denied |
| V34 | Unknown identity mapping | no side effect |
| V35 | Password policy length boundaries | explicit acceptance/refusal |
| V36 | Compromised password blocklist | rejected without plaintext logging |
| V37 | Same password twice | distinct salted hashes |
| V38 | Old hash version | upgraded only after valid verification |
| V39 | Concurrent password change/rehash | no stale overwrite |
| V40 | Bounded KDF stress | resource cap and useful goodput |
| V41 | TOTP accepted code replay | second acceptance denied |
| V42 | TOTP clock drift | only policy window accepted |
| V43 | Recovery code reused | denied |
| V44 | Passkey wrong RP/origin fixture | denied by supported verifier |
| V45 | Passkey challenge replay fixture | denied |
| V46 | Passkey user verification missing | denied where required |
| V47 | Unauthorized authenticator enrollment | blocked and audited |
| V48 | Session fixation | session rotated on sign-in |
| V49 | Cookie missing anti-forgery | unsafe action refused |
| V50 | Idle expiry | reauthentication required |
| V51 | Absolute expiry despite activity | reauthentication required |
| V52 | Concurrent renew and revoke | no resurrection |
| V53 | Redis loss | no privilege elevation |
| V54 | Data Protection key ring mismatch | safe refusal |
| V55 | SAML wrong audience | rejected by library |
| V56 | SAML replay | denied under configured replay policy |
| V57 | LDAP outage | sensitive action fails closed |
| V58 | Kerberos wrong SPN | authentication fails |
| V59 | Expired client certificate | rejected |
| V60 | Wrong workload role | data-plane denied |
| V61 | Managed identity token outage | durable jobs remain |
| V62 | IdP metadata outage | no acceptance of unknown trust |
| V63 | Restore stale revocation epoch | region fenced |
| V64 | Audit exporter stopped | local durable evidence intact |
| V65 | Logs and traces inspection | no credential material |
| V66 | Dependency architecture check | domain independent of HTTP identity |
| V67 | Account recovery tabletop | approved verification and old-session revocation |
| V68 | Settlement after human deprovision | existing obligations processed only by approved workload |
| V69 | Tenant-specific cache collision | no cross-tenant disclosure |
| V70 | Risk decision unavailable | high-risk operation blocked |
| V71 | Load plus key rotation | bounded resource use; correct validation |
| V72 | Regional combined outage | controlled recovery and exact reconciliation |

Traceability: I1–I3 → V01–V20, V34, V55–V60; I4 → V02–V12, V53–V54, V62; I5–I7 → V11–V13, V20–V32, V70; I8 → V36, V64–V65; I9 → V41–V47, V67; I10–I12 → V53, V57, V61–V63, V68, V72. Tests V35–V59 and deployment fault exercises require the separate adapters described in labs E–L. No assertion of passing results.

## 10 — Production readiness checklist

All items are pending until independently verified and linked to evidence.

- [ ] Identity threat model and inventory approved.
- [ ] IAL, AAL and FAL selected per use case.
- [ ] Human and workload identities separated.
- [ ] Approved issuer and audience contracts documented.
- [ ] Token type and algorithm policy verified.
- [ ] Signature, expiry and not-before validation tested.
- [ ] No arbitrary metadata or key URL trust.
- [ ] Stable issuer-subject mapping enforced.
- [ ] Business tenant provisioning independent of directory tenant.
- [ ] Account linking requires verified governance.
- [ ] Joiner/mover/leaver SLAs measured.
- [ ] Current entitlement checks on sensitive transactions.
- [ ] Independent maker-checker actor mapping verified.
- [ ] Transaction confirmation binds exact revision and details.
- [ ] Fresh assurance policy and claims challenge implemented.
- [ ] Proof expiry, single use and epoch enforced atomically.
- [ ] Financial effects and approval evidence share transaction where required.
- [ ] Revocation serialization point documented.
- [ ] Lost response recovery uses original identity.
- [ ] Password KDF reviewed and benchmarked.
- [ ] Unique salts and approved pepper custody if used.
- [ ] Breached-password and length policies tested.
- [ ] KDF resource admission bounded.
- [ ] Generic authentication failures reviewed.
- [ ] Account throttling avoids indefinite denial of service.
- [ ] MFA enrollment protected.
- [ ] TOTP seed and replay policy verified.
- [ ] Passkey RP/origin/user verification tested.
- [ ] Authenticator assurance and exportability verified.
- [ ] Recovery codes single use and protected.
- [ ] Recovery does not silently downgrade assurance.
- [ ] Privileged recovery requires independent approval.
- [ ] Session idle and absolute limits enforced.
- [ ] Session rotated after sign-in/privilege change.
- [ ] Cookie flags and anti-CSRF tested.
- [ ] Protected shared key ring and rotation tested.
- [ ] Session renewal cannot resurrect revoked state.
- [ ] Redis loss handled safely.
- [ ] Token retention and refresh rotation reviewed.
- [ ] Revocation delay measured and accepted.
- [ ] SAML metadata and replay policy tested where applicable.
- [ ] Kerberos SPN/delegation and directory TLS reviewed.
- [ ] Workload identities have named owners.
- [ ] Managed identity permissions scoped to resources.
- [ ] Federation issuer, subject and audience restricted.
- [ ] Certificate trust, rotation and expiry verified.
- [ ] Broker producer/consumer identities separated.
- [ ] SQL procedure permissions and direct-write denial verified.
- [ ] No human bearer token in durable jobs.
- [ ] Audit records contain approved identity evidence only.
- [ ] Secrets excluded from telemetry.
- [ ] Mandatory audit survives exporter loss.
- [ ] Security SLOs and alerts defined.
- [ ] Independent evidence custody approved.
- [ ] Backup key material and revocation history recoverable.
- [ ] Regional fencing and recovery epochs verified.
- [ ] IdP outage policy tested.
- [ ] Accepted settlement obligations recoverable under scoped identity.
- [ ] Real provider negative and concurrency tests executed.
- [ ] Authorized chaos and performance tests executed.
- [ ] Residual risks and exceptions approved with expiry.
- [ ] ADR and operating runbooks reviewed.

## 11 — Architecture Decision Record — ADR-SEC-002

**Title:** Provider-owned credentials, explicit identity mapping and transaction-bound financial assurance. **Status:** Proposed. **Context:** The preceding banking reference architecture distributes APIs, workers and data across cells while keeping financial invariants local. Login success alone cannot authorize high-impact actions. Credential recovery, federation, stale claims and regional restoration can undermine financial identity integrity.

**Decision:** Prefer approved managed identity providers and phishing-resistant human authentication. Separate proofing, authentication, federation, session and authorization contracts. Use stable issuer-scoped subjects mapped to durable internal actors and current business tenant membership. Require fresh, provider-verified assurance and exact transaction confirmation for sensitive operations. Consume single-use evidence in the authoritative transaction; enforce distinct maker/checker and current revocation epoch. Prefer managed identities or tightly scoped workload federation for services. Use supported cryptographic libraries, bounded credential verification and explicit session expiry/revocation. Keep Redis advisory/ephemeral, SQL authoritative and independent audit/recovery evidence protected. Preserve committed obligations after human deprovisioning through scoped workloads. Fail closed on uncertain financial authority.

**Alternatives:** Local password-only identity (rejected for privileged banking; weaker phishing resistance and more credential custody); gateway-only authorization (rejected; bypass and stale claims); fully stateless JWT without current membership checks (acceptable only for explicitly low-risk contracts, rejected for high-impact approval); custom WebAuthn/SAML protocol implementation (rejected; unnecessary cryptographic/protocol risk); blanket always-online IdP calls for every request (rejected as default; availability and latency impact, evaluate policy-specific checks).

**Consequences:** Additional state and verification calls, identity provider availability dependency, enrollment/recovery complexity and operational key lifecycle. Benefits: bounded identity exposure, explicit trust, durable attribution and revocation semantics. Remaining risks: compromised endpoint, privileged administrator, provider outage, colluding authorized actors, stale DR state, recovery social engineering. Mitigate with independent controls and verification; do not claim elimination. Evidence: V01–V72, release checklist, provider configuration review, proof issuance and financial integration test, regional recovery drill. Owners: identity platform, payment domain, security assurance and operations; review on issuer change, authentication policy change, new financial flow, incident or region migration.

**Reusable ADR template:** Context and threat IDs; affected assets/trust boundaries; alternatives; identity/assurance and token contract; resource authorization; credential/session lifecycle; recovery and outage semantics; operational budgets; controls and test IDs; residual risk owner; review date and status.

## 12 — Official technical references

Selected NIST, Microsoft and OWASP material checked during authoring; remaining links supplied as engineering references, not individually opened. Verify package/runtime support, cloud licensing and exact provider configuration before implementation.

1. [NIST SP 800-63-4 Digital Identity Guidelines](https://pages.nist.gov/800-63-4/sp800-63.html)
2. [NIST SP 800-63A-4 Identity Proofing](https://pages.nist.gov/800-63-4/sp800-63a.html)
3. [NIST SP 800-63B-4 Authentication](https://pages.nist.gov/800-63-4/sp800-63b.html)
4. [NIST authentication assurance levels](https://pages.nist.gov/800-63-4/sp800-63b/aal/)
5. [NIST authenticator requirements](https://pages.nist.gov/800-63-4/sp800-63b/authenticators/)
6. [NIST SP 800-63C-4 Federation](https://pages.nist.gov/800-63-4/sp800-63c.html)
7. [NIST implementation FAQ](https://pages.nist.gov/800-63-4-Implementation-Resources/faqs/)
8. [OWASP Authentication](https://cheatsheetseries.owasp.org/cheatsheets/Authentication_Cheat_Sheet.html)
9. [OWASP Password Storage](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html)
10. [OWASP Session Management](https://cheatsheetseries.owasp.org/cheatsheets/Session_Management_Cheat_Sheet.html)
11. [OWASP MFA](https://cheatsheetseries.owasp.org/cheatsheets/Multifactor_Authentication_Cheat_Sheet.html)
12. [OWASP Forgot Password](https://cheatsheetseries.owasp.org/cheatsheets/Forgot_Password_Cheat_Sheet.html)
13. [OWASP Transaction Authorization](https://cheatsheetseries.owasp.org/cheatsheets/Transaction_Authorization_Cheat_Sheet.html)
14. [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
15. [WebAuthn](https://www.w3.org/TR/webauthn-3/)
16. [FIDO Alliance passkeys](https://fidoalliance.org/passkeys/)
17. [RFC 6238 TOTP](https://www.rfc-editor.org/rfc/rfc6238)
18. [RFC 9106 Argon2](https://www.rfc-editor.org/rfc/rfc9106)
19. [RFC 8018 PBKDF2](https://www.rfc-editor.org/rfc/rfc8018)
20. [RFC 4511 LDAP](https://www.rfc-editor.org/rfc/rfc4511)
21. [RFC 4120 Kerberos](https://www.rfc-editor.org/rfc/rfc4120)
22. [OASIS SAML 2.0](https://www.oasis-open.org/standard/saml/)
23. [OpenID Connect Core](https://openid.net/specs/openid-connect-core-1_0.html)
24. [RFC 9700 OAuth Security BCP](https://www.rfc-editor.org/rfc/rfc9700)
25. [RFC 8725 JWT BCP](https://www.rfc-editor.org/rfc/rfc8725)
26. [RFC 8705 OAuth mTLS](https://www.rfc-editor.org/rfc/rfc8705)
27. [RFC 8446 TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446)
28. [Microsoft Entra security fundamentals](https://learn.microsoft.com/en-us/entra/architecture/secure-fundamentals)
29. [Entra workload authorization](https://learn.microsoft.com/en-us/entra/architecture/authorize-applications-resources-workloads)
30. [Authentication strengths](https://learn.microsoft.com/en-us/entra/identity/authentication/concept-authentication-strengths)
31. [How authentication strengths work](https://learn.microsoft.com/en-us/entra/identity/authentication/concept-authentication-strength-how-it-works)
32. [Claims challenges and authentication context](https://learn.microsoft.com/en-us/entra/identity-platform/claims-challenge)
33. [Access token claims reference](https://learn.microsoft.com/en-us/entra/identity-platform/access-token-claims-reference)
34. [Access tokens](https://learn.microsoft.com/en-us/entra/identity-platform/access-tokens)
35. [Continuous access evaluation](https://learn.microsoft.com/en-us/entra/identity/conditional-access/concept-continuous-access-evaluation)
36. [Managed identities overview](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
37. [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation)
38. [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview)
39. [ASP.NET Core authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/?view=aspnetcore-10.0)
40. [ASP.NET Core Identity](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/identity?view=aspnetcore-10.0)
41. [Identity configuration](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/identity-configuration?view=aspnetcore-10.0)
42. [ASP.NET Core passkeys](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/passkeys?view=aspnetcore-10.0)
43. [ASP.NET Core MFA](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/mfa?view=aspnetcore-10.0)
44. [JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
45. [Cookie authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/cookie?view=aspnetcore-10.0)
46. [Certificate authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/certauth?view=aspnetcore-10.0)
47. [Windows authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/windowsauth?view=aspnetcore-10.0)
48. [Data Protection configuration](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/configuration/overview?view=aspnetcore-10.0)
49. [Anti-request forgery](https://learn.microsoft.com/en-us/aspnet/core/security/anti-request-forgery?view=aspnetcore-10.0)
50. [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
51. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
52. [EF Core global query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
53. [SQL Server transaction locking](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
54. [SQL GRANT object permissions](https://learn.microsoft.com/en-us/sql/t-sql/statements/grant-object-permissions-transact-sql)
55. [Azure Service Bus managed identity](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-managed-service-identity)
56. [Redis ACL](https://redis.io/docs/latest/operate/oss_and_stack/management/security/acl/)
57. [Redis TLS](https://redis.io/docs/latest/operate/oss_and_stack/management/security/encryption/)
58. [Kafka security](https://kafka.apache.org/documentation/#security)
59. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
60. [BenchmarkDotNet](https://benchmarkdotnet.org/)
61. [Testcontainers for .NET](https://dotnet.testcontainers.org/)
62. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
63. [NIST Zero Trust Architecture](https://csrc.nist.gov/pubs/sp/800/207/final)

**Completion and limitations:** Document authored, structural checks only. No .NET SDK, SQL Server instance, test Entra tenant, real passkey browser tests or broker deployment were available for execution. Core SQL exercise verifies intended identity/approval invariants by design, not actual financial posting. Trusted proof issuance, real claims challenge, Redis ticket store, complete recovery service, local password blocklist/TOTP replay adapter, full mTLS/LDAP/SAML integration and settlement integration are specified extensions. Do not deploy as-is. Next: Phase 04 Guide 03 — Authorization & Access Control (RBAC, ABAC, ReBAC, resource policies, separation of duties and least privilege). See [master roadmap](../../roadmaps/enterprise-engineering/README.md).
