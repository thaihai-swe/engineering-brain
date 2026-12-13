# Guide 14 — Security Testing & Assurance Decision Guide

**Phase 04 — Enterprise Security Engineering Handbook · Guide 14/15 · ADR-SEC-014**  
**Baseline:** 2026-12-13 | **Audience:** enterprise architects, developers, AppSec, SRE, QA, risk and audit teams  
**Reference stack:** C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server, Redis, Kubernetes and Azure.

> **Scope and safety:** All exercises use synthetic data, isolated environments and explicitly authorized assets. Never direct scanners, load generators, fault injection or adversarial exercises at third-party or production systems without separate written authorization, approved limits and a stop procedure. Examples are engineering starting points, not certification or proof of compliance. No live tests, compilation, deployment or benchmarks have been performed for this document.

## 01 — Core principles and mental models

### 1.1 Verification, validation and assurance

Verification asks whether implementation satisfies a specified security requirement. Validation asks whether that requirement and its implementation actually address the business threat in context. Assurance is the justified confidence obtained from a reasoned argument, independent evidence and explicit residual risk. A green pipeline is evidence of selected observations, not a proof that no vulnerability exists.

| Concept | Question | Evidence | Failure example |
|---|---|---|---|
| Verification | Is the specified control implemented correctly? | Repeatable assertion, configuration snapshot | JWT audience validation disabled |
| Validation | Does the control address the actual threat? | End-to-end abuse-case test | Valid token can approve someone else's payment |
| Assurance | Is confidence sufficient for this release and scope? | Traceable evidence, review, exceptions | Tests ran against a different image |
| Assessment | What weaknesses exist and how material are they? | Findings with affected assets and impact | Scanner lists vulnerable but unreachable library |
| Independent challenge | Can another team reproduce and dispute the claim? | Separate review, reconciliation, retest | Developer signs off own high-risk bypass |

Security testing must examine both permitted and prohibited behavior, state changes, information disclosure, concurrency, degradation and recovery. A 403 alone is insufficient: verify no committed side effect, cache entry, outbox message or unauthorized disclosure occurred. For high-risk financial workflows verify the **business invariant**, not merely the endpoint status.

### 1.2 Assurance case and threat traceability

Use a claim–argument–evidence structure. Record assumptions, scope, threat model version, asset inventory, test environment, build digest, evidence hash, reviewer, expiry and exceptions. Confidence decays when dependencies, configuration, identity policies or business rules change. A claim without a test oracle is not verifiable; evidence without artifact identity is not attributable.

```mermaid
flowchart TD
 A[Business asset and loss scenario] --> B[Threat and trust boundary]
 B --> C[Control and security requirement]
 C --> D[Positive and negative test oracles]
 D --> E[Evidence tied to artifact digest]
 E --> F[Independent review]
 F --> G{Residual risk acceptable?}
 G -->|No| H[Remediate and retest]
 H --> D
 G -->|Yes| I[Time bounded release decision]
 I --> J[Production monitoring and reassessment]
 J --> B
```

Example top claim: a payment cannot be posted without an authorized independent checker. Subclaims: authenticated identities are immutable and unique; permission and tenant are checked against authoritative state; maker and checker differ; approval applies to exact payment version; posting is atomic and idempotent; audit is reliable; independent reconciliation detects inconsistent state. Each subclaim needs both direct evidence and challenge of assumptions. An IdP compromise or malicious collusion remains residual risk; dual approval alone cannot eliminate either.

### 1.3 Risk-based test selection

Prioritize loss magnitude, exposure, exploitability, privilege, transaction irreversibility, regulatory obligations, changes and uncertainty. Use ordinal scores as triage aids, not probabilities. Mandatory invariants override numerical scoring. For example score impact 1–5, exposure 1–5 and control uncertainty 1–5; sum gives 3–15. Scores >=12 require independent review and integration tests; any cross-tenant disclosure or unauthorized financial posting blocks release irrespective of score. Calibrate against local risk taxonomy and keep scoring reasons.

| Layer | Typical oracle | Frequency |
|---|---|---|
| Unit/domain | Pure invariants, policy outcomes | Every commit |
| Component | Parser boundaries, crypto behavior | Every commit |
| Integration | Real DB transaction, cache, policy wiring | Every PR |
| Contract | Token validation, service identity, schema | Every PR and provider change |
| System | Network, ingress, cross-tenant flows | Candidate build |
| Independent assessment | Unmodeled trust-boundary failures | Risk-triggered and periodic |
| Operational exercise | Detect, contain, recover, reconcile | Scheduled and after material change |

### 1.4 Financial security invariants

* Amounts use exact decimal or checked minor-unit integers, currency-specific precision and explicit rounding rules. Never use floating point for ledger balances.
* Each posted journal balances per currency; FX legs require explicit accounts and rates rather than summing unlike currencies.
* No unauthorized debit, duplicate economic effect or negative balance where prohibited. Authorization and posting preconditions must be checked atomically or under a concurrency-safe protocol.
* Maker/checker must be distinct authoritative principals, not merely different usernames or role strings; delegation, service accounts and self-approval are explicitly governed.
* Changes to amount, destination or currency invalidate approval. Idempotency is bound to tenant, operation and request fingerprint.
* Reconciliation derives independently from immutable postings and external settlement records; it must not merely re-read the same computed balance.
* Privacy and audit requirements coexist: collect minimum necessary metadata, restrict evidence access, preserve required records and never log tokens or keys.

### 1.5 Standards and their roles

Use OWASP ASVS 5.0.0 as the versioned application control catalog, WSTG as testing methodology, API Security Top 10 (2023 edition) as a risk-awareness cross-check, and NIST SSDF SP 800-218 v1.1 as a secure development process baseline. The SSDF v1.2 initial public draft is not treated as a final requirement here. Verify the adopted editions and requirement IDs in your organization's catalog. ASVS levels are assurance targets, not scanner settings; choose applicable requirements and justify exclusions, with higher assurance for critical banking systems. SSDF groups prepare the organization (PO), protect software (PS), produce well-secured software (PW), and respond to vulnerabilities (RV). Neither framework replaces a banking threat model or jurisdiction-specific obligations.

## 02 — Architecture and internal mechanisms

### 2.1 Assurance architecture and trust boundaries

```mermaid
flowchart LR
 Dev[Developer PR] --> CI[Isolated CI runner]
 CI --> Static[SAST SCA secrets IaC]
 CI --> Build[Build signed candidate]
 Build --> Reg[Artifact registry]
 Reg --> Env[Ephemeral test environment]
 Env --> Tests[Integration DAST and load tests]
 Tests --> Evidence[Restricted evidence store]
 Static --> Evidence
 Evidence --> Gate[Independent release gate]
 Gate --> Prod[Approved production deployment]
 Prod --> Obs[Security telemetry]
 Obs --> Evidence
```

Separate untrusted pull-request runners from credentials and signing. Build once and promote the immutable digest; never rebuild after approval. Use short-lived scoped test identities, isolated networks, synthetic fixtures and egress allowlists. Evidence store must reject unauthorized modification, have retention and deletion policy, support chain of custody and record access. Signing attests provenance, not correctness. Protect pipeline definitions, scanner configuration and exception files as security-sensitive code. An attacker who can alter a test oracle can manufacture a pass.

### 2.2 Testing techniques and internals

SAST parses source or intermediate representation, builds control/data-flow models and traces sources to sinks; interprocedural analysis improves reach but increases cost and false positives. DAST observes externally reachable runtime behavior and needs authenticated route coverage; it cannot reliably infer hidden business invariants. IAST observes instrumented application execution and can associate request paths with sensitive operations, but coverage depends on exercised code. SCA builds a component inventory from resolved dependencies, images and SBOMs and correlates advisories; reachability analysis reduces noise but uncertain reachability is not proof of safety. Secret scanning uses patterns, entropy and context; revoke exposed credentials before history cleanup. Container scanning examines packages and image configuration, not all runtime policy. IaC testing checks intended resources and policy; cloud drift requires actual deployed-state validation.

Fuzzing explores malformed/boundary inputs under resource limits; property-based testing generates structured inputs against invariants and shrinks failing cases; mutation testing changes code and checks whether tests detect behavior changes. An equivalent mutant cannot be killed by any valid test. Architecture tests constrain dependency directions and forbidden references, not runtime access. Combine these methods because each observes a different abstraction.

### 2.3 Identity and authorization pipeline

```mermaid
sequenceDiagram
 participant C as Synthetic client
 participant I as Identity provider
 participant A as API
 participant P as Policy service
 participant D as SQL Server
 C->>I: Obtain scoped test token
 C->>A: Request with token
 A->>A: Validate signature issuer audience lifetime
 A->>P: Evaluate principal tenant action resource
 P-->>A: Allow or deny
 alt allowed
 A->>D: Tenant scoped transaction with state preconditions
 D-->>A: Commit or conflict
 else denied
 A->>A: No protected mutation
 end
 A-->>C: Minimal result
```

OAuth is delegated authorization; OIDC adds authentication and ID tokens. APIs accept access tokens intended for that API, not ID tokens. Validate issuer, audience, signature, allowed algorithms, expiration, not-before and applicable scopes/roles; for browser authorization code flows validate state and nonce and use PKCE. Check redirect URI matching, consent boundaries and refresh-token rotation/reuse behavior as configured. Test unknown signing keys, planned rollover, metadata outage and clock skew with local test keys or approved IdP tenant. Do not relax production validation to simplify tests. A token's tenant claim must map to an authorized application tenant; an IdP tenant is not necessarily a business tenant.

### 2.4 Data plane, caches and workload identity

Tenant keys belong in SQL predicates, unique indexes, foreign keys, cache key namespaces, outbox rows and audit records. EF Core global query filters are defense in depth, not the sole boundary: raw SQL, IgnoreQueryFilters, bulk operations and background workers require explicit review. SQL row-level security can add protection but must validate connection pooling, SESSION_CONTEXT lifecycle, privileged principals and policy predicates. Use a restricted application login rather than the migration owner. Redis is not authoritative for payment approvals; cache failures must not silently turn denial into allow. Test cache miss, stale permission, invalidation race, cross-tenant collision and failover. Managed/workload identity tests verify intended resource, audience, federated issuer/subject, token refresh, least privilege and lack of fallback credentials in deployed environments.

### 2.5 Evidence lifecycle

```mermaid
stateDiagram-v2
 [*] --> Planned
 Planned --> Executed
 Executed --> Failed
 Executed --> Passed
 Failed --> Remediated
 Remediated --> Executed
 Passed --> Reviewed
 Reviewed --> Accepted
 Accepted --> Expired
 Expired --> Planned
```

Distinguish pass, fail, blocked, not run and not applicable. A failed test may be a product defect or harness defect; neither is a pass. Record reproduction, environment, exact assertion, expected versus observed and a minimal redacted evidence pointer. Exceptions need accountable owner, compensating controls, expiry and explicit review; they do not change observed test results.

## 03 — Capability comparison matrices

