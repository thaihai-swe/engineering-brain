# Enterprise API & Web Application Security Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook | Guide 05 | ADR-SEC-005**

Edition: 2026-12-11. Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 compatibility 160, Redis, YARP and Microsoft Entra ID. Proposed engineering reference, not an ASVS certification or production deployment. All exercises are restricted to owned disposable environments, synthetic records and approved test identities. No production traffic, credentials, customer information or external targets.

Prerequisites: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Identity](guide-02-identity-and-authentication.md), [Authorization](guide-03-authorization-and-access-control.md), [OAuth/OIDC](guide-04-oauth2-and-openid-connect.md), [Database security](../../databases/sql-server/database-security-access-control.md), [Backend API](../../system-design/decision-guides/api-design-and-architecture.md), [Backend security](../../system-design/decision-guides/application-security.md), [Distributed reference architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Idempotency](../../system-design/distributed-systems/decision-guides/idempotency-deduplication-and-retries.md), [Distributed rate limiting](../../system-design/distributed-systems/decision-guides/rate-limiting-and-backpressure.md), [Observability](../../system-design/distributed-systems/decision-guides/observability-and-troubleshooting.md). Reuse contracts rather than merging incompatible lab databases.

## 01 — Core principles and mental models

Security is a property of an entire request and business lifecycle, not of a single WAF rule or middleware. A request crosses multiple interpreters (HTTP parser, router, JSON decoder, business policy, SQL engine, browser renderer). At each boundary identify which data is trusted, which grammar is accepted, which resource is protected and which identity is allowed to act. The same string can be harmless in plain text yet dangerous when interpreted as markup, SQL, shell syntax, a URL or a filesystem path. Avoid interpretation where possible; use typed interfaces and context-specific output handling otherwise.

Distinguish authentication (who), authorization (may do what to which resource now), validation (is input structurally and semantically acceptable), integrity (was exact intent preserved), confidentiality (who may observe), availability (can legitimate work progress) and accountability (can decisions be attributed). Validation is not authorization. Encoding is not sanitization. TLS is not object-level authorization. An authenticated provider callback is not automatically proof that a specific payment settled. An idempotency key is not a bearer credential. A rate-limit permit is not a financial permission.

### Security invariants

| ID | Required invariant | Authority |
|---|---|---|
| I01 | Only validated issuer/audience/principal enters protected routes | JWT/OIDC middleware |
| I02 | Every operation checks tenant, resource and action | Application policy and SQL |
| I03 | Only explicitly supported request fields are accepted | DTO and strict parser |
| I04 | Untrusted data never becomes executable syntax | Parameters, encoding, safe APIs |
| I05 | Cookie-authenticated mutations require request correlation | Antiforgery |
| I06 | Outbound destinations are preapproved | Egress policy |
| I07 | Uploaded content cannot execute or become public before clearance | Quarantine and release gate |
| I08 | CPU, memory, connections and queues have hard bounds | Ingress and resource bulkheads |
| I09 | Maker cannot approve own immutable instruction | Transactional guard |
| I10 | Approval respects current entitlement, version and amount | SQL transaction |
| I11 | Retries preserve one business identity and payload | Durable uniqueness |
| I12 | Provider events are authenticated, fresh and deduplicated | Signature and durable inbox |
| I13 | Unknown financial outcomes retain obligations | Receipt/provider verification |
| I14 | Sensitive values never appear in public errors or ordinary logs | Allowlisted output |
| I15 | Recovery cannot re-enable revoked authority or replay committed effects | Fencing and reconciliation |

```mermaid
flowchart LR
 U[Untrusted input] --> P[Parse once and bound]
 P --> V[Validate typed contract]
 V --> A[Authenticate and authorize resource]
 A --> T[Authoritative transaction]
 T --> O[Explicit response projection]
 O --> E[Context-specific output encoding]
 T --> D[Durable audit and outbox]
```

The diagram represents conceptual checks, not literal middleware order: cheap ingress bounds must precede expensive parsing, authentication must precede resource authorization, and authorization-dependent validation may require trusted business data. Reject unknowns by default, handle uncertainty explicitly, and grant minimum privileges to each component. Financial writes must remain safe when cache, telemetry or broker is unavailable. Denial of new work is distinct from loss of already accepted obligations.

### OWASP baseline and evidence model

