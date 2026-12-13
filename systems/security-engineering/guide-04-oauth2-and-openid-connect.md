# Enterprise OAuth 2.0 & OpenID Connect Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook | Guide 04 | ADR-SEC-004**

Edition: 2026-12-11. Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 compatibility level 160, Redis, Microsoft Entra ID. Proposed reference architecture, not a conformance certification. All tests use authorized disposable systems, synthetic accounts and dedicated test app registrations. Do not use production credentials or customer data.

Prerequisites: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Identity](guide-02-identity-and-authentication.md), [Authorization](guide-03-authorization-and-access-control.md), [SQL security](../../databases/sql-server/database-security-access-control.md), [Backend API](../../system-design/decision-guides/api-design-and-architecture.md), [Backend security](../../system-design/decision-guides/application-security.md), [Distributed capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Idempotency](../../system-design/distributed-systems/decision-guides/idempotency-deduplication-and-retries.md), [Regional recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md). Reuse contracts, not incompatible lab schemas.

## 01 — Core principles and mental models

OAuth is an authorization framework for obtaining restricted access to resources. OpenID Connect (OIDC) layers authentication and identity assertions on OAuth. A successful login does not imply permission to call every API; an access token for one API is not a credential for another API; consent does not replace a current business entitlement. OAuth scopes express delegated capabilities, not arbitrary database privileges. A resource server owns the final authorization decision. For money movement it must additionally enforce current membership, resource scope, immutable instruction, approval limits, segregation of duties, sufficient funds and transaction identity in authoritative storage.

| Role | Responsibility | Banking example |
|---|---|---|
| Resource owner | Party capable of granting access | Customer or authorized enterprise principal |
| Client | Requests tokens and consumes API | Mobile app, BFF, service |
| Authorization server (AS) | Authorizes and issues credentials | Microsoft Entra ID |
| Resource server (RS) | Validates credentials and enforces API policy | Payments API |
| OIDC relying party (RP) | Validates identity assertion and starts session | Bank web application |
| OpenID Provider (OP) | Authenticates end user and issues ID token | Approved identity provider |

A public client cannot reliably protect a client secret (native app, browser JavaScript); a confidential client can protect its own credentials within a controlled server environment. PKCE protects authorization-code redemption, not all attacks against a compromised browser or server. A client ID is public identification, not a password. Client authentication identifies the client; end-user authentication establishes user assurance; delegated authorization permits an app to act on behalf of a user within a grant. Workload authorization permits the workload to act as itself. These identities must not be collapsed.

### Security properties and invariants

| ID | Invariant | Enforcement |
|---|---|---|
| I01 | Only configured issuers and signing trust accepted | Metadata allowlist, validation |
| I02 | Access token is intended for this API | Exact audience and token profile |
| I03 | User routes cannot accept app-only credentials | Required delegated scope and verified user mapping |
| I04 | Workload routes cannot accept delegated credentials | Separate scheme/policy, assigned role and workload allowlist |
| I05 | Browser session is protected and mutations resist CSRF | OIDC middleware, protected cookie, antiforgery |
| I06 | Authorization response is bound to initiating client transaction | State, PKCE, nonce, issuer binding |
| I07 | No tokens or secrets in telemetry, URLs or business records | Redaction and safe transport |
| I08 | Directory identity is not an implicit business tenant | Explicit mapping of issuer/subject and business membership |
| I09 | Revoked business entitlement cannot authorize new posting | Current transactional guard |
| I10 | Approval is tied to immutable payment and independent actor | Resource authority and revision check |
| I11 | Duplicate network attempts do not duplicate financial effects | Stable business ID, atomic receipt/postings/outbox |
| I12 | Unknown outcomes are verified, not assumed rolled back | Original receipt/provider reference |
| I13 | Token/cache/session loss does not reset business identities | Durable authoritative history |
| I14 | Regional promotion preserves entitlement and payment history | Independent fencing and reconciliation |

```mermaid
flowchart LR
  H[Human] --> C[OIDC client / BFF]
  C <-->|Authentication and grants| A[Authorization server]
  C -->|API access token| R[Resource server]
  W[Workload] -->|Client credentials| A
  W -->|Workload access token| R
  R --> P[Resource policy]
  P --> S[(SQL financial authority)]
  S --> E[Durable audit and outbox]
```

### Standards baseline and evolution