| Technique | Strength | Blind spot | Best gate |
|---|---|---|---|
| SAST | Early code-flow findings | Runtime configuration, business semantics | PR |
| DAST | Exposed runtime behavior | Unreached routes, internal controls | Candidate |
| IAST | Runtime code context | Unexercised paths, overhead | Integration |
| SCA/SBOM | Dependency risk and inventory | Unknown vulnerabilities, reachability uncertainty | Build and continuous |
| Secret scanning | Accidental credential exposure | Unknown patterns, externally leaked secrets | Commit and history |
| Container scan | OS/library findings | Running identity and network controls | Registry |
| IaC/policy | Misconfiguration before deployment | Drift, provider defaults | Plan and admission |
| Fuzz | Parser and robustness failures | Missing semantic oracle | Component/nightly |
| Property-based | Broad invariant exploration | Incorrect property specification | PR |
| Mutation | Assertion sensitivity | Equivalent mutants, cost | Nightly |
| Penetration test | Human-led contextual challenge | Time-bound sampling | Risk-triggered |
| Purple team | Detection and response validation | Not exhaustive prevention test | Exercise |
| Reconciliation | Independent financial outcome | Delayed detection; shared-source bias | Daily/continuous |

### 3.1 Standards mapping (conceptual, not compliance attestation)

| Source | Engineering use | Evidence examples |
|---|---|---|
| ASVS | Versioned application requirements | Requirement-to-test catalog |
| WSTG | Test design for web attack surfaces | Auth/session/input test procedure |
| API Top 10 | Risk-category gap review | Object/function authorization matrix |
| SSDF PO | Governance and roles | Test strategy, reviewer ownership |
| SSDF PS | Protect software and artifacts | Provenance and restricted pipeline |
| SSDF PW | Secure design, review and testing | Threat model, negative tests |
| SSDF RV | Identify and respond to vulnerabilities | Triage, fixed digest, retest |

### 3.2 API Top 10 risk coverage

| 2023 category | Defensive verification |
|---|---|
| API1 Broken Object Level Authorization | Cross-tenant read/write/delete, resource ownership |
| API2 Broken Authentication | Invalid issuer/audience/signature, expiry, session lifecycle |
| API3 Broken Object Property Level Authorization | DTO allowlist, response projection, forbidden state changes |
| API4 Unrestricted Resource Consumption | Bounded payload, pagination, timeouts, rate/concurrency budget |
| API5 Broken Function Level Authorization | Every privileged route/method/role combination |
| API6 Unrestricted Access to Sensitive Business Flows | Transaction quotas, velocity and maker-checker rules |
| API7 Server Side Request Forgery | Approved destination policy and egress enforcement using controlled mock |
| API8 Security Misconfiguration | TLS, headers, debug routes, cloud/Kubernetes policy |
| API9 Improper Inventory Management | Route/version inventory, retired endpoint denial |
| API10 Unsafe Consumption of APIs | Validate upstream schemas, trust, timeout and failure semantics |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Change or finding] --> B{Touches trust boundary or money?}
 B -->|Yes| C[Threat model delta and mandatory negative tests]
 B -->|No| D[Baseline automated suite]
 C --> E{New external interface?}
 E -->|Yes| F[Authenticated runtime tests and independent review]
 E -->|No| G[Domain and integration tests]
 F --> H[Candidate evidence gate]
 G --> H
 D --> H
 H --> I{Critical invariant failure or missing evidence?}
 I -->|Yes| J[Block release]
 I -->|No| K[Review residual risk and promote digest]
```

### 4.1 Choosing depth and ownership

| Change | Required additions | Independent reviewer |
|---|---|---|
| Token validation or IdP migration | Real signed-token negatives, rollover, federation | IAM/AppSec |
| New payment route | Object/action/tenant matrix, atomic posting, reconciliation | Banking control owner |
| Cache authorization optimization | Staleness, invalidation, failover, latency | Security architect |
| DB schema/index/isolation change | Real SQL concurrency, constraints, migration rollback | DBA and finance |
| Dependency upgrade | SCA delta, regression, SBOM and provenance | AppSec for material findings |
| Kubernetes/IaC change | Plan, admission, runtime drift and identity | Platform security |
| Incident fix | Original reproduction, variants, detection and recovery | Incident owner |

### 4.2 Authorized penetration testing and rules of engagement

Define named asset owners, written permission, exact targets and excluded systems, dates/time zone, source addresses, accounts, permitted techniques, data handling, rate/concurrency ceilings, no-go actions, escalation contacts, stop authority, cleanup and reporting. Prefer replicas with production-like configuration and synthetic data. Prohibit destructive tests, persistence, real customer-data extraction and uncontrolled lateral movement unless explicitly authorized under a separate specialist plan. Stop on unexpected sensitive data, service degradation, out-of-scope access or incident declaration. Use a severity rubric incorporating business impact and compensating controls. Document findings as observed behavior, scope, impact, evidence and remediation; share only with authorized recipients. Retest on the patched artifact and check nearby variants; closure requires independent evidence, not developer assertion.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Lab environment and reproducibility contract

Use a disposable workstation or CI runner with .NET 10 SDK, Docker compatible with SQL Server Linux images, and synthetic fixtures. On ARM hosts use an approved compatible remote runner if SQL Server images cannot run reliably. Create a fresh solution, API and xUnit project. Commands intentionally resolve packages from approved feeds; review and pin exact supported patches and image digests before running in enterprise CI. The following snippets are connected teaching examples; they are not a prebuilt repository and require the indicated supporting setup. Never point them at a real banking system.

```bash
dotnet new sln -n SecurityAssurance
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln add Bank.Api Bank.Tests
dotnet add Bank.Tests reference Bank.Api
dotnet add Bank.Api package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add Bank.Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add Bank.Tests package Microsoft.AspNetCore.Mvc.Testing --version '10.0.*'
dotnet add Bank.Tests package Testcontainers.MsSql
dotnet add Bank.Tests package Testcontainers.Redis
dotnet add Bank.Tests package StackExchange.Redis
dotnet add Bank.Tests package FsCheck.Xunit
dotnet restore --use-lock-file
# Review generated package lock files; commit them before locked-mode CI.
dotnet restore --locked-mode
dotnet test --no-restore
```

Set `<LangVersion>14.0</LangVersion>` in both project files if explicit language pinning is required. Record `dotnet --info`, lockfile hash, source commit, test seed, container digests, OS, DB compatibility level and suite result. Use ephemeral test-only secrets injected by runner. Container images below are illustrative tags, not immutable enterprise pins.

### 5.2 Domain model: exact amounts and independent approval

Place the following in `Bank.Api/Payment.cs`. This deliberately small model is for domain tests; durable authorization and persistence are demonstrated separately. Production requires authoritative principal mapping and transactionally enforced state.

```csharp
namespace Bank.Api;

public enum PaymentState { Pending, Approved, Posted }
public sealed record Payment(Guid Tenant, Guid Id, Guid Maker,
    long MinorUnits, string Currency, int Version,
    PaymentState State = PaymentState.Pending, Guid? Checker = null)
{
    public Payment Approve(Guid tenant, Guid checker, int expectedVersion)
    {
        if (tenant != Tenant || checker == Guid.Empty || checker == Maker)
            throw new UnauthorizedAccessException();
        if (State != PaymentState.Pending || Version != expectedVersion || MinorUnits <= 0)
            throw new InvalidOperationException();
        return this with { State = PaymentState.Approved, Checker = checker,
            Version = checked(Version + 1) };
    }
}

public static class Journal
{
    public static bool IsBalanced(IEnumerable<(string Currency, long Amount)> lines)
    {
        var groups = lines.GroupBy(x => x.Currency).ToArray();
        return groups.Length > 0 && groups.All(g => g.Count() >= 2 &&
            g.Any(x => x.Amount > 0) && g.Any(x => x.Amount < 0) &&
            g.Sum(x => (decimal)x.Amount) == 0m);
    }
}
```

```csharp
using Bank.Api;
using Xunit;

public class PaymentTests
{
    [Fact]
    public void MakerCannotApproveOwnPayment()
    {
        var p = new Payment(Guid.NewGuid(), Guid.NewGuid(), Guid.NewGuid(), 1250, "SGD", 1);
        Assert.Throws<UnauthorizedAccessException>(() => p.Approve(p.Tenant, p.Maker, 1));
        Assert.Equal(PaymentState.Pending, p.State);
    }

    [Fact]
    public void IndependentCheckerApprovesExactVersion()
    {
        var p = new Payment(Guid.NewGuid(), Guid.NewGuid(), Guid.NewGuid(), 1250, "SGD", 1);
        var checker = Guid.NewGuid();
        var approved = p.Approve(p.Tenant, checker, 1);
        Assert.Equal(checker, approved.Checker);
        Assert.Equal(2, approved.Version);
        Assert.Throws<InvalidOperationException>(() => approved.Approve(p.Tenant, checker, 1));
    }

    [Fact]
    public void CurrenciesCannotCancelEachOther()
        => Assert.False(Journal.IsBalanced(new[] { ("SGD", 100L), ("USD", -100L) }));
}
```

### 5.3 ASP.NET Core identity and endpoint policy

In the minimal API use a configured trusted issuer and audience. The following read endpoint demonstrates authentication and tenant validation; it returns a synthetic object, not a real payment. In production query the authoritative tenant-scoped resource and require ownership/action permission. Use immutable subject mapping; do not treat arbitrary caller-supplied GUIDs as principals. A role claim must originate from the trusted issuer and be appropriate for the application.

```csharp
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.IdentityModel.Tokens;

var builder = WebApplication.CreateBuilder(args);
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
    .AddJwtBearer(o =>
    {
        o.Authority = builder.Configuration["Auth:Authority"];
        o.Audience = builder.Configuration["Auth:Audience"];
        o.MapInboundClaims = false;
        o.RequireHttpsMetadata = true;
        o.TokenValidationParameters = new TokenValidationParameters
        {
            ValidateIssuer = true, ValidateAudience = true,
            ValidateLifetime = true, ValidateIssuerSigningKey = true,
            RequireSignedTokens = true, RequireExpirationTime = true,
            ClockSkew = TimeSpan.FromSeconds(30), RoleClaimType = "roles"
        };
    });
builder.Services.AddAuthorization(o => o.AddPolicy("PaymentRead", p =>
    p.RequireAuthenticatedUser().RequireClaim("roles", "Payment.Reader")));
var app = builder.Build();
app.UseAuthentication();
app.UseAuthorization();
app.MapGet("/tenants/{tenant:guid}/payments/{id:guid}",
    (Guid tenant, Guid id, System.Security.Claims.ClaimsPrincipal user) =>
        Guid.TryParse(user.FindFirst("bank_tenant")?.Value, out var allowed) && allowed == tenant
            ? Results.Ok(new { id, tenant }) : Results.NotFound())
    .RequireAuthorization("PaymentRead");
app.Run();
public partial class Program { }
```

For Entra ID or another provider use its documented claim and issuer semantics, including valid tenant/issuer pairing and application-specific scopes or roles. Configure accepted algorithms and signing-key handling according to provider contract. Never select an arbitrary verification key based solely on untrusted token metadata.

### 5.4 WebApplicationFactory with real signed test tokens

Use actual JWT middleware, replacing metadata only in the test host. Generate an ephemeral HMAC test key; production should use the IdP's supported asymmetric signatures and must not load this test configuration. A separate fake-auth suite is useful for policy combinatorics but cannot establish cryptographic validation.

```csharp
using System.IdentityModel.Tokens.Jwt;
using System.Net;
using System.Net.Http.Headers;
using System.Security.Claims;
using System.Security.Cryptography;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Hosting;
using Microsoft.AspNetCore.Mvc.Testing;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.IdentityModel.Tokens;
using Xunit;