Use the [OWASP Top 10:2025](https://top10.owasp.org/2025/) awareness categories, [API Security Top 10:2023](https://owasp.org/projects/api-security-project) and [ASVS 5.0.0](https://asvs.owasp.org/) verification baseline. They serve different purposes. Top 10 is not an exhaustive test checklist; ASVS is a requirements catalogue. For banking, select a risk-appropriate ASVS level and document stricter business requirements. Do not claim compliance from coverage of category names. Pin ASVS release and exact requirement IDs from the official machine-readable artifact in the actual assurance register; the mappings here are thematic, not a certified clause crosswalk.

| Web 2025 ID | Risk theme (paraphrased) | Banking control |
|---|---|---|
| A01 | Access control, including SSRF | Tenant and resource enforcement, egress restriction |
| A02 | Insecure configuration | Harden ingress, disable debug, trusted proxy settings |
| A03 | Supply chain compromise | Locked dependencies, provenance and patch gates |
| A04 | Cryptography weaknesses | TLS, approved key custody, rotation |
| A05 | Injection | Parameterized data access, output encoding |
| A06 | Design weaknesses | Threat models, immutable intent and separation of duties |
| A07 | Authentication weaknesses | Verified OIDC, session lifecycle |
| A08 | Code/data integrity failures | Signed artifacts, verified callbacks, safe parsers |
| A09 | Logging and alerting gaps | Bounded security telemetry and protected audit |
| A10 | Exceptional condition failures | Fail closed, atomic rollback, unknown-outcome recovery |

The 2025 list differs from 2021: SSRF is folded into access control, supply-chain coverage expands, and exceptional conditions receive explicit attention. Retain SSRF as a first-class engineering threat despite its category change.

| API 2023 ID | Risk theme | Control and verification |
|---|---|---|
| API1 | Object-level access | Test known objects across tenants and portfolios |
| API2 | Authentication | Reject wrong issuer, audience, expired tokens |
| API3 | Property-level access | Strict request DTOs, explicit output projections |
| API4 | Resource consumption | Body, depth, rate, concurrency and cost ceilings |
| API5 | Function-level access | Separate endpoint permissions and deny default |
| API6 | Sensitive business flow abuse | Velocity limits, maker-checker, fraud review |
| API7 | SSRF | Fixed destinations, network egress, redirect denial |
| API8 | Misconfiguration | TLS, headers, production-safe errors, route inventory |
| API9 | Inventory gaps | Versioned API catalogue and retirement controls |
| API10 | Unsafe upstream consumption | Schema, authenticity, deadlines and business correlation |

Evidence chain: threat ID -> requirement -> design control -> source/infra location -> test ID -> execution evidence -> owner -> residual risk and expiry. A skipped test is not a passing test. Record negative paths and independent financial observations, not merely status codes.

## 02 — Architecture and internal mechanisms

### Trust boundaries and layered control

```mermaid
flowchart TB
 subgraph Internet
 B[Browser / mobile] 
 P[Partner provider]
 end
 subgraph Edge
 W[WAF and TLS ingress] --> G[YARP fixed routes]
 end
 subgraph Application
 F[BFF session and CSRF] --> A[Payments API]
 H[Webhook verifier] --> Q[Durable inbox]
 A --> S[Resource policy]
 S --> D[SQL procedures]
 A --> R[Redis advisory cache / quotas]
 A --> U[Quarantine upload store]
 end
 subgraph RestrictedEgress
 X[Approved risk/provider client]
 end
 B --> W
 P --> W
 G --> F
 G --> A
 G --> H
 A --> X
 D --> L[Ledger audit and outbox]
 Q --> J[Verified workflow activity]
 J --> D
 L --> C[Independent reconciliation]
```

Separate browser, API, provider callback, administrative and worker audiences. An API gateway limits exposure, but internal APIs must validate credentials and resource scope independently. Network paths and forwarded headers are not user identity. Use firewall/private endpoint controls to prevent direct access to origins, authenticated workload hops and route-specific limits. Treat control plane, backup and telemetry as separate boundaries. Place Redis, SQL and brokers on restricted networks with independent credentials; do not expose them publicly. Trace data is diagnostic, not authoritative authorization evidence.

### Validation, canonicalization and parser boundaries

Validate length, type, range, allowed enumeration, cardinality, encoding and relationships. Use bounded integers in minor currency units, explicit currency contract and checked arithmetic. Separate syntactic checks (positive integer) from semantic checks (account exists, belongs to tenant, sufficient funds). Validate using the same representation consumed by the sink. Avoid recursive percent decoding, ad hoc Unicode folding and ambiguous multiple representations. For identifiers use typed GUIDs, fixed numeric IDs or tightly defined ASCII grammar; normalize human display text only according to a documented domain policy. Unicode normalization is not a general security filter. Reject control characters in log/display identifiers; do not normalize opaque signed bytes before verification.

For JSON, reject unknown fields on financial commands, duplicates, excessive nesting, overflow, nonfinite numbers and unsupported media types. Choose case-sensitive names, explicit naming and bounded body sizes. Canonical fingerprints must encode the semantic operation version and all relevant fields, never just arbitrary JSON serialization order. Sign raw bytes for webhook protocols that define that contract. Enforce identical parser behavior across gateway and backend; reject ambiguous framing and rely on supported HTTP stacks, not custom header splitting. Request smuggling defense is primarily parser agreement, timely patching and correct proxy configuration; do not pass ambiguous Content-Length/Transfer-Encoding combinations through custom code.

| Input | Accepted form | Additional enforcement |
|---|---|---|
| Payment ID | Nonempty GUID | Tenant-scoped unique identity |
| Amount | Integer 1..150000 minor SGD | Approval limit and funds at commit |
| Account | Positive integer | Ownership and target tenant |
| Version | Exact eight-byte rowversion | Compare current revision |
| Sort | Named enum | Map to fixed expression |
| Webhook | Bounded raw bytes and signed metadata | Durable unique provider event |
| Attachment | Allowed content class and bounded bytes | Quarantine, inspection, scoped retrieval |
| Outbound target | Registered service identifier | Fixed HTTPS URI, restricted egress |

### Injection and safe interpretation

SQL parameters keep values separate from query structure. EF LINQ typically translates values into parameters, but interpolating a user string into raw SQL text before calling a raw method defeats this protection. Use typed parameters and length/precision; identifiers cannot be bound as ordinary SQL values, so map a sort column or table to a fixed code constant. Stored procedures are not inherently safe if they build dynamic SQL from untrusted input. Use least-privilege procedure execution and avoid privileged generic query endpoints. Database authorization is a separate layer: parameterized cross-tenant queries can still disclose data.

For OS commands, prefer native library APIs. If an external tool is unavoidable, fix executable path and operation, use ArgumentList without a shell, validate all arguments and prevent option injection (a literal argument can still be interpreted as a flag). Run in constrained identity, filesystem, network and resource sandbox; set timeout, bound output and terminate process tree. Never allow a user to supply executable, arbitrary arguments or working directory. An antivirus or document converter is itself untrusted-content processing and belongs in an isolated worker.

XSS comes from unsafe rendering of untrusted data in HTML, attributes, JavaScript, CSS or URLs. Encode for the final context, use Razor automatic encoding and DOM textContent rather than innerHTML, avoid Html.Raw and unsafe script interpolation. If rich text is truly needed, use a maintained allowlist sanitizer and avoid subsequent transformations that reintroduce markup. URL encoding does not establish an allowed scheme. CSP limits execution opportunities but cannot substitute safe rendering. Trusted Types can add defense for supported browsers; assess compatibility.

### Browser security, CORS, CSRF and BFF

```mermaid
sequenceDiagram
 participant B as Browser
 participant F as BFF
 participant I as Identity provider
 participant A as API
 B->>F: Login
 F->>I: OIDC code and PKCE via browser
 I-->>F: Verified callback and code redemption
 F-->>B: Protected session cookie
 B->>F: Fetch antiforgery request token
 F-->>B: No-store request token
 B->>F: Mutation with cookie and CSRF header
 F->>F: Validate session and antiforgery
 F->>A: Audience-specific delegated token
 A->>A: Current resource authorization
 A-->>F: Restricted result
 F-->>B: Restricted response
```

CSRF exploits ambient credentials such as cookies. SameSite reduces some cross-site requests, not all; validate antiforgery on unsafe cookie-authenticated operations including logout, and never mutate through GET. Bearer-only APIs accepting explicit Authorization headers are generally not exposed to the same ambient-cookie mechanism, but must not silently accept cookies or URL tokens. XSS can undermine CSRF defenses, hence layered protections. CORS governs browser JavaScript access to cross-origin responses, not authentication or server-to-server access. Some simple requests may reach the server even when CORS blocks reading the response. Use exact scheme/host/port origins, narrow methods/headers, never wildcard credentialed access. CORS is unnecessary for same-origin BFF. Preflight is not authorization for the actual request.

Cookie: Secure, HttpOnly, explicit SameSite and path, host-only __Host- prefix where applicable, short idle and absolute lifetime, session fixation protection, server-side revocation. OIDC correlation/nonce cookies need middleware-appropriate cross-site behavior; do not blindly force Strict on every cookie. Data Protection key ring must survive replicas and restarts, be encrypted/protected and isolated by application and environment. Redis ticket storage is optional; lost ticket should lead to controlled reauthentication, not silently recreated privileges. Cookies and tokens never enter URLs or logs.

| Header | Default for banking HTML | Caveat |
|---|---|---|
| Content-Security-Policy | default-src 'none'; script-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'self' | Tailor styles, images, connect and OIDC form endpoints; nonce/hash for necessary inline code |
| Strict-Transport-Security | max-age=31536000 | Enable on HTTPS after validation; includeSubDomains/preload only after domain-wide review |
| X-Content-Type-Options | nosniff | Correct Content-Type still required |
| Referrer-Policy | no-referrer | Consider legitimate navigation requirements |
| Permissions-Policy | camera=(), microphone=(), geolocation=() | Enable necessary features explicitly |
| X-Frame-Options | DENY | Legacy complement to frame-ancestors |
| Cache-Control | no-store for private responses | Does not erase already stored data |

CSP report-only rollout: collect sanitized violation reports, fix legitimate resources, then enforce. Nonces must be fresh unpredictable per HTML response and bound to trusted scripts, not reused cached pages. Avoid unsafe-inline and broad hosts. Do not log report URLs with sensitive query strings. HSTS is learned after a secure visit unless preloaded; never treat redirect as protection of an already-sent plaintext secret. Production clients call HTTPS directly. TLS termination must preserve trusted scheme through configured forwarded headers and secure origin transport.

### BOLA, BFLA and property-level authorization

Object-level checks must use verified principal plus requested tenant and object. Unpredictable GUIDs are not authorization. Function-level controls separate read, create, approve, admin and settlement operations; no default allow on new endpoints. Property-level checks cover both writes and reads. Bind explicit DTOs, not persistence entities. Reject fields such as CheckerId, State, Balance or EntitlementRevision on creation even if caller is authenticated. Use explicit response projections; never serialize navigation graphs or secret fields. Different audiences need different DTOs. EF filters reduce accidental cross-tenant queries, not all access paths; SQL RLS, composite keys and procedure-only write roles provide independent defense. A privileged maintenance process must have separate credentials and audit. A gateway role claim does not establish source account entitlement or available funds.

```mermaid
flowchart LR
 R[Request DTO] --> V[Strict schema]
 V --> P[Endpoint scope]
 P --> A[Object and field policy]
 A --> S[SQL current entitlement and version]
 S --> L[Atomic postings]
 L --> D[Restricted response DTO]
```

### SSRF and outbound API trust

Prefer service identifiers mapped to fixed approved HTTPS endpoints over user-supplied URLs. Restrict egress with network policy/proxy; isolate arbitrary URL retrieval if unavoidable. For dynamic destinations require scheme/port/hostname allowlists, validate all resolved IPv4/IPv6 addresses against policy, prevent DNS rebinding by binding validated resolution to connection, prohibit redirects or revalidate each hop, disallow credentials in URLs, block metadata/internal/loopback destinations according to environment policy. A DNS lookup followed by a separate unpinned connection is a time-of-check/time-of-use gap. Do not rely on string prefix or denylist alone. Disable unintended system proxy use for fixed-destination clients; use managed egress proxy explicitly when required. Bound connection, total duration, response size and decompression, validate upstream schema, content type and business identity. Do not automatically propagate inbound Authorization headers or cookies. mTLS and a valid certificate do not make upstream data semantically trustworthy.

### Upload, traversal and serialization defense

Uploads are untrusted bytes, regardless of filename, extension or claimed MIME. Use authenticated upload scope, size limits at each hop, random server-generated storage identity, nonpublic quarantine outside webroot, no executable permissions, scanner result bound to content hash and exact object version, safe release after approval, independent download authorization. Reject archives unless business-required; then limit expanded size, entry count, nesting, time, paths and symbolic links. Avoid using supplied file paths at all. For legitimate path selection, resolve relative paths against a fixed root, verify containment and protect against symlink/reparse-point and race conditions. A basename check alone is insufficient. Store original display names only if needed, with safe encoding; never serve arbitrary active content inline. Use separate origin and attachment response where appropriate.

```mermaid
stateDiagram-v2
 [*] --> Quarantined: bounded immutable object
 Quarantined --> Scanning
 Scanning --> Rejected: unsafe / invalid
 Scanning --> Review: timeout / unknown
 Scanning --> Cleared: hash-bound result
 Cleared --> Released: authorization and policy
 Released --> Revoked: later threat finding
```

Avoid polymorphic deserialization from untrusted type metadata. Use explicit DTOs and supported System.Text.Json; no BinaryFormatter or unsafe generic type activation. Limit nesting and collections; validate semantic sizes after parsing. XML only if required: disallow DTD and external resolution, bound characters. Treat decompression as a separate size boundary. Deserialization of authenticated messages still requires schema and integrity validation. Unknown enum values, duplicate fields and schema version mismatches need deliberate handling.

### Webhook authenticity and replay protection

```mermaid
sequenceDiagram
 participant P as Provider
 participant H as Webhook receiver
 participant D as Durable inbox
 participant W as Workflow worker
 P->>H: Signed timestamp, event ID, raw bytes
 H->>H: Size, signature, freshness, schema
 H->>D: Unique provider/event identity + payload hash
 D-->>H: Commit or exact replay
 H-->>P: 2xx only after durable acceptance
 W->>D: Claim event
 W->>W: Match original reference and instruction
 W->>W: Verify authoritative provider outcome
```

Use provider's documented signing scheme, not a guessed generic one. TLS plus HMAC or public-key verification as specified, fixed-time comparison, authenticated timestamp and key identifier, bounded skew, replay protection with durable event identity scoped to provider and environment. A valid duplicate receives stable success after durable acceptance; same ID with changed content is quarantined/conflict. Signature freshness does not bound business replay horizon: a provider can legitimately re-sign old facts, so retain durable uniqueness. Secret rotation must have a bounded overlap with key identifiers and audit. Never log raw body, signature or secret. Persist validated event and processing intent atomically; separate webhook receipt from financial capture. Unknown settlement requires verifying original provider reference and definitive outcome, not releasing funds just because a callback is delayed. Source IP allowlist can complement, not replace authentication.

### Resource protection and failure semantics

Rate controls bound arrivals; concurrency controls bound occupancy. Apply global, tenant and operation-specific ceilings, request size/depth/header/time limits, pagination bounds, bounded decompression and queue capacity. Edge controls cover unauthenticated floods; application controls protect expensive authenticated workflows and dependencies. Avoid attacker-controlled unbounded partition keys. Redis counters are operational quotas, not exact financial rights; fail closed for mandatory quota or fall back to explicitly bounded local policy for low-risk reads. Reserve separate capacity for receipt lookup, settlement and reconciliation. 429 signals quota refusal; 503 temporary capacity or dependency failure. Retry-After applies only when estimated; clients retain original payment identity. Neither response proves a previous attempt failed. Use stable error codes, sanitized Problem Details (RFC 9457), trace identifier and no exception details. Authentication challenge vs forbidden vs not-found should reflect policy; consistent 404 for hidden resources reduces enumeration but is not complete side-channel protection.

```mermaid
flowchart TB
 E[Edge body and rate bounds] --> A[Authentication]
 A --> T[Tenant and operation quotas]
 T --> C[Bounded concurrency]
 C --> D[SQL / provider bulkheads]
 D --> O[Durable accepted obligations]
 C -->|capacity exhausted| R[503 / 429 before new work]
 O --> W[Reserved recovery workers]
```

## 03 — Capability comparison matrices

| Control | Primary protection | Does not replace | Placement |
|---|---|---|---|
| WAF | Known request patterns and coarse abuse | Domain authorization | Edge |
| API gateway | Routing, coarse policy, quota | Resource checks | Edge/regional |
| DTO allowlist | Unexpected fields | SQL authorization | API |
| Parameterized SQL | Value injection | Tenant filtering | Data access |
| Output encoding | Context injection | CSP and rich text sanitizer | Renderer |
| CSP | Browser execution restrictions | Safe DOM sinks | HTML response |
| Antiforgery | Ambient credential misuse | XSS defense | BFF |
| CORS | Browser cross-origin read policy | CSRF or API authorization | API |
| RLS | Database row isolation | Field and business policy | SQL |
| HMAC | Callback authenticity/integrity | Financial finality | Receiver |
| Durable inbox | Duplicate event effects | Authenticity | Consumer |
| Redis quota | Shared operational limits | Durable financial limits | Application |
| Egress firewall | Destination access | Upstream schema validation | Network |
| Quarantine | Untrusted content isolation | Safe release workflow | Storage |

| Architecture | Token exposure | CSRF | Selection |
|---|---|---|---|
| Same-origin BFF | Server-side | Required on mutations | Default browser banking |
| Native app bearer | Device secure storage | Not ambient cookie | Mobile with PKCE |
| SPA bearer | Browser runtime | Depends on credential mechanism | Only with assessed browser threat model |
| Server worker | Workload identity | Not applicable | Narrow app role |
| Provider webhook | Signed message | No browser cookie | Dedicated route and durable inbox |

| Storage mechanism | Appropriate data | Prohibited role |
|---|---|---|
| SQL transaction | Payment identity, authorization, ledger | Arbitrary unbounded user SQL |
| Redis | Derived cache, bounded quotas, ephemeral sessions | Sole deduplication or funds authority |
| Object store | Immutable quarantined bytes | Public executable uploads |
| Broker | Committed notification transport | Proof of payment finality |
| Logs and traces | Sanitized diagnostics | Sole audit or financial evidence |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 S[New endpoint] --> B{Browser ambient credential?}
 B -->|Yes| F[BFF plus antiforgery]
 B -->|No| T[Explicit bearer or signed callback]
 F --> O{Mutates financial state?}
 T --> O
 O -->|Yes| M[Current transactional authorization and idempotency]
 O -->|No| R[Scoped projection and read policy]
 M --> X{External effect?}
 X -->|Yes| W[Durable workflow and provider evidence]
 X -->|No| L[Local ACID]
 R --> K[Bounded read and cache policy]
```

Decision checklist: identify asset and actor, accepted input grammar, expected side effects, resource authorization point, limits, error semantics, data retention and external dependencies. If cookie authentication applies, explicitly verify antiforgery rather than assuming JSON is immune. If an endpoint accepts a URL or path, replace it with an opaque registered resource ID unless essential. If a new workflow has external effects, persist intent and stable identity before dispatch. If a cache or remote PDP is unavailable, never relax a financial guard. If an operation is optional, shed it before capacity needed for obligations is consumed. If a security control cannot be independently tested, record it as unverified and block sensitive rollout.

## 05 — Practical implementation examples and integrated laboratories

Core A–D use the mapped-identity financial schema from Guide 04, renamed to WebSecurityDecisionLab, with stricter transport and DTO checks. E–M are separate extensions: do not paste separate Program.cs samples into one host. Lab uses internal SGD transfers, no actual external settlement. No real credentials included. Run only in isolated test infrastructure. Production proof consumption, risk gate and regional fencing require integration from Guides 02–04 and Phase 03 capstone.

### Lab A — Environment and contract

Use the dedicated Entra registrations and roles in Guide 04: Payments.Read/Create/Approve delegated scopes, Settlement.Read app role, v2 access tokens, approved interactive client IDs, separate workload client and idtyp optional claim. Map actual test directory/object IDs to internal synthetic actors. Use a TLS-enabled SQL connection with validated certificate, constrained procedure user and separate DBA. Set Auth__Directory, Auth__Audience, Auth__InteractiveClients__0, Auth__WorkerClient and ConnectionStrings__Bank through approved secret/config storage. HTTPS local development only. Pin approved dependencies after restore.

```bash
dotnet new web -n Bank.WebSecurity.Api -f net10.0
cd Bank.WebSecurity.Api
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Data.SqlClient
dotnet add package StackExchange.Redis
dotnet restore --use-lock-file
dotnet dev-certs https --trust
```

Use `dotnet restore --locked-mode` in CI. Treat package versions as bootstrap ranges, not reviewed release pins. Build, run integration tests against SQL Server 2022 and test issuer before deployment. Reserve fresh fixture per test. Expected initial balances tenant 1: 100000 and 50000 minor SGD; tenant 2: 90000. API never accepts ActorId, tenant claim override or approval limit in request DTO. Lab fault injection stays DBA-only.

### Lab B — SQL financial authority

Reused SQL core from Guide 04, including mapped wrappers and restricted role. It deliberately serializes membership changes with financial effects. Mapping is immutable in fixture; production mapping changes must share the authoritative serialization boundary. A compromised runtime with procedure access can impersonate a mapped subject, so independently verified transaction proof and workload isolation remain necessary for that threat. Do not grant runtime direct table access. Apply both blocks before assigning role. Replace fixture directory/object IDs with dedicated test registration/user values, retaining internal actor IDs.

```sql
CREATE DATABASE WebSecurityDecisionLab;
GO
ALTER DATABASE WebSecurityDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE WebSecurityDecisionLab;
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



-- Production: remove the failure switch from the deployed procedure signature.
-- Provision a separate least-privilege login/user using approved identity tooling.
-- ALTER ROLE payment_api ADD MEMBER [approved_api_user];
```

```sql
USE WebSecurityDecisionLab;
GO
CREATE TABLE dbo.ExternalIdentity(
 DirectoryId uniqueidentifier NOT NULL, ObjectId uniqueidentifier NOT NULL,
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 PRIMARY KEY(DirectoryId,ObjectId,TenantId),
 UNIQUE(TenantId,ActorId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Member(TenantId,ActorId));
GO
-- DBA only: replace placeholders with actual test directory/OIDs and keep internal actor IDs unchanged.
-- INSERT dbo.ExternalIdentity VALUES('<directory>','<maker-oid>',1,'11111111-1111-1111-1111-111111111111');
-- INSERT dbo.ExternalIdentity VALUES('<directory>','<checker-oid>',1,'22222222-2222-2222-2222-222222222222');
CREATE OR ALTER PROCEDURE dbo.CreateMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.CreatePayment @TenantId,@actor,@PaymentId,@SourceId,@DestinationId,@AmountMinor;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApproveMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier,@ExpectedVersion binary(8)
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.ApprovePayment @TenantId,@actor,@PaymentId,@ExpectedVersion;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.ReadPayment @TenantId,@actor,@PaymentId;
END;
GO
GRANT EXECUTE ON dbo.CreateMapped TO payment_api;
GRANT EXECUTE ON dbo.ApproveMapped TO payment_api;
GRANT EXECUTE ON dbo.ReadMapped TO payment_api;
GO
-- DBA: separate authorization transaction for revocation, same member row locked by approval.
CREATE OR ALTER PROCEDURE dbo.RevokeMember @TenantId int,@ActorId uniqueidentifier AS
BEGIN
 SET XACT_ABORT ON; SET NOCOUNT ON;
 UPDATE dbo.Member SET Active=0,EntitlementRevision=EntitlementRevision+1
 WHERE TenantId=@TenantId AND ActorId=@ActorId;
END;
GO
```

### Lab C — Hardened ASP.NET Core bearer API

Adapted Guide 04 API with strict JSON contract, small body cap, no-store, safe error mapping, security response headers and bounded concurrency. Use HTTPS endpoint directly; if deployed behind proxy configure forwarded headers only for known proxies before authentication and scheme handling. The code below is a single Program.cs for the bearer API, not the BFF or upload host. .NET 10 System.Text.Json rejects duplicate properties using AllowDuplicateProperties=false; verify this with real HTTP integration tests. Body cap covers this JSON API only, not upload extension. Configure ingress header limits, connection limits and timeouts independently. No HTTP body logging. Do not enable developer exception page. Existing handler maps unknown SQL outcomes conservatively.

```csharp
using System.Data;
using System.Text.Json.Serialization;
using System.Security.Claims;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;

var b = WebApplication.CreateBuilder(args);
b.WebHost.ConfigureKestrel(o => {
    o.Limits.MaxRequestBodySize = 16 * 1024;
    o.Limits.MaxRequestHeadersTotalSize = 16 * 1024;
    o.Limits.RequestHeadersTimeout = TimeSpan.FromSeconds(10);
});
b.Services.ConfigureHttpJsonOptions(o => {
    var j = o.SerializerOptions;
    j.PropertyNameCaseInsensitive = false;
    j.UnmappedMemberHandling = JsonUnmappedMemberHandling.Disallow;
    j.AllowDuplicateProperties = false;
    j.NumberHandling = JsonNumberHandling.Strict;
    j.MaxDepth = 8;
});
string Required(string k) => b.Configuration[k] ?? throw new InvalidOperationException(k);
var directory = Guid.Parse(Required("Auth:Directory"));
var issuer = $"https://login.microsoftonline.com/{directory:D}/v2.0";
var audience = Guid.Parse(Required("Auth:Audience")).ToString("D");
var interactive = b.Configuration.GetSection("Auth:InteractiveClients").Get<string[]>()
    ?.Select(Guid.Parse).ToHashSet() ?? throw new InvalidOperationException("InteractiveClients");
if (interactive.Count == 0) throw new InvalidOperationException("No approved client");
var worker = Guid.Parse(Required("Auth:WorkerClient"));
if (interactive.Contains(worker)) throw new InvalidOperationException("Separate workload required");
var cs = Required("ConnectionStrings:Bank");
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority = issuer;
    o.Audience = audience;
    o.MapInboundClaims = false;
    o.RequireHttpsMetadata = true;
    o.SaveToken = false;
    o.IncludeErrorDetails = false;
    o.TokenValidationParameters = new TokenValidationParameters
    {
        ValidateIssuer = true, ValidIssuer = issuer,
        ValidateAudience = true, ValidAudience = audience,
        IgnoreTrailingSlashWhenValidatingAudience = false,
        ValidateLifetime = true, RequireExpirationTime = true,
        ValidateIssuerSigningKey = true, RequireSignedTokens = true,
        ClockSkew = TimeSpan.FromSeconds(30),
        ValidAlgorithms = [SecurityAlgorithms.RsaSha256]
    };
});
static bool ClaimGuid(ClaimsPrincipal p, string type, Guid expected) =>
    Guid.TryParse(p.FindFirst(type)?.Value, out var value) && value == expected;