OAuth 2.0 RFC 6749 and bearer usage RFC 6750 remain foundational; RFC 9700 (January 2025, BCP 240) updates security recommendations. OAuth 2.1 is still an Internet-Draft in the retrieved IETF record (revision 17, October 2026); do not advertise it as an issued RFC. It consolidates modern OAuth practices, including PKCE and omitting implicit/password grants. Use authorization code with S256 PKCE for new interactive applications, including confidential web clients. RFC 9700 prohibits resource owner password credentials and discourages issuing access tokens in the authorization response. Use exact registered redirect URIs (native loopback port exception), enforce TLS, protect refresh tokens and avoid open redirects. Public-client refresh tokens require replay protection through rotation or sender constraint. See [RFC 9700](https://www.rfc-editor.org/rfc/rfc9700) and [OAuth 2.1 status](https://datatracker.ietf.org/doc/draft-ietf-oauth-v2-1/). FAPI 2.0 Security Profile is final, a separate high-security profile, not synonymous with any OAuth deployment.

## 02 — Architecture and internal mechanisms

### 2.1 Authorization code flow with PKCE and OIDC

The client starts an authorization transaction using high-entropy state, a unique nonce for OIDC, and an independently generated code verifier (43–128 permitted unreserved characters). S256 challenge = base64url(SHA256(ASCII(verifier))) without padding. Use a maintained library to generate and store these values. The AS authenticates the user and applies consent and assurance policy. The browser returns an authorization code to the registered redirect URI. The client validates response correlation and issuer as applicable, redeems the code with verifier and client authentication when required, validates the ID token (including nonce), and creates a local session. Access token is sent to its intended API using Authorization header; the ID token is consumed by the client, not that API. Never echo codes or tokens into diagnostics. Use authorization code once; lost token response may require a new interaction, not blindly replaying a consumed code.

```mermaid
sequenceDiagram
  participant B as Browser
  participant C as BFF client
  participant A as Authorization server
  participant R as Payments API
  B->>C: Begin sign-in
  C->>B: Redirect with state, nonce, S256 challenge
  B->>A: Authenticate and consent
  A->>B: Authorization code to registered redirect
  B->>C: Code and correlated state
  C->>A: Code, verifier, confidential client authentication
  A-->>C: ID token, access token, optional refresh token
  C->>C: Validate ID token and establish protected session
  B->>C: Session cookie and antiforgery proof
  C->>R: Access token for Payments API
  R-->>C: Authorized resource result
  C-->>B: Allowed response fields only
```

| Value | Generated by | Verified by | Purpose |
|---|---|---|---|
| state | Client | Client | Correlate response, CSRF protection |
| nonce | OIDC client | Client | Bind ID token to authentication request, replay defense |
| code_verifier | Client | AS | Prove redemption belongs to originating client transaction |
| code_challenge | Client | AS | Commitment to verifier |
| redirect_uri | Registered client | AS and client | Restrict response destination |
| iss response parameter | AS where supported | Client | Bind response to expected AS, mitigate mix-up |

Do not make state a URL containing secrets or blindly redirect to a state-provided destination. Correlation must be single-use and expire. PKCE, nonce and state are not interchangeable; a particular profile may define alternatives but a generic deployment should use framework defaults and explicit correlation. If multiple providers are allowed, bind provider selection to the transaction; never discover arbitrary issuer metadata from a token or user request.

### 2.2 Client credentials and device authorization

Client credentials are for confidential workloads acting as themselves; there is no end-user delegation. Authenticate with managed identity, workload identity federation, certificate/private_key_jwt or another provider-supported method. In Entra, `.default` requests statically configured permissions for a resource, not a blanket permission across all resources. App roles must be assigned and validated; role-less tokens must not be accepted by accident. Use a separate app registration, role and endpoint for settlement workers. A worker cannot approve as a human merely because it has an application role.

Device Authorization Grant (RFC 8628) serves input-constrained devices. The device requests device/user codes, shows a verification URI and user code, and polls at the server-specified interval. The user authenticates on a separate trusted browser. Honor `authorization_pending`, `slow_down` (increase polling interval as specified), `access_denied`, expiry and cancellation. No client credential embedded in public devices. Display the provider-supplied verification URI and clearly identify the device; do not encourage users to enter unsolicited codes. Restrict or disable device flow for high-risk financial approval; use approved device enrollment and fresh transaction confirmation. Do not implement phishing simulations against real users.

```mermaid
sequenceDiagram
 participant W as Workload
 participant A as Authorization server
 participant R as Resource server
 W->>A: Client authentication and resource scope
 A-->>W: App-only access token
 W->>R: Bearer or supported sender-constrained token
 R->>R: Validate issuer, audience, workload role and client identity
 R-->>W: Scoped result
```

### 2.3 OIDC discovery, OAuth metadata and JWKS

OIDC discovery supplies issuer, authorization endpoint, token endpoint, jwks_uri, supported response types, signing algorithms and optional capabilities. OAuth AS metadata RFC 8414 has related but distinct discovery rules. Load metadata only from explicitly configured HTTPS authorities, validate returned issuer exactly, configure network access and timeouts, and rely on supported middleware for caching and rollover. JWKS provides public verification keys; `kid` selects a candidate key, not an authority. Verify algorithm, key type, issuer/key binding, signature and token semantics. Never follow token-supplied `jku` or `x5u` to arbitrary addresses. Do not accept `alg=none` or dynamically pick an algorithm merely because a token asks for it. Unknown key should trigger bounded framework refresh, not per-request unbounded downloads. Existing known valid keys can be used according to an approved metadata freshness policy; after maximum stale interval deny and alert. Key compromise is not ordinary rotation: explicitly invalidate affected keys and sessions according to incident plan. Signing certificates need not be TLS certificates.

```mermaid
flowchart TD
 T[Incoming token] --> I{Configured issuer?}
 I -->|No| D[Reject]
 I -->|Yes| K[Trusted metadata and key cache]
 K --> U{Known compatible signing key?}
 U -->|No| F[Bounded metadata refresh]
 F --> V{Signature and profile valid?}
 U -->|Yes| V
 V -->|No| D
 V -->|Yes| C{Audience, lifetime, scopes/roles valid?}
 C -->|No| D
 C -->|Yes| P[Current resource authorization]
```

### 2.4 Token formats, validation and lifecycle

| Credential | Consumer | Typical contents | Handling |
|---|---|---|---|
| Authorization code | Token endpoint | Opaque short-lived grant artifact | Single use; PKCE binding |
| ID token | OIDC client | Issuer, subject, client audience, nonce and authentication claims | Verify before creating session |
| Access token | Resource server | JWT or opaque capability | Intended API only |
| Refresh token | AS token endpoint | Long-lived grant credential | Protected server-side storage or supported client cache |
| Session cookie | Web app/BFF | Protected ticket or opaque session reference | Secure, HttpOnly, appropriate SameSite, expiry and revocation |
| Client assertion | AS | Short-lived signed authentication proof | Provider-defined audience and replay rules |

JWT is a container format, not inherently an access token and not necessarily encrypted. JWS authenticates integrity; JWE encrypts; base64url is not confidentiality. A decoded claim is untrusted until validation completes. APIs should validate signature, trusted issuer, exact intended audience, expiry, not-before if supplied, appropriate token type/profile and authorization claims. RFC 9068 JWT access token profile uses `typ=at+jwt`, but not all provider tokens implement that profile. Entra tokens must follow their documented version/claim contract, not an invented universal typ check. Configure explicit API audience distinct from web client ID; ensure ID tokens cannot satisfy API scope policy. Validate accepted algorithms as part of issuer contract; test rollover and algorithm migration. Claims like `sub`, `oid`, `tid`, `azp`, `appid`, `scp`, `roles`, `auth_time`, `acr`, `acrs`, `amr` are provider/profile dependent; do not treat them as interchangeable. v2 Entra audience is typically API application ID; v1 can differ. The lab accepts only approved v2 tokens and RS256 under a fixed directory. Use exact casing and parsed GUID comparison for Entra IDs. Do not use `email`, `preferred_username` or UPN as durable authorization keys. For generic OIDC identity use validated issuer + subject; in Entra directory-specific mapping use validated tid + oid, with independent business tenant. Guest identities may differ across resource tenants; no implicit email-based account linking.

Opaque tokens require an authorized RS to query introspection endpoint (RFC 7662), validate active and expected resource/client/scope/time attributes according to contract, and avoid logging tokens. Cache positive introspection results only within expiry and an explicit revocation staleness budget; timeout is indeterminate, not active. Not every provider exposes introspection to your API; Entra access token validation typically uses JWT middleware, not an assumed universal introspection endpoint. Do not introspect ID tokens as access tokens. Token type confusion, cross-resource use, and client spoofing are distinct negative tests.

### 2.5 Refresh, revocation and sessions

Refresh tokens may be rotated, reused under provider policy or sender-constrained. Rotation creates a family: exchange current token for successor and invalidate previous according to provider semantics; reuse detection may revoke family. Concurrent refresh across nodes can appear as replay, so coordinate with supported token cache and serialization by account/client/authority. Do not implement a second rotating-token server on top of MSAL. A failed response after rotation may leave the client holding an obsolete token; recover via provider-supported path or reauthentication. Do not retry token endpoint POST indiscriminately. Token revocation RFC 7009 is a provider endpoint capability; revoking a refresh token does not necessarily instantly invalidate already issued access tokens. Logout clears local session; provider logout can be separate; consent removal, membership disablement, account disablement, session revocation and key compromise have different effects. CAE depends on supported resources and clients; do not promise instant custom API revocation. Sensitive operations recheck current membership and approval evidence. Never treat `iat` as fresh user authentication time; use provider-guaranteed authentication context and `auth_time` where available with approved semantics. Local sessions enforce absolute and idle expiration, regenerate after authentication/privilege change, share protected Data Protection keys across approved replicas and revoke server-side tickets. Cookie SameSite settings must be compatible with OIDC correlation/nonce cookies; use framework defaults for these transient cookies. Do not globally force Strict and break cross-site callbacks. Browser does not receive stored refresh token in BFF design. Encrypt token caches with controlled keys and distinct identity namespace; Redis is not permanent authority for revocation.

```mermaid
stateDiagram-v2
 [*] --> Interactive
 Interactive --> SessionActive: Valid OIDC response
 SessionActive --> Renewing: Token near expiry
 Renewing --> SessionActive: Provider returns new token
 Renewing --> Reauthenticate: Interaction required or uncertain rotation
 SessionActive --> Revoked: Local revocation or absolute expiry
 Reauthenticate --> Interactive
 Revoked --> Interactive: Governed new login
```

### 2.6 Delegated permissions, application permissions, consent and OBO

Delegated scope describes what a client may request on behalf of a user; current user membership limits what can actually occur. App-only permission (Entra application role) represents a workload grant, with no human delegation. `roles` may also occur in user tokens; absence of `scp` alone is insufficient to classify app-only. Configure optional `idtyp=app` where appropriate and explicit client allowlist, role assignment and workload mapping. Consent creates a grant; it does not create a banking checker entitlement. Administrator consent is sensitive change management. Separate read, create, approve, settlement and administration scopes/roles; avoid broad Graph or resource grants. Review grants and app assignments periodically, remove stale principals and rotate credentials. In Entra OBO API A validates token A for API A, uses confidential client authentication plus the user assertion to obtain token B for API B, and forwards token B only. Do not forward token A, exchange an ID token or turn user delegation into application authority. Use tenant-specific authority from validated identity for guests; propagate claims challenges safely so an interactive client can satisfy downstream requirements. Restrict requested downstream resources to configured allowlists; no arbitrary URL or scope proxy. RFC 8693 token exchange is a generic standard with subject/actor token semantics; Entra OBO is provider-specific and should not be assumed to implement arbitrary RFC 8693 exchanges. Delegation and impersonation differ: preserve initiating actor and executing workload in business audit.

```mermaid
sequenceDiagram
 participant C as Client
 participant A as API A
 participant I as Entra ID
 participant B as API B
 C->>A: Token A, audience A
 A->>A: Validate and authorize
 A->>I: OBO with token A and client authentication
 I-->>A: Token B, audience B
 A->>B: Token B
 B->>B: Validate B and resource policy
 B-->>A: Scoped response or claims challenge
 A-->>C: Result or controlled interaction required
```

### 2.7 Managed identity, workload federation and client authentication

System-assigned managed identity follows resource lifecycle; user-assigned managed identity can be shared deliberately across resources but wider sharing enlarges blast radius. Azure Identity obtains short-lived tokens for supported resources; assign least-privilege SQL, Key Vault, Service Bus roles separately. Workload identity federation establishes trust in an external issuer subject and audience (e.g. Kubernetes service account or CI job). Pin exact identity and environment, avoid wildcard subject grants, separate runtime and deployment identities, monitor federated credential edits. Certificate client authentication (`private_key_jwt` or provider equivalent) proves possession to token endpoint; mTLS authenticates transport and can additionally bind tokens. These are not identical. Keep private keys non-exportable where supported, rotate with overlap, verify expiration and key ownership. A client secret is a fallback for a confidential client only, stored in a secret manager and rotated. Never place one in SPA or mobile application. Explicit ManagedIdentityCredential in production avoids unintended developer credential fallback; DefaultAzureCredential useful in controlled development with constrained chain.

### 2.8 Sender-constrained tokens: DPoP and mutual TLS

Bearer tokens can be replayed by holders until expiry unless additional controls intervene. RFC 8705 mTLS can bind an access token to client certificate via `cnf.x5t#S256`; the RS verifies the actual authenticated certificate and binding. TLS termination at gateway requires a trustworthy validated certificate forwarding contract, or enforcement there plus protected authenticated downstream hop; never trust arbitrary certificate headers. Rotate certificate and tokens together, plan reconnect and session draining. RFC 9449 DPoP uses a signed proof with key, HTTP method (`htm`), URI (`htu`), time (`iat`), unique ID (`jti`), and for resource calls access token hash (`ath`); optional server nonce. The AS binds access token to JWK thumbprint (`cnf.jkt`). RS verifies proof signature, allowed asymmetric algorithm, method/URI, time, token hash, binding, nonce if required and replay policy. Use libraries and supported provider capabilities, no home-grown proof acceptance or synthetic proof signer in production. Reverse proxy URI reconstruction must be canonical and trusted; bind forwarded headers to known proxies. DPoP does not bind arbitrary request body by itself, nor establish end-user approval. A compromised client that holds both token and private key may still misuse them. Do not claim provider support merely because .NET can parse JWT. Validate supported sender-constraint capabilities against issuer and target resource before architecture approval.

### 2.9 PAR, JAR and FAPI

PAR (RFC 9126) sends authorization parameters via authenticated/appropriate backchannel request to AS; front channel carries short-lived request_uri and client_id. Reduces exposure and tampering of authorization parameters; not a replacement for resource authorization. JAR (RFC 9101) encodes authorization request as signed JWT request object; encryption optional by profile. JAR and PAR can combine where required; not the same function. Verify exact endpoint and client authentication support, request object audience and lifetime, AS replay controls. ASP.NET Core OIDC handler supports PAR when advertised and can be configured to require it; don't assume an Entra deployment supports every PAR/JAR feature. FAPI 2.0 final security profile focuses high-value APIs, requires PAR, authorization code + PKCE and sender-constrained access tokens, with confidential client authentication and additional protocol restrictions. Review the full normative profile and attacker model, message signing profile where applicable, interoperability suite and ecosystem-specific requirements; example code in this guide is **not FAPI compliant** by assertion. A FAPI deployment also needs financial transaction authorization, audit, idempotency and regulatory review.

```mermaid
sequenceDiagram
 participant C as Confidential client
 participant A as Authorization server
 participant B as Browser
 participant R as Resource server
 C->>A: PAR authorization request + client authentication
 A-->>C: Short-lived request_uri
 C->>B: Redirect with request_uri and client_id
 B->>A: Authenticate and authorize
 A-->>B: Code to registered callback
 B->>C: Correlated response
 C->>A: Code + PKCE + client authentication / binding
 A-->>C: Sender-constrained access token
 C->>R: Access token and verified proof/certificate
 R->>R: Validate binding and business policy
```

### 2.10 BFF architecture and secure browser sessions

Use a confidential BFF per trust domain to hold access/refresh tokens server-side. Browser sees only protected same-origin session cookie, no access token in browser storage. BFF exposes allowlisted routes and DTOs, never a general-purpose proxy; uses antiforgery on unsafe methods including logout, strict origin policy, CSP and XSS defenses. Cookie HttpOnly reduces script access but XSS can still issue authenticated requests. Avoid caching personalized responses at gateway/CDN; no-store for token and sensitive endpoints. Use secure session ID, fixed maximum lifetime and idle policy, token cache partitioned by account/tenant/client/resource, encrypted key ring, controlled revocation. Redis eviction should lead to reauthentication or bounded recovery, not bypass. Separate ticket store and general cache resources. OAuth callbacks use framework-managed nonce and correlation cookies; callbacks must not be blocked by blanket CSRF middleware. Browser SPA alternative uses authorization code+PKCE with provider-supported SDK, short-lived tokens and no client secret; assess XSS/storage risk. Native apps use system browser and registered claimed HTTPS/app redirect or loopback where applicable; no embedded credential collection. BFF and API each validate their own security context.

```mermaid
flowchart LR
 B[Browser] -->|Secure cookie + CSRF proof| F[BFF]
 F <-->|OIDC / token acquisition| I[Identity provider]
 F --> T[(Protected server token cache)]
 F -->|Audience-specific access token| A[Payments API]
 A --> M[(Current identity and entitlement mapping)]
 A --> L[(Ledger + receipt + audit)]
```

### 2.11 Financial security boundaries and regional recovery

User token is evidence for initiating a command, not a durable workflow credential. At acceptance persist actor, authenticated issuer/client context, approved intent and policy revision, never token bytes. Worker uses scoped workload identity and durable authorization/dispatch intent; before irreversible step verify current resource policy and exact workflow state as required. Maker-checker binds separate human actors and fresh proof to revision; risk and fraud results bound to exact instruction; external provider callbacks authenticated, deduplicated and matched to original reference. Unknown settlement keeps obligation pending. Access token expiry during durable job does not itself cancel a committed instruction. Revocation policy must define effect on pending operations separately from committed obligations. Redis advisory state and replica caches do not establish fresh entitlement. During failover verify identity mappings, entitlement revisions, key ring, pending approvals, ledger history and independent ownership fence; do not promote because token validation or API health succeeds. Preserve business operation IDs across regions; never replay missing history without independent evidence.

## 03 — Capability comparison matrices

| Flow | Client type | User involved | Typical usage | Decision |
|---|---|---|---|---|
| Authorization code + S256 | Public/confidential | Yes | Browser, native, BFF | Default interactive |
| Client credentials | Confidential | No | Worker, daemon | Least privilege app role |
| Device authorization | Usually public | Yes | Input-constrained terminal | Restricted, risk assessed |
| OBO | Confidential API | Yes, original assertion | Delegated downstream API | Audience-specific exchange |
| Refresh | Authorized client | Prior grant | Token renewal | Supported SDK/cache |
| Implicit | Legacy public | Yes | Legacy SPA | Migrate away |
| Password grant | Legacy | Yes | Credential collection | Do not use |

| Protection | Addresses | Does not establish |
|---|---|---|
| TLS | Transport confidentiality/integrity | Correct token audience or resource permission |
| PKCE | Code redemption binding | User intent for payment |
| State | Response correlation | Signature integrity |
| Nonce | ID token binding | API token permission |
| PAR | Authorization request integrity/exposure | API proof of possession |
| JAR | Signed request object | External financial finality |
| DPoP | Application key/token binding | Body integrity or user approval |
| mTLS bound token | Certificate/token binding | Human maker-checker |
| FAPI 2.0 | Integrated high-security protocol profile | Full financial domain controls |

| Technology | Responsibility | Selection constraints |
|---|---|---|
| Microsoft Entra ID | Identity and token issuance | Directory/app registration, licensing and supported features |
| MSAL.NET | Acquisition, account and token cache | Not RS validation |
| Microsoft.Identity.Web | ASP.NET Entra integration | Configure distinct policies and downstream consent |
| JwtBearer | API validation | Provider-specific contract, no custom parsing |
| OpenIdConnect + Cookies | Web sign-in and session | CSRF, secure key ring and server cache |
| Azure.Identity | Workload token acquisition | Scoped roles, explicit credential source |
| EF Core | Mapping and read model | Not token validator |
| SQL Server | Authoritative resource guard | Restricted caller, atomic business effects |
| Redis | Protected cache/tickets | No financial authority; bounded failure policy |
| YARP | Gateway routing | Not sole token/resource enforcement |

| Token design | Latency | Revocation | Main tradeoff |
|---|---|---|---|
| Locally validated JWT | Local signature cost | Expiry plus explicit controls | Metadata/key rotation and stale claims |
| Opaque with introspection | Network dependency | Provider-dependent freshness | Cache vs revocation delay |
| Sender-constrained | Extra signature or mTLS | Same lifecycle plus key binding | Key lifecycle and interoperability |
| BFF opaque session | Session lookup | Server-side control | Shared protected storage availability |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 S[Choose API access architecture] --> U{Human delegated access?}
 U -->|No| W[Managed identity / workload federation / confidential client credentials]
 U -->|Yes| B{Browser application?}
 B -->|Yes| F[BFF code + PKCE, protected cookie]
 B -->|No| N[Native system browser code + PKCE]
 N --> D{Input constrained?}
 D -->|Yes| E[Evaluate restricted device flow]
 D -->|No| R[Audience-specific access token]
 F --> R
 E --> R
 W --> R
 R --> H{High-value security profile required?}
 H -->|Yes| P[Select supported FAPI / sender constraint / PAR capabilities]
 H -->|No| V[Apply RFC 9700 and issuer contract]
 P --> A[Resource-level policy + authoritative guards]
 V --> A
```

Selection sequence: inventory actors and API resources; determine delegated vs app-only; identify trust domain and issuer; choose client type; choose flow and token audience; define consent and scope/role matrix; choose key and session lifecycle; assess FAPI or ecosystem policy; bind sensitive business effects to current authorization; test denial, rotation, outage and recovery. Reject any proposal that relies on universal tokens, custom password collection, identity-only authorization or forwarding bearer tokens across audiences. Use centralized identity governance but service-local enforcement. A gateway can reject invalid traffic early, not grant final financial authority.

| Decision question | Required evidence |
|---|---|
| Can the client protect credentials? | Deployment and key custody model |
| Is delegation necessary? | Business action and audit actor requirements |
| Must revocation be immediate? | Serialization point and authoritative current check |
| Is cross-region availability needed? | Residency, identity history, recovery RPO/RTO |
| Is a sender-constrained profile mandated? | Provider and RS interoperability and conformance report |
| Can token acquisition fail independently? | Bounded timeout, safe retry and reauthentication policy |

## 05 — Practical implementation examples and integrated laboratories

Core track A–D: separate API audience, explicit v2 issuer/client policy, SQL membership and scoped maker-checker transaction. Extensions E–M illustrate BFF, OBO, workloads, proof profiles, session caching, assurance, resilience and tests. Assemble projects independently, do not paste multiple Program.cs snippets into one project. SQL schema adapted from Guide 03; do not deploy into earlier lab databases. All IDs synthetic except dedicated test registration IDs supplied via configuration. Code is teaching implementation, not executed or certified; no actual token issuer is implemented.

### Lab A — Provision identity and projects

Create dedicated single-directory Entra test registrations: `Bank.Payments.Api` exposes delegated `Payments.Read`, `Payments.Create`, `Payments.Approve` and application role `Settlement.Read` (allowed member type Applications); require assignment for app-only roles as appropriate. Request v2 access tokens on resource registration. `Bank.Web.Bff` confidential web client registered with exact HTTPS callback `/signin-oidc` and logout callback, granted only requested scopes. `Bank.Test.Native` public client with approved platform redirect, delegated consent, no secret. `Bank.Worker` separate confidential client or managed identity, assign only Settlement.Read. Separate downstream `Bank.Risk.Api` audience and delegated `Risk.Read` for OBO. Configure optional `idtyp` claim for application token classification. Use explicit admin consent only when required. Register test users maker/checker; internal IDs below are different from actual Entra object IDs. Store configuration in approved secure system, use development secret storage only for disposable local test credentials. Set actual API audience GUID, not Graph audience or web client ID. Use TLS trust, do not disable validation.

```bash
dotnet new web -n Bank.Payments.Api -f net10.0
cd Bank.Payments.Api
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Data.SqlClient
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.0.*'
dotnet restore --use-lock-file
dotnet dev-certs https --trust
```

Bootstrap versions must be resolved, reviewed and locked; use `dotnet restore --locked-mode` in CI. Separate clients use Microsoft.Identity.Client, Microsoft.Identity.Web, Azure.Identity and OpenIdConnect packages as applicable, versions compatible with .NET 10. Inspect package provenance, vulnerabilities and support lifecycle. Environment variables `Auth__Directory`, `Auth__Audience`, `Auth__InteractiveClients__0`, `Auth__InteractiveClients__1`, `Auth__WorkerClient`, `ConnectionStrings__Bank`. Configure secure SQL login/user with procedure role only. Test on localhost HTTPS; never paste tokens into online decoders or shared terminal history.

### Lab B — Authoritative SQL maker-checker and mapped identity

The following SQL base is adapted from Guide 03. It protects internal transfers, not external rail settlement. The original actor-ID procedures are inner procedures; add mapping wrappers and remove direct runtime grants below before assigning runtime role. Only trusted test DBA seeds mapping and controls fault injection. Fixture mappings are immutable; production mapping changes require a governed freeze/drain or in-transaction lookup. Entitlement changes follow member lock order. A compromised application identity can impersonate a mapped subject in these procedures; stronger threat models need independently verifiable transaction proof and distinct workload boundaries (Guide 02). Fixed SGD minor units, no overdraft, two test business tenants.

```sql
CREATE DATABASE OAuthDecisionLab;
GO
ALTER DATABASE OAuthDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE OAuthDecisionLab;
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

The procedures above own their transaction and reject ambient transactions. Consequently mapping wrappers must not simply open a transaction around them. For this teaching lab the mapping is immutable for the lifetime of the fixture; disable membership to revoke access. Mapping changes in production require migration with a freeze, draining in-flight calls, authoritative identity mapping and evidence, or move mapping lookup into the same transaction as the inner procedure. Never reassign an external identity to a different actor in place. The wrappers below resolve existing mappings and inner procedures recheck current membership. Do not assign payment_api to the DBA.

```sql
USE OAuthDecisionLab;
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

Do not grant RevokeMember to runtime. Production administrative mutations must record operator, reason, policy revision and time atomically; see Guide 03. Mapping lookup above does not recheck mapping inside financial transaction; immutable fixtures avoid reassignment race, but production must resolve in transaction. The inner procedure validates current member, source scope, amount and policy freeze, locks source/destination in ascending ID order, debits/credits, writes exact two postings and success audit/outbox atomically. Replay by same currently authorized checker returns existing posted state; changed instruction returns conflict. A later revocation does not erase earlier posted outcome. Deadlocks can occur because create and approve have different resource order; recover with bounded same-identity retry. Fault switch is inner procedure DBA-only; remove before production. This lab does not integrate Guide 02 single-use proof into posting yet; required before a high-assurance financial release. Do not treat scope alone as transaction consent.

### Lab C — API token validation and distinct policies

The API accepts only v2 tokens from the configured directory. For the delegated policy, `azp` is required and must match a registered interactive client, and exact scope must match. For workload policy, require idtyp=app, no scp, exact workload app ID and Settlement.Read role. If your provider doesn't issue these claims, change contract with verified evidence, not by weakening checks. Use separate resource registration for settlement write API in production. A client ID allowlist is authorization narrowing, not proof of public-client secret possession. No tokens are stored or logged. No public token creation endpoint.

```csharp
using System.Data;
using System.Security.Claims;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;

var b = WebApplication.CreateBuilder(args);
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
app.Use(async (ctx,next)=>{ctx.Response.Headers.CacheControl="no-store";await next();});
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
public record CreateDto(int SourceId,int DestinationId,long AmountMinor);
public record ApproveDto(string Version);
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

The route tenant is a requested resource, not an identity assertion; every procedure resolves directory/object/tenant membership before operation. Read returns only authorized payment fields. Avoid exposing maker ID to retail users if not needed. Use uniform resource error behavior where object enumeration is a concern. Global concurrency limit is per process, not fleet quota; add edge admission and separate reserved settlement capacity. Authentication metadata acquisition, SQL connection open and command timeout are separate; configure overall deadline and safe diagnostics. The SQL catch classifies unknown conservatively, not all failures transient; production distinguishes known permanent errors and monitors failure rates. App-only capability endpoint has no money-moving effect. No assumption that an app-only token automatically contains `oid` equal to client ID; if mapping workloads, verify service principal object separately. Scope and role array representation must be integration-tested. Current approval route deliberately omits step-up proof (Guide 02) and is only an internal teaching transfer. Deployment gate requires integrating proof consumption atomically with posting. Do not expose externally.

### Lab D — EF Core identity mapping and read-side policy

Use separate constrained read principal; do not grant direct table reads to payment_api. EF filters improve defense in depth but do not substitute SQL authorization. Mapping entity reflects immutable fixture; scope is derived from trusted token + requested tenant after database validation. In this example query only an approved projection. Add RLS or database-specific principal for stronger isolation. Do not use context pooling with mutable tenant state without verified reset.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed record RequestIdentity(int TenantId, Guid DirectoryId, Guid ObjectId);
public sealed class IdentityRow {
 public Guid DirectoryId{get;set;}
 public Guid ObjectId{get;set;}
 public int TenantId{get;set;}
 public Guid ActorId{get;set;}
}
public sealed class IdentityReadDb(DbContextOptions<IdentityReadDb> options,RequestIdentity identity):DbContext(options){
 public DbSet<IdentityRow> Identities=>Set<IdentityRow>();
 protected override void OnModelCreating(ModelBuilder m){
  var e=m.Entity<IdentityRow>();e.ToTable("ExternalIdentity","dbo");
  e.HasKey(x=>new{x.DirectoryId,x.ObjectId,x.TenantId});
  e.HasQueryFilter("Tenant",x=>x.TenantId==identity.TenantId);
  e.HasQueryFilter("Principal",x=>x.DirectoryId==identity.DirectoryId&&x.ObjectId==identity.ObjectId);
 }
}
```

Register RequestIdentity from validated token in a scoped factory after authorization; never from request headers. `SingleOrDefaultAsync` yields no mapping -> deny. Do not cache positive membership for final approval. Named filters can be disabled; architecture tests disallow bypass in business assemblies. Use separate read DTO and current entitlement. For production maintain mapping/entitlement mutation protocol in same authoritative transaction. Guide 03 contains SQL RLS exercise; replicate with different database principals and verify tenant isolation even when EF filters disabled in authorized negative tests.

### Lab E — Confidential BFF with OpenID Connect, cookies and antiforgery

Separate ASP.NET Core web project, not the API from Lab C. Register confidential client, exact callback and a distinct API audience. This sign-in skeleton intentionally does not persist access/refresh tokens in cookies (`SaveTokens=false`); downstream token acquisition is a separate Microsoft.Identity.Web integration below. Configure server-side ticket store before exposing business routes. Use approved secrets/certificate from configuration, not source. The example uses client secret for local provider interoperability; prefer certificate or supported federation in production. Use HTTPS only.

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

Use same-origin UI and no permissive CORS. Sensitive responses no-store; configure CSP, frame-ancestors, HSTS in production, trusted forwarded headers only from enumerated ingress proxies, and correct external scheme/host. Local logout does not revoke all provider tokens or copies of self-contained cookies. To guarantee local revocation use server-side tickets and current session authority. Do not expose arbitrary return URLs. Validate antiforgery on every unsafe BFF endpoint; GET is read-only. Configure server-side absolute expiry across renewal; framework transient nonce/correlation cookies must retain provider-compatible settings. This code is a sign-in baseline, not a finished BFF proxy or session revocation service. For downstream calls use supported acquisition/cache integration (Lab F), fixed destinations, allowlisted DTOs and explicit resource scope; never relay browser-provided Authorization header as trusted BFF identity.

### Lab F — MSAL.NET and Microsoft.Identity.Web token acquisition

Use a separate authorized native client registered as public client, with system browser redirect matching provider registration. Install Microsoft.Identity.Client; interactive login prompts are handled by provider, not by application password collection. Do not print token values. This console experiment uses the access token only for a permitted test API read. Production cache persistence uses OS-protected storage and account selection; in-memory cache is deliberately ephemeral.

```csharp
using Microsoft.Identity.Client;
using System.Net.Http.Headers;
var directory=Guid.Parse(Environment.GetEnvironmentVariable("BANK_DIRECTORY")!);
var client=Environment.GetEnvironmentVariable("BANK_NATIVE_CLIENT")!;
var api=Environment.GetEnvironmentVariable("BANK_API_ID")!;
var pca=PublicClientApplicationBuilder.Create(client)
 .WithAuthority($"https://login.microsoftonline.com/{directory:D}")
 .WithRedirectUri("http://localhost").Build();
string[] scopes=[$"api://{api}/Payments.Read"];
using var cts=new CancellationTokenSource(TimeSpan.FromMinutes(3));
var accounts=(await pca.GetAccountsAsync()).ToArray();
AuthenticationResult result;
try{
 if(accounts.Length!=1) throw new MsalUiRequiredException("account_selection","Select a user");
 result=await pca.AcquireTokenSilent(scopes,accounts[0]).ExecuteAsync(cts.Token);
}catch(MsalUiRequiredException){
 result=await pca.AcquireTokenInteractive(scopes).WithPrompt(Prompt.SelectAccount).ExecuteAsync(cts.Token);
}
using var http=new HttpClient{BaseAddress=new Uri("https://localhost:7043/"),Timeout=TimeSpan.FromSeconds(5)};
using var req=new HttpRequestMessage(HttpMethod.Get,"tenants/1/payments/aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa");
req.Headers.Authorization=new AuthenticationHeaderValue("Bearer",result.AccessToken);
using var response=await http.SendAsync(req,cts.Token);
Console.WriteLine((int)response.StatusCode); // no token or customer payload
```

Interactive authorization code flow and PKCE are managed by MSAL. Set actual HTTPS API launch port; use registered scope URI. Device code alternative is only for approved device scenario: `AcquireTokenWithDeviceCode(scopes, callback).ExecuteAsync(ct)`; display provider message to the local user only, never log user/device code in centralized telemetry. Do not implement password grant. Test silent acquisition after login, multiple accounts, interaction required and cancellation. For OBO use supported Microsoft.Identity.Web rather than manually forwarding inbound token; example separate API project registration (configure AzureAd instance, tenant, API client ID and confidential client credential using approved store):

```csharp
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.Identity.Web;
var b=WebApplication.CreateBuilder(args);
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
 .AddMicrosoftIdentityWebApi(b.Configuration.GetSection("AzureAd"))
 .EnableTokenAcquisitionToCallDownstreamApi()
 .AddDistributedTokenCaches();
b.Services.AddStackExchangeRedisCache(o=>{
 o.Configuration=b.Configuration.GetConnectionString("ProtectedTokenCache");
 o.InstanceName="bank-risk-obo:v1:";
});
b.Services.AddAuthorization();
// Register an HttpClient with a fixed downstream URI and bounded timeout.
```

This is registration only, not a replacement for Lab C's policies. Implement equivalent exact issuer/audience, client and scope policies, explicitly request `Risk.Read` for approved risk resource. Use `ITokenAcquisition.GetAccessTokenForUserAsync` with the validated principal, fixed scopes and appropriate tenant; send the returned token to risk API only. If downstream requires interaction (e.g., Conditional Access), return provider-supported claims challenge to original client via controlled WWW-Authenticate response; never forward arbitrary upstream headers or claims JSON into logs. Follow Microsoft.Identity.Web `ReplyForbiddenWithWwwAuthenticateHeader` guidance and test client-side claims challenge handling. The risk API must validate its own audience and resource policy. OBO token cache encryption, account/tenant partitioning, bounded L1, eviction, cross-node concurrency and credential provisioning are deployment requirements, not completed by AddDistributedTokenCaches alone. Use `AddMicrosoftIdentityWebApp(...).EnableTokenAcquisitionToCallDownstreamApi(...)` for confidential web client instead of merging both authentication configurations into one scheme. Maintain protected cache and ticket lifecycle separately.

### Lab G — Workload authentication and least-privilege clients

Use Azure.Identity package for a managed identity assigned the target app role; user-assigned identity client ID is configuration. For cloud development use a separate explicit development credential; no static key in code. This example calls only nonfinancial capability endpoint. Managed identity is not supported by arbitrary issuers; confirm resource token issuance configuration. Scope is the API application URI plus `/.default`.

```csharp
using Azure.Core;
using Azure.Identity;
using System.Net.Http.Headers;
public sealed class CapabilityProbe(TokenCredential credential,HttpClient http,string scope){
 public async Task<int> Get(CancellationToken ct){
  var token=await credential.GetTokenAsync(new TokenRequestContext([scope]),ct);
  using var request=new HttpRequestMessage(HttpMethod.Get,"worker/capability");
  request.Headers.Authorization=new AuthenticationHeaderValue("Bearer",token.Token);
  using var result=await http.SendAsync(request,ct);
  return (int)result.StatusCode;
 }
}
// Production Azure workload: register a singleton ManagedIdentityCredential
// and a named HttpClient with fixed HTTPS base address and bounded timeout.
```

For federated Kubernetes workload configure approved issuer/subject/audience, projected service-account token with restricted filesystem access and `WorkloadIdentityCredential`; never persist projected tokens in SQL or logs. For confidential MSAL client use approved certificate `ConfidentialClientApplicationBuilder.WithCertificate(...)`, tenant-specific authority and `AcquireTokenForClient([resource+"/.default"])`. Certificate acquisition and private key access depend on platform and approved key custody. Test wrong workload, unassigned role, wrong resource and disabled service principal. API workload token must not satisfy any user approval policy. For SQL Azure managed authentication use appropriate SqlClient managed identity configuration and explicit database principal grants; do not grant runtime account db_owner. For Service Bus assign narrowly scoped sender/receiver role, not namespace owner; use distinct identity for deployment administration. Kafka authentication depends on broker mechanism and issuer support, not automatically Entra JWT. Keep Redis and Key Vault identities separate. Document token acquisition time, cache hit behavior and failure modes.

### Lab H — Sender constraint, PAR and FAPI verification workshop

Use a dedicated provider that explicitly supports the selected standards, approved SDK and official conformance harness. No homemade proof generator or production identity provider. Define a test manifest of provider discovery claims, PAR endpoint, supported algorithms, client authentication, token binding and resource verification. Run successful authorization code+PKCE+PAR sequence; inspect only redacted metadata and validation outcomes. Verify that unsupported PAR fails if configured Require rather than silently downgrades. Confirm request URI is client-bound and expires. For JAR verify provider rejects altered request object, incorrect audience and expired request object. For DPoP verify mismatched method/URI, token hash, key binding and nonce are rejected, same proof replay follows profile, and legitimate retry uses newly generated proof. For mTLS verify token bound to certificate A does not authorize certificate B. Test trusted gateway certificate forwarding and deny untrusted headers. Record each result without capturing token material. These are authorized negative tests of your own test system, not instructions for manipulating third-party sessions. FAPI conformance requires the entire normative profile and interoperability tests; this guide's Entra bearer sample is intentionally not FAPI-compliant by default.

### Lab I — Protected Redis session and refresh coordination design

Use `ITicketStore` with opaque session identifier, protect serialized ticket via IDataProtector, absolute TTL, distinct application namespace and current session epoch in authority. Implement the store against an approved package or reviewed internal adapter; the following Lua illustrates compare-and-delete for advisory refresh ownership only. Do not use a Redis lock as financial authority or guarantee provider rotation correctness. Use MSAL/provider cache integration instead of implementing refresh token rotation yourself.

```lua
-- KEYS[1] is refresh coordination key; ARGV[1] is unique owner token.
if redis.call('GET', KEYS[1]) == ARGV[1] then
  return redis.call('DEL', KEYS[1])
end
return 0
```

Acquire with SET NX PX via StackExchange.Redis `StringSetAsync(key, owner, expiry, When.NotExists)`; bounded duration, release via above script. If ownership expires while refresh in progress, overlap is possible. Redis replication/failover can lose lock; provider family state remains authoritative. Use per-user/client/resource cache keys with privacy-preserving identifiers, restrict ACLs, use TLS, encrypt stored token/ticket data and never log values. If token cache unavailable, protected financial action fails closed or reauthenticates under bounded capacity; never accept arbitrary identity claims. Data Protection key ring must be durable across nodes and encrypted at rest; avoid using evictable Redis as only key store. Key rotation retains previous decrypt keys for approved ticket lifetime unless compromised; key compromise demands incident invalidation. Test app restart, Redis outage, stale session resurrection, rotation race, and logout on node A then session attempt on B. Full ITicketStore and encrypted cache adapter are extension tasks, not included in core API.

### Lab J — Transaction-bound assurance and financial settlement integration

Revisit Guide 02 single-use ApprovalProof and Guide 14 workflow. High-risk approval requires provider-specific step-up (e.g., Entra authentication context), validated actor, actual display of immutable source/destination/amount, consent bound to exact revision, and short-lived evidence. Challenge request from trusted resource policy, not client claim. Approval proof issuance must be restricted to independently trusted assurance service, with verified authentication evidence, not merely fresh token issue time. Bind proof to business tenant, internal actor, payment identity, version, current security epoch and expiry; generate random identifier and consume once. In production merge proof validation/consumption into `ApprovePayment` before debit, in same transaction as membership, checker scope, amount, funds, postings and audit; include proof ID in successful receipt and exact retry comparison. Do not commit proof in a separate database and assume atomic posting. Existing approval must be replayable only under authorized status policy. Use current resource version from primary and revoke stale proof on membership changes. Record policy version and authentication assurance reference without storing access/refresh token.

```mermaid
sequenceDiagram
 participant H as Checker
 participant B as BFF
 participant I as Identity provider
 participant P as Assurance service
 participant S as SQL authority
 H->>B: Review immutable instruction
 B->>I: Approved step-up challenge
 I-->>B: Validated authentication evidence
 H->>B: Confirm exact instruction
 B->>P: Verified evidence and revision
 P->>S: Issue short-lived bound proof
 H->>B: Approve with proof reference
 B->>S: Current entitlement + proof + financial transaction
 S->>S: Consume proof and commit effects atomically
 S-->>B: Durable receipt
```

This diagram is target integration, not implemented proof issuer. For external settlement use reservation then durable dispatch, provider idempotency reference, independently authenticated callbacks, verified final outcomes and capture/release state machine. Do not pass a user refresh token to worker. Job carries durable intent, actor and policy metadata; worker uses its own narrow identity and validates authority. A network timeout is unknown; verify original reference and hold funds until definitive outcome. Reconciliation compares independent instruction, postings and provider evidence. Risk decisions must match exact instruction revision; token scope cannot substitute risk approval.

### Lab K — Concurrency, fault injection and reconciliation

Seed two actual test user mappings via DBA after Lab B; acquire real tokens only via approved client. Create stable GUID payment with source 1 destination 2 and 12500 minor units, read version as base64, approve using checker token and same version. Maker self-approval denied; checker limit 50000. Same checker repeated approval yields no new postings. Use test client request bodies with no actor or tenant authority fields; route tenant requested only. A different tenant without mapping is denied. No real customer accounts. Use two API processes against same SQL fixture. Tests below are DBA-only on disposable DB; no fault injection parameter exposed in API.

```sql
USE OAuthDecisionLab;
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

Run simultaneous duplicate approvals in two sessions, expect one posting pair. For revocation race hold member row lock in session A using transaction and update Active=0, issue approval from B, commit A; B waits then denies. Reverse order: already committed posting remains posted. Use fresh fixture per case; do not assume previous balance state. Simulate response loss by authorized test proxy dropping reply after verifying SQL commit; retry original identity, not new payment. Stop Redis, verify core API independent of Redis; stop identity metadata endpoint in controlled test provider, evaluate known-key cache policy and new-key denial; stop SQL, no approval based on cached entitlement. Restore dependencies gradually; capture bounded response and goodput. Token expiry in mid-request: define policy at validation and business commit; for high-risk fresh proof expiry guard at transaction. No token is accepted based on client-supplied decoded claims.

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

Expected zero discrepancy rows. Additionally compare independent expected accepted manifest to all payments and provider references; internal consistency alone cannot detect correlated loss of receipt and postings. For concurrent live checks use consistent snapshot/watermark; quiesced lab avoids mixed reads. Check duplicate approval audit counts and pending outbox age. Outbox relay not implemented in core; see Phase 03 Guide 06 for independently committed consumer and ack-loss drill.

### Lab L — Automated policy tests, architecture and benchmark

Extract pure scope/client rule into a library. Unit tests exercise exact matching, wrong audience handled by real middleware integration (not pure helper), and separate workload/user behavior. Never use unit tests alone to establish cryptographic validation. Test-only fake authentication handler must be confined to test host, never conditionally enabled in deployed API. Real JWT validation tests use an isolated approved test issuer and ephemeral generated signing material via a standard test fixture; production discovery remains configured. No custom token creation code supplied for real issuer identities.

```csharp
public static class ScopeRules{
 public static bool Contains(string? claim,string required)=>
  claim?.Split(' ',StringSplitOptions.RemoveEmptyEntries)
        .Contains(required,StringComparer.Ordinal)==true;
}
```

```csharp
using Xunit;
public class ScopeTests{
 [Theory]
 [InlineData("Payments.Read Payments.Approve",true)]
 [InlineData("Payments.Approve.All",false)]
 [InlineData("payments.approve",false)]
 [InlineData("",false)]
 [InlineData(null,false)]
 public void ScopeIsExact(string? claim,bool expected)=>
  Assert.Equal(expected,ScopeRules.Contains(claim,"Payments.Approve"));
}
```

Use WebApplicationFactory with dedicated test authority, mock only transport for dependency fault tests, real SQL provider through Testcontainers for concurrent payment invariants. Architecture test inspect endpoint metadata: every business endpoint has named policy; no `IAllowAnonymous` except explicitly documented health and OIDC framework callbacks; inspect dependencies to prevent domain referencing MSAL or HttpContext; ensure infrastructure token acquisition cannot enter ledger transaction; check runtime database role cannot invoke inner actor-ID procedures. Build a test fixture that configures actual isolated JwtBearer validation and verifies wrong issuer, audience, signature, expiry, algorithm, v1 profile, user/app-only confusion, scope substring and unapproved client. Validate 401 vs 403 and absence of financial effects. Scan repository and telemetry fixture for token leakage; do not retain credential samples. A complete WebApplicationFactory fixture is an exercise.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<PolicyBench>();
[MemoryDiagnoser]
public class PolicyBench{
 [Params("Payments.Read Payments.Approve","Payments.Read Payments.Approve.All")]
 public string Claim{get;set;}="";
 [Benchmark] public bool ExactScope()=>ScopeRules.Contains(Claim,"Payments.Approve");
}
```

This microbenchmark measures only scope parsing, not JWT crypto or endpoint throughput. Run Release on controlled hardware and record allocation, mean, variance, p95 endpoint separately. k6 open-loop read test with authorized test token injected from secure harness (never command history or output); token expiry bounded to test duration and no automatic token printing. Prefer pre-issued test tokens to avoid load testing identity provider unintentionally. Load-test token acquisition only with provider permission, budget and isolated tenant.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:50,timeUnit:'1s',duration:'30s',preAllocatedVUs:10,maxVUs:30}},thresholds:{http_req_duration:['p(95)<300'],checks:['rate>0.99']}};
export default function(){
 const r=http.get(`${__ENV.BANK_URL}/tenants/1/payments/${__ENV.PAYMENT_ID}`,{headers:{Authorization:`Bearer ${__ENV.TEST_ACCESS_TOKEN}`},redirects:0});
 check(r,{'authorized read':x=>x.status===200});
}
```

Never run with verbose HTTP debug logging. Validate URL allowlist outside script, use disposable token and clean environment after run. Track dropped iterations, achieved goodput, CPU, allocations, metadata fetches and SQL waits; thresholds are illustrative, not measured. Do not benchmark financial POSTs without immutable manifest, fresh account fixtures and reconciliation.

### Lab M — Security observability and regional recovery tabletop

Instrument token validation result categories (`invalid_signature`, `issuer`, `audience`, `expired`, `missing_scope`, `unapproved_client`, `membership_denied`, `metadata_unavailable`) as bounded enums, not raw exception text or token claims. Use ActivitySource and Meter, route template, outcome and dependency; do not attach bearer token, code, verifier, nonce, session ID or refresh token. Restrict audit access and retention separately from sampled telemetry. Audit successful financial operation with actor, tenant, business identity, policy version and evidence reference; log denied attempts safely with approved reason code. Simulate metadata outage, key rotation, token cache outage, loss of region and stale entitlement copy. Stop traffic, fence old owner independently, verify identity/entitlement history, protected key material and receipt/provider evidence, enable new epoch, ramp traffic, reconcile. API token validation can remain green while authoritative financial history is stale. Do not re-enable money movement merely because token signatures validate. Tabletop only; no actual cloud promotion included.

## 06 — Enterprise banking scenarios

| Scenario | Identity and OAuth contract | Business authority and recovery |
|---|---|---|
| Retail mobile payment | Native code+PKCE, approved passkey/MFA policy, API-specific token | Current account ownership, transaction confirmation, original request ID |
| Corporate treasury BFF | Confidential OIDC client, protected session, narrow delegated scopes | Portfolio checker entitlement, amount limit, independent approval |
| Partner integration | Confidential client with certificate/federation, separate resource audience | Partner-specific permission, stable payment identity, no human impersonation |
| AML/risk downstream | OBO token only if delegated user context necessary; workload otherwise | Version-bound result, mandatory risk gate, no approval on dependency failure |
| Batch settlement | Managed identity with narrow worker role | Durable dispatch intent, lease fence, provider idempotency and reconciliation |
| Fraud analytics | Workload access to approved derived data | No permission to mutate ledger; data minimization |
| Customer service | Delegated read scope plus resource permission | Field redaction, purpose-specific audit, no arbitrary tenant traversal |
| Emergency operator | PIM/JIT, phishing-resistant authentication, scoped time-bound role | No bypass of financial SoD; independent review |
| Credential compromise | Revoke sessions/grants, rotate keys, contain affected workloads | Verify accepted instructions, unknown outcomes, audit and reconcile |
| Regional failover | Re-establish trusted issuer, keys, client and entitlement history | Exclusive write ownership, higher epoch, verified receipts before writes |

Example: Corporate checker has `Payments.Approve` and a valid audience-specific access token, but only source account 1 with limit S$500. S$125 approval succeeds if all SQL guards pass; S$600 denied even though scope valid. If membership revoked while JWT unexpired, SQL transaction rejects after revocation serialization. If first approval committed and response lost, later 403 does not disprove commit; authorized reconciliation route must recover original result without disclosing to revoked actor. If risk check returns unknown, retain durable state; do not retry financial dispatch under new identity. Distinguish transport retry, token reacquisition, business replay and recovery. A worker acquiring a new token after expiry continues same authorized durable instruction, not a new payment. Before sensitive dispatch require current policy according to workflow contract.

## 07 — Performance, security and operations

### 7.1 Worked calculations (illustrative, not measured)

| # | Model | Example and result | Assumptions / interpretation |
|---|---|---|---|
| 1 | JWT CPU | 4,000 validations/s × 0.25 ms = 1 CPU-second/s | One core at saturation, not including app work |
| 2 | CPU headroom | 1 / 0.65 = 1.54 cores, round to 2 | Separate resource reservation |
| 3 | Signature cost regression | 0.25→0.5 ms doubles CPU to 2 cores | Same algorithm/workload mix |
| 4 | Metadata fan-out | 60 instances × 2 issuers = 120 potential fetches on cold start | Stagger startup and bound refresh |
| 5 | Introspection concurrency | 1,000/s × 0.020s = 20 in flight | Little's Law, stable load |
| 6 | Cache effect | 90% hit ⇒ 100 introspections/s, 2 in flight | Eligible token results only |
| 7 | Cache outage | 1,000/100 = 10× dependency demand | Admission prevents saturation |
| 8 | Revocation stale window | min(30s cache TTL, token remaining lifetime) | Plus propagation/clock uncertainties; not a strict SLA without proof |
| 9 | JWT lifetime exposure | 15 min + 30s skew = 930s from issue | Worst nominal validation period; issuer rules matter |
| 10 | Refresh rate | 120,000 sessions / 900s = 133.3/s | Evenly distributed expiry |
| 11 | Synchronized expiry | 120,000 / 30s = 4,000/s | 30× mean; jitter and single-flight |
| 12 | Token cache storage | 120,000 × 4 KiB = 468.75 MiB | Raw entries, excludes overhead |
| 13 | Replicated cache | 468.75 × 2 = 937.5 MiB | Two raw copies |
| 14 | Ticket storage | 80,000 × 2 KiB = 156.25 MiB | Excludes indexes/allocator |
| 15 | OBO cache cardinality | 20k users × 3 resources × 2 clients = 120k keys | Worst distinct combinations, not all active |
| 16 | OBO latency | 5ms validate + 100ms token miss + 30ms API = 135ms | Serial model, excludes queueing |
| 17 | Deadline | 800ms total − 150ms elapsed − 100ms safety = 550ms | Budget remaining for downstream work |
| 18 | Retry amplification | 3 attempts at two layers = 9 downstream attempts | Worst nested retries |
| 19 | DPoP replay state | 2k proofs/s × 120s = 240k identifiers | Window example, profile determines actual policy |
| 20 | DPoP state memory | 240k × 96B = 23.04 MB | Raw state estimate |
| 21 | TLS handshakes | 200 new connections/s × 3ms CPU = 0.6 cores | Measured input required; pooling reduces churn |
| 22 | Authorization occupancy | 800 writes/s × 30ms = 24 SQL permits | Stable mean, not p99 |
| 23 | Audit storage | 500 actions/s × 300B × 86400 = 12.96 GB/day | Decimal units, excludes indexes |
| 24 | Regional capacity | 2 regions × 8 nodes × 250/s; lose one ⇒ 2,000/s | Traffic must be legally and safely movable |
| 25 | Error budget | 10M eligible requests × 0.001 = 10k bad requests | 99.9% availability objective; no integrity allowance |
| 26 | Recovery exposure | 400 accepted/s × 12s lag = 4,800 identities | Potential missing history, not proven loss |
| 27 | Consent review workload | 600 grants × 4 min = 40 reviewer-hours | Risk tiering can reduce workload, not controls |
| 28 | Approval proof backlog | 80 proofs/s × 300s = 24k live proofs | Upper steady-state example before consumption |

Benchmark protocol: establish validated workload and provider permission; measure warm/cold discovery, known/unknown key behavior, signature CPU, cache hit/miss, OBO, SQL transaction, BFF session and antiforgery. Use same environment, randomized order, warmup and repeated runs, report p50/p95/p99, offered rate, achieved goodput, errors, allocations, CPU and dependency saturation. Separate test provider latency from local application. Never weaken verification to meet latency targets. Results table (fill from executed lab): version/hardware, traffic, p95, p99, CPU, allocations, cache hit, issuer fetch rate, SQL waits, integrity discrepancies. All currently TBD.

### 7.2 Telemetry and SLOs

| Indicator | Labels (bounded) | Alert intent |
|---|---|---|
| auth_validation_total | route class, outcome, provider class | Unexpected rejection increase |
| auth_metadata_refresh_total | configured issuer alias, result | Key refresh storm or outage |
| auth_token_acquire_duration | flow, outcome | Token endpoint latency |
| auth_session_lookup_total | outcome | Cache failure or unexpected misses |
| auth_claims_challenge_total | policy class | Step-up loop |
| financial_authz_total | decision, reason category | Unauthorized approval pattern |
| financial_unknown_age | workflow class | Missing provider evidence |
| reconciliation_discrepancy_count | cell, discrepancy class | Integrity incident, immediate response |

Define eligible availability requests explicitly; expected unauthenticated/denied requests separate from unexpected service errors. Example 99.9% 30-day objective, burn=bad fraction/0.001; 14.4× in both 1h and 5m is an example fast-burn page; 6× in 6h and 30m slower page. Alert on missing metrics independently. Integrity violation triggers incident regardless of remaining budget. PromQL example assumes explicit counters and bounded result values; adapt to exporter naming, use recording rules for absent denominator.

```promql
sum(rate(auth_validation_total{outcome="metadata_unavailable"}[5m]))
/
clamp_min(sum(rate(auth_validation_total[5m])), 0.001)
```

Avoid tenant/user IDs, token jti, claim contents or full URL in metric dimensions. Structured logs must redact Authorization, cookies, code, verifier, nonce, client assertion, DPoP proof, refresh token and sensitive query strings. Avoid PII in baggage. Durable audit requires protected retention, restricted access, independent evidence and reconciliation. Key rotation and session invalidation events should be audited without key material. Use safe synthetic probes: known valid token acquired securely, wrong-scope test and dependency health; readiness does not establish financial write authority.

### 7.3 Operational runbooks

| Incident | Contain | Diagnose | Recover / evidence |
|---|---|---|---|
| Signing key rollover | Bound metadata fetch, reject unknown unverified key | Compare trusted discovery and key ID transitions | Confirm new and allowed overlap keys, no cross-issuer acceptance |
| Signing key compromise | Follow issuer incident revocation, stop affected trust | Establish scope and impacted sessions | Rotate, invalidate, verify audit and financial history |
| Metadata outage | Preserve approved known-key cache only within policy | DNS/TLS/provider status | Restore with staggered refresh, deny beyond approved staleness |
| Token endpoint outage | Limit acquisition retries, avoid login storm | Rate, latency, 429/5xx, Retry-After | Reauthenticate or refresh gradually; don't bypass auth |
| Refresh concurrency | Stop competing refresh, preserve session state | Cache key partition and provider rotation behavior | Supported SDK recovery or interactive sign-in |
| BFF cookie loss | Deny session, keep business obligations | Data Protection key ring, cache eviction | Restore protected keys or reauthenticate |
| Revocation lag | Disable affected membership in authority | Token expiry, cache, CAE support | Verify post-revocation rejection, reconcile previous effects |
| Consent escalation | Suspend affected client/grant | Audit grant changes and client identity | Revoke, restore least privilege, review financial activity |
| Workload key exposure | Disable principal/credential, isolate deployment | Identify roles and accessed resources | Rotate, reassign narrow role, verify service audit |
| OBO claims loop | Stop unbounded retry | Downstream audience, tenant and challenge handling | Approved interactive recovery, no scope escalation |
| Redis token cache outage | Bound fallback, deny unsafe calls | ACL/TLS, memory, latency, replication | Restore protected storage, reauth as needed |
| Regional identity/history loss | Fence writer, suspend sensitive writes | Compare directory mapping and entitlement revision | Verify history, enable higher epoch, reconcile |
| Unknown financial outcome | Keep original identity, do not duplicate | Primary receipt and provider evidence | Authorized status lookup and durable review |

Every runbook needs owner, severity, timeline, independent audit evidence, stop condition and rollback/recovery plan. For high-value API integrations test provider contracts (issuer, token type, client authentication, PAR, sender constraint, claims challenge, revocation) during onboarding and major version updates. Legal/regulatory requirements vary by jurisdiction; use approved compliance assessment rather than treating FAPI or OAuth alone as legal compliance.

## 08 — Best practices and anti-patterns

| # | Anti-pattern | Required correction |
|---|---|---|
| 01 | Using ID token at API | Require access-token audience and scope |
| 02 | Accepting any tenant issuer | Explicit approved directory/issuer registry |
| 03 | Treating email as immutable identity | Issuer-scoped subject or verified tid+oid |
| 04 | Trusting directory tenant as business tenant | Explicit current mapping |
| 05 | Accepting scope substring | Ordinal exact scope token comparison |
| 06 | Treating app role as human checker | Separate workload and delegated policies |
| 07 | Public client embeds secret | Public client PKCE, no secret |
| 08 | Password grant for new app | Interactive code flow |
| 09 | Implicit grant for SPA | Code+PKCE and approved SDK/BFF |
| 10 | PKCE plain for new clients | S256 with library |
| 11 | Unvalidated state or nonce | Framework correlation and nonce validation |
| 12 | Wildcard callback URLs | Exact registered redirects |
| 13 | Open redirect after login | Local allowlisted destinations |
| 14 | Token-supplied JWKS URL | Configured trusted metadata |
| 15 | Trusting decoded claims | Signature and profile validation |
| 16 | Dynamic algorithm from JWT alone | Explicit allowed algorithm contract |
| 17 | Unbounded metadata refresh | Bounded shared refresh and backoff |
| 18 | Accepting tokens from wrong audience | Exact API audience |
| 19 | Forwarding inbound token to other API | OBO or appropriate workload token |
| 20 | Broad .default understood as universal grant | Static resource-specific role review |
| 21 | Consent used as business entitlement | Current resource policy |
| 22 | Refresh token in browser local storage | BFF protected server cache or supported client policy |
| 23 | Logging tokens or proofs | Redact all credential-bearing data |
| 24 | Using trace ID for payment ID | Durable business identity |
| 25 | Blind refresh retry | Provider-supported recovery |
| 26 | Assuming logout revokes JWT | Separate local/provider/entitlement revocation |
| 27 | iat treated as authentication freshness | Verified auth_time/assurance context |
| 28 | Using stale cached Permit for posting | Authoritative transaction guard |
| 29 | Redis lock treated as rotation guarantee | Provider family semantics and cache coordination |
| 30 | Trusting client-supplied tenant or actor | Validated claim and mapping |
| 31 | Step-up without transaction binding | Single-use revision-bound proof |
| 32 | Proof consumption separate from posting | Same local transaction |
| 33 | mTLS gateway header accepted from arbitrary client | Trusted forwarding or direct verification |
| 34 | DPoP treated as request body signature | Separate intent/message signing |
| 35 | Claiming FAPI compliance from PKCE alone | Normative conformance testing |
| 36 | Unrestricted token acquisition proxy | Fixed resource and scope allowlist |
| 37 | Long-lived static workload secrets | Managed identity/federation and rotation |
| 38 | Sharing workload across unrelated cells | Scoped workload identity |
| 39 | No CSRF on BFF logout or mutation | Antiforgery and same-origin policy |
| 40 | Self-contained cookie claimed instantly revocable | Server-side session and authority check |
| 41 | Unbounded retries on 429 | Retry-After, deadline and budget |
| 42 | New payment after lost response | Original receipt and provider reference |
| 43 | Promote region on token health only | Fence and reconcile history |
| 44 | Test authentication bypass in production | Isolated test host and build guard |
| 45 | Benchmark by disabling verification | Measure and provision secure implementation |
| 46 | Overbroad SQL runtime role | Procedure-only permissions |
| 47 | Storing tokens in durable workflow history | Store actor/intent/evidence references |
| 48 | Using sample code as compliance certification | Test actual deployment and obtain assurance |

## 09 — Testing and validation

All experiments require written authorization, disposable resources, synthetic data, bounded load and recovery plan. No attack against external providers or live users. Record actual evidence separately; all cases below are **proposed, not executed**. Verify no unexpected financial effects in every denied request. Use provider integration tests for real protocol claims, test middleware with isolated issuer, SQL real-provider tests for concurrency, and dedicated conformance suite for FAPI.

| ID | Test | Expected result |
|---|---|---|
| V01 | Authentication: Valid v2 delegated token | Accepted only for matching scope and audience |
| V02 | Authentication: Missing token | 401 |
| V03 | Authentication: Expired token | 401 outside configured skew |
| V04 | Authentication: Future not-before | 401 outside skew |
| V05 | Authentication: Wrong issuer | 401 |
| V06 | Authentication: Wrong audience | 401 |
| V07 | Authentication: Invalid signature | 401 |
| V08 | Authentication: Unsigned token | 401 |
| V09 | Authentication: Unsupported algorithm | 401 |
| V10 | Authentication: Unknown key after bounded refresh | 401 unless valid trusted rollover key obtained |
| V11 | Authentication: v1 token on v2 API | Rejected |
| V12 | Authentication: ID token on API | Rejected |
| V13 | Authentication: Token of another resource | Rejected |
| V14 | Authentication: Wrong directory | Rejected |
| V15 | Authentication: Unapproved client | 403 |
| V16 | Authentication: Malformed oversized credential | Bounded rejection |
| V17 | Authorization: Read-only scope on approve | 403 |
| V18 | Authorization: Scope substring | 403 |
| V19 | Authorization: Wrong case scope | 403 |
| V20 | Authorization: Missing scope | 403 |
| V21 | Authorization: App-only token on approve | 403 |
| V22 | Authorization: User token on worker probe | 403 |
| V23 | Authorization: Wrong workload role | 403 |
| V24 | Authorization: Unapproved workload client | 403 |
| V25 | Authorization: App-only token without idtyp contract | 403 |
| V26 | Authorization: Unmapped object | Denied |
| V27 | Authorization: Cross-tenant route | Denied |
| V28 | Authorization: Maker self-approval | Denied |
| V29 | Authorization: Out-of-scope checker | Denied |
| V30 | Authorization: Amount over limit | Denied |
| V31 | Authorization: Frozen policy | Denied |
| V32 | Authorization: Stale instruction version | Conflict |
| V33 | Protocol: Registered code+PKCE login | Success |
| V34 | Protocol: Incorrect verifier | Rejected by test AS |
| V35 | Protocol: Expired or reused code | Rejected |
| V36 | Protocol: State mismatch | Rejected |
| V37 | Protocol: Nonce mismatch | Rejected |
| V38 | Protocol: Unregistered redirect | Rejected |
| V39 | Protocol: Wrong AS response binding | Rejected |
| V40 | Protocol: PAR required but absent | No downgrade |
| V41 | Protocol: Expired PAR request URI | Rejected |
| V42 | Protocol: Invalid JAR signature | Rejected |
| V43 | Protocol: Device polling slow_down | Respects interval |
| V44 | Protocol: Device authorization denied | Stops polling |
| V45 | Protocol: OBO valid downstream token | Audience B only |
| V46 | Protocol: OBO wrong tenant | Denied or controlled interaction |
| V47 | Protocol: Downstream claims challenge | Controlled reauthentication |
| V48 | Protocol: Opaque introspection inactive | Denied |
| V49 | Session and lifecycle: Cookie missing antiforgery | Mutation denied |
| V50 | Session and lifecycle: Wrong antiforgery token | Denied |
| V51 | Session and lifecycle: Cross-site unsafe BFF request | Denied |
| V52 | Session and lifecycle: Local logout | Current session cleared |
| V53 | Session and lifecycle: Absolute expiration | Reauthentication |
| V54 | Session and lifecycle: Restart with approved shared keys | Session policy maintained |
| V55 | Session and lifecycle: Redis ticket loss | No bypass |
| V56 | Session and lifecycle: Concurrent refresh | Bounded supported recovery |
| V57 | Session and lifecycle: Refresh response lost | Reauthenticate or supported recovery |
| V58 | Session and lifecycle: Revoked membership with valid JWT | Financial commit denied |
| V59 | Session and lifecycle: Known-key metadata outage | Approved bounded cache policy |
| V60 | Session and lifecycle: New key rollover | Validated new trusted key |
| V61 | Session and lifecycle: Compromised key incident drill | Trust removed per incident policy |
| V62 | Session and lifecycle: Token log scan | No credential material |
| V63 | Sender constraint: Valid DPoP test profile | Accept |
| V64 | Sender constraint: Wrong method or URI | Deny |
| V65 | Sender constraint: Wrong ath or key binding | Deny |
| V66 | Sender constraint: Proof replay | Reject per profile |
| V67 | Sender constraint: Required nonce missing | Deny or challenge |
| V68 | Sender constraint: mTLS wrong certificate | Deny |
| V69 | Sender constraint: Untrusted forwarded certificate | Deny |
| V70 | Sender constraint: FAPI conformance suite | All required cases must pass before claim |
| V71 | Financial and chaos: Simultaneous duplicate approve | Exactly two postings once |
| V72 | Financial and chaos: Injected failure after debit | Complete rollback |
| V73 | Financial and chaos: Competing debits | No negative balance |
| V74 | Financial and chaos: Revocation wins lock race | No new effect |
| V75 | Financial and chaos: Approval wins lock race | Earlier commit remains |
| V76 | Financial and chaos: Lost HTTP response | Original receipt resolves |
| V77 | Financial and chaos: Redis unavailable | No cache-based permission bypass |
| V78 | Financial and chaos: SQL unavailable | No financial approval |
| V79 | Financial and chaos: Token acquisition outage | Bounded failure, no bypass |
| V80 | Financial and chaos: Old region replay | Fenced in target architecture |
| V81 | Financial and chaos: Missing recovered entitlement history | Promotion blocked |
| V82 | Financial and chaos: Independent reconciliation | No discrepancies |
| V83 | Financial and chaos: Expired approval proof extension | Denied |
| V84 | Financial and chaos: Proof replay extension | No duplicate posting |
| V85 | Financial and chaos: Runtime principal direct inner proc | Denied |
| V86 | Financial and chaos: Architecture no anonymous business routes | Pass |

Concurrency protocol: reset fixture per scenario; record transaction start/end, identity, expected outcome, observed state and exact signed postings. Never treat HTTP success alone as test pass. Fault injection abort if unexpected financial effect, exposure, resource saturation beyond approved ceiling or test traffic escapes isolated environment. Restore dependencies, verify no leaked secrets and reconcile all identities. Maintain test-to-invariant mapping: V01–V16 I01/I02/I07; V17–V32 I03/I04/I08/I09/I10; V33–V48 I06/I02; V49–V62 I05/I07/I09/I13; V63–V70 I01/I02; remaining cases I09–I14.

## 10 — Production readiness checklist

All unchecked: proposed gates, not certification. Assign control owner, evidence URI, date and exception expiry. Financial integrity and tenant isolation are hard gates.

### Standards and architecture

- [ ] Approved issuer and token profile inventory
- [ ] OAuth 2.1 draft status not represented as RFC
- [ ] RFC 9700 security requirements reviewed
- [ ] FAPI requirement and actual conformance scope documented
- [ ] Client types correctly classified
- [ ] No implicit/password grant for new applications
- [ ] Exact registered redirect URIs
- [ ] S256 PKCE supported
- [ ] State and nonce correlation verified
- [ ] Discovery trust allowlist and TLS validation
- [ ] Separate API and web client audiences
- [ ] No arbitrary metadata URL from token

### Identity and access

- [ ] Delegated vs workload policy separate
- [ ] Exact scope checks
- [ ] Explicit app roles and assignment
- [ ] Approved client allowlist
- [ ] Tenant/issuer/subject mapping verified
- [ ] Business tenant independently scoped
- [ ] Consent lifecycle and administrative approval
- [ ] Resource and field authorization verified
- [ ] Current entitlement serialization
- [ ] Maker-checker separation verified
- [ ] Transaction proof bound to immutable revision
- [ ] Approval amount and funds guard
- [ ] No token in durable workflow history

### Credentials and sessions

- [ ] Managed identities where supported
- [ ] Workload federation subject/issuer/audience restricted
- [ ] Private key custody and rotation verified
- [ ] No public client secret
- [ ] Token cache protected and scoped
- [ ] Refresh race policy verified
- [ ] Cookie Secure/HttpOnly/SameSite reviewed
- [ ] Server-side session revocation verified
- [ ] Absolute and idle lifetime policy
- [ ] Antiforgery on mutations
- [ ] Protected Data Protection key ring
- [ ] Logout and issuer revocation distinguished

### API and resilience

- [ ] YARP not sole authorization boundary
- [ ] Bounded metadata refresh
- [ ] Key rollover and compromise tested
- [ ] Opaque introspection contract if used
- [ ] OBO audience and tenant validated
- [ ] Claims challenge handling tested
- [ ] PAR/JAR capability confirmed if required
- [ ] DPoP/mTLS binding verified if required
- [ ] Retry owner and deadlines configured
- [ ] Bounded admission and origin fallback
- [ ] Redis outage behavior tested
- [ ] No sensitive caching at CDN

### Financial and recovery

- [ ] SQL runtime role restricted
- [ ] Mapping mutation atomic or governed freeze/drain
- [ ] Single-use proof atomic with posting
- [ ] Durable request identity and outbox
- [ ] Independent provider verification
- [ ] Unknown outcomes retained and reconciled
- [ ] Regional fencing verified
- [ ] Entitlement and ledger recovery history verified
- [ ] External settlement reconciliation tested

### Assurance and operations

- [ ] Negative JWT middleware tests executed
- [ ] Real-provider SQL concurrency tests executed
- [ ] Architecture tests executed
- [ ] Authorized conformance and security testing approved
- [ ] Telemetry redaction tested
- [ ] Audit retention and restricted access
- [ ] SLIs and incident runbooks owned
- [ ] Benchmark and capacity evidence measured
- [ ] Residual risk approved and expiry documented

## 11 — Architecture Decision Record — ADR-SEC-004

**Status:** Proposed. **Date:** 2026-12-11. **Owners:** Identity platform, payments, security architecture, SRE and financial control teams.

**Context:** Distributed banking cells require safe delegated and workload access across browser, mobile, partner and service boundaries. Token validity, current business entitlement and financial authority have different lifecycles. Prior ADR-SEC-001 threat modeling, SEC-002 identity and SEC-003 resource authorization establish mandatory controls.

**Decision:** Use supported OAuth/OIDC providers and libraries; authorization code with S256 PKCE for interactive access; confidential BFF for sensitive web apps; explicit issuer/audience/profile validation; narrow delegated scope and distinct app role policies; Entra identity mapping to internal actor/tenant; managed identity or federation for workloads; OBO only for necessary user delegation; protected server-side token and session state; current transactional authorization and revision-bound proof for sensitive effects. Use PAR and sender-constrained tokens when required and supported, with full FAPI conformance evidence before claiming compliance. Preserve original business identities across retry and regional recovery.

**Alternatives:** Implicit/password grant (reject for new development); broad shared token (reject cross-audience and privilege risks); bespoke issuer/validator (reject unnecessary cryptographic and lifecycle risk); all opaque introspection (consider when provider contract supports and latency/revocation needs justify); direct SPA (consider lower-risk use with supported SDK and threat assessment); all app-only downstream calls (reject where delegated accountability required); all OBO (reject unnecessary human delegation for durable jobs).

**Consequences:** Additional app registrations, consent governance, explicit policy and cache boundaries, key lifecycle and dependency availability controls. More integration testing and latency planning. Stronger audience isolation, reduced static secrets and clearer audit. No automatic guarantee of financial correctness, immediate revocation or compliance.

**Evidence and acceptance:** Require all Section 10 gates applicable to chosen profile, executed test evidence, independent reconciliation and risk approval. Revisit on issuer/profile changes, new trust domains, key compromise, major client/SDK changes, regulator requirements or incidents. Rollback must preserve accepted payments and identity history; do not relax token validation to restore availability.

**Reusable ADR template:** Context; constraints and threat model; options; chosen client/issuer/resource contracts; decision; risks; consequences; controls and tests; rollout/rollback; residual risk owner; review trigger.

## 12 — Official technical references

Selected current verification: RFC 9700, OAuth 2.1 draft status, FAPI 2.0 final, Microsoft OIDC middleware, Entra token validation and OBO documentation were consulted for this edition. Other links are reference reading; not individually verified during this authoring pass.

- [RFC 6749 — OAuth 2.0](https://www.rfc-editor.org/rfc/rfc6749)
- [RFC 6750 — Bearer token usage](https://www.rfc-editor.org/rfc/rfc6750)
- [RFC 9700 — OAuth security BCP](https://www.rfc-editor.org/rfc/rfc9700)
- [RFC 7636 — PKCE](https://www.rfc-editor.org/rfc/rfc7636)
- [RFC 8252 — Native apps](https://www.rfc-editor.org/rfc/rfc8252)
- [RFC 8628 — Device authorization](https://www.rfc-editor.org/rfc/rfc8628)
- [RFC 7009 — Token revocation](https://www.rfc-editor.org/rfc/rfc7009)
- [RFC 7662 — Token introspection](https://www.rfc-editor.org/rfc/rfc7662)
- [RFC 8693 — Token exchange](https://www.rfc-editor.org/rfc/rfc8693)
- [RFC 7519 — JWT](https://www.rfc-editor.org/rfc/rfc7519)
- [RFC 7515 — JWS](https://www.rfc-editor.org/rfc/rfc7515)
- [RFC 7516 — JWE](https://www.rfc-editor.org/rfc/rfc7516)
- [RFC 7517 — JWK](https://www.rfc-editor.org/rfc/rfc7517)
- [RFC 8725 — JWT security BCP](https://www.rfc-editor.org/rfc/rfc8725)
- [RFC 9068 — JWT access token profile](https://www.rfc-editor.org/rfc/rfc9068)
- [RFC 8414 — Authorization server metadata](https://www.rfc-editor.org/rfc/rfc8414)
- [RFC 8705 — Mutual TLS](https://www.rfc-editor.org/rfc/rfc8705)
- [RFC 9449 — DPoP](https://www.rfc-editor.org/rfc/rfc9449)
- [RFC 9126 — PAR](https://www.rfc-editor.org/rfc/rfc9126)
- [RFC 9101 — JAR](https://www.rfc-editor.org/rfc/rfc9101)
- [RFC 9207 — Authorization server issuer identification](https://www.rfc-editor.org/rfc/rfc9207)
- [RFC 8707 — Resource indicators](https://www.rfc-editor.org/rfc/rfc8707)
- [RFC 9396 — Rich authorization requests](https://www.rfc-editor.org/rfc/rfc9396)
- [RFC 9110 — HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 8446 — TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446)
- [RFC 10017 — OAuth browser-based applications](https://www.rfc-editor.org/rfc/rfc10017)
- [OAuth 2.1 draft status](https://datatracker.ietf.org/doc/draft-ietf-oauth-v2-1/)
- [OpenID Connect Core](https://openid.net/specs/openid-connect-core-1_0.html)
- [OIDC Discovery](https://openid.net/specs/openid-connect-discovery-1_0.html)
- [FAPI 2.0 Security Profile](https://openid.net/specs/fapi-security-profile-2_0-final.html)
- [OpenID Foundation conformance](https://openid.net/certification/)
- [OWASP OAuth cheat sheet](https://cheatsheetseries.owasp.org/cheatsheets/OAuth2_Cheat_Sheet.html)
- [OWASP session management](https://cheatsheetseries.owasp.org/cheatsheets/Session_Management_Cheat_Sheet.html)
- [OWASP CSRF prevention](https://cheatsheetseries.owasp.org/cheatsheets/Cross-Site_Request_Forgery_Prevention_Cheat_Sheet.html)
- [NIST digital identity](https://pages.nist.gov/800-63-4/)
- [Redis SET](https://redis.io/docs/latest/commands/set/)
- [Redis security](https://redis.io/docs/latest/operate/oss_and_stack/management/security/)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [k6](https://grafana.com/docs/k6/latest/)
- [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
- [SRE alerting on SLOs](https://sre.google/workbook/alerting-on-slos/)
- [Microsoft — Authentication flows](https://learn.microsoft.com/en-us/entra/identity-platform/authentication-flows-app-scenarios)
- [Microsoft — Access tokens](https://learn.microsoft.com/en-us/entra/identity-platform/access-tokens)
- [Microsoft — Access token claims](https://learn.microsoft.com/en-us/entra/identity-platform/access-token-claims-reference)
- [Microsoft — ID tokens](https://learn.microsoft.com/en-us/entra/identity-platform/id-tokens)
- [Microsoft — OIDC protocol](https://learn.microsoft.com/en-us/entra/identity-platform/v2-protocols-oidc)
- [Microsoft — Authorization code](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-auth-code-flow)
- [Microsoft — Client credentials](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-client-creds-grant-flow)
- [Microsoft — Device flow](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-device-code)
- [Microsoft — OBO](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-on-behalf-of-flow)
- [Microsoft — Refresh tokens](https://learn.microsoft.com/en-us/entra/identity-platform/refresh-tokens)
- [Microsoft — Scopes and permissions](https://learn.microsoft.com/en-us/entra/identity-platform/scopes-oidc)
- [Microsoft — App roles](https://learn.microsoft.com/en-us/entra/identity-platform/howto-add-app-roles-in-apps)
- [Microsoft — Claims challenges](https://learn.microsoft.com/en-us/entra/identity-platform/claims-challenge)
- [Microsoft — Signing key rollover](https://learn.microsoft.com/en-us/entra/identity-platform/signing-key-rollover)
- [Microsoft — MSAL OBO](https://learn.microsoft.com/en-us/entra/msal/dotnet/acquiring-tokens/web-apps-apis/on-behalf-of-flow)
- [Microsoft — API downstream configuration](https://learn.microsoft.com/en-us/entra/identity-platform/scenario-web-api-call-api-app-configuration)
- [Microsoft — Managed identities](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
- [Microsoft — Workload federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation)
- [Microsoft — Conditional Access](https://learn.microsoft.com/en-us/entra/identity/conditional-access/overview)
- [Microsoft — CAE](https://learn.microsoft.com/en-us/entra/identity/conditional-access/concept-continuous-access-evaluation)
- [Microsoft — OIDC web authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-oidc-web-authentication?view=aspnetcore-10.0)
- [Microsoft — JWT bearer](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
- [Microsoft — Cookie authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/cookie?view=aspnetcore-10.0)
- [Microsoft — Antiforgery](https://learn.microsoft.com/en-us/aspnet/core/security/anti-request-forgery?view=aspnetcore-10.0)
- [Microsoft — Data Protection](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/introduction?view=aspnetcore-10.0)
- [Microsoft — Resource authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
- [Microsoft — EF query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
- [Microsoft — HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
- [Microsoft — SQL row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security)
- [Microsoft — ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)

---

**Validation limits:** Markdown structural checks only. No .NET SDK, Docker, sqlcmd or configured test issuer available; code, SQL, Mermaid, provider conformance and benchmarks not executed. The primary API uses immutable fixture mappings and SQL current membership; production mapping migration, single-use proof integration, real BFF ticket/cache implementation, full OBO and claims challenge wiring, sender constraint and regional fencing remain extensions.

**Handbook progress:** Phase 04 guide 04/15; 56/128 authored guides. Next: Guide 05 — API & Web Application Security.