public sealed class ApiFactory : WebApplicationFactory<Program>
{
    private readonly SymmetricSecurityKey key = new(RandomNumberGenerator.GetBytes(32));
    protected override void ConfigureWebHost(IWebHostBuilder builder)
    {
        builder.ConfigureServices(services => services.PostConfigure<JwtBearerOptions>(
            JwtBearerDefaults.AuthenticationScheme, o =>
            {
                o.Authority = null;
                o.MetadataAddress = null;
                o.ConfigurationManager = null;
                o.Configuration = null;
                o.TokenValidationParameters = new()
                {
                    ValidateIssuer = true, ValidIssuer = "urn:lab:issuer",
                    ValidateAudience = true, ValidAudience = "urn:lab:api",
                    ValidateIssuerSigningKey = true, IssuerSigningKey = key,
                    ValidateLifetime = true, RequireExpirationTime = true,
                    RequireSignedTokens = true, ClockSkew = TimeSpan.Zero,
                    ValidAlgorithms = new[] { SecurityAlgorithms.HmacSha256 },
                    RoleClaimType = "roles"
                };
            }));
    }
    public string Token(Guid tenant, string role = "Payment.Reader",
        string audience = "urn:lab:api", bool expired = false)
    {
        var now = DateTime.UtcNow;
        return new JwtSecurityTokenHandler().WriteToken(new JwtSecurityToken(
            "urn:lab:issuer", audience,
            new[] { new Claim("bank_tenant", tenant.ToString()), new Claim("roles", role),
                new Claim("sub", Guid.NewGuid().ToString()) },
            notBefore: now.AddMinutes(-10), expires: expired ? now.AddMinutes(-1) : now.AddMinutes(5),
            signingCredentials: new SigningCredentials(key, SecurityAlgorithms.HmacSha256)));
    }
}
public class ApiTests(ApiFactory factory) : IClassFixture<ApiFactory>
{
    [Theory]
    [InlineData("valid", 200)]
    [InlineData("missing", 401)]
    [InlineData("expired", 401)]
    [InlineData("wrong-audience", 401)]
    [InlineData("wrong-role", 403)]
    [InlineData("wrong-tenant", 404)]
    public async Task AuthorizationMatrix(string scenario, int expected)
    {
        using var client = factory.CreateClient();
        var tenant = Guid.NewGuid();
        if (scenario != "missing")
            client.DefaultRequestHeaders.Authorization = new AuthenticationHeaderValue("Bearer",
                factory.Token(scenario == "wrong-tenant" ? Guid.NewGuid() : tenant,
                    scenario == "wrong-role" ? "Other" : "Payment.Reader",
                    scenario == "wrong-audience" ? "urn:other" : "urn:lab:api",
                    scenario == "expired"));
        using var response = await client.GetAsync($"/tenants/{tenant}/payments/{Guid.NewGuid()}");
        Assert.Equal((HttpStatusCode)expected, response.StatusCode);
    }
}
```

Test host does not cover real TLS, ingress, IdP discovery, federation or actual persistence. Add separate contract and deployed-environment tests. Include wrong issuer, wrong signing key, future not-before and tampered-token cases using your local fixture. Check denial bodies and logs for sensitive content.

### 5.5 SQL Server, EF Core and Testcontainers

The database must enforce tenant scope and concurrency even if callers race. Create test schema with migrations in production-like tests; this simplified fixture uses `EnsureCreated` only to demonstrate a real provider, never as a migration validation substitute. Configure `rowversion` for optimistic concurrency; authorization and status changes are evaluated before saving, and a conflict must trigger re-read and reauthorization rather than blind retry.

```csharp
using Microsoft.EntityFrameworkCore;
using Testcontainers.MsSql;
using Xunit;

public sealed class PaymentRow
{
    public Guid Tenant { get; set; }
    public Guid Id { get; set; }
    public Guid Maker { get; set; }
    public Guid? Checker { get; set; }
    public string State { get; set; } = "Pending";
    public byte[] Version { get; set; } = [];
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<PaymentRow> Payments => Set<PaymentRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        b.Entity<PaymentRow>().HasKey(x => new { x.Tenant, x.Id });
        b.Entity<PaymentRow>().Property(x => x.Version).IsRowVersion();
        b.Entity<PaymentRow>().ToTable(t => t.HasCheckConstraint("CK_DistinctChecker",
            "[Checker] IS NULL OR [Checker] <> [Maker]"));
    }
}
public sealed class SqlTests
{
    [Fact]
    public async Task StaleApprovalCannotOverwriteCommittedApproval()
    {
        await using var sql = new MsSqlBuilder("mcr.microsoft.com/mssql/server:2022-latest").Build();
        await sql.StartAsync();
        var options = new DbContextOptionsBuilder<BankDb>()
            .UseSqlServer(sql.GetConnectionString()).Options;
        var tenant = Guid.NewGuid(); var id = Guid.NewGuid();
        await using (var setup = new BankDb(options))
        {
            await setup.Database.EnsureCreatedAsync();
            setup.Payments.Add(new() { Tenant = tenant, Id = id, Maker = Guid.NewGuid() });
            await setup.SaveChangesAsync();
        }
        await using var a = new BankDb(options);
        await using var b = new BankDb(options);
        var first = await a.Payments.SingleAsync(x => x.Tenant == tenant && x.Id == id);
        var stale = await b.Payments.SingleAsync(x => x.Tenant == tenant && x.Id == id);
        first.Checker = Guid.NewGuid(); first.State = "Approved";
        stale.Checker = Guid.NewGuid(); stale.State = "Approved";
        await a.SaveChangesAsync();
        await Assert.ThrowsAsync<DbUpdateConcurrencyException>(() => b.SaveChangesAsync());
        await using var verify = new BankDb(options);
        Assert.Equal(first.Checker, (await verify.Payments.AsNoTracking().SingleAsync()).Checker);
    }
}
```

The test checks optimistic conflict, not a complete payment authorization or transaction. Add database login tests under a restricted principal, migration tests, tenant-scope tests on raw SQL and RLS if used. Do not use EF Core InMemory to validate SQL constraints, locking, isolation or rowversion behavior.

### 5.6 Redis isolation and fail-safe behavior

```csharp
using StackExchange.Redis;
using Testcontainers.Redis;
using Xunit;

public class CacheTests
{
    [Fact]
    public async Task SameResourceIdDoesNotCrossTenantCacheBoundary()
    {
        await using var redis = new RedisBuilder("redis:7.4-alpine").Build();
        await redis.StartAsync();
        using var conn = await ConnectionMultiplexer.ConnectAsync(redis.GetConnectionString());
        var db = conn.GetDatabase();
        var a = Guid.NewGuid(); var b = Guid.NewGuid(); var id = Guid.NewGuid();
        static string Key(Guid t, Guid i) => $"lab:payment:{t:N}:{i:N}";
        await db.StringSetAsync(Key(a, id), "synthetic-a", TimeSpan.FromMinutes(1));
        Assert.True((await db.StringGetAsync(Key(b, id))).IsNull);
        Assert.Equal("synthetic-a", (string?)await db.StringGetAsync(Key(a, id)));
    }
}
```

Extend with application-level cache access tests, namespace migration, ACL-denied commands, TLS, expiration and failover. A key naming unit test is not proof that every caller enforces authorization. For money-moving endpoints query authoritative permission/state and do not authorize from stale cached data. On cache outage, fall back to authorized DB reads only within a bounded budget; otherwise deny or return unavailable.

### 5.7 Property-based, fuzz and mutation testing

```csharp
using Bank.Api;
using FsCheck.Xunit;

public class JournalProperties
{
    [Property(MaxTest = 1000)]
    public bool BalancedPairIsAccepted(int amount)
    {
        long x = Math.Abs((long)amount) + 1;
        return Journal.IsBalanced(new[] { ("SGD", x), ("SGD", -x) });
    }
    [Property(MaxTest = 1000)]
    public bool OneMinorUnitMismatchIsRejected(int amount)
    {
        long x = Math.Abs((long)amount) + 2;
        return !Journal.IsBalanced(new[] { ("SGD", x), ("SGD", -x + 1) });
    }
}
```

Add generated transfer sequences with deposits, reversals, duplicate messages, tenant IDs and currency boundaries. Preserve failing seeds and shrunk examples; distinguish generator bias from product correctness. Use bounded deterministic parser fuzzing with synthetic bytes, max input size, timeout and no network. Assert invalid input yields a controlled rejection, never an unhandled crash, oversized allocation or partial mutation. A timeout is a finding to investigate, not automatically a vulnerability. Mutation testing with Stryker.NET should target critical domain and authorization modules; mutants changing equality, tenant predicate, amount sign or version checks must be killed by tests. Review surviving/equivalent mutants individually.

```bash
# Optional, use a reviewed pinned local tool manifest in CI.
dotnet new tool-manifest
dotnet tool install dotnet-stryker
cd Bank.Tests
dotnet stryker
```

### 5.8 SQL financial integrity and independent reconciliation

Illustrative T-SQL schema for a separate disposable database. A journal's aggregate balance cannot be enforced by a simple row CHECK; enforce in a restricted posting procedure/transaction and independently reconcile. A unique idempotency key must be bound to a canonical request fingerprint; identical retries return the original outcome, mismatches reject. Never use a Redis lock as the sole guarantee of durable uniqueness.

```sql
CREATE TABLE dbo.JournalHeader (
 TenantId uniqueidentifier NOT NULL,
 JournalId uniqueidentifier NOT NULL,
 IdempotencyKey varchar(100) NOT NULL,
 RequestHash binary(32) NOT NULL,
 MakerId uniqueidentifier NOT NULL,
 CheckerId uniqueidentifier NOT NULL,
 CONSTRAINT PK_JournalHeader PRIMARY KEY (TenantId, JournalId),
 CONSTRAINT UQ_JournalRequest UNIQUE (TenantId, IdempotencyKey),
 CONSTRAINT CK_IndependentApproval CHECK (MakerId <> CheckerId)
);
CREATE TABLE dbo.JournalLine (
 TenantId uniqueidentifier NOT NULL,
 JournalId uniqueidentifier NOT NULL,
 LineNo int NOT NULL,
 Currency char(3) NOT NULL,
 MinorUnits bigint NOT NULL,
 CONSTRAINT PK_JournalLine PRIMARY KEY (TenantId, JournalId, LineNo),
 CONSTRAINT FK_JournalLine FOREIGN KEY (TenantId, JournalId)
 REFERENCES dbo.JournalHeader(TenantId, JournalId),
 CONSTRAINT CK_NonZero CHECK (MinorUnits <> 0)
);
-- Independent read-only reconciliation: any returned row is an exception.
SELECT h.TenantId, h.JournalId, l.Currency,
       SUM(CONVERT(decimal(38,0), l.MinorUnits)) AS Net,
       COUNT(l.LineNo) AS Lines