static bool HasScope(ClaimsPrincipal p, string required) =>
    p.FindAll("scp").SelectMany(x => x.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries))
       .Contains(required, StringComparer.Ordinal);
b.Services.AddAuthorization(o =>
{
    foreach (var scope in new[] { "Payments.Read", "Payments.Create", "Payments.Approve" })
        o.AddPolicy(scope, p => p.RequireAuthenticatedUser().RequireAssertion(c =>
            ClaimGuid(c.User,"tid",directory) && c.User.FindFirst("ver")?.Value == "2.0" &&
            Guid.TryParse(c.User.FindFirst("oid")?.Value,out _) &&
            Guid.TryParse(c.User.FindFirst("azp")?.Value,out var client) && interactive.Contains(client) &&
            c.User.FindFirst("idtyp")?.Value != "app" && HasScope(c.User,scope)));
    o.AddPolicy("Settlement.Read",p => p.RequireAuthenticatedUser().RequireAssertion(c =>
        ClaimGuid(c.User,"tid",directory) && c.User.FindFirst("ver")?.Value == "2.0" &&
        ClaimGuid(c.User,"azp",worker) && c.User.FindFirst("idtyp")?.Value == "app" &&
        !c.User.HasClaim(x=>x.Type=="scp") && c.User.FindAll("roles").Any(x=>x.Value=="Settlement.Read")));
    // Unclassified endpoints deny by default (not merely authenticated).
    o.FallbackPolicy = new AuthorizationPolicyBuilder().RequireAssertion(_=>false).Build();
    o.DefaultPolicy = o.FallbackPolicy;
});
b.Services.AddProblemDetails();
b.Services.AddRateLimiter(o => {
    o.RejectionStatusCode=503;
    o.AddConcurrencyLimiter("db",x=>{x.PermitLimit=12;x.QueueLimit=0;});
});
b.Services.AddSingleton(new Store(cs));
var app=b.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.Use(async (ctx,next)=>{
    ctx.Response.Headers.CacheControl="no-store";
    ctx.Response.Headers["X-Content-Type-Options"]="nosniff";
    ctx.Response.Headers["Referrer-Policy"]="no-referrer";
    await next();
});
if (!app.Environment.IsDevelopment()) app.UseHsts();
app.UseHttpsRedirection();
app.UseAuthentication(); app.UseAuthorization(); app.UseRateLimiter();
static Guid ActorObject(ClaimsPrincipal p)=>Guid.Parse(p.FindFirst("oid")!.Value);
app.MapPost("/tenants/{tenant:int}/payments/{id:guid}",async (int tenant,Guid id,CreateDto body,
 ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    if(tenant<=0 || id==Guid.Empty || body.SourceId<=0 || body.DestinationId<=0 ||
       body.SourceId==body.DestinationId || body.AmountMinor is <1 or >150000) return Results.BadRequest();
    try { await store.Create(tenant,directory,ActorObject(user),id,body,ct);
      return Results.Accepted($"/tenants/{tenant}/payments/{id}"); }
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Create").RequireRateLimiting("db");
app.MapGet("/tenants/{tenant:int}/payments/{id:guid}",async (int tenant,Guid id,ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    try {var result=await store.Read(tenant,directory,ActorObject(user),id,ct);
      return result is null?Results.NotFound():Results.Ok(result);}
    catch(SqlException e) when(e.Number==51002){return Results.NotFound();}
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Read").RequireRateLimiting("db");
app.MapPost("/tenants/{tenant:int}/payments/{id:guid}/approve",async (int tenant,Guid id,ApproveDto body,
 ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    byte[] version;
    try {version=Convert.FromBase64String(body.Version??"");}
    catch(FormatException){return Results.BadRequest();}
    if(version.Length!=8) return Results.BadRequest();
    try {await store.Approve(tenant,directory,ActorObject(user),id,version,ct);return Results.NoContent();}
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Approve").RequireRateLimiting("db");
// Deliberately nonfinancial probe, not a settlement write grant.
app.MapGet("/worker/capability",()=>Results.Ok(new{capability="Settlement.Read"}))
   .RequireAuthorization("Settlement.Read");
app.Run();
static IResult Map(SqlException e)=>e.Number switch
{
    51001=>Results.Problem(statusCode:400,title:"Invalid instruction"),
    51002=>Results.Problem(statusCode:403,title:"Not authorized"),
    51004=>Results.NotFound(),
    51003 or 51005=>Results.Problem(statusCode:409,title:"Payment conflict"),
    _=>Results.Problem(statusCode:503,title:"Outcome not established",
         detail:"Verify the original payment identity before any replay.")
};
public record CreateDto(
    [property:JsonRequired] int SourceId,
    [property:JsonRequired] int DestinationId,
    [property:JsonRequired] long AmountMinor);
public record ApproveDto([property:JsonRequired] string Version);
public record PaymentView(Guid PaymentId,Guid MakerId,int SourceId,int DestinationId,long AmountMinor,string State,byte[] Version);
public sealed class Store(string cs)
{
    static SqlCommand Command(SqlConnection c,string proc,int t,Guid d,Guid actor,Guid id)
    {
        var q=new SqlCommand(proc,c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        q.Parameters.Add("@TenantId",SqlDbType.Int).Value=t;
        q.Parameters.Add("@DirectoryId",SqlDbType.UniqueIdentifier).Value=d;
        q.Parameters.Add("@ObjectId",SqlDbType.UniqueIdentifier).Value=actor;
        q.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
        return q;
    }
    public async Task Create(int t,Guid d,Guid a,Guid id,CreateDto x,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.CreateMapped",t,d,a,id);
        q.Parameters.Add("@SourceId",SqlDbType.Int).Value=x.SourceId;
        q.Parameters.Add("@DestinationId",SqlDbType.Int).Value=x.DestinationId;
        q.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=x.AmountMinor;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task Approve(int t,Guid d,Guid a,Guid id,byte[] v,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ApproveMapped",t,d,a,id);
        q.Parameters.Add("@ExpectedVersion",SqlDbType.Binary,8).Value=v;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task<PaymentView?> Read(int t,Guid d,Guid a,Guid id,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ReadMapped",t,d,a,id);
        await using var r=await q.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetGuid(1),r.GetInt32(2),r.GetInt32(3),r.GetInt64(4),r.GetString(5),r.GetFieldValue<byte[]>(6)):null;
    }
}
public partial class Program { }
```

The JSON naming policy remains camelCase. Expected create body is `{"sourceId":1,"destinationId":2,"amountMinor":12500}`. Extra fields or duplicate names should return a generic 400; unsupported content type should fail. For approvals version is Base64 from GET; version comparison is authoritative SQL. `Accepted` means a pending instruction exists, not posted or externally settled. A subsequent 403/429/503 does not disprove a prior commit. For invalid token, 401; for scope refusal, 403; hidden read resource, 404. No automatic unsafe HTTP retry. A dedicated API audience and required scope protect against ID-token substitution; test actual issuer claim profiles. App-only capability route is nonfinancial. Add edge/global limits before expensive auth; the local 12-permit limiter is not fleet-wide protection. Safe log configuration must also cover reverse proxy and framework diagnostics; do not infer redaction from this code alone.

### Lab D — EF Core and parameterized access

The core API intentionally uses procedure-only SqlClient. The following is a separate read-side extension using an approved projection and distinct constrained read identity. A tenant filter does not authorize account access; call current resource policy before materializing protected data, or expose a principal-scoped view/procedure. This example demonstrates only parameterization against a synthetic catalogue, not customer statements.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class ProductRow {
 public int TenantId {get;set;} public int Id {get;set;}
 public string Name {get;set;} = "";
 public long PriceMinor {get;set;}
}
public sealed record ProductView(int Id,string Name,long PriceMinor);
public sealed class CatalogDb(DbContextOptions<CatalogDb> options, int tenant):DbContext(options) {
 public DbSet<ProductRow> Products => Set<ProductRow>();
 protected override void OnModelCreating(ModelBuilder m) {
  var e=m.Entity<ProductRow>();e.ToTable("Product");e.HasKey(x=>new{x.TenantId,x.Id});
  e.HasQueryFilter("Tenant",x=>x.TenantId==tenant);
 }
 public Task<List<ProductView>> Search(string term,string order,CancellationToken ct) {
  if(term.Length>64) throw new ArgumentException("Term too long");
  var q=Products.AsNoTracking().Where(x=>x.Name.Contains(term));
  q=order switch {
   "name"=>q.OrderBy(x=>x.Name).ThenBy(x=>x.Id),
   "price"=>q.OrderBy(x=>x.PriceMinor).ThenBy(x=>x.Id),
   _=>throw new ArgumentException("Unsupported order")};
  return q.Take(50).Select(x=>new ProductView(x.Id,x.Name,x.PriceMinor)).ToListAsync(ct);
 }
}
```

Fixture: create `dbo.Product(TenantId int, Id int, Name nvarchar(64), PriceMinor bigint, PRIMARY KEY(TenantId,Id))` in separate DB; seed two tenants. Explicitly construct context with verified tenant, not route value alone. Grant read-only catalogue permissions; no payment ledger access. Inspect SQL generated by `ToQueryString` with synthetic data only, verify parameters and tenant predicate, test unsupported sort and maximum length. For raw SQL use `FromSql` interpolated overload on DbSet or explicit `SqlParameter` with constant statement; do not build raw SQL text by concatenation. Use Guide 03 RLS exercise for independent principal enforcement. Disable sensitive data logging. A compromised app with shared reader can bypass filter; distinct tenant principal/RLS for stronger boundary. Architecture checks prohibit `IgnoreQueryFilters` and raw SQL outside reviewed infrastructure.

### Lab E — Browser BFF and safe rendering

Use separate confidential OIDC host from Guide 04; below is a session-only teaching BFF, not a complete downstream token relay. Cookie auth, code+PKCE and explicit antiforgery on JSON mutation. The production BFF must use MSAL/Microsoft.Identity.Web server token cache and fixed downstream audience, not forward arbitrary URLs. No access tokens exposed to browser. Configure shared protected Data Protection keys and revocation-aware ticket storage before multi-node use.

```csharp
using Microsoft.AspNetCore.Authentication;
using Microsoft.AspNetCore.Authentication.Cookies;
using Microsoft.AspNetCore.Authentication.OpenIdConnect;
using Microsoft.AspNetCore.Antiforgery;
using Microsoft.AspNetCore.HttpOverrides;
var b=WebApplication.CreateBuilder(args);
var tenant=Guid.Parse(b.Configuration["Auth:Directory"]!);
b.Services.AddAuthentication(o=>{
 o.DefaultScheme="session";o.DefaultChallengeScheme="oidc";
}).AddCookie("session",o=>{
 o.Cookie.Name="__Host-bank-session";o.Cookie.Path="/";
 o.Cookie.HttpOnly=true;o.Cookie.SecurePolicy=CookieSecurePolicy.Always;
 o.Cookie.SameSite=SameSiteMode.Lax;
 o.ExpireTimeSpan=TimeSpan.FromMinutes(15);o.SlidingExpiration=false;
}).AddOpenIdConnect("oidc",o=>{
 o.Authority=$"https://login.microsoftonline.com/{tenant:D}/v2.0";
 o.ClientId=b.Configuration["Auth:WebClient"]!;
 o.ClientSecret=b.Configuration["Auth:WebSecret"]!;
 o.SignInScheme="session";o.ResponseType="code";o.UsePkce=true;
 o.RequireHttpsMetadata=true;o.SaveTokens=false;o.MapInboundClaims=false;
 o.Scope.Clear();o.Scope.Add("openid");o.Scope.Add("profile");
 // Enable Require only for a provider tested to advertise PAR.
 // o.PushedAuthorizationBehavior=PushedAuthorizationBehavior.Require;
});
b.Services.AddAuthorization();
b.Services.AddAntiforgery(o=>{
 o.HeaderName="X-CSRF-TOKEN";o.Cookie.SecurePolicy=CookieSecurePolicy.Always;
});
var app=b.Build();
app.Use(async (ctx,next)=>{
 ctx.Response.Headers.CacheControl="no-store";
 ctx.Response.Headers["Content-Security-Policy"]="default-src 'none'; script-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'";
 ctx.Response.Headers["X-Content-Type-Options"]="nosniff";
 ctx.Response.Headers["X-Frame-Options"]="DENY";
 ctx.Response.Headers["Referrer-Policy"]="no-referrer";
 ctx.Response.Headers["Permissions-Policy"]="camera=(), microphone=(), geolocation=()";
 await next();
});
if(!app.Environment.IsDevelopment()) app.UseHsts();
app.UseHttpsRedirection();app.UseAuthentication();app.UseAuthorization();app.UseAntiforgery();
app.MapGet("/",()=>Results.Text("Signed in")).RequireAuthorization();
app.MapGet("/session/csrf",(HttpContext c,IAntiforgery a)=>{
 c.Response.Headers.CacheControl="no-store";
 return Results.Ok(new{token=a.GetAndStoreTokens(c).RequestToken});
}).RequireAuthorization();
app.MapPost("/session/logout",async (HttpContext c,IAntiforgery a)=>{
 try{await a.ValidateRequestAsync(c);}catch(AntiforgeryValidationException){return Results.BadRequest();}
 await c.SignOutAsync("session");
 return Results.NoContent(); // local logout only; provider logout is a separate policy
}).RequireAuthorization();
app.Run();
```

Install Microsoft.AspNetCore.Authentication.OpenIdConnect 10.0.* in separate web project. Configure Auth:WebClient and WebSecret via secret store. Verify login callbacks with actual provider: the restrictive CSP is appropriate for this text-only host, but must be assessed for any middleware-generated HTML and logout flows. Explicitly validate antiforgery for every unsafe JSON route, not just form endpoints. Session token endpoint no-store and authenticated. Local logout only; global logout/revocation separate. Do not expose a generic proxy route from the BFF. For a Razor UI, use `@Model.DisplayName` in normal HTML context; never use `Html.Raw` for user-controlled strings. In JavaScript use `element.textContent = response.displayName`; avoid dynamic HTML. Safe rendering tests use inert local text fixtures and assert DOM text rather than executable markup.

For separate-origin public-client API (not cookie BFF) configure CORS:

```csharp
builder.Services.AddCors(o=>o.AddPolicy("ApprovedWeb",p=>p
 .WithOrigins("https://bank-web.example.invalid")
 .WithMethods("GET","POST")
 .WithHeaders("Authorization","Content-Type")));
// UseRouting, UseCors("ApprovedWeb"), UseAuthentication, UseAuthorization.
```

Replace reserved example hostname with controlled test origin. Do not combine wildcard origins with credentials. For same-origin BFF omit CORS. A rejected browser preflight is not proof of authorization. Test direct bearer HTTP requests independently.

### Lab F — Fixed outbound destinations and safe upstream parsing

This example deliberately supports one approved risk service, not arbitrary URL fetch. Configure a fixed HTTPS origin controlled by deployment, network egress allowlist and service credential acquisition separately. No incoming credentials forwarded. Avoid automatic redirects, cap response bytes, validate schema and bind decision to exact payment revision. A risk result is candidate evidence, not automatic settlement authorization.

```csharp
using System.Net;
using System.Net.Http.Json;
using System.Text.Json;
using System.Text.Json.Serialization;
// In a separate host, trusted configuration only:
builder.Services.AddHttpClient<RiskClient>(c=>{
 c.BaseAddress=new Uri("https://risk.lab.example.invalid/");
 c.Timeout=TimeSpan.FromSeconds(2);
 c.MaxResponseContentBufferSize=16*1024;
}).ConfigurePrimaryHttpMessageHandler(()=>new SocketsHttpHandler{
 AllowAutoRedirect=false,UseCookies=false,UseProxy=false,
 AutomaticDecompression=DecompressionMethods.None,
 ConnectTimeout=TimeSpan.FromMilliseconds(500),MaxConnectionsPerServer=8,
 PooledConnectionLifetime=TimeSpan.FromMinutes(2)
});
public sealed record RiskRequest(Guid PaymentId,string Revision);
public sealed record RiskResult(Guid PaymentId,string Revision,string Decision);
public sealed class RiskClient(HttpClient http) {
 public async Task<RiskResult> Check(RiskRequest input,CancellationToken ct) {
  using var response=await http.PostAsJsonAsync("v1/check",input,ct);
  response.EnsureSuccessStatusCode();
  if(response.Content.Headers.ContentType?.MediaType!="application/json")
   throw new InvalidDataException("Unexpected content type");
  var opt=new JsonSerializerOptions(JsonSerializerDefaults.Web){
    UnmappedMemberHandling=JsonUnmappedMemberHandling.Disallow,
    AllowDuplicateProperties=false,MaxDepth=8,PropertyNameCaseInsensitive=false};
  var r=await response.Content.ReadFromJsonAsync<RiskResult>(opt,ct);
  if(r is null||r.PaymentId!=input.PaymentId||r.Revision!=input.Revision||
     r.Decision is not ("Allow" or "Deny" or "Review"))
   throw new InvalidDataException("Invalid evidence");
  return r;
 }
}
```

`PostAsJsonAsync` uses default response buffering, making MaxResponseContentBufferSize applicable here. If changing to ResponseHeadersRead, explicitly stream with byte cap and deadline. Replace reserved hostname with owned TLS simulator and add resource-specific token/mTLS configuration. Do not relax TLS or allow arbitrary redirect to make tests pass. Network policy protects against compromised DNS; fixed host alone is insufficient. Mandatory risk checks fail closed on timeout, malformed result or unknown decision. Do not automatically retry POST unless the upstream contract guarantees same-key replay. Persist approved risk evidence bound to exact immutable instruction in the financial workflow; this adapter is not integrated into the core SQL approval procedure.

### Lab G — Bounded file quarantine

Standalone helper, not public upload endpoint. Use separate authenticated host, dedicated nonpublic root owned by service, disk quota, no symlinks or untrusted writers, separate scanner workload, per-tenant quota and bounded concurrency. Generated GUID filenames avoid path traversal. Never return a filesystem path to caller. Do not use original filename for storage. This writes a single bounded object; MIME validation and scanner/release process must be completed before serving anything.

```csharp
using System.Buffers;
using System.Security.Cryptography;
public sealed record QuarantineReceipt(Guid Id,long Bytes,string Sha256);
public sealed class Quarantine(string trustedRoot) {
 const int MaxBytes=2*1024*1024;
 public async Task<QuarantineReceipt> Put(Stream source,CancellationToken ct){
  var id=Guid.NewGuid();var path=Path.Combine(trustedRoot,id.ToString("N")+".pending");
  var buffer=ArrayPool<byte>.Shared.Rent(32*1024);
  bool created=false;
  try {
   using var hash=IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
   long total=0;
   await using(var target=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None,
      32*1024,FileOptions.Asynchronous)){
    created=true;
    int n;
    while((n=await source.ReadAsync(buffer.AsMemory(0,32*1024),ct))!=0){
     total+=n;if(total>MaxBytes) throw new InvalidDataException("Too large");
     hash.AppendData(buffer,0,n);await target.WriteAsync(buffer.AsMemory(0,n),ct);
    }
    if(total==0)throw new InvalidDataException("Empty upload");
    await target.FlushAsync(ct);
   }
   return new(id,total,Convert.ToHexString(hash.GetHashAndReset()));
  } catch {
   if(created) File.Delete(path); // cleanup failure requires orphan sweep in production
   throw;
  } finally {ArrayPool<byte>.Shared.Return(buffer,clearArray:true);}
 }
}
```

Use raw request stream with endpoint cap (2 MiB plus protocol overhead as applicable); do not bind arbitrary large IFormFile in memory. Store tenant, actor, hash, size, immutable object generation and PendingScan metadata durably. Local file+SQL are separate atomicity domains: reconcile orphans, do not claim durable acceptance until storage and metadata confirmed. Scanner consumes isolated copy, validates allowed document type using supported parser and malware service with CPU/memory/time ceilings. Record result against hash and version. Download service rechecks authorization and released state; never reads caller-provided path; use attachment content disposition and nosniff. No scanner implementation or public download is supplied; fail closed. Test size boundary, interrupted stream, disk-full simulation, duplicate upload and mismatched scan hash using benign files only.

### Lab H — Signed webhook and durable inbox

Illustrative synthetic provider protocol: HMAC-SHA256 over ASCII `v1|timestamp|eventGuid|` followed by exact raw body bytes. Timestamp is canonical Unix seconds, GUID lowercase D format, signature 64 hex characters. This is not a claim about any real provider. Use dedicated per-provider key (32 random bytes minimum), managed storage, rotation with explicit key version; this simple lab uses one key. Verify before JSON interpretation. Provider can re-sign identical body with new timestamp; durable event identity still deduplicates. Never expose verification details. No direct payment capture.

```csharp
using System.Globalization;
using System.Security.Cryptography;
using System.Text;
public static class WebhookSignature {
 public static bool Verify(byte[] key,string timestamp,string eventId,string signature,
   ReadOnlySpan<byte> body,DateTimeOffset now,out Guid id){
  id=Guid.Empty;
  if(key.Length<32||body.Length is <1 or >16384||timestamp.Length>12||signature.Length!=64||
     !long.TryParse(timestamp,NumberStyles.None,CultureInfo.InvariantCulture,out long seconds)||
     timestamp!=seconds.ToString(CultureInfo.InvariantCulture)||
     !Guid.TryParseExact(eventId,"D",out id)||id==Guid.Empty||eventId!=id.ToString("D"))return false;
  long current=now.ToUnixTimeSeconds();
  if(seconds<current-300||seconds>current+30)return false;
  byte[] received;
  try{received=Convert.FromHexString(signature);}catch(FormatException){return false;}
  using var h=IncrementalHash.CreateHMAC(HashAlgorithmName.SHA256,key);
  h.AppendData(Encoding.ASCII.GetBytes($"v1|{timestamp}|{eventId}|"));
  h.AppendData(body);
  return CryptographicOperations.FixedTimeEquals(h.GetHashAndReset(),received);
 }
}
```

Host integration contract: require POST, exact single header values, body cap before buffering, TLS, ingress rate limiter; read bounded raw body, verify signature, parse strict versioned event DTO with ProviderReference and Outcome enum, require known provider/environment. SQL below stores exact verified raw bytes for synthetic reconciliation, not production PII. Use encrypted restricted payload storage and retention review. Acknowledge only after successful `AcceptWebhook`; SQL timeout is unknown so respond retryable 503, not 2xx. Invalid signature generic 401; invalid authenticated schema 400; conflicting event identity 409 plus protected alert. A signed but semantically inconsistent result enters review. Worker reads inbox and verifies original provider reference, exact amount/currency and state against authoritative workflow. The webhook receiver cannot execute posting procedures.

```sql
USE WebSecurityDecisionLab;
GO
CREATE TABLE dbo.WebhookInbox(
 ProviderId int NOT NULL, EventId uniqueidentifier NOT NULL,
 Payload varbinary(16384) NOT NULL, PayloadHash binary(32) NOT NULL,
 ReceivedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 State varchar(12) NOT NULL DEFAULT 'Pending' CHECK(State IN('Pending','Processed','Review')),
 PRIMARY KEY(ProviderId,EventId));
GO
CREATE OR ALTER PROCEDURE dbo.AcceptWebhook
 @ProviderId int,@EventId uniqueidentifier,@Payload varbinary(max)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51100,'Invalid transaction',1;
 IF @ProviderId IS NULL OR @ProviderId<>1 OR @EventId IS NULL OR @Payload IS NULL
  OR DATALENGTH(@Payload) NOT BETWEEN 1 AND 16384 THROW 51101,'Invalid envelope',1;
 DECLARE @hash binary(32)=HASHBYTES('SHA2_256',@Payload),@old varbinary(16384),@oldhash binary(32);
 BEGIN TRY
  BEGIN TRAN;
  SELECT @old=Payload,@oldhash=PayloadHash FROM dbo.WebhookInbox WITH(UPDLOCK,HOLDLOCK)
   WHERE ProviderId=@ProviderId AND EventId=@EventId;
  IF @oldhash IS NOT NULL
  BEGIN
   IF @oldhash<>@hash OR DATALENGTH(@old)<>DATALENGTH(@Payload) OR @old<>@Payload
    THROW 51102,'Event conflict',1;
   COMMIT; RETURN;
  END;
  INSERT dbo.WebhookInbox(ProviderId,EventId,Payload,PayloadHash)
   VALUES(@ProviderId,@EventId,@Payload,@hash);
  COMMIT;
 END TRY BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
CREATE ROLE webhook_receiver;
GRANT EXECUTE ON dbo.AcceptWebhook TO webhook_receiver;
GO
```

Grant only to separate verified receiver identity, never to browser-facing API. Procedure assumes signature and schema verified by trusted receiver. Compromised receiver threat requires stronger evidence verification at worker. Durable inbox processing/claim with fence and state+effect atomicity is an extension using Guide 12/14; pending rows must be monitored, not discarded. Do not delete identities solely because timestamp window expired. Test duplicate payload, changed content, invalid timestamp and concurrent same event using locally signed fixture; no live provider endpoints.

### Lab I — YARP, gateway protection and distributed quotas

Separate gateway host. Configure fixed routes and destinations; never accept user-selected destination URLs or arbitrary forward proxy behavior. Install Yarp.ReverseProxy and lock reviewed version. This sample runs with TLS to a locally trusted HTTPS origin; actual origin certificate and network restriction must be configured. Gateway applies admission before forwarding; backend still validates token and resource. Authentication at edge, WAF, DDoS protection and private origin network are deployment extensions. Do not trust forwarded actor or tenant headers. Strip any custom identity headers and configure trusted proxy networks explicitly; use the bearer token at the backend. Default ASP.NET Core forwarded-header handling should not be overridden to trust all networks. Do not forward unbounded request bodies; configure limits at both ingress and origin.

```csharp
using Microsoft.AspNetCore.RateLimiting;
using System.Threading.RateLimiting;
var builder=WebApplication.CreateBuilder(args);
builder.WebHost.ConfigureKestrel(o=>{
 o.Limits.MaxRequestBodySize=16*1024;
 o.Limits.MaxRequestHeadersTotalSize=16*1024;
 o.Limits.RequestHeadersTimeout=TimeSpan.FromSeconds(10);
});
builder.Services.AddRateLimiter(o=>{
 o.RejectionStatusCode=429;
 o.AddTokenBucketLimiter("payments-edge",x=>{
  x.TokenLimit=40;x.TokensPerPeriod=20;
  x.ReplenishmentPeriod=TimeSpan.FromSeconds(1);
  x.AutoReplenishment=true;x.QueueLimit=0;
 });
});
builder.Services.AddReverseProxy().LoadFromConfig(builder.Configuration.GetSection("ReverseProxy"));
var app=builder.Build();
if(!app.Environment.IsDevelopment())app.UseHsts();
app.UseHttpsRedirection();app.UseRouting();app.UseRateLimiter();
app.MapReverseProxy();app.Run();
```

```json
{
 "ReverseProxy": {
  "Routes": {
   "payments": {
    "ClusterId":"bank", "RateLimiterPolicy":"payments-edge",
    "Match":{"Path":"/tenants/{tenant}/payments/{**rest}"},
    "Transforms":[{"RequestHeaderRemove":"X-Actor-Id"},{"RequestHeaderRemove":"X-Tenant-Id"}]
   }
  },
  "Clusters": {
   "bank": {"Destinations":{"primary":{"Address":"https://localhost:7041/"}}}
  }
 }
}
```

This route forwards only the selected payments path; actual allowed methods and endpoint inventory are enforced at origin. Configure strict host allowlist, TLS certificate policy, header normalization, explicit timeouts, WAF in monitoring then blocking mode, per-route body limit, request/response header sanitation and origin access control. Test direct origin access from an authorized but disallowed network and spoofed forwarded metadata; denial should occur at the configured boundary. WAF false positives require narrow, documented exception with expiry and tests; never disable entire rule set casually. Gateway rate above is local per process and global across this route, not per actor. A fleet with five instances permits roughly five times the nominal total under uniform distribution.

For a simple shared operational quota, Redis fixed-window per approved actor ID and operation (never raw uncontrolled user keys). Script is an intentionally limited extension, not strict financial authorization or durable quota. Use Redis server time, one hash per bounded principal+operation, validated configured cap and expiry. At expiry or failover counts can be lost; no claim of hard global contractual quota. Boundary burst can reach twice per-window limit. For strict rolling or hierarchical limits see Distributed Guide 11.

```lua
-- KEYS[1] = bounded actor/operation key
-- ARGV[1] = positive integer cap, ARGV[2] = positive window ms
local cap=tonumber(ARGV[1]); local window=tonumber(ARGV[2])
if not cap or cap<1 or cap>100000 or cap%1~=0 or not window or
 window<1000 or window>3600000 or window%1~=0 then return redis.error_reply('bad config') end
local t=redis.call('TIME')
local ms=tonumber(t[1])*1000+math.floor(tonumber(t[2])/1000)
local w=math.floor(ms/window)
local old=redis.call('HMGET',KEYS[1],'w','n')
local ow=tonumber(old[1]); local n=tonumber(old[2]) or 0
if ow and w<ow then return {0,window} end -- conservative clock regression
if ow~=w then n=0 end
local remaining=(w+1)*window-ms
if n>=cap then return {0,remaining} end
redis.call('HSET',KEYS[1],'w',w,'n',n+1)
redis.call('PEXPIRE',KEYS[1],window*2)
return {1,remaining}
```

StackExchange.Redis: singleton ConnectionMultiplexer, `GetDatabase().ScriptEvaluateAsync(script, new RedisKey[]{key}, new RedisValue[]{cap,windowMs})`, bounded timeout and local concurrency around call. Key derives from approved internal actor and fixed operation enum; maximum active actors and route count known. Redis ACL limits command/key scope, encrypted connection, separate instance or resource budget for sessions. Script result [allowed, remaining ms]; on refusal use 429 and ceil(ms/1000) Retry-After. On Redis failure mandatory quota returns 503, not unrestricted fallback. Cancellation of awaiting a script does not undo a possibly consumed permit. Never refund on ambiguous result without durable permit protocol. Financial transfer procedures do not depend on quota state for correctness. Reserve receipt lookups and accepted settlement recovery via separate route budgets and dependency pools.

### Lab J — Secure errors, audit and observability

Use Problem Details with safe titles and stable error type identifiers. Do not echo request bodies, SQL exceptions, stack traces, provider payloads or auth claims. `UseExceptionHandler` is a last-resort boundary; distinguish validation errors, denied actions, conflicts, known rollback and unknown outcomes at correct layer. Rejection response must not assert no prior commit. In production configure exception logging and telemetry exporters so sensitive exception message contents cannot leak. A safe response alone does not sanitize application logs. Error correlation uses server-generated trace ID, not client-supplied arbitrary strings.

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;
public static class SecuritySignals {
 public static readonly ActivitySource Trace=new("Bank.Security");
 public static readonly Meter Meter=new("Bank.Security");
 public static readonly Counter<long> Decisions=Meter.CreateCounter<long>("bank.security.decisions");
 public static void Record(string operation,string outcome){
  // Only fixed values from server-controlled enum mapping.
  Decisions.Add(1,new KeyValuePair<string,object?>("operation",operation),
                  new KeyValuePair<string,object?>("outcome",outcome));
 }
}
```

Use only fixed bounded labels (read/create/approve/webhook and allow/deny/invalid/unknown); never IDs, tokens, full URL, file name, signature, raw error or body. Emit structured allowlisted log facts with event ID, route template, policy version, outcome and diagnostic trace ID. Audit accepted approvals durably in same SQL transaction; denied security audit uses independent protected sink with bounded resources, aggregate repeated failures and monitor loss. Audit custody, access and retention separate from operational telemetry. Do not sample away required business audit. OpenTelemetry exports approved trace/metric/log fields; use collector filters and independent pipeline health. Do not include arbitrary baggage or user-controlled trace attributes. See Distributed Guide 16 for collector and SLO setup.

Example PromQL (assuming exporter names as shown; inspect actual exposition):

```promql
sum by (operation) (rate(bank_security_decisions_total{outcome="deny"}[5m]))
sum(rate(bank_security_decisions_total{outcome="unknown"}[5m]))
```

Alert on unusual deny rates, signature verification failures, event conflicts, oldest pending inbox age, authorization policy freeze, SQL lock contention, quota backend failure, log/collector loss and reconciliation discrepancies. Low traffic and missing signals require separate alerts. Incident triage: contain affected routes, preserve evidence, revoke compromised grants, rotate relevant keys, check original payment identities, reconcile exact postings, then gradually restore admission. Do not reverse transactions based solely on anomalous traces.

### Lab K — Financial concurrency, fault injection and reconciliation

Use DBA-only SQL against fresh fixture; no fault control exposed via API. First run failure injection then successful retry. Capture balances, payment state, posting count, audit and outbox before/after. Concurrent duplicate approvals must produce at most one effect. Concurrent distinct payments cannot overdraw. Current membership revocation serializes with approval: if revocation commits first, approval rejects; if approval commits first, revocation does not retroactively reverse it. For race tests use separate sessions, controlled locks and bounded timeout; reset fixture between tests. If client response lost after commit, GET original payment; never generate fresh ID for ambiguous retry. 403 on a later attempt may mean current permission changed, not rollback. If user no longer entitled to see receipt, escalate to authorized operations rather than leaking outcome.

```sql
USE WebSecurityDecisionLab;
DECLARE @id uniqueidentifier='aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa';
EXEC dbo.CreatePayment 1,'11111111-1111-1111-1111-111111111111',@id,1,2,12500;
DECLARE @v binary(8)=(SELECT Version FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id);
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v,1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS LabError; END CATCH;
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
SELECT State FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id;
SELECT * FROM dbo.Posting WHERE TenantId=1 AND PaymentId=@id;
-- Expected rollback: original balances, Pending, no postings.
-- Then approve with @InjectFailure=0, same version, same identity.
```

```sql
-- DBA read-only reconciliation on quiesced synthetic dataset.
-- Each posted payment must have exact signed source and destination legs.
SELECT p.TenantId,p.PaymentId
FROM dbo.Payment p
WHERE (p.State='Posted' AND (
 (SELECT COUNT(*) FROM dbo.Posting x WHERE x.TenantId=p.TenantId AND x.PaymentId=p.PaymentId)<>2 OR
 NOT EXISTS(SELECT 1 FROM dbo.Posting x WHERE x.TenantId=p.TenantId AND x.PaymentId=p.PaymentId AND x.AccountId=p.SourceId AND x.DeltaMinor=-p.AmountMinor) OR
 NOT EXISTS(SELECT 1 FROM dbo.Posting x WHERE x.TenantId=p.TenantId AND x.PaymentId=p.PaymentId AND x.AccountId=p.DestinationId AND x.DeltaMinor=p.AmountMinor) OR
 NOT EXISTS(SELECT 1 FROM dbo.SecurityAudit a WHERE a.TenantId=p.TenantId AND a.PaymentId=p.PaymentId AND a.Action='Approved' AND a.ActorId=p.CheckerId) OR
 NOT EXISTS(SELECT 1 FROM dbo.Outbox o WHERE o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId AND o.EventType='PaymentPosted')))
 OR (p.State='Pending' AND EXISTS(SELECT 1 FROM dbo.Posting x WHERE x.TenantId=p.TenantId AND x.PaymentId=p.PaymentId));
WITH Opening(TenantId,AccountId,Amount) AS (
 SELECT * FROM (VALUES(1,1,100000),(1,2,50000),(2,1,90000)) v(t,a,m)
)
SELECT a.TenantId,a.AccountId,a.BalanceMinor,o.Amount+COALESCE(SUM(p.DeltaMinor),0) Expected
FROM dbo.Account a JOIN Opening o ON o.TenantId=a.TenantId AND o.AccountId=a.AccountId
LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,o.Amount
HAVING a.BalanceMinor<>o.Amount+COALESCE(SUM(p.DeltaMinor),0);
```

Reconciliation independently verifies each expected source/destination leg, one financial approval and required outbox event; sums alone cannot detect equal/opposite wrong accounts. Also compare independent accepted-instruction manifest and external provider evidence in full workflow; this core internal-transfer lab has no external rail. Verify no unauthorized reads or state changes and no sensitive output on failure. Inspect SQL role grants and effective permissions using runtime principal. Never run fault injection against shared environment. For Redis outage verify core SQL safety; for webhook receiver outage provider retry remains within retention and signed event identity contract. For database restore verify event deduplication history before resuming.

### Lab L — Automated defensive and architecture tests

Use xUnit, WebApplicationFactory and real SQL Testcontainers or isolated SQL Server. Authentication replacement is useful for resource policy tests, but separate real issuer integration is required to verify signature, lifetime, audience and middleware. Never register test authentication scheme in production. Use synthetic identities, known fixture accounts and controlled test requests. The following xUnit tests demonstrate deterministic validation logic; integration host assembly is separate.

```csharp
using Xunit;
using System.Text.Json;
using System.Text.Json.Serialization;
public sealed class JsonContractTests {
 static readonly JsonSerializerOptions Options=new(JsonSerializerDefaults.Web){
  PropertyNameCaseInsensitive=false,UnmappedMemberHandling=JsonUnmappedMemberHandling.Disallow,
  AllowDuplicateProperties=false,NumberHandling=JsonNumberHandling.Strict,MaxDepth=8};
 public record Command([property:JsonRequired] int SourceId,[property:JsonRequired] int DestinationId,
                       [property:JsonRequired] long AmountMinor);
 [Fact] public void ValidCommandParses()=>Assert.Equal(12500L,JsonSerializer.Deserialize<Command>(
  """{"sourceId":1,"destinationId":2,"amountMinor":12500}""",Options)!.AmountMinor);
 [Theory]
 [InlineData("""{"sourceId":1,"destinationId":2,"amountMinor":12500,"state":"Posted"}""")]
 [InlineData("""{"sourceId":1,"sourceId":2,"destinationId":2,"amountMinor":12500}""")]
 [InlineData("""{"sourceId":1,"destinationId":2,"amountMinor":"12500"}""")]
 [InlineData("""{"sourceId":1,"destinationId":2}""")]
 public void AmbiguousOrUnexpectedCommandRejected(string json)=>
  Assert.Throws<JsonException>(()=>JsonSerializer.Deserialize<Command>(json,Options));
}
```

The positive test validates shape only, not business permission. Add `WebhookSignature` unit tests using independent known-good HMAC fixture and fixed clock: exact bytes, changed byte, expiry, future skew, invalid length, noncanonical GUID/timestamp and wrong key. Use local owned synthetic fixtures only. Integration tests: API route and policy inventory from EndpointDataSource, no missing policy except reviewed infrastructure endpoints, bearer-only route cannot accept cookie, BFF JSON POST requires antiforgery, invalid CORS origin cannot read response, DTO projection excludes sensitive fields, SQL direct writes denied to runtime principal. Inspect authorization metadata including AllowAnonymous explicitly; do not simply count RequireAuthorization attributes.

Architecture rules: Domain depends on no ASP.NET Core, EF, Redis or HTTP client assemblies; payment SQL calls only from reviewed infrastructure; no raw SQL in API routes; no direct ledger updates from webhook or cache; no arbitrary URI fetch interface; file writes only in quarantine adapter; no dynamic type activation; no direct shell invocation from input; no tokens in logs; test-only fault flags excluded from production role and build. Implement using project-reference checks, Roslyn analyzers, dependency tests and review. A text grep is not complete static analysis. Use SAST, dependency and secret scanners in CI; DAST only approved test environment, bounded rate, no production target. Record exact version and environment for results. Verify all OWASP category mappings with manual business tests, not only scanner pass.

### Lab M — Benchmarking, chaos and release evidence

Benchmark strict JSON and HMAC cost independently from full HTTP and SQL. In separate BenchmarkDotNet project reference helper/DTO library, use synthetic data, Release build, memory diagnoser. Do not log secrets or benchmark with real keys. Example benchmark for contract parser (copy DTO and options from Lab L into shared library, not test class):

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Text.Json;
using System.Text.Json.Serialization;
BenchmarkRunner.Run<ContractBench>();
[MemoryDiagnoser]
public class ContractBench {
 static readonly byte[] Body="""{"sourceId":1,"destinationId":2,"amountMinor":12500}"""u8.ToArray();
 static readonly JsonSerializerOptions Strict=new(JsonSerializerDefaults.Web){
  UnmappedMemberHandling=JsonUnmappedMemberHandling.Disallow,AllowDuplicateProperties=false,
  PropertyNameCaseInsensitive=false,NumberHandling=JsonNumberHandling.Strict,MaxDepth=8};
 [Benchmark(Baseline=true)]public Input? Default()=>JsonSerializer.Deserialize<Input>(Body,JsonSerializerOptions.Web);
 [Benchmark]public Input? StrictParse()=>JsonSerializer.Deserialize<Input>(Body,Strict);
 public record Input([property:JsonRequired]int SourceId,[property:JsonRequired]int DestinationId,[property:JsonRequired]long AmountMinor);
}
```

Use k6 constant arrival rate against approved read-only synthetic endpoint; pass token through protected test environment (avoid shell history and output, account for expiry), verify TLS. The script aborts rather than falling back to a public target. Restrict network egress; local test host only, supply test ID and bearer. Set short duration and hard VU ceiling. Never target production with this lab.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{read:{executor:'constant-arrival-rate',rate:20,timeUnit:'1s',
 duration:'30s',preAllocatedVUs:10,maxVUs:20}},thresholds:{checks:['rate>0.99'],
 http_req_duration:['p(95)<300'],dropped_iterations:['count==0']}};
export default function(){
 if(!__ENV.TEST_TOKEN||!__ENV.TEST_ID)throw new Error('Test fixture required');
 const r=http.get('https://localhost:7041/tenants/1/payments/'+encodeURIComponent(__ENV.TEST_ID),
 {headers:{Authorization:'Bearer '+__ENV.TEST_TOKEN},timeout:'2s',redirects:0});
 check(r,{'authorized read':x=>x.status===200});
}
```

Ensure test TLS trust for k6; do not disable verification. Record baseline and hardened p50/p95/p99, CPU, allocation, SQL waits, rejection rates, offered/accepted goodput, queue age and reconciliation. Thresholds are illustrative, not observed. Run isolated fault injection: stop Redis, delay SQL, lose reply after commit, expire test token, rotate test webhook key, fail scanner, exhaust synthetic quota, disconnect telemetry collector. Each has steady-state hypothesis, blast radius, maximum test duration, abort condition and recovery. Stop immediately on any incorrect financial effect or unauthorized disclosure; restore fixture, investigate and rerun. No runtime results supplied.

## 06 — Enterprise banking scenarios

| Scenario | Control design | Independent proof |
|---|---|---|
| Retail statement read | Verified tenant and account scope, field allowlist, no-store | Cross-tenant and same-tenant wrong-account tests |
| Corporate payment creation | Strict immutable DTO, stable ID, maker scope | Exact intent and unique pending row |
| High-value approval | Separate checker, current limit, proof bound to revision | Approval receipt and signed postings |
| Duplicate transfer attempts | Stable key plus exact payload comparison | No duplicate ledger/outbox effect |
| Provider callback | Signed raw bytes, event uniqueness, durable review | Original reference, provider finality and reconciliation |
| Attachment review | Quarantine, isolated inspection, explicit release | Hash-bound scan, tenant-scoped retrieval |
| Risk integration | Fixed egress, trusted identity, versioned decision | Evidence matches exact immutable payment |
| Reporting surge | Separate bulkhead and quota | Settlement goodput preserved |
| Compromised session | Revoke session and current entitlement | New actions denied at authority |
| Regional failover | Verified fencing, restored audit and dedup history | Accepted manifest and exact-effect reconciliation |

### Case study: unauthorized payment mutation

A corporate maker creates an S$125 instruction. An approved checker has S$500 limit and source-account scope. The API accepts only source, destination and amount at creation; clients cannot set maker, checker, state or limit. The maker identity is derived from validated directory object mapping, not JSON or gateway headers. The checker obtains current rowversion and approves via distinct route scope; SQL checks current membership, same tenant, independent actor, scope, policy freeze, limit, version and funds. On success source goes from S$1,000 to S$875 and destination S$500 to S$625 with exact signed legs, durable audit and outbox. On injected failure after debit transaction rolls back. Duplicate same instruction does not post twice; changed intent under same key conflicts. This is local internal transfer only. A full external settlement workflow reserves funds, binds mandatory risk and assurance evidence, persists dispatch intent, and captures only after verified provider outcome. Unknown remains reserved; cancellation is not arbitrary rollback.

### Case study: provider retries and callback uncertainty

Provider sends one immutable event and loses receiver acknowledgement. It re-signs same payload with fresh timestamp. Receiver validates key and timestamp, checks exact bytes against durable event identity, returns stable success after existing receipt. Worker may still crash before applying effect; recover pending event with fenced claim and atomic inbox/business transition. If changed bytes appear under same event identity, quarantine and alert; do not overwrite first event. If provider says pending or response unknown, retain reservation and query original reference. Independent reconciliation detects a missing event even if broker dashboard is healthy. Avoid allowing the webhook identity to act as a human checker.

### Case study: regional security recovery

Recovering an older database can resurrect revoked memberships or forget used idempotency keys, audit and callback identities. Quiesce writes, verify old authority independently fenced, recover current security and financial histories, compare independent accepted manifest/provider evidence, allocate higher epoch, validate keys and sessions, gradually restore traffic. Do not treat a successful health probe as authority. Redis restoration does not establish financial state. Preserve evidence custody across regions and approved residency boundaries. Test loss of IdP metadata, signing-key rollover, backup corruption and provider connectivity separately. Regional control-plane implementation follows Distributed Guide 17, not simulated by the core API.

## 07 — Performance, security and operations

All calculations below are hypothetical engineering models. Use measured service demand and workload distribution for release. Units explicit; decimal GB unless stated. Mean occupancy does not establish p99 latency or hard security limits.

| # | Model and worked example | Engineering implication |
|---|---|---|
| 1 | JSON cap 16 KiB × 500 buffered requests = 7.81 MiB raw | Allocation overhead and multiple copies increase memory |
| 2 | 2 MiB upload × 32 simultaneous = 64 MiB if buffered | Stream with bounded buffers instead |
| 3 | 32 KiB buffer × 32 uploads = 1 MiB requested buffers | ArrayPool actual allocation may differ |
| 4 | 1000 uploads/day × 2 MiB × 7 days = 13.67 GiB | Add quarantine quota and retention |
| 5 | 20 uploads/s × 0.5 s scan = 10 mean active scans | At 70% utilization need ceil(10/.7)=15 ideal slots |
| 6 | 3000 validations/s × 0.3 ms CPU = 0.9 cores | At 60% target need 1.5 cores before other work |
| 7 | 600 SQL operations/s × 25 ms = 15 mean occupied connections | 12-permit gate cannot sustain offered load at same mean time |
| 8 | 12 permits / .025 s = 480/s theoretical | Measure lock contention and p99 |
| 9 | 4 API nodes × 12 permits = 48 possible SQL calls | Bound fleet, not only process |
| 10 | Gateway 20 tokens/s × 5 instances = 100/s steady nominal | Shared quota if required |
| 11 | Fixed window cap 100 / minute can admit 200 near boundary | Choose rolling/token bucket if bursts unsafe |
| 12 | 100k actor keys × 300 B estimated = 30 MB | Measure Redis MEMORY USAGE and overhead |
| 13 | 1000 calls/s × 90% cache hit gives 100 origin/s | Redis loss gives 1000/s, 10× amplification |
| 14 | 400 requests/s × 2 KB log payload × 86400 = 69.12 GB/day | Bounded fields and retention |
| 15 | 10 routes × 5 outcomes × 8 replicas = 400 series | Histogram buckets and additional labels multiply |
| 16 | 500 callbacks/s × 300 s freshness window = 150k arrivals | Durable dedup horizon is separate |
| 17 | 100 unique callbacks/s × 86400 × 30 × 400 B = 103.68 GB raw | Payload and indexes may dominate |
| 18 | HMAC 16 KiB × 1000/s = 16.384 MB/s hashed input | Measure fixed overhead and CPU |
| 19 | 3 retries across 2 layers (4 attempts each) = 16 worst-case attempts | One retry owner and deadline |
| 20 | 500/s accepted, 400/s processed -> 100/s backlog; 10k slots in 100s | Reject or durably defer new work |
| 21 | 60k backlog, 750/s processing, 500/s ongoing -> 240s catch-up | Reserve recovery capacity |
| 22 | 2s total deadline - 0.3s ingress - 0.5s policy - 0.4s SQL = 0.8s remaining | Do not spend full independent timeout at each layer |
| 23 | 8 dependency calls × 1% independent slow probability -> 1-.99^8=7.73% chance of slow branch | Correlation may worsen tail |
| 24 | 99.9% SLO over 1M eligible requests = 1000 bad budget | Unauthorized effects not allowed within budget |
| 25 | 0.5% bad rate / 0.1% budget fraction = 5× burn | Multi-window alerts, independent integrity alerts |
| 26 | 2 regions × 1000/s; one lost -> 1000/s; 1200/s demand -> 200/s excess | Static stability and legal ownership matter |
| 27 | 10s replication exposure × 200 accepted/s = 2000 potentially affected IDs | Not confirmed lost; reconcile |
| 28 | 30s detection + 60s fence + 120s restore + 240s verification = 450s sequential RTO model | Financial verification part of recovery |
| 29 | 1M requests × 1% invalid = 10k denied; logging all at 1 KiB = 9.77 MiB | Avoid unbounded attacker-driven telemetry |
| 30 | 500k objects × 64 B tombstone = 32 MB raw | Durable identity retention beyond payload lifecycle |

### Security operational signals

| Signal | Investigate | Action |
|---|---|---|
| 401 increases | Issuer, key rollover, expiry, token audience, client changes | Check auth metadata and test valid client; never bypass validation |
| 403 spikes | Policy version, scope, revoked actors, rollout | Verify intended permission changes and tenant context |
| 404 on hidden resources | Object access denials, legitimate stale links | Correlate protected reason counts; avoid exposing existence |
| 400 parser errors | Client schema drift, body size and unknown properties | Compare versioned contract and sanitized error type |
| 429 | Tenant or edge rate budget | Protect settlement and receipt path, tune measured limits |
| 503 | Dependency capacity or uncertain outcome | Verify receipts before replay; bound retries |
| Webhook invalid signature | Key mismatch, clock, changed bytes | Stop accepting invalid events; verify provider rotation |
| Webhook conflict | Same event identity with different bytes | Quarantine and verify original reference |
| Queue age | Consumer failures, slow sink, poisoned event | Recover durable obligations, do not skip silently |
| Scanner outage | Quarantine backlog, capacity | Fail closed on release |
| Egress denials | Configuration or unexpected destination | Verify approved inventory; don't broaden blindly |
| Audit or telemetry loss | Queue saturation, exporter or storage failure | Protect required audit, alert on telemetry blind spot |

### Incident runbooks

| Incident | First containment | Verification and restoration |
|---|---|---|
| Suspected cross-tenant exposure | Disable affected route, preserve logs | Check authorization scope, affected records and privacy response |
| Unauthorized approval | Freeze affected authority, preserve ledger | Verify exact instructions and entitlement history; governed correction |
| Input contract regression | Roll back compatible application change | Verify old/new DTO behavior without undoing committed effects |
| WAF false positive | Narrow temporary exception with approval | Reproduce with benign fixture and validate compensating controls |
| Credential compromise | Revoke affected identity, rotate credentials | Verify current membership and signed audit before restoration |
| Webhook key incident | Pause affected receiver processing | Verify provider keys, exact event history and pending obligations |
| Redis outage | Enforce local ceilings or mandatory quota refusal | Rewarm gradually, ensure SQL authority unchanged |
| SQL timeout | Bound admission and retries | Original receipt lookup and exact reconciliation |
| File scanner unavailable | Keep objects quarantined | Reconcile metadata/storage, clear verified objects only |
| Egress policy failure | Disable outbound integration | Validate fixed endpoints, network restrictions and evidence |
| Log exposure | Restrict access, preserve forensic evidence | Rotate exposed secrets, assess retention/notification obligations |
| Regional failover | Freeze and fence old owner | Recover entitlements/dedup history, verify before traffic shift |

Security incident evidence must be access-controlled, time-stamped, immutable where needed and separated from ordinary dashboards. Follow organization incident response and jurisdiction-specific notification process; do not assume a generic regulatory deadline. Establish accountable owner, scope, timeline, containment, remediation and regression tests. Recovery must preserve business obligations. A financial integrity discrepancy is a hard gate even if availability SLO remains green.

## 08 — Best practices and anti-patterns

Use this register in architecture and pull-request reviews. Each replacement is a required design direction, not evidence of deployment.

| Anti-pattern | Replacement |
|---|---|
| Trust gateway identity headers | Validate resource audience and map trusted principal |
| Assume internal network is trusted | Workload identity and explicit network policy |
| Use route tenant as identity | Resolve current tenant membership |
| Use GUID secrecy as authorization | Object-level policy |
| Check role only | Resource scope and contextual limits |
| Bind EF entity from request | Strict command DTO |
| Serialize entity graph | Explicit response projection |
| Ignore unknown JSON fields | Reject ambiguous financial commands |
| Accept duplicate JSON members | Strict parser across hops |
| Normalize opaque signed data | Verify exact raw bytes |
| Use floating-point money | Bounded integer minor units or fixed decimal |
| Concatenate SQL values | Typed parameters |
| Accept arbitrary ORDER BY | Fixed enum mapping |
| Assume all stored procedures safe | Review dynamic SQL and grants |
| Invoke shell for user input | Native typed library API |
| Render raw user HTML | Contextual encoding and approved sanitizer |
| Use CSP as sole XSS defense | Safe rendering plus CSP |
| Mutate through GET | Explicit unsafe method with policy |
| Rely on SameSite alone | Antiforgery for cookie mutations |
| Assume CORS is authorization | Independent resource enforcement |
| Allow wildcard credentialed CORS | Exact origin allowlist |
| Store browser tokens in URLs | Protected server-side session/token handling |
| Disable TLS validation | Approved certificate trust |
| Trust every forwarded header | Known proxy configuration |
| Expose origin directly | Private origin and network controls |
| Fetch arbitrary callback URL | Registered destinations and egress policy |
| Validate DNS then reconnect unpinned | Bind allowed resolution or controlled egress proxy |
| Follow all redirects | Disable or revalidate each destination |
| Trust upstream response schema | Bound and validate external data |
| Use original filename as path | Generated storage identity |
| Serve upload from webroot | Nonpublic quarantine |
| Trust file extension | Content inspection and release gate |
| Release on scanner timeout | Keep quarantined for review |
| Allow arbitrary deserialization types | Explicit DTO and bounded parser |
| Authenticate webhook by IP only | Documented signature verification |
| Use timestamp alone for replay | Durable provider/event uniqueness |
| Acknowledge before inbox commit | 2xx after durable acceptance |
| Let webhook post directly | Verified workflow outcome transition |
| Delete dedup keys after short TTL | Retention matched to business replay horizon |
| Retry payment with new key | Original identity and receipt verification |
| Use Redis as funds authority | Authoritative SQL transaction |
| Limit rate but not occupancy | Separate concurrency bulkheads |
| Queue unlimited requests | Bound and shed optional work |
| Return SQL exception text | Sanitized Problem Details |
| Log all bodies for debugging | Allowlisted structured evidence |
| Use trace ID as payment ID | Separate durable business identity |
| Treat WAF as authorization | Resource policy and transaction guards |
| Assume green SLO proves integrity | Independent financial reconciliation |
| Grant runtime db_owner | Procedure-only least privilege |
| Restore old DB and open writes | Verify history and exclusive ownership |
| Run tests against production by default | Approved disposable environment |
| Claim ASVS from scanner report | Requirement-specific evidence and review |

## 09 — Testing and validation

All tests below are proposed, not executed. Each requires synthetic fixture, expected outcome, evidence and cleanup. Use independently provisioned authorized actors and known resource identifiers. Do not perform unsanctioned scanning, high-rate testing or credential testing against third parties. Establish test owner, permitted targets, scope, traffic limit, time window and stop condition before running. For financial denials verify absence of new postings, receipt, state change or outbox effect; for reads verify response contains no unauthorized data. For allowed effects verify exact signed legs, not just balance sum. For failures after commit verify original durable identity.

| ID | Test condition | Required evidence |
|---|---|---|
| V001 | Identity and authorization: Missing bearer | 401, no effect |
| V002 | Identity and authorization: Expired test token | 401, no effect |
| V003 | Identity and authorization: Wrong audience | 401, no effect |
| V004 | Identity and authorization: Wrong issuer | 401, no effect |
| V005 | Identity and authorization: Unapproved client | 403, no effect |
| V006 | Identity and authorization: App-only approval attempt | 403, no effect |
| V007 | Identity and authorization: User token on worker route | 403, no effect |
| V008 | Identity and authorization: Cross-tenant object read | No disclosure |
| V009 | Identity and authorization: Wrong owner within tenant | No disclosure |
| V010 | Identity and authorization: Checker without source grant | No posting |
| V011 | Identity and authorization: Maker self approval | No posting |
| V012 | Identity and authorization: Approval exceeds limit | No posting |
| V013 | Identity and authorization: Obsolete payment revision | Conflict, no new posting |
| V014 | Identity and authorization: Policy freeze active | No posting |
| V015 | Identity and authorization: Revoked checker | No posting |
| V016 | Identity and authorization: New unclassified route | Deny default |
| V017 | Input and output: Valid create DTO | Pending immutable instruction |
| V018 | Input and output: Missing amount | 400, no new instruction |
| V019 | Input and output: Unknown field | 400, no new instruction |
| V020 | Input and output: Duplicate property | 400, no new instruction |
| V021 | Input and output: Wrong property casing | 400, no new instruction |
| V022 | Input and output: Quoted numeric field | 400, no new instruction |
| V023 | Input and output: Overflow integer | 400, no new instruction |
| V024 | Input and output: Negative or zero amount | 400, no new instruction |
| V025 | Input and output: Same source/destination | 400, no new instruction |
| V026 | Input and output: Empty GUID | 400, no new instruction |
| V027 | Input and output: Invalid rowversion encoding | 400, no effect |
| V028 | Input and output: Excess JSON depth | Rejected before effect |
| V029 | Input and output: Body above 16 KiB | Rejected before effect |
| V030 | Input and output: Unsupported media type | No parsing into command |
| V031 | Input and output: Unsupported sort name | Rejected without dynamic SQL |
| V032 | Input and output: Inert display text fixture | Rendered as text, not markup |
| V033 | Input and output: Restricted output projection | Only approved fields |
| V034 | Input and output: Malformed SQL dependency response | Sanitized 503 or safe failure |
| V035 | Browser and gateway: BFF missing CSRF token | Mutation rejected |
| V036 | Browser and gateway: BFF invalid CSRF token | Mutation rejected |
| V037 | Browser and gateway: BFF valid CSRF token | Authorized local action |
| V038 | Browser and gateway: Logout via GET | No mutation |
| V039 | Browser and gateway: Unapproved origin | No browser-readable credentialed response |
| V040 | Browser and gateway: Allowed CORS preflight | Only expected methods/headers |
| V041 | Browser and gateway: Cookie flags | Secure HttpOnly host-only |
| V042 | Browser and gateway: HTML response headers | CSP and frame policy present |
| V043 | Browser and gateway: Private API response | No-store |
| V044 | Browser and gateway: Proxy identity header fixture | Ignored/removed, token policy applied |
| V045 | Browser and gateway: Direct origin from forbidden network | Connection blocked |
| V046 | Browser and gateway: Unknown gateway path | No forwarding |
| V047 | Browser and gateway: HTTP plaintext attempt | No credential processing in production |
| V048 | Egress and files: Approved risk simulator | Bounded matching result |
| V049 | Egress and files: Unexpected redirect | No follow |
| V050 | Egress and files: Wrong risk revision | Evidence rejected |
| V051 | Egress and files: Wrong payment ID | Evidence rejected |
| V052 | Egress and files: Oversized upstream body | Bounded failure |
| V053 | Egress and files: Upstream timeout | No mandatory risk permit |
| V054 | Egress and files: Unapproved destination config | Deployment gate denies |
| V055 | Egress and files: Valid benign file | Quarantined only |
| V056 | Egress and files: Empty file | Rejected |
| V057 | Egress and files: Oversized file | Rejected and cleanup |
| V058 | Egress and files: Interrupted upload | No released object |
| V059 | Egress and files: File name containing separators | Never used as path |
| V060 | Egress and files: Scanner unavailable | No release |
| V061 | Egress and files: Scan hash mismatch | No release |
| V062 | Egress and files: Cross-tenant file read | No disclosure |
| V063 | Webhook and idempotency: Valid signed test event | One durable inbox row |
| V064 | Webhook and idempotency: Changed signed bytes | Rejected signature |
| V065 | Webhook and idempotency: Wrong test key | Rejected signature |
| V066 | Webhook and idempotency: Expired timestamp | Rejected |
| V067 | Webhook and idempotency: Future timestamp outside skew | Rejected |
| V068 | Webhook and idempotency: Noncanonical event ID | Rejected |
| V069 | Webhook and idempotency: Duplicate header values | Rejected |
| V070 | Webhook and idempotency: Concurrent same event | One inbox row |
| V071 | Webhook and idempotency: Same ID different valid payload | Conflict, original preserved |
| V072 | Webhook and idempotency: Re-signed exact duplicate | Stable durable success |
| V073 | Webhook and idempotency: SQL loss before acknowledgement | No false success |
| V074 | Webhook and idempotency: Unknown provider outcome | Reservation retained in workflow extension |
| V075 | Webhook and idempotency: Webhook principal tries approval | Denied |
| V076 | Webhook and idempotency: Same payment ID exact retry | No duplicate instruction |
| V077 | Webhook and idempotency: Same payment ID changed amount | Conflict |
| V078 | Concurrency and operations: Concurrent checker approval | One exact posting pair |
| V079 | Concurrency and operations: Concurrent distinct debits | No overdraft |
| V080 | Concurrency and operations: Revocation wins lock race | No new posting |
| V081 | Concurrency and operations: Approval wins lock race | Committed effect retained |
| V082 | Concurrency and operations: Injected failure after debit | Atomic rollback |
| V083 | Concurrency and operations: Lost reply after commit | Original receipt resolves |
| V084 | Concurrency and operations: Redis unavailable | No relaxed financial guard |
| V085 | Concurrency and operations: Quota saturation | Bounded 429/503 |
| V086 | Concurrency and operations: SQL unavailable | No cache-authorized write |
| V087 | Concurrency and operations: Telemetry exporter unavailable | No loss of required SQL audit |
| V088 | Concurrency and operations: Recovery with old epoch | Blocked in regional extension |
| V089 | Concurrency and operations: Missing accepted manifest item | Reconciliation detects omission |
| V090 | Concurrency and operations: Runtime direct table write | Permission denied |
| V091 | Concurrency and operations: Test-only fault parameter exposure | Absent from public route |
| V092 | Concurrency and operations: Security telemetry cardinality | Bounded labels |
| V093 | Concurrency and operations: Token or signature in logs | Absent from all sinks |
| V094 | Concurrency and operations: Benchmark under allowed load | Recorded latency and goodput |
| V095 | Concurrency and operations: Dependency vulnerability gate | Fail on unapproved critical finding |

### Evidence and release process

Run fast deterministic unit tests first; then real provider middleware tests, SQL transactional tests, browser automation (Playwright or approved equivalent), gateway topology tests, dependency and secret scanning, controlled DAST and failure drills. Capture exact build hash, dependency lock, environment, policy version and fixture hash. Separate security expected rejection from infrastructure failure. Record actual result and evidence pointer for every test; a result not run is unverified. Test restore and revocation before approving regional recovery. For benchmark compare baseline and candidate at same load and data, warmup, resource limits and TLS. Report p50/p95/p99, goodput, errors and drops, not average latency alone.

| Evidence field | Example value (illustrative) |
|---|---|
| Requirement | I10 current authorization |
| Test | Revocation wins lock race |
| Environment | Isolated SQL fixture, API build digest |
| Expected | No new posting |
| Actual | Not run |
| Evidence | Pending |
| Owner | Payments security engineering |
| Release disposition | Block until verified |

## 10 — Production readiness checklist

All items are unchecked intentionally. A release owner must record evidence and residual risk; hard financial integrity and tenant isolation gates cannot be waived by an availability target.

### Governance

- [ ] Threat model covers each trust boundary
- [ ] OWASP 2025 and API 2023 mappings reviewed
- [ ] ASVS version and applicable exact requirements pinned
- [ ] Security ownership and exception expiry defined
- [ ] API inventory includes all versions and administrative routes
- [ ] Dependencies locked and provenance reviewed
- [ ] Authorized test scope approved

### Identity and authorization

- [ ] Issuer and audience verified
- [ ] Delegated and app-only routes distinct
- [ ] Unknown endpoint denied by default
- [ ] Current tenant membership enforced
- [ ] Object and property permissions verified
- [ ] Maker-checker distinctness enforced
- [ ] Approval limits checked at commit
- [ ] Payment revision bound to approval
- [ ] Single-use step-up proof integrated for sensitive approval
- [ ] Entitlement revocation race verified
- [ ] Runtime DB principal cannot mutate tables directly

### Input and browser

- [ ] Strict JSON field and duplicate checks tested
- [ ] Body, header and parser depth caps configured
- [ ] Money range and checked arithmetic verified
- [ ] SQL parameterization and fixed identifier mapping reviewed
- [ ] No untrusted shell invocation
- [ ] Output encoding and rich text policy reviewed
- [ ] CSP tested on actual UI and OIDC flow
- [ ] HSTS rollout approved
- [ ] Secure cookie flags and absolute lifetime verified
- [ ] Unsafe cookie operations validate antiforgery
- [ ] Exact CORS policy verified or disabled
- [ ] Protected Data Protection keys and session revocation tested
- [ ] Sensitive responses no-store

### Network and integration

- [ ] Origins inaccessible except approved paths
- [ ] Trusted proxy configuration tested
- [ ] TLS certificate validation enforced
- [ ] WAF policy and exceptions reviewed
- [ ] Outbound service inventory fixed
- [ ] Egress network policy verified
- [ ] Redirect and response size controls tested
- [ ] Risk results bound to exact instruction
- [ ] Webhook signing contract verified against provider
- [ ] Webhook signature rotation tested
- [ ] Durable event dedup retention approved
- [ ] Webhook receiver cannot post funds
- [ ] Pending inbox monitored and recoverable

### Uploads and resilience

- [ ] Quarantine nonpublic and nonexecutable
- [ ] Generated object identity and disk quota enforced
- [ ] Scanner isolation and hash-bound release tested
- [ ] Orphan cleanup and failure recovery tested
- [ ] Download authorization and content disposition verified
- [ ] Edge global admission configured
- [ ] Tenant and operation quota configured
- [ ] SQL and upstream concurrency bounded
- [ ] Redis outage policy tested
- [ ] Receipt and settlement capacity reserved
- [ ] Retry and deadline budgets verified
- [ ] Unknown outcomes have governed recovery

### Observability and recovery

- [ ] Errors contain no sensitive internals
- [ ] All telemetry sinks redact secrets
- [ ] Metric cardinality bounded
- [ ] Required audit independent of sampling
- [ ] Security alert and incident runbooks exercised
- [ ] Exact ledger reconciliation verified
- [ ] Independent accepted manifest verified
- [ ] Regional fencing and entitlement history tested
- [ ] Backup and restoration integrity verified
- [ ] Capacity and chaos test evidence approved
- [ ] Production fault injection controls removed
- [ ] Residual risk approval and release evidence signed

## 11 — Architecture Decision Record — ADR-SEC-005

**Title:** Adopt layered web/API protection with strict contracts and resource-authoritative financial enforcement.

**Status:** Proposed; pending implementation verification and security review. **Date:** 2026-12-11. **Owners:** Application security, payments engineering, platform/SRE and data security. **Scope:** Banking APIs, BFF, gateway, callbacks, file ingestion and outbound integrations.

**Context:** Phase 01 established SQL authority, Phase 02 modular backend and Phase 03 distributed cells. SEC-001 identifies threats, SEC-002 establishes identity assurance, SEC-003 governs resource authorization and SEC-004 governs OAuth/OIDC. Application-layer vulnerabilities remain possible even when these controls are correct in isolation: malformed requests, interpreter misuse, unsafe rendering, stale policy, untrusted upstream data, replay and overload. Financial effects must be resilient to retries and dependency failure.

**Decision:** Use explicit typed request/response contracts and strict parsing; parameterized access; contextual rendering; same-origin confidential BFF with antiforgery; narrow bearer policies for APIs; fixed destinations and restricted egress; quarantined uploads; signed and durably deduplicated callbacks; WAF and YARP as additional ingress controls; bounded concurrency and quotas; protected error and telemetry contracts. Keep money movement in current-authority SQL transactions with exact idempotency, independent maker-checker, limits, proof and reconciliation. Redis remains advisory. External settlement uses durable workflow and verified provider evidence.

**Alternatives:** (1) Gateway/WAF-only security: rejected because resource scope and financial atomicity are not established. (2) Generic entity CRUD: rejected for sensitive business operations due to property-level authority and immutable intent. (3) Custom security protocols and arbitrary outbound proxy: rejected due to unnecessary trust and implementation risk. (4) All checks in database: rejected as sole design because browser, transport, parsing and integration boundaries require separate controls. (5) Separate service per control: use only when measured isolation and ownership justify additional failure domains.

**Consequences:** More explicit contracts and tests, additional latency from verification, operational burden for policy, keys, quarantine and audit, and some deliberate rejection during outages. Benefits: smaller attack surface, auditable authorization, bounded failure, stable retry semantics and independent proof of correctness. Tradeoff: strict unknown-field rejection requires coordinated schema evolution; version contracts and support compatible deployment rather than silently accepting new financial fields.

**Verification:** Execute Section 09; satisfy Section 10; independently reconcile synthetic ledger, verify browser headers, permission boundaries, signed callback dedup and quarantine release. Production release requires real IdP, proof integration, actual gateway/WAF and egress controls, provider signing interoperability, scanner workflow and regional recovery tests. Review on new route, identity provider, parser, dependency, trust boundary, financial product or incident. Supersedes no prior ADR; extends SEC-001–004 and DS-018.

**Reusable ADR template:** title; context and assets; threat model and invariants; decision; alternatives; tradeoffs; implementation owners; failure semantics; verification requirements; residual risk; rollout/rollback; review triggers; status and date.

## 12 — Official technical references

Selected verification for this edition: OWASP 2025 categories, API Security 2023, ASVS 5.0.0, OWASP webhook/SSRF/upload guidance, Microsoft antiforgery, rate limiting, file upload and YARP route policy documentation. Other links are technical reading and not individually verified. Use exact versioned ASVS requirement identifiers in actual assurance register.

- [OWASP Top 10:2025](https://top10.owasp.org/2025/)
- [OWASP API Security](https://owasp.org/projects/api-security-project)
- [OWASP ASVS](https://asvs.owasp.org/)
- [OWASP WSTG](https://owasp.org/www-project-web-security-testing-guide/)
- [OWASP developer guide](https://devguide.owasp.org/)
- [OWASP cheat sheets](https://cheatsheetseries.owasp.org/)
- [NIST SSDF](https://csrc.nist.gov/projects/ssdf)
- [CWE](https://cwe.mitre.org/)
- [RFC 9110 HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 9457 Problem Details](https://www.rfc-editor.org/rfc/rfc9457)
- [RFC 6797 HSTS](https://www.rfc-editor.org/rfc/rfc6797)
- [RFC 9700 OAuth BCP](https://www.rfc-editor.org/rfc/rfc9700)
- [RFC 2104 HMAC](https://www.rfc-editor.org/rfc/rfc2104)
- [CSP Level 3](https://www.w3.org/TR/CSP3/)
- [Fetch standard](https://fetch.spec.whatwg.org/)
- [Redis security](https://redis.io/docs/latest/operate/oss_and_stack/management/security/)
- [Redis scripting](https://redis.io/docs/latest/develop/programmability/eval-intro/)
- [Redis TIME](https://redis.io/docs/latest/commands/time/)
- [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [k6](https://grafana.com/docs/k6/latest/)
- [Playwright .NET](https://playwright.dev/dotnet/)
- [Testcontainers .NET](https://dotnet.testcontainers.org/)
- [YARP rate limiting](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/rate-limiting?view=aspnetcore-10.0)
- [EF Core filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
- [EF Core SQL queries](https://learn.microsoft.com/en-us/ef/core/querying/sql-queries)
- [SQL row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security)
- [HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
- [System.Text.Json unmapped members](https://learn.microsoft.com/en-us/dotnet/standard/serialization/system-text-json/missing-members)
- [JSON duplicate handling](https://learn.microsoft.com/en-us/dotnet/api/system.text.json.jsonserializeroptions.allowduplicateproperties)
- [Azure WAF](https://learn.microsoft.com/en-us/azure/web-application-firewall/overview)
- [OWASP Input Validation](https://cheatsheetseries.owasp.org/cheatsheets/Input_Validation_Cheat_Sheet.html)
- [OWASP SQL Injection Prevention](https://cheatsheetseries.owasp.org/cheatsheets/SQL_Injection_Prevention_Cheat_Sheet.html)
- [OWASP OS Command Injection Defense](https://cheatsheetseries.owasp.org/cheatsheets/OS_Command_Injection_Defense_Cheat_Sheet.html)
- [OWASP Cross Site Scripting Prevention](https://cheatsheetseries.owasp.org/cheatsheets/Cross_Site_Scripting_Prevention_Cheat_Sheet.html)
- [OWASP DOM based XSS Prevention](https://cheatsheetseries.owasp.org/cheatsheets/DOM_based_XSS_Prevention_Cheat_Sheet.html)
- [OWASP Cross-Site Request Forgery Prevention](https://cheatsheetseries.owasp.org/cheatsheets/Cross-Site_Request_Forgery_Prevention_Cheat_Sheet.html)
- [OWASP Server Side Request Forgery Prevention](https://cheatsheetseries.owasp.org/cheatsheets/Server_Side_Request_Forgery_Prevention_Cheat_Sheet.html)
- [OWASP Content Security Policy](https://cheatsheetseries.owasp.org/cheatsheets/Content_Security_Policy_Cheat_Sheet.html)
- [OWASP HTTP Headers](https://cheatsheetseries.owasp.org/cheatsheets/HTTP_Headers_Cheat_Sheet.html)
- [OWASP File Upload](https://cheatsheetseries.owasp.org/cheatsheets/File_Upload_Cheat_Sheet.html)
- [OWASP Webhook Security](https://cheatsheetseries.owasp.org/cheatsheets/Webhook_Security_Cheat_Sheet.html)
- [OWASP Deserialization](https://cheatsheetseries.owasp.org/cheatsheets/Deserialization_Cheat_Sheet.html)
- [OWASP REST Security](https://cheatsheetseries.owasp.org/cheatsheets/REST_Security_Cheat_Sheet.html)
- [OWASP Authorization](https://cheatsheetseries.owasp.org/cheatsheets/Authorization_Cheat_Sheet.html)
- [OWASP Session Management](https://cheatsheetseries.owasp.org/cheatsheets/Session_Management_Cheat_Sheet.html)
- [OWASP Logging](https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html)
- [OWASP Error Handling](https://cheatsheetseries.owasp.org/cheatsheets/Error_Handling_Cheat_Sheet.html)
- [OWASP Secrets Management](https://cheatsheetseries.owasp.org/cheatsheets/Secrets_Management_Cheat_Sheet.html)
- [OWASP Transport Layer Security](https://cheatsheetseries.owasp.org/cheatsheets/Transport_Layer_Security_Cheat_Sheet.html)
- [OWASP Authentication](https://cheatsheetseries.owasp.org/cheatsheets/Authentication_Cheat_Sheet.html)
- [Microsoft Antiforgery](https://learn.microsoft.com/en-us/aspnet/core/security/anti-request-forgery?view=aspnetcore-10.0)
- [Microsoft CORS](https://learn.microsoft.com/en-us/aspnet/core/security/cors?view=aspnetcore-10.0)
- [Microsoft XSS prevention](https://learn.microsoft.com/en-us/aspnet/core/security/cross-site-scripting?view=aspnetcore-10.0)
- [Microsoft HTTPS enforcement](https://learn.microsoft.com/en-us/aspnet/core/security/enforcing-ssl?view=aspnetcore-10.0)
- [Microsoft Cookies](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/cookie?view=aspnetcore-10.0)
- [Microsoft JWT bearer](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
- [Microsoft Resource authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
- [Microsoft Data Protection](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/introduction?view=aspnetcore-10.0)
- [Microsoft File uploads](https://learn.microsoft.com/en-us/aspnet/core/mvc/models/file-uploads?view=aspnetcore-10.0)
- [Microsoft Rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
- [Microsoft Kestrel limits](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/kestrel/options?view=aspnetcore-10.0)
- [Microsoft Forwarded headers](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/proxy-load-balancer?view=aspnetcore-10.0)
- [Microsoft Error handling](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling?view=aspnetcore-10.0)
- [Microsoft HTTP logging](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/http-logging?view=aspnetcore-10.0)
- [Microsoft Integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)

---

**Validation limits:** Structural validation only. No .NET SDK, Docker, sqlcmd or configured test identity provider available. SQL, C#, Lua, Mermaid, real browser flows, security testing and benchmarks were not executed. Main API reuses Guide 04's mapped-identity transaction with strict JSON and transport controls. Separate snippets for BFF, egress, upload, webhook, gateway and Redis require host assembly and real provider configuration. No actual scanner, complete BFF token relay, webhook HTTP host, production WAF/egress policy, integrated single-use step-up proof, mandatory risk enforcement or external rail settlement supplied. These are explicit release-blocking extensions. Synthetic local internal transfers are not complete double-entry accounting. Reference links beyond selected verification are not individually checked.

**Handbook progress:** Phase 04 guide 05/15 (33.3%); 57/128 authored guides (44.5%); three phases completed. Authoring progress only. Next Guide 06 — Cryptography & Key Management.