FROM dbo.JournalHeader h
LEFT JOIN dbo.JournalLine l ON l.TenantId=h.TenantId AND l.JournalId=h.JournalId
GROUP BY h.TenantId, h.JournalId, l.Currency
HAVING COUNT(l.LineNo)<2 OR SUM(CONVERT(decimal(38,0), l.MinorUnits))<>0;
```

Reconciliation must additionally compare journal IDs, amounts, currencies and settlement references to independently obtained source records, detect missing/extra items and define timing windows and exception ownership. Balance alone cannot detect a balanced fraudulent transfer. Use consistent snapshots or a documented watermark; avoid dirty reads for financial assurance.

### 5.9 OWASP ZAP and k6 in isolated test environment

Use ZAP passive baseline scanning first; authenticated active scans require separately approved scope and resource budgets. TestServer is in-process, so expose a disposable API via real HTTP for ZAP/k6. Place scanner and API on an isolated Docker network, with target alias `bank-lab` and no production routing. Pin reviewed ZAP image digest before use. The example baseline uses no active scanner; spidering still sends requests and must be scoped to non-mutating routes.

```bash
mkdir -p evidence
# Assumes bank-lab network and API already exist; report directory must be writable.
docker run --rm --network bank-lab -v "$PWD/evidence:/zap/wrk:rw" \
  ghcr.io/zaproxy/zaproxy:stable zap-baseline.py \
  -t http://bank-lab:8080/ -m 1 -r zap-baseline.html
```

Baseline findings and exit codes need triage; never suppress all warnings to make CI green. Import API definitions into an approved ZAP automation plan for authenticated route coverage, provide disposable credentials securely and redact reports. A passive scan does not validate business authorization. Use explicit allow/deny test cases alongside it.

```javascript
// security-budget.js — local synthetic read-only endpoint only.
import http from 'k6/http';
import { check, sleep } from 'k6';
export const options = {
  vus: 2, duration: '30s',
  thresholds: { checks: ['rate==1'], http_req_duration: ['p(95)<300'] }
};
export default function () {
  const r = http.get('http://localhost:8080/tenants/11111111-1111-1111-1111-111111111111/payments/22222222-2222-2222-2222-222222222222');
  check(r, { 'anonymous denied': x => x.status === 401 });
  sleep(1);
}
```

This measures anonymous denial latency only. For authenticated workloads use ephemeral tokens and separate scenarios; default k6 HTTP failure metrics count expected 401 responses as failures unless configured otherwise. Avoid logging headers. Increase load only within authorized caps, with stop thresholds and monitoring. Compare same dataset, topology, artifact and workload against baseline; never extrapolate this two-user example to production capacity.

### 5.10 Cloud, Kubernetes, cryptography and architecture labs

Use an isolated namespace and approved cloud sandbox. Validate IaC plans before apply; reject public data-plane exposure, wildcard privilege, unapproved regions, plaintext secrets and disabled audit according to local policy. At runtime verify identity, effective permissions, network reachability and drift. Example manifest fragment for restricted workload posture (merge with actual deployment):

```yaml
securityContext:
  runAsNonRoot: true
  seccompProfile:
    type: RuntimeDefault
containers:
  - name: api
    image: registry.example.invalid/bank/api@sha256:<approved-digest>
    securityContext:
      allowPrivilegeEscalation: false
      readOnlyRootFilesystem: true
      capabilities:
        drop: [ALL]
```

This is a pod-spec fragment, not a deployable manifest. Use a restricted Pod Security Admission namespace, plus admission rules for approved registries, digest pinning and resource constraints; NetworkPolicy enforcement depends on CNI. Verify rejected noncompliant synthetic manifests with server-side dry-run where supported, and validate actual policies in runtime. Deny egress by default with documented DNS/IdP/DB exceptions. Test workload identity with intended service account, wrong subject, wrong audience, revoked role and token renewal; verify no shared secret fallback.

Cryptographic tests should use standard library/provider APIs and official known-answer vectors, not invent algorithms. Test tamper detection, wrong key, nonce uniqueness policy, key ID, ciphertext version, context binding and malformed input. For rotation, encrypt with old key, introduce new write key, verify both read paths during overlap, migrate old ciphertext, confirm inventory and only then retire old key; test failure and rollback. Preserve required decryptability of retained data. Never store production keys in fixtures.

Architecture testing: validate project references and prohibit domain dependencies on transport/persistence, direct secret retrieval outside adapter, and forbidden raw SQL access outside approved repository. Use project graph checks or NetArchTest/ArchUnitNET, and pair with runtime tests; reflection-based tests miss dynamic loading and configuration. Establish separate mutation tests for policy decisions.

### 5.11 Integrated lab workbook

The following laboratories form a single assurance campaign for a synthetic multi-tenant payment API. The code above is a starting point, not an end-to-end product. Implement any missing fixture or endpoint before executing the corresponding lab. Keep each exercise repeatable and independent; use new databases, tenant IDs and idempotency keys. Stop on scope violations and preserve sanitized evidence.

| Lab | Setup and steps | Expected evidence and acceptance |
|---|---|---|
| L01 Threat traceability | Define two tenants, maker, checker, outsider and payment lifecycle. Enumerate assets, trust boundaries and threats; assign IDs and map each control to positive/negative tests. | No critical threat lacks a control, oracle, owner or justified residual risk. |
| L02 Identity validation | Run WebApplicationFactory token suite; add issuer, signature, not-before, expiry, role and audience variations. Use real test IdP for separate contract suite. | Allowed request works; invalid tokens rejected; logs redact tokens; metadata/key rollover tested. |
| L03 Object and function authorization | Seed same payment ID for tenants A/B, route/action matrix across actor types; inspect body, DB, audit and outbox. | No cross-tenant data or state changes; permission check precedes protected effects. |
| L04 Maker-checker | Approve as original maker, independent checker, delegated identity, wrong tenant and revoked checker; change amount after approval. | Self approval denied; prior approval invalidated on material change; immutable principal used. |
| L05 SQL concurrency | Run two contexts with same rowversion, synchronize simultaneous approval attempts; run duplicate idempotency-key transactions. | One winning transition; duplicate same payload returns same outcome; mismatch rejected; no lost update. |
| L06 Cache isolation | Seed tenant-qualified keys, read from other tenant, simulate permission revocation and unavailable Redis. | No collision or stale allow; controlled fallback and latency budget. |
| L07 Journal properties | Run generated balanced/unbalanced/cross-currency and boundary cases; mutate tenant/maker checks and sign arithmetic. | All mandatory invariants hold; critical semantic mutants killed; failing seed retained. |
| L08 Reconciliation | Seed balanced, unbalanced, missing, duplicate and balanced-but-wrong settlement entries; compare independent input manifest and ledger. | All injected discrepancies identified; no silent offset across currencies or tenants. |
| L09 Dependency and secret gates | Use test fixture with nonsecret dummy marker, deliberately flagged package fixture and synthetic misconfigurations. Run scanners against fixtures only. | Detection rules and routing demonstrated; no real secrets committed; release blocked for policy violations. |
| L10 Passive web assessment | Deploy local API, verify disposable URL, scope non-mutating routes, run ZAP baseline and review report. | Routes observed, findings triaged, false positives documented; no external traffic. |
| L11 Load and budget | Execute bounded k6 denial and allowed read scenarios separately; measure latency, CPU, DB and Redis; compare baseline. | All denial assertions pass; error/latency budgets and load limits respected; no mutation. |
| L12 Cloud policy | Evaluate IaC plan, perform admission dry-run, compare cloud actual state; test intended and denied identity access in sandbox. | Reject noncompliant configuration; least privilege and no fallback verified. |
| L13 Key rotation | Use disposable key ring; introduce new writer, retain old reader, simulate provider failure, migrate, verify inventory then retire. | No lost ciphertext or unauthorized decrypt; no fallback to insecure plaintext; audit without key values. |
| L14 Privacy | Generate synthetic identifiers; execute export, masking, log redaction, retention and deletion scenarios. | Only authorized fields returned; required retention/hold protected; no tokens or identifiers in broad telemetry. |
| L15 Fault injection | Delay or disconnect Redis/SQL/IdP dependencies in isolated environment; inject failure before/after transaction commit and before acknowledgement. | Bounded retries; no duplicate posting; no fail-open; reconciliation and recovery meet target. |
| L16 Incident and purple team | Simulate known denied tenant access and test alert signals; conduct tabletop for leaked test credential; exercise approved containment. | Incident ticket, correlated trace, revocation, recovery verification and after-action changes. |
| L17 Remediation retest | Introduce a controlled failing test fixture, record defect, fix, rerun original and neighboring tests on new artifact. | Failing-before/passing-after evidence, no regression, independent review and closed finding. |
| L18 Architecture and release evidence | Check project dependency policy, protect pipeline, attest candidate digest and compare evidence manifest with deployed digest. | Unauthorized changes rejected; all required evidence current and tied to candidate. |

Suggested execution order: L01 → L02–L08 → L09–L14 → L15–L17 → L18. Assign realistic data volumes only after baseline correctness. Repeat critical tests after migrations, identity changes, dependency updates, policy changes and incident remediation.

## 06 — Enterprise banking scenarios

### 6.1 Multi-tenant payment processing

**Scenario:** A bank provides B2B corporate payment services. Two businesses use separate application tenants under a shared platform. Operators can create payment instructions; authorized supervisors approve only within their own business and limit. The platform consumes asynchronous settlement callbacks. A single instruction may be retried by the client, broker and worker.

Threats include confused tenant mapping, horizontal access, privilege escalation, state manipulation, duplicate settlement, approval after revocation, stale cache, concurrency races and missing audit. Treat user identity, service identity and tenant as separate dimensions. Use immutable tenant/resource keys and explicit policy evaluation; store idempotency records durably alongside financial effects. A worker must re-check applicable transaction state rather than blindly trust an earlier front-end approval. Decide which permissions must be current at posting and which durable approval evidence remains valid under business rules; model revocation semantics explicitly.

```mermaid
flowchart LR
 M[Maker] --> A[Payment API]
 C[Independent checker] --> A
 A --> P[Policy and approval rules]
 P --> T[(SQL transaction)]
 T --> J[(Journal and balances)]
 T --> O[(Transactional outbox)]
 O --> W[Settlement worker]
 W --> S[Settlement provider sandbox]
 S --> R[Independent reconciler]
 J --> R
 R --> E[Exceptions and review]
 A --> L[Security audit]
 W --> L
```

| Transition | Required predicates | Assurance evidence |
|---|---|---|
| Create | Active maker, tenant scope, valid destination and amount, unique request | Authoritative identity + request + persisted pending state |
| Approve | Pending exact version, checker distinct, current entitlement and limit | Approved state, policy version and checker identity |
| Amend | Authorized maker, not posted, new version and reset approval | Old approval cannot authorize amended payload |
| Post | Approved exact version, durable idempotency, sufficient funds as required | Atomic balanced journal and one outbox record |
| Settle | Trusted callback and expected correlation, idempotent consumption | One state transition, duplicate no-op, external reference |
| Reverse | Approved reversal workflow, original posting reference | New balanced entries rather than rewriting history |

Test money movement at each transition. For same-tenant unauthorized object access, do not assume tenant membership grants every object permission. Policy also considers ownership, role, assigned account, legal entity, limit, jurisdiction, workflow state and risk restrictions.

### 6.2 Race conditions: approval, amendment and revocation

A maker submits payment version 1 for SGD 100. Checker views version 1. Maker amends destination and amount to SGD 10,000, producing version 2. Checker attempts approval based on old view. A correct implementation refuses stale approval; checker must re-read exact new details and approve independently. Use rowversion or explicit optimistic compare-and-swap plus transaction-level state predicate. A stale UI confirmation does not prove authorization. If approval transaction wins the race before amendment, amendment must either be prohibited or atomically invalidate the approval before posting can occur. Tests exercise both orders with a barrier and assertions on durable state.

| Concurrent operation A | Concurrent operation B | Expected behavior |
|---|---|---|
| Approve v1 | Amend to v2 | No v2 posting under v1 approval |
| Approve | Revoke checker | Explicit policy-defined linearization, audit of effective entitlement |
| Post | Post duplicate | One durable economic effect |
| Debit account | Another debit | No balance violation under concurrent requests |
| Commit | Client timeout/retry | Return committed result for identical idempotency key |
| Outbox publish | Worker restart | At-least-once delivery; idempotent consumer |
| Reconcile | Posting in flight | Watermark or snapshot prevents false discrepancy |

Do not use a process-local mutex for horizontally scaled correctness. Rowversion protects one row, not all multi-row constraints. SQL isolation, uniqueness, conditional writes and transaction boundaries must be chosen for the full invariant. Retry deadlocks with bounded jitter and re-read all relevant predicates; do not retry unauthorized actions or ambiguous requests using a new idempotency key.

### 6.3 Independent reconciliation and fraud assurance

Reconciliation answers whether records agree across independently sourced systems. Use independent operational roles and data extraction paths. Match internal journal, payment instruction, settlement file or provider API records, fees, currency and status. Classify exceptions (missing debit, missing credit, duplicate, unmatched external settlement, amount mismatch, currency mismatch, timing mismatch, unknown reference). Financial fraud may balance mathematically; investigate destination changes, unusual velocity, collusion and privilege anomalies rather than relying solely on net sum zero.

Example: 10,000 internal settlement instructions and 9,998 matching external confirmations do not necessarily imply two missing confirmations: two internal records could be outside the settlement cutoff while a duplicate and unrelated external record exist. Reconcile by identifiers and agreed lifecycle/watermark, not aggregate counts. Require explicit accountable review for every exception and prevent the payment creator from clearing their own exception where separation of duties applies.

### 6.4 High-risk enterprise scenarios and test design

| Scenario | Test design | Business acceptance |
|---|---|---|
| Customer data export | Same tenant roles, foreign tenant, large result, masking, cancellation | No excess fields or unauthorized data; bounded resource use |
| Privileged back-office correction | Dual control, immutable journal, reason code and approval version | Corrections use auditable compensating entries |
| Beneficiary modification | Change destination before/after approval, risk workflow | Approved data exactly matches posted data |
| Batch payment file | Schema, malformed records, duplicate batch, partial failure policy | Deterministic whole/partial acceptance; reconciled totals |
| API onboarding partner | OAuth audience, scope, credential rotation, revocation | No privilege expansion beyond contract |
| Cloud workload migration | Managed identity, private endpoints, RBAC and drift | No broad fallback credentials or public data-plane access |
| Reporting cache | Cache key and entitlement staleness, failover | No tenant leakage; security not delegated to stale cache |
| Incident recovery | Restore backup in isolation, replay outbox, revoke identity | Recovery meets RPO/RTO and financial invariants |
| Third-party outage | Timeouts, circuit breaking, duplicate callbacks | No ambiguous final state; operational queue for investigation |
| Insider risk | Maker/checker collusion tabletop, access review and unusual patterns | Detection and independent review; no claim of perfect prevention |

## 07 — Performance, security and operations

### 7.1 Security observability architecture

```mermaid
flowchart TD
 A[API authorization decision] --> T[Structured telemetry]
 B[Database audit and concurrency] --> T
 C[Identity and Kubernetes audit] --> T
 D[Reconciliation exceptions] --> T
 T --> O[OpenTelemetry collection]
 O --> S[SIEM and incident pipeline]
 O --> M[Operational metrics]
 S --> R[Correlation and triage]
 M --> R
 R --> E[Exercise evidence and control retest]
```

Emit low-cardinality metrics such as `authorization_denials_total` grouped by policy and outcome, `payment_post_conflicts_total`, `reconciliation_exceptions_total`, `identity_token_validation_failures_total`, `cache_fallback_total` and `security_evidence_age_seconds`. Avoid tenant/customer identifiers as metric dimensions; use restricted audit records for attributable investigations. In logs record timestamp UTC, correlation ID, service, operation, decision, reason category, policy version, artifact digest, pseudonymous actor/tenant where justified, and resource classification. Never log authorization headers, secret values, full account numbers, raw tokens, private keys or sensitive payload. Correlation IDs are untrusted input; normalize/generate appropriately and avoid treating trace IDs as authentication or authorization. Use append-oriented restricted audit records and integrity verification independent of application logs.

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

public static class SecurityMetrics
{
    private static readonly Meter Meter = new("Bank.Security", "1.0");
    private static readonly Counter<long> Decisions = Meter.CreateCounter<long>("bank.authz.decisions");
    public static void RecordPaymentRead(bool allowed)
    {
        Decisions.Add(1, new KeyValuePair<string, object?>("policy", "PaymentRead"),
            new KeyValuePair<string, object?>("outcome", allowed ? "allow" : "deny"));
        Activity.Current?.SetTag("security.policy", "PaymentRead");
        Activity.Current?.SetTag("security.decision", allowed ? "allow" : "deny");
    }
}
```

Instrument at the actual policy decision including early authentication rejection (separate middleware/event hooks), not just success path. Export via approved OpenTelemetry SDK configuration; secure collector endpoint and control sampling. Sampled traces cannot be sole audit source. Test telemetry pipeline outage, backpressure, dropped events, clock skew and duplicate ingestion. Where audit durability is mandatory, use an atomic audit/outbox mechanism and documented fail-closed behavior rather than silently discarding required records.

### 7.2 Quantitative planning and worked examples

All values below are hypothetical calculations, not measured benchmarks, legal thresholds or universal recommendations. Set production thresholds from baseline distributions, approved capacity and risk tolerance.

| Metric | Formula and worked example | Interpretation |
|---|---|---|
| Requirement coverage | 180 verified / 200 applicable = 90% | 20 missing; critical gap blocks despite high average |
| Threat coverage | 39 evidenced / 40 modeled = 97.5% | One uncovered threat needs disposition |
| Risk-weighted coverage | (8+5+3) / (8+5+3+9) = 64% | Missing highest-weight threat distorts count coverage |
| Negative-path coverage | 72 / 80 required = 90% | Positive coverage cannot substitute |
| Auth matrix size | 5 actors × 6 actions × 4 resource states × 2 tenant relations = 240 cases | Generate meaningful combinations; justify impossible cases |
| Evidence freshness | 190 current / 200 required = 95% | Expired evidence not counted as current |
| Mutation score | 85 killed / (100 valid mutants − 5 equivalent) = 89.47% | Exclude equivalent only after documented review |
| Critical mutation score | 12 / 12 mandatory mutants = 100% | Targeted invariants, not proof of all defects absent |
| True positive precision | 24 confirmed / 40 alerts = 60% | Requires consistent adjudication and scope |
| Recall on seeded cases | 18 detected / 20 seeded = 90% | Only known seeded set; unknown real recall not established |
| False positive rate | 16 false positives / 200 known negatives = 8% | Different denominator from 1 − precision |
| Fix verification rate | 45 independently retested / 50 reported fixed = 90% | Five not yet verified |
| Escaped defect density | 4 security defects / 20 releases = 0.2/release | Track exposure and severity; avoid rewarding underreporting |
| Mean remediation time | (2+4+9)/3 = 5 days | Also report age distribution and overdue critical cases |
| Alert latency | Event 10:00:00, alert 10:00:25 → 25 s | Synchronized clocks and ingestion delay needed |
| Detection recall confidence | Zero misses in 100 independent representative seeds gives approximate upper miss rate 3% (rule of three) | Independence and representativeness rarely perfect |
| Flaky rate | 8 inconsistent tests / 400 executed = 2% | Quarantine with owner; critical checks cannot silently disappear |
| CPU security overhead | (0.95−0.70) ms/request = 0.25 ms; at 2,000 requests/s = 0.5 CPU cores | CPU service demand, not elapsed time |
| Throughput reduction | (1,000−900)/1,000 = 10% | Compare equal workload and resource budgets |
| p95 latency change | (150−120)/120 = 25% | Do not add percentiles from independent components |
| Little's Law | 800 req/s × 0.15 s mean time = 120 mean in-flight | Stable system, consistent population |
| Worker saturation | 40 workers × 80% utilization = 32 busy on average | Queue delay may spike near capacity |
| Cache fallback DB load | 1,200 req/s × (1−0.95 hit ratio) = 60 DB reads/s; full outage 1,200 reads/s | 20× read increase; enforce bounded fallback |
| Rate limit burst | Capacity 50 tokens; refill 10/s; 80 arrivals at t=0 → at most 50 admitted instantly | Distributed enforcement and clock semantics matter |
| Retry amplification | Three layers each making 3 total attempts → worst-case 27 downstream attempts | Centralize retry budget; distinguish total attempts from retries |
| Journal duplication | 1,000 unique requests + 200 identical retries → 1,000 effects expected | Audit attempts separately from effects |
| Reconciliation exception ratio | 12 exceptions / 100,000 eligible items = 0.012% | Any unauthorized posting requires response irrespective of ratio |
| RPO example | Latest durable recovery point 10:00; incident 10:03 → 3 min exposure window | Verify actual recoverability; financial replay can alter impact |
| RTO example | Declaration 10:00; validated service restored 10:22 → 22 min | Include reconciliation and authorization verification, not just health endpoint |
| Evidence storage | 40 MB/build × 30 builds/day × 90 days = 108,000 MB ≈ 108 GB decimal | Add replication/index overhead; apply retention |
| Log volume | 2,000 events/s × 500 bytes × 86,400 s ≈ 86.4 GB/day | Before compression/replication; don't log sensitive payload |
| Fuzz execution budget | 500 inputs/s × 900 s = 450,000 executions | Distinct paths and seeds matter more than count |
| Load generator concurrency | Target 1,000 req/s × 0.2 s mean iteration = 200 concurrent iterations | Add headroom and confirm generator not bottleneck |
| Canary guardrail | 0 unauthorized successes / 10,000 synthetic probes | Strong expected outcome, still not proof of universal absence |
| Evidence review capacity | 120 findings/week × 15 min = 30 analyst-hours/week | Prioritize risk; preserve enough time for investigation |

### 7.3 Benchmarking methodology

Use paired baseline/candidate tests on equivalent resources and topology, same data distribution, warm-up, fixed load profile, request mix and connection settings. Record load-generator CPU, application CPU, GC, allocation rate, thread-pool queue, SQL waits/locks, query plans, Redis hit ratio, dependency latency and network errors. Capture p50/p95/p99 with sample count and duration; avoid aggregating percentiles by averaging them. Use histogram merge where supported. Separate allowed, denied, throttled and unavailable requests. A fast denial is not good performance if legitimate callers are rejected; assert correctness before evaluating latency.

1. Verify test scope, caps and stop criteria. Run correctness smoke suite and zero-load baseline.
2. Warm up JIT, pools, caches and database according to workload; document cold and warm tests separately.
3. Measure stepped load within authorized limit; use constant-arrival tests to expose queue buildup where appropriate. Monitor generator dropped iterations and coordinated omission.
4. Compare repeated runs under controlled conditions; record noise and uncertainty, not just best run.
5. Run controlled dependency fault scenario and recovery test; validate security and financial invariants at every phase.
6. Stop on unexpected writes, out-of-scope egress, resource saturation, alert thresholds or owner request; restore fixtures and reconcile.

Example provisional budgets (not empirical): p95 allowed read <= 250 ms, p99 <= 500 ms at agreed synthetic throughput; 100% expected denials; zero forbidden effects; bounded retry attempts; no sustained queue growth; audit completeness 100% for mandatory events; no unreviewed high-risk policy bypass. Establish actual release targets and error budgets with service owners.

### 7.4 Vulnerability assessment and remediation workflow

Inventory affected versions and deployments; correlate scanner findings with component inventory and advisory identifiers; assess exposure, exploitability, privileges, business loss, reachability and compensating controls. CVSS describes vulnerability severity under assumptions, not the bank's full business risk. Consider known exploitation and public threat intelligence as prioritization inputs; confirm actual version and reachable code. A dependency may be unreachable today yet become reachable after change. Record triage evidence, owner and deadline. Remediation may be patch, design correction, removal, configuration change or time-limited compensating control. Retest original behavior plus variant boundaries using patched artifact and verify deployed version. Continue monitoring for regressions and re-open if assumptions change.

```mermaid
flowchart TD
 F[Finding] --> V[Validate asset and evidence]
 V --> R[Risk triage and owner]
 R --> M[Fix or approved temporary exception]
 M --> T[Independent retest and regression]
 T --> D{Fixed behavior and correct digest?}
 D -->|No| R
 D -->|Yes| C[Close and monitor]
 C --> N[Reopen if exposure or evidence changes]
```

### 7.5 Fault injection and security chaos engineering

Chaos engineering is controlled experimentation on resilience assumptions, not indiscriminate disruption. Form hypothesis, define steady-state metrics, select smallest blast radius, authorize experiment, pre-stage rollback and stop conditions, inject one variable, observe and recover. Prefer local dependency simulation and sandbox before production. A production experiment requires separate governance and approvals; avoid live money movement in test exercises.

| Fault | Hypothesis | Safety and expected outcome |
|---|---|---|
| IdP unavailable | Existing valid tokens follow configured policy; new/unknown key requests fail safely | Local mock metadata; no weakening signature checks |
| SQL timeout before commit | No partial journal/outbox persists | Synthetic transaction; inspect actual state |
| SQL commit acknowledgement lost | Retry same key returns original outcome | Controlled adapter fault; reconcile one economic effect |
| Redis unavailable | Authorization never trusts stale data | Cap DB fallback; return unavailable if budget exhausted |
| Audit exporter down | Required audit persisted durably or operation fails closed by policy | Local collector fault; verify backlog and replay |
| Key provider throttled | No plaintext fallback or insecure key | Disposable key provider; bounded retries |
| Broker duplicate delivery | Consumer deduplicates durably | Synthetic message only; verify journal count |
| Partial network partition | Service identity and policy fail safe | Isolated network; avoid external endpoints |
| Concurrent rollout | Mixed compatible versions enforce same invariant | Canary sandbox; version contract checks |

### 7.6 Incident exercises and purple-team validation

Purple teaming collaborates across defensive engineering, security testing and operations to validate prevention/detection/response using approved simulations. Start from threat model and intended signal rather than unbounded attack activity. Use benign synthetic actions (denied test account access, test token revocation, simulated alert payload, dummy secret exposure in controlled fixture). Validate sensor visibility, correlation, incident classification, analyst access, containment approval and recovery. Avoid real credentials and customer data. Do not claim that replayed alert fixtures validate upstream sensors; exercise both end-to-end and component paths.

Incident tabletop example: a synthetic workload identity is unexpectedly granted broad database read permission. IAM owner confirms change source, incident commander scopes impact, SOC correlates identity audit and DB audit, platform owner revokes test role, SRE validates service health, risk/privacy owner evaluates whether any real exposure exists (none in sandbox). Reconciliation confirms no financial effects. Capture time-to-detect, time-to-triage, time-to-contain, time-to-recover, evidence completeness, failed assumptions and corrective actions. Review release controls and update threat-to-test mapping.

## 08 — Best practices and anti-patterns

| Anti-pattern | Why unsafe or misleading | Preferred approach |
|---|---|---|
| Scanner-only assurance | Misses workflow and authorization semantics | Layered tests plus independent challenge |
| 100% line coverage means secure | Executed lines may have no meaningful assertions | Requirement, threat, negative and mutation coverage |
| Test happy path only | Denials and state changes invisible | Assert no forbidden effects and no data disclosure |
| Fake authentication everywhere | Bypasses JWT validation | Separate real-token and policy combinatorics suites |
| Test only HTTP status | Side effects may still commit | Inspect authoritative DB, outbox, cache and audit |
| Tenant filter in UI | Direct API calls bypass UI | Server-side resource policy and durable tenant scoping |
| Shared administrator test account | Cannot measure least privilege | Distinct synthetic actor identities |
| EF InMemory for SQL assurance | Different constraints and concurrency behavior | Real SQL Server with Testcontainers |
| Redis as authorization source | Stale permissions and failure modes | Authoritative checks for high-risk operations |
| Redis lock as financial uniqueness | Expiry/failover races | Durable unique constraints and transactions |
| Blind retries on concurrency | Reapplies stale authorization | Re-read and re-evaluate business preconditions |
| Aggregate reconciliation only | Balanced fraud and missing/extra records hidden | Independent item-level matching plus aggregate checks |
| Using same source for oracle | Common-mode defect masks error | Independent reconciliation and distinct implementation |
| Broad DAST against production | Unapproved impact, data risk | Isolated scope, passive-first, written authorization |
| Commit real secret as scan test | Creates genuine exposure | Dummy patterns and synthetic fixture |
| Disable TLS verification for convenience | Hides certificate failures | Trusted test CA and explicit TLS tests |
| Unlimited fuzz/load | Resource exhaustion and noisy results | Bounded runs, abort criteria, isolated resources |
| Ignore scanner warnings globally | Eliminates meaningful gates | Narrow documented exceptions and expiry |
| Every CVE treated identically | Severity differs from business exposure | Triage with risk and reachability evidence |
| Close findings after merge | Fix may not be deployed/effective | Retest exact deployed artifact and variants |
| Store unrestricted test logs | Evidence contains sensitive data | Redact, restrict, retain under policy |
| Treat test environment as production proof | Cloud identity and drift differ | Deployment-specific contract and configuration verification |
| Disable security controls under load | Benchmarks unrealistic and insecure | Compare candidates with controls enabled |
| Approve own exception | Conflict of interest | Independent risk authority, owner and expiry |
| Flaky denial tests ignored | Real intermittent bypass may be hidden | Investigate, block critical unknowns, repair harness |
| Counting audit logs by trace sampling | Missing mandatory records | Durable separate audit path |
| Rely on key rotation calendar | Old ciphertext may become unreadable | Inventory, dual read, migration, retirement verification |
| Claim zero risk | Sampling cannot prove absence | Document residual risk and assumptions |

## 09 — Testing and validation

### 9.1 Threat-to-control-to-test register

IDs below are handbook-local, not official ASVS or WSTG identifiers. Map to exact adopted requirement IDs using versioned source exports. Assign applicability and owner per asset; the sample register is not exhaustive.

| Threat | Control | Tests | Required evidence | Owner |
|---|---|---|---|---|
| T01 Unauthenticated or forged identity | C01 Strict token verification | V01–V08 | Signed-token contract and integration results | IAM |
| T02 Cross-tenant access | C02 Authoritative resource scope | V09–V16 | Response plus persisted state | API/DB |
| T03 Unauthorized workflow change | C03 Independent exact-version approval | V17–V24 | State and identity audit | Banking |
| T04 Duplicate or partial posting | C04 Atomic state and idempotency | V25–V32 | Journal, outbox, reconciliation | Banking/DB |
| T05 Cache stale authorization | C05 Authoritative policy and bounded fallback | V33–V38 | Decisions and dependency telemetry | API/SRE |
| T06 Cryptographic failure | C06 Standard crypto and key lifecycle | V39–V46 | Known vectors, rotation and inventory | Crypto/IAM |
| T07 Excessive service privilege | C07 Least privilege and workload identity | V47–V54 | Effective access and audit | Platform |
| T08 Unsafe software/configuration | C08 Pipeline and runtime policy | V55–V64 | Scanner, admission, provenance | AppSec |
| T09 Sensitive information exposure | C09 Data minimization and retention | V65–V70 | Restricted evidence and privacy tests | Privacy |
| T10 Undetected compromise or failure | C10 Detection, recovery, reconciliation | V71–V80 | Incident timeline and independent outcomes | SOC/SRE |

### 9.2 Verification catalog (proposed test cases)

All cases start with synthetic inputs and disposable state. Record `Not run` until execution; the outcomes here are expected, not observed. For deny cases assert no protected disclosure, durable mutation or outbox emission unless explicitly required for security audit.

| ID | Test stimulus | Expected oracle |
|---|---|---|
| V01 | No access token | 401 and no protected data |
| V02 | Expired signed token | 401 under configured clock tolerance |
| V03 | Wrong audience | 401 even with otherwise valid signature |
| V04 | Wrong issuer | 401 |
| V05 | Token signed with unrelated test key | 401 |
| V06 | Future not-before | 401 outside permitted skew |
| V07 | Missing required permission | 403 after successful authentication |
| V08 | Valid intended access token | Authorized result for permitted resource |
| V09 | Tenant A actor reads tenant B ID | 403/404 by consistent policy; no disclosure |
| V10 | Tenant A actor updates tenant B ID | Denial, DB unchanged |
| V11 | Same resource ID in two tenants | Correct distinct records |
| V12 | Same tenant, unassigned account | Denial despite tenant membership |
| V13 | Caller-supplied tenant claim in request body | Authoritative identity not overridden |
| V14 | Privileged property supplied by ordinary actor | Rejected or ignored per explicit DTO contract |
| V15 | List/search/export across tenant boundary | Only authorized records and totals |
| V16 | Background worker processes inconsistent tenant/resource | Reject or quarantine; no mutation |
| V17 | Maker approves own payment | Denied |
| V18 | Independent authorized checker | Exact version approved |
| V19 | Checker exceeds limit | Denied |
| V20 | Checker revoked before authorization point | Denied under defined revocation policy |
| V21 | Amount amended after approval | Prior approval invalidated or amendment prohibited |
| V22 | Destination amended during approval | No approval of unintended version |
| V23 | Replayed stale approval | Conflict or idempotent result as specified |
| V24 | Privileged correction without second approval | Denied |
| V25 | Same idempotency key, same fingerprint | Same outcome, one financial effect |
| V26 | Same key, different fingerprint | Reject conflict; original unchanged |
| V27 | Concurrent duplicate posting | One economic effect and durable outbox identity |
| V28 | Unbalanced journal | Reject entire transaction |
| V29 | Cross-currency net cancellation | Reject unless explicit balanced FX design |
| V30 | Concurrent debits exceed available funds | Invariant preserved |
| V31 | Failure between journal and outbox writes | Both commit or neither |
| V32 | Lost commit acknowledgement and retry | Reconcile original effect, no duplicate |
| V33 | Cache key identical ID across tenants | No cross-tenant value |
| V34 | Permission revoked with stale cached allow | No unauthorized high-risk operation |
| V35 | Redis timeout | Bounded fallback or unavailable |
| V36 | Cache flush | No privilege expansion |
| V37 | Redis ACL denies disallowed command | Access rejected under app identity |
| V38 | Concurrent invalidation and read | Explicit staleness contract enforced |
| V39 | Approved crypto known-answer vector | Exact expected output |
| V40 | Tampered authenticated ciphertext | Verification fails, no plaintext returned |
| V41 | Incorrect key/context | Decrypt rejected |
| V42 | Nonce reuse prevention test | No reuse within key and algorithm constraints |
| V43 | Rotation with old ciphertext | Decrypt during approved overlap |
| V44 | New encryption after rotation | New approved key ID used |
| V45 | Retire old key with remaining dependent records | Retirement blocked or approved recoverability assured |
| V46 | Key provider unavailable | No insecure key/plaintext fallback |
| V47 | Correct federated workload identity | Access to intended resource only |
| V48 | Wrong federated subject | Token exchange denied |
| V49 | Wrong audience/resource | Target access rejected |
| V50 | Revoked workload role | Denied after documented propagation window |
| V51 | Attempt DDL with application DB login | Denied |
| V52 | Restricted SQL principal accesses foreign tenant | Denied where DB isolation layer promises it |
| V53 | Connection pool reuse from prior tenant | No stale session context or tenant access |
| V54 | Workload identity unavailable | No shared-secret fallback |
| V55 | Dummy secret-pattern fixture | Scanner detects configured pattern, no actual secret |
| V56 | Known vulnerable package fixture | SCA flags version with advisory evidence |
| V57 | Unapproved image digest | Admission/pipeline rejects |
| V58 | IaC public DB fixture | Policy rejects according to bank rule |
| V59 | Privileged pod fixture | Restricted admission rejects |
| V60 | Disallowed sandbox egress | Network policy blocks |
| V61 | Forbidden architectural reference | Dependency rule fails |
| V62 | Critical policy mutant | Test kills mutant |
| V63 | Bounded malformed synthetic parser inputs | Controlled rejection/no partial effects |
| V64 | Candidate digest differs from attested digest | Release gate blocks |
| V65 | Export requested by unauthorized actor | Denial and minimal audit |
| V66 | Authorized export with prohibited fields | Prohibited fields absent |
| V67 | Synthetic identifier sent through exception path | Redacted logs and traces |
| V68 | Retention period expires | Data removed according to verified policy |
| V69 | Deletion request during legal hold | Retention exception correctly enforced |
| V70 | Evidence viewer without case permission | Access denied and audited |
| V71 | Synthetic denied-access burst | Expected detection and correlation |
| V72 | Simulated test credential compromise | Approved containment and revocation verified |
| V73 | Mandatory audit sink outage | Durable queue or controlled failure, no silent loss |
| V74 | Restore isolated backup | Required recovery and invariants demonstrated |
| V75 | Duplicate settlement callback | Idempotent transition |
| V76 | Independent external record missing | Reconciliation exception identified |
| V77 | Balanced but incorrect destination/amount | Item-level reconciliation detects mismatch where source contains truth |
| V78 | Dependency fault during load | Bounded errors, no fail-open, recovery observed |
| V79 | Patched vulnerability reproduction | Original and variants pass on fixed digest |
| V80 | Evidence older than permitted validity | Gate requires rerun or formal exception |

### 9.3 Additional verification depth by domain

| Domain | Additional test design | Critical negative assertion |
|---|---|---|
| OIDC interactive flow | State, nonce, PKCE, redirect URI, logout and session fixation in approved IdP sandbox | Wrong state/nonce cannot establish session |
| OAuth service flow | Correct access-token audience, scopes/roles, consent, refresh rotation and sender constraints where supported | ID token is not accepted as access token |
| Authentication lifecycle | Lockout/rate limiting, MFA policy, recovery, revocation, account disable | Recovery cannot bypass assurance level |
| Web input and output | Encoding context, schema, content type, upload size, safe file handling, CSRF when cookie-authenticated | Invalid data cannot execute or cross boundary |
| API inventory | Compare OpenAPI, gateway routes and deployed versions | Retired/debug route inaccessible |
| External requests | Validate allowlisted destination and egress via synthetic mock | Unapproved destination cannot be reached |
| SQL Server | Parameterized queries, dynamic SQL review, GRANT/DENY, RLS, encrypted connections, backup permissions | Restricted login cannot access unauthorized rows or backup |
| Redis | TLS, ACL, key namespace, TTL, persistence policy, failover | Other tenant data never returned |
| Azure | Effective RBAC, private networking, managed identity, diagnostic settings, resource locks where applicable | Unauthorized identity cannot read secret/data plane |
| Kubernetes | Pod Security, service accounts, CNI policy, admission, image provenance, secret mounts | Privileged or unapproved workload rejected |
| Privacy | Minimization, retention, masking, legal hold, export and evidence permissions | No unintended disclosure from errors, logs or reports |
| Performance | Warm/cold tests, realistic traffic, denial/allow mix, resource caps | Security decisions correct throughout load |
| Incident response | Sensor path, triage, authority, containment, restore, reconciliation | No false declaration of recovery without validation |

### 9.4 Evidence manifest example

```yaml
schema: bank.security.evidence/v1
candidate_digest: '<sha256 of approved artifact>'
source_commit: '<commit>'
threat_model_version: 'payments-v1'
control_id: C03
test_id: V17
requirement_refs:
  - catalog: internal-banking-controls
    version: '1.0'
    id: distinct-maker-checker
status: not-run
expected: maker cannot approve own payment
actual: null
run_id: null
environment: isolated-synthetic
fixture_version: '1'
evidence_uri: null
evidence_sha256: null
reviewer: null
reviewed_at_utc: null
expires_at_utc: null
exception_id: null
```

Validate schema, artifact digest, mandatory test set, environment, review independence, timestamps and evidence existence. Evidence should be signed or otherwise integrity-protected according to organizational requirements; a self-reported hash alone is insufficient. Store the actual result separately from expected outcome. Require independent reviewers for critical controls. For automated release use a deterministic policy evaluation that rejects missing/expired evidence rather than defaulting to success.

### 9.5 Release gate example

```csharp
public enum EvidenceStatus { NotRun, Passed, Failed, Blocked, NotApplicable }
public sealed record Evidence(string TestId, string Digest, EvidenceStatus Status,
    DateTimeOffset ExpiresAt, bool IndependentlyReviewed);
public static class AssuranceGate
{
    public static bool CanRelease(string digest, IReadOnlySet<string> mandatory,
        IEnumerable<Evidence> evidence, DateTimeOffset now)
    {
        if (mandatory.Count == 0 || string.IsNullOrWhiteSpace(digest)) return false;
        var records = evidence.Where(e => e.Digest == digest).ToArray();
        return mandatory.All(id =>
        {
            var matches = records.Where(e => e.TestId == id).ToArray();
            return matches.Length == 1 && matches[0].Status == EvidenceStatus.Passed &&
                matches[0].ExpiresAt > now && matches[0].IndependentlyReviewed;
        });
    }
}
```

This pure-function example assumes trusted mandatory catalog and authenticated evidence input. Real gate must verify signatures/provenance, reject duplicate/conflicting records, require risk disposition and protect policy configuration. It deliberately cannot waive a mandatory invariant. Test no evidence, expired evidence, duplicate evidence, wrong digest, failure and valid evidence. Ensure gate cannot be skipped through alternate deployment paths.

## 10 — Production readiness checklist

Treat every applicable mandatory item as a release condition. Record owner, evidence reference, decision, date and expiry. Checkboxes are intentionally unmarked because no production environment was inspected.

### Governance, assurance and scope

- [ ] G01 Asset inventory, business owners and trust boundaries documented.
- [ ] G02 Threat model reviewed against actual deployment and money movement.
- [ ] G03 Applicable ASVS version and requirement IDs adopted; exclusions justified.
- [ ] G04 WSTG/API risk coverage and SSDF process evidence mapped.
- [ ] G05 All critical threats map to controls, tests, or accepted residual risk.
- [ ] G06 Mandatory financial and tenant invariants cannot be waived through routine exception.
- [ ] G07 Independent review and separation of duties defined.
- [ ] G08 Written authorization and rules of engagement approved for intrusive tests.
- [ ] G09 Test environment isolation and synthetic data verified.
- [ ] G10 Evidence store permissions, retention, integrity and access review validated.

### Software supply chain and pipeline

- [ ] G11 Protected branches and reviewed test/pipeline changes.
- [ ] G12 SAST configured and high-risk findings triaged.
- [ ] G13 SCA and SBOM generated from resolved dependencies and final image.
- [ ] G14 Secret scanning enabled, with revocation procedure exercised.
- [ ] G15 Container and IaC policy scans complete.
- [ ] G16 Dependency versions and images pinned to reviewed artifacts.
- [ ] G17 Untrusted PR jobs isolated from signing and deployment identities.
- [ ] G18 Build provenance and candidate digest verified at promotion.
- [ ] G19 Findings and time-bounded exceptions have accountable owners.
- [ ] G20 Independent remediation retest verified for relevant vulnerabilities.

### Identity, authorization and isolation

- [ ] G21 Real token verification negatives pass.
- [ ] G22 Accepted algorithms, issuer, audience, lifetime and provider contract verified.
- [ ] G23 OAuth/OIDC interactive flows and service flows separately tested where applicable.
- [ ] G24 MFA, recovery, revocation and session behavior match policy.
- [ ] G25 Function-level and object-level authorization tested for every privileged action.
- [ ] G26 Same-tenant unauthorized access and cross-tenant tests pass.
- [ ] G27 Request body cannot override authoritative identity or approval fields.
- [ ] G28 Tenant isolation applies to reporting, jobs, cache, exports and audit.
- [ ] G29 Workload identities have effective least privilege and no insecure fallback.
- [ ] G30 Key rollover and identity-provider outage behavior tested.

### Financial correctness, storage and concurrency

- [ ] G31 Immutable authoritative maker/checker identities and separation enforced.
- [ ] G32 Approval bound to exact version, amount, currency and destination.
- [ ] G33 Approval/amendment/revocation race semantics defined and tested.
- [ ] G34 Financial amounts, currency precision and rounding policy tested.
- [ ] G35 Balanced journals and prohibited balance violations tested.
- [ ] G36 Idempotency key/fingerprint uniqueness durable and tenant scoped.
- [ ] G37 Concurrent posting and duplicate callback tests prove one economic effect.
- [ ] G38 Journal and outbox transaction boundary validated.
- [ ] G39 SQL integration tests use real provider and production-like migrations.
- [ ] G40 Restricted DB login, query parameterization and isolation verified.
- [ ] G41 RLS/session context and connection pooling tested where applicable.
- [ ] G42 Redis namespace, ACL, expiration and stale-permission handling verified.
- [ ] G43 Independent item-level reconciliation and exception ownership exercised.
- [ ] G44 Recovery from lost acknowledgement and transaction failure tested.

### Cloud, privacy and cryptographic controls

- [ ] G45 Effective cloud configuration compared with IaC baseline.
- [ ] G46 Network exposure, ingress and egress restrictions tested.
- [ ] G47 Kubernetes admission and actual runtime policy validated.
- [ ] G48 Secret delivery and service account scopes reviewed.
- [ ] G49 Crypto known-answer and tamper rejection tests pass.
- [ ] G50 Key rotation, rollback, inventory and retirement procedure exercised.
- [ ] G51 No insecure plaintext or default-key fallback.
- [ ] G52 Data minimization, masking, retention, legal hold and deletion tested.
- [ ] G53 Test logs, scan reports and traces contain no exposed sensitive values.
- [ ] G54 Backup, restore and evidence permissions independently validated.

### Operational resilience and release decision

- [ ] G55 Passive/runtime assessment scoped and findings reviewed.
- [ ] G56 Authenticated system tests run in approved deployment topology.
- [ ] G57 Critical negative paths and semantic mutants covered.
- [ ] G58 Fuzz/property tests bounded and seeds retained.
- [ ] G59 Benchmark baseline, workload, caps and reproducible environment documented.
- [ ] G60 Performance and security correctness measured together.
- [ ] G61 Dependency failure and bounded retry/fallback behavior validated.
- [ ] G62 Security telemetry and mandatory audit completeness tested.
- [ ] G63 Incident and purple-team exercise findings assigned and tracked.
- [ ] G64 Recovery targets verified including independent reconciliation.
- [ ] G65 Mandatory evidence current and tied to exact candidate digest.
- [ ] G66 Release gate enforces fail-closed evidence policy and alternate paths reviewed.
- [ ] G67 Residual risk, accepted exceptions, rollback and post-release monitoring approved.
- [ ] G68 Reassessment triggers and next review dates recorded.

**No-go rule:** unauthorized access, tenant leakage, unauthorized or duplicate economic effect, unreconciled critical inconsistency, missing mandatory audit evidence, or missing critical test evidence blocks release pending remediation and review. A risk score or aggregate coverage percentage cannot override these failures.

## 11 — Architecture Decision Record — ADR-SEC-014

**Title:** Adopt risk-based, layered, evidence-driven security assurance for enterprise banking systems  
**Status:** Proposed reference decision; requires organization-specific approval  
**Date:** 2026-12-13  
**Decision owners:** architecture, application security, platform security, banking control owner and independent risk authority.

### Context and drivers

The organization operates distributed payment APIs, identity providers, SQL Server, Redis, cloud and Kubernetes infrastructure. Security defects can cause unauthorized financial effects, privacy breaches, operational disruption and loss of assurance. Automated scanners are necessary but cannot establish semantic correctness or deployed identity boundaries. Delivery teams need repeatable tests without sacrificing independent review, performance or release velocity.

### Options considered

| Option | Benefits | Costs and risks | Decision |
|---|---|---|---|
| Scanner-only CI | Fast and easy to automate | Misses business invariants and deployed trust | Reject |
| Periodic manual penetration testing only | Independent contextual findings | Late feedback, sampling and limited repeatability | Reject as sole strategy |
| Exhaustive manual gate for every change | High review visibility | Unscalable, inconsistent, delayed changes | Reject as default |
| Layered risk-based assurance with independent challenge | Early feedback, semantic coverage, attributable release evidence | Infrastructure, ownership and maintenance cost | Adopt |

### Decision

Adopt a versioned threat/control/test register and evidence manifest. Enforce static and dependency gates at build, domain and real-provider tests on changes, authenticated runtime tests on candidate artifacts, independent risk-triggered assessments and operational exercises. Mandatory tenant and financial invariants are non-waivable through ordinary release exceptions. Promote the exact reviewed digest. Test environments must be isolated with synthetic data and written scope; do not use production scanning or chaos without separately authorized controls. Security evidence is protected and retained under policy. Verify remediation independently and continuously reevaluate residual risk.

### Consequences and trade-offs

Positive: faster feedback, fewer common-mode test gaps, reproducible financial correctness evidence, explicit risk ownership, improved incident learning. Negative: test infrastructure cost, longer candidate feedback, reviewer capacity, false positives, fixture maintenance and possible test drift. Mitigate with parallel isolated jobs, risk tiering, deterministic seeds, reusable fixtures, scanner tuning and coverage reviews. Residual risks include unknown vulnerabilities, compromised test pipeline, collusion, cloud drift, provider defects and nonrepresentative workloads. No claim of absolute security is made.

### Acceptance and review triggers

Acceptance requires completed critical traceability, all applicable mandatory gates, reviewed candidate evidence, approved residual-risk record, benchmark and recovery targets, and an operational monitoring plan. Review after material architecture/identity/data-flow changes, significant new threats, incident findings, critical dependency advisories, regulatory changes or evidence expiration. Track metrics without making aggregate percentages substitute for critical assertions. Roll back to a previously verified compatible artifact only after assessing migrations, key compatibility and in-flight payments; do not blindly reverse irreversible postings.

## 12 — Official technical references and handbook integration

### 12.1 Standards, security testing and governance

The following are primary-source entry points. ASVS 5.0.0 and NIST SSDF v1.1 were checked against official pages during preparation. WSTG, tool documentation and other links below are reference entry points; not all were individually retrieved or version-validated. Pin the exact adopted versions and verify URLs/API signatures before implementing the labs. A draft is not equivalent to a final standard.

| Reference | Use |
|---|---|
| [OWASP ASVS](https://owasp.org/projects/ASVS/) and [ASVS downloads](https://asvs.owasp.org/downloads/) | Versioned verification requirements (5.0.0 baseline) |
| [OWASP WSTG](https://owasp.org/www-project-web-security-testing-guide/) | Testing methodology and versioned scenarios |
| [OWASP API Security Top 10](https://owasp.org/API-Security/) | 2023 risk categories and awareness |
| [NIST SP 800-218 SSDF v1.1](https://csrc.nist.gov/pubs/sp/800/218/final) | Final secure development framework baseline |
| [NIST SSDF project](https://csrc.nist.gov/projects/ssdf) | Publication status and updates, including draft revisions |
| [NIST SP 800-115](https://csrc.nist.gov/pubs/sp/800/115/final) | Technical assessment planning and execution |
| [NIST SP 800-61 Rev. 3](https://csrc.nist.gov/pubs/sp/800/61/r3/final) | Incident response and cybersecurity risk management |
| [NIST SP 800-160 Vol. 1 Rev. 1](https://csrc.nist.gov/pubs/sp/800/160/v1/r1/final) | Systems security engineering and assurance |
| [FIRST CVSS](https://www.first.org/cvss/) | Vulnerability severity scoring |
| [CISA Known Exploited Vulnerabilities](https://www.cisa.gov/known-exploited-vulnerabilities-catalog) | Prioritization input |
| [MITRE ATT&CK](https://attack.mitre.org/) | Threat-informed defensive validation |
| [OWASP SAMM](https://owaspsamm.org/) | Software assurance maturity |
| [OAuth 2.0 Security BCP RFC 9700](https://www.rfc-editor.org/rfc/rfc9700) | OAuth security recommendations |
| [JWT BCP RFC 8725](https://www.rfc-editor.org/rfc/rfc8725) | JWT validation best practices |
| [OpenID Connect Core](https://openid.net/specs/openid-connect-core-1_0.html) | OIDC authentication semantics |
| [Singapore MAS technology risk management](https://www.mas.gov.sg/regulation/guidelines/technology-risk-management-guidelines) | Banking risk governance reference; confirm applicability |
| [Singapore PDPC](https://www.pdpc.gov.sg/) | Privacy obligations and guidance; consult privacy/legal owner |

### 12.2 Microsoft, cloud and data platform

| Reference | Use |
|---|---|
| [C# 14 language changes](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14) | Language baseline |
| [.NET 10 changes](https://learn.microsoft.com/en-us/dotnet/core/whats-new/dotnet-10/overview) | Runtime baseline |
| [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) | WebApplicationFactory and test host |
| [ASP.NET Core JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0) | API token validation |
| [ASP.NET Core authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/introduction?view=aspnetcore-10.0) | Policies and resource authorization |
| [EF Core testing](https://learn.microsoft.com/en-us/ef/core/testing/) | Real-provider and test-double trade-offs |
| [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency) | Optimistic concurrency and conflict handling |
| [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions) | Transaction boundaries |
| [SQL Server row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security) | Database isolation |
| [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine) | Database audit verification |
| [Azure managed identities](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview) | Workload identity |
| [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview) | Federation and service accounts |
| [Azure Policy](https://learn.microsoft.com/en-us/azure/governance/policy/overview) | Cloud policy and compliance evaluation |
| [Redis ACL](https://redis.io/docs/latest/operate/oss_and_stack/management/security/acl/) | Redis least privilege |
| [Kubernetes Pod Security Standards](https://kubernetes.io/docs/concepts/security/pod-security-standards/) | Pod policy requirements |
| [Kubernetes NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/) | Network isolation and CNI caveats |

### 12.3 Tools and observability

| Reference | Use |
|---|---|
| [xUnit.net](https://xunit.net/) | .NET test runner and assertions |
| [Testcontainers for .NET](https://dotnet.testcontainers.org/) | Disposable real dependencies |
| [Testcontainers SQL Server module](https://dotnet.testcontainers.org/modules/mssql/) | SQL integration fixtures |
| [Testcontainers Redis module](https://dotnet.testcontainers.org/modules/redis/) | Redis integration fixtures |
| [FsCheck](https://fscheck.github.io/FsCheck/) | Property-based tests and shrinking |
| [Stryker.NET](https://stryker-mutator.io/docs/stryker-net/introduction/) | Mutation testing |
| [OWASP ZAP baseline scan](https://www.zaproxy.org/docs/docker/baseline-scan/) | Scoped passive-first testing |
| [ZAP Automation Framework](https://www.zaproxy.org/docs/automate/automation-framework/) | Controlled automation plans |
| [Grafana k6 thresholds](https://grafana.com/docs/k6/latest/using-k6/thresholds/) | Benchmark pass/fail criteria |
| [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Security metrics and traces |
| [Microsoft .NET metrics instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/metrics-instrumentation) | Metrics API and cardinality considerations |
| [Trivy](https://trivy.dev/latest/docs/) | Vulnerability, secret and misconfiguration scanning |
| [Gitleaks](https://github.com/gitleaks/gitleaks) | Secret scanning |
| [OpenSSF Scorecard](https://securityscorecards.dev/) | Supply chain risk signals |
| [CycloneDX](https://cyclonedx.org/) | SBOM format and ecosystem |
| [SLSA](https://slsa.dev/) | Supply chain provenance framework |

### 12.4 Handbook integration and validation status

Guide 14 consumes the earlier phase's threat modeling, identity, application security, data protection, infrastructure and monitoring decisions. Guide 13's telemetry and incident response controls become executable assurance claims through detection tests and recovery exercises. Feed test failures, production regressions, incident lessons and independent assessment findings into the risk register, threat model and future handbook decisions. Retain ADR-SEC-014 alongside evidence and related architectural decisions; actual release approval remains with accountable organization owners.

**Document validation:** structural checks cover the twelve ordered sections, paired code fences, unique test and gate IDs, and artifact presence. Examples are authored for the stated stack but not compiled or run. Container versions and package patches require local pinning and compatibility verification; Mermaid syntax has not been rendered. No scan, penetration test, deployment, cloud policy evaluation, database migration, benchmark or exercise was executed. Calculations are illustrative and proposed acceptance criteria require stakeholder approval. This is a technical decision guide and lab workbook, not an independently certified security assessment or a complete deployable application.
