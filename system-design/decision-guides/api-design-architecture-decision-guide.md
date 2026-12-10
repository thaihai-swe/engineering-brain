# Backend Engineering Handbook — Guide 06: API Design & Architecture

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10 / ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160) | **Audience:** backend engineers, architects, DBAs, security and SRE teams.

This guide follows Guides 01–05: architecture boundaries, DDD, SOLID, OO/functional design and dependency injection. It also applies the SQL Server handbook's transaction, indexing, integration, security, observability, DevOps and HA/DR principles. Examples use synthetic banking data. No performance measurements or live execution results are claimed. The laboratory accepts a payment instruction, not an actual movement of money; posting belongs to an independently validated ledger workflow.

## 01. Core principles and mental models

An API is a durable contract between independently evolving parties, not a direct view of tables or internal classes. Design around consumer tasks, authorization boundaries, observable outcomes and failure semantics. Distinguish transport success from business success: accepting a payment is different from posting it or settling it. An HTTP timeout is not evidence that a database transaction rolled back.

### Resource vs operation orientation

| Model | Example | Choose when |
|---|---|---|
| Resource-oriented | `GET /v1/payments/123` | Stable identifiable business objects |
| Resource creation | `POST /v1/payments` | Client submits a new instruction |
| Operation resource | `POST /v1/payments/123/cancellations` | Auditable lifecycle transition |
| RPC | `AuthorizePayment` | Explicit domain command or tightly typed internal interface |
| Query interface | GraphQL `payment(id: ...)` | Client-selected graph of read data |

Avoid artificial CRUD for every domain operation. A cancellation is a business decision, not necessarily deletion. Use nouns where they clarify resources; action names are legitimate when the operation is the real contract. Never let clients freely assign a posted or settled status.

### HTTP semantics

| Method | Safe by semantics | Idempotent by semantics | Typical purpose |
|---|---|---|---|
| GET | Yes | Yes | Read representation |
| HEAD | Yes | Yes | GET metadata without response content |
| OPTIONS | Yes | Yes | Discover communication options |
| POST | No | No | Submit command or create resource |
| PUT | No | Yes | Replace representation at known URI |
| PATCH | No | Not guaranteed | Apply partial changes |
| DELETE | No | Yes | Remove resource or association |

Idempotence refers to intended server effect, not identical response codes, logging or timestamps. A second DELETE can return 404. A POST may implement application-level idempotency. A PATCH setting a field can be idempotent; incrementing it is not. GET must not trigger requested financial mutations. HTTP is stateless at the protocol interaction level; services can persist state and maintain sessions if required, but avoid hidden affinity for horizontally scaled APIs.

### Status code contract

| Status | Meaning and design use |
|---|---|
| 200 | Successful response with representation |
| 201 | Resource created; provide Location where appropriate |
| 202 | Accepted, not completed; durable operation/status contract |
| 204 | Success without response content |
| 304 | Conditional GET/HEAD validator matched; no content |
| 400 | Invalid syntax, malformed parameters or documented validation failure |
| 401 | Missing/invalid credentials; authentication challenge |
| 403 | Authenticated but not permitted |
| 404 | Missing resource or deliberately concealed existence |
| 405 | Method unsupported for target; Allow header |
| 409 | Conflict with current state or reused key with different payload |
| 412 | Supplied precondition failed |
| 413 | Content too large |
| 415 | Unsupported media type |
| 422 | Syntactically valid content cannot be processed under chosen contract |
| 428 | Required conditional request absent |
| 429 | Client quota exceeded; Retry-After when meaningful |
| 500 | Unexpected server error; sanitized details |
| 502/503/504 | Upstream error, unavailable capacity or gateway timeout respectively |

### Headers and representations

`Content-Type` describes sent content; `Accept` describes desired response types. `Authorization: Bearer ...` is a credential, never a log field. `Location` identifies created resources or documented operation endpoints. `Retry-After` may be a delay or HTTP date. `ETag` is an opaque representation validator; `If-Match` protects writes and `If-None-Match` enables conditional retrieval. `Cache-Control: no-store` is a sensible default for sensitive account and payment data; shared caches require explicit safe keys and policies. `Vary` declares header-dependent representation selection. `traceparent` propagates tracing context, not authorization. `Idempotency-Key` is an application contract here: specify scope, payload comparison, lifetime and replay behavior explicitly. Never put secrets in URLs.

### REST maturity and hypermedia

Richardson levels are a teaching model, not a compliance score: level 0 uses HTTP as a tunnel, level 1 introduces resources, level 2 uses HTTP methods/status semantics, level 3 adds hypermedia controls. HATEOAS lets a consumer discover available transitions through links with documented relations. Links do not authorize an operation; every transition is rechecked. JSON representation example:

```json
{"id":123,"status":"Pending","links":[{"rel":"self","href":"/v1/payments/123"},{"rel":"cancel","href":"/v1/payments/123/cancellations","method":"POST"}]}
```

The `cancel` relation is a custom contract, not a universal standard. Remove it once cancellation is unavailable. Do not require elaborate hypermedia when consumers need only a stable documented workflow.

## 02. Architecture and internal mechanisms

### Protocols and interaction shapes

REST is an architectural style (commonly HTTP/JSON), GraphQL is a query language and execution model, gRPC is an RPC framework commonly using Protobuf and HTTP/2, and WebSocket is a bidirectional messaging protocol. SSE is a server-to-client event stream over HTTP. These are not equivalent layers and can coexist.

```mermaid
flowchart LR
  Mobile --> BFF[Mobile BFF]
  Partner --> Gateway
  BFF --> Gateway
  Gateway --> REST[REST command API]
  Gateway --> GraphQL[GraphQL read facade]
  REST --> App[Application use cases]
  App --> DB[(SQL Server authority)]
  App --> RPC[gRPC internal service]
  DB --> Relay[Outbox relay]
  Relay --> Broker
  Broker --> Stream[SSE or SignalR gateway]
  Broker --> Hooks[Webhook delivery worker]
  GraphQL --> Read[(Read projections)]
```

Keep authorization at both gateway and service boundaries. A BFF shapes data for a specific channel; it should not independently implement accounting rules. A gateway handles routing, identity policy, quotas and common telemetry, not long-lived business orchestration. Avoid multiplying network hops when a modular monolith can deliver the same requirement.

**REST:** JSON resource representations, cache validators, HTTP semantics and portable public contracts. Prefer explicit command endpoints for sensitive transitions. **GraphQL:** use schema-defined fields, typed inputs, resolver authorization and batching. Limit depth, aliases, complexity, result cardinality and execution time; HTTP request-count quotas alone are insufficient. **gRPC:** strongly typed generated clients; unary, client-streaming, server-streaming and bidirectional calls. Propagate cancellation and deadlines; native browser use often requires gRPC-Web or a gateway, and streaming capabilities differ. **WebSocket:** long-lived bidirectional channel, explicit message schemas, origin checks, bounded queues, reconnect and heartbeat logic. **SSE:** UTF-8 `text/event-stream`, one-way server notifications, event IDs and reconnect; define replay window and resume from Last-Event-ID. Neither streaming method inherently ensures durable delivery. SignalR adds connection/hub abstractions and negotiation, not an exactly-once message broker.

### Request processing pipeline

```mermaid
sequenceDiagram
 participant C as Client
 participant G as Gateway
 participant A as ASP.NET API
 participant S as SQL Server
 C->>G: HTTPS + token + idempotency key
 G->>A: Validated routing and quota
 A->>A: Authenticate, authorize, validate DTO
 A->>S: Atomic request and outbox insert
 S-->>A: Commit or known replay
 A-->>C: 201 + Location
 Note over S,C: A lost response can occur after commit
 C->>A: Retry same key and payload
 A->>S: Read persisted request identity
 S-->>A: Existing resource
 A-->>C: 200 + same resource identity
```

Order middleware intentionally: forwarded headers from trusted proxies, exception handling, HTTPS handling as topology requires, routing, authentication, authorization and endpoint-aware limiting. Choose whether unauthenticated traffic is limited before authentication as an additional edge safeguard. Use cancellation tokens through asynchronous I/O. Do not conflate cancellation of the caller with cancellation of committed work.

### Versioning and compatibility

| Technique | Strength | Trade-off |
|---|---|---|
| URL `/v1/...` | Visible, easy routing | New URLs and docs |
| Query `api-version=` | Explicit selectable contract | Cache/routing configuration |
| Header version | Stable URI | Less visible; Vary/cache complexity |
| Media-type version | Representation-specific | Negotiation complexity |

Additive fields are often compatible only when consumers tolerate unknown fields. New enum values, required inputs, changed defaults, precision, authorization and pagination semantics may break clients even without schema removals. Protobuf field numbers must not be reused; reserve removed names/numbers. GraphQL uses deprecation and parallel fields; removal still requires coordination. Publish migration guides, consumer usage telemetry, sunset dates and overlap windows. Avoid exposing persistence schema changes through EF entities. Deploy backward-compatible database migrations before API contract cutover (SQL handbook Guide 12).

### OpenAPI and delivery style

Contract-first starts with reviewed OpenAPI and generated clients/stubs; code-first derives a document from implementation metadata. Both require compatibility diffing and behavior tests; generated documents do not prove runtime conformance. Pin the OpenAPI version and client-generator versions. ASP.NET Core 10 supports OpenAPI generation with `AddOpenApi` and `MapOpenApi`; built-in generation does not itself provide an interactive UI. Document auth, headers, error variants, numeric precision, pagination and examples. Keep production schema endpoints intentionally exposed or restricted.

Minimal APIs offer compact endpoint groups and explicit use-case handlers; Controllers offer conventions, filters, model binding and `[ApiController]` automatic model validation. .NET 10 Minimal API validation can be enabled via `AddValidation`; the lab uses explicit validation for predictable contracts. Do not choose solely on microbenchmarks.

### Pagination, filters and projections

Offset pagination supports direct page jumps but large offsets may require scanning/skipping many rows; concurrent inserts/deletes can shift results. Keyset pagination uses an ordered boundary and matching index. A cursor is an opaque client contract encoding the boundary, filters, sort, expiry and optionally a snapshot watermark; keyset is the database access strategy underneath it. Use a unique order (timestamp plus ID, or ID alone). Protect cursors with integrity validation, not just Base64. Bind to tenant and filter shape. Never authorize by cursor possession. A stable ordering is not a snapshot: new records and changes can still affect traversal. For exact financial reports use immutable snapshot/versioned datasets or suitable snapshot transactions with controlled lifetime.

```sql
-- Offset (deep page may be costly)
SELECT PaymentId, Amount FROM dbo.Payment
WHERE TenantId = @tenant ORDER BY PaymentId
OFFSET @skip ROWS FETCH NEXT @take ROWS ONLY;
-- Keyset (unique ordering within tenant)
SELECT TOP (@take) PaymentId, Amount FROM dbo.Payment
WHERE TenantId = @tenant AND PaymentId > @last
ORDER BY PaymentId;
```

Whitelist sort fields and filter operators, parameterize values, cap page size, date range and selected fields. Do not concatenate user-provided SQL or expose arbitrary expression execution. Use DTO projections and no-tracking reads. Total counts may be expensive and inconsistent with page reads; return them only when justified.

### ETags and optimistic concurrency

```mermaid
sequenceDiagram
 participant A as Client A
 participant B as Client B
 participant API
 A->>API: GET payment
 API-->>A: ETag v1
 B->>API: PATCH If-Match v1
 API-->>B: 204 (version v2)
 A->>API: PATCH If-Match v1
 API-->>A: 412 Precondition Failed
 A->>API: GET fresh representation
 API-->>A: ETag v2
```

SQL Server `rowversion` is an automatically generated binary change token, not a clock. EF Core `IsRowVersion()` makes it a concurrency token; UPDATE includes the original value. On stale writes EF Core throws `DbUpdateConcurrencyException`. A rowversion can support a strong ETag only if every representation-relevant change changes that token and the representation variant is accounted for. Do not reuse it as validator for a composite response with independently changing related data. HTTP If-Match normally supports a list of strong tags and wildcard; the lab deliberately documents a single strong tag contract. Weak validators are unsuitable for If-Match. Never trust a client-supplied current balance.

### Async request-reply and webhooks

```mermaid
stateDiagram-v2
 [*] --> Pending: durable acceptance
 Pending --> Running: worker lease
 Running --> Succeeded: commit result
 Running --> Failed: terminal rejection
 Running --> Pending: retry after lease expiry
 Pending --> Cancelled: approved cancellation
 Succeeded --> [*]
 Failed --> [*]
 Cancelled --> [*]
```

Long work: persist operation and outbox in one transaction; return 202 with status Location and polling hint. Worker leases must be fenced, and business side effects idempotent. Status endpoint enforces ownership, returns state/result link, and defines retention. A 303 redirect to the final resource is an option after success. Never enqueue only in process memory and call it durable acceptance. A webhook is outbound delivery of a published contract: sign raw bytes with a versioned key, include event ID and timestamp, use constant-time verification, enforce replay windows, acknowledge only after durable inbox insert, and retry with jitter. Protect registration and delivery against SSRF (approved destinations, DNS/IP revalidation, egress restrictions, redirect restrictions). Never promise exactly-once network delivery.

## 03. Capability comparison matrices

| Interface | Direction | Contract | Best fit | Principal risk |
|---|---|---|---|---|
| REST/HTTP | Request-response | OpenAPI/JSON | Public resource APIs | Contract drift, overfetch |
| GraphQL | Query/mutation; subscriptions via transport | GraphQL schema | Client-shaped reads | Expensive resolver graphs |
| gRPC | Unary or streaming | Protobuf | Internal typed RPC | Proxy/browser compatibility |
| WebSocket | Bidirectional | Message schema | Interactive sessions | Connection and buffer pressure |
| SSE | Server to client | Event schema | Progress updates | Replay gaps, proxy buffering |
| Webhook | Server initiated HTTP | Versioned events | Partner notifications | Retries, SSRF, duplicates |
| Async polling | Request-response | Operation resource | Durable jobs | Polling load |

| Pattern | Consistency | Cost | Decision |
|---|---|---|---|
| Synchronous command | Local committed state before response | Request holds resources | Short bounded work |
| Async acceptance | Durable intent now, outcome later | Queue and worker infrastructure | Long or unpredictable work |
| Keyset | Stable order traversal, not snapshot | Low deep-page scan potential | Next/previous navigation |
| Offset | Position-based | Grows with depth | Small lists and page jumps |
| ETag | Compare-and-swap representation | Conflict handling | Editable resources |
| Idempotency key | Replay-safe intended effect | Durable receipt/storage | Retryable commands |
| Gateway | Central policy | Added hop | Cross-cutting edge requirements |
| BFF | Channel-specific interface | Additional deployment | Different client needs |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A[Consumer need] --> B{Long-running command?}
 B -->|Yes| C[Durable operation and 202]
 B -->|No| D{Continuous updates?}
 D -->|One-way| E[SSE or polling]
 D -->|Two-way| F[WebSocket or SignalR]
 D -->|No| G{Typed internal RPC?}
 G -->|Yes| H[gRPC]
 G -->|No| I{Client-shaped graph reads?}
 I -->|Yes| J[GraphQL read facade]
 I -->|No| K[REST resource or command endpoint]
```

```mermaid
flowchart TD
 A[Mutation] --> B{Retry can duplicate effect?}
 B -->|Yes| C[Durable scoped request identity]
 B -->|No| D[Document idempotent semantics]
 C --> E{Editing observed state?}
 D --> E
 E -->|Yes| F[If-Match plus DB concurrency]
 E -->|No| G[Authoritative invariant checks]
 F --> G
 G --> H[Commit local change and outbox atomically]
```

Evaluate mandatory requirements first: client capabilities, data sovereignty, accessibility, authorization, required consistency, business latency and supportability. Then score candidate designs (1–5) against independently agreed weights. Example weights: compatibility 30%, financial correctness 30%, operations 20%, latency 20%. REST scores 5/5/4/3 = 4.4; internal gRPC scores 3/5/3/5 = 4.0 for a public partner scenario. These are illustrative judgments, not benchmarks. Re-evaluate if browser streaming or bandwidth dominates. Never compensate for a failed security or consistency requirement with a higher weighted score.

## 05. Practical implementation examples and laboratories

### Lab A — Setup and boundaries

Use a disposable SQL Server instance/database and .NET 10 SDK. Run the SQL below with an administrator only in the lab; provision a separate least-privilege application identity in real environments. Configure connection strings through user secrets or environment configuration. Pin reviewed patch versions; examples use the 10.0.0 package baseline for reproducibility, not a recommendation to deploy unpatched dependencies.

```bash
dotnet new web -n ApiDecisionLab -f net10.0
cd ApiDecisionLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
dotnet add package Microsoft.AspNetCore.OpenApi --version 10.0.0
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version 10.0.0
dotnet user-secrets init
dotnet user-secrets set 'ConnectionStrings:Bank' '<local SQL connection string>'
```

Suggested production layout: `Bank.Domain` (invariants), `Bank.Application` (use cases/ports), `Bank.Infrastructure` (EF/SQL), `Bank.Api` (HTTP contracts/composition), `Bank.Tests` and `Bank.IntegrationTests`. For copyable lab simplicity the code lives in one project; extract boundaries in Lab J. API uses authenticated JWT tenant and subject claims, not tenant IDs in request bodies. Configure `Auth:Authority` and `Auth:Audience` to an actual trusted development identity provider; issue tokens with `tenant_id` integer, `sub` stable identity and `scope` values. No token issuer is provided. This is a payment instruction API, not a ledger or complete banking security model.

### Lab B — SQL schema and atomic idempotency

```sql
CREATE DATABASE ApiDecisionLab;
GO
ALTER DATABASE ApiDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ApiDecisionLab;
GO
CREATE TABLE dbo.Payment (
 PaymentId bigint IDENTITY PRIMARY KEY,
 TenantId int NOT NULL CHECK (TenantId > 0),
 OwnerId nvarchar(128) COLLATE Latin1_General_100_BIN2 NOT NULL,
 RequestKey uniqueidentifier NOT NULL,
 Amount decimal(19,2) NOT NULL CHECK (Amount > 0),
 Currency char(3) NOT NULL CHECK (Currency = 'SGD'),
 Memo nvarchar(200) NOT NULL DEFAULT N'',
 Status varchar(20) NOT NULL DEFAULT 'Pending'
   CHECK (Status IN ('Pending','Processing','Posted','Rejected','Cancelled')),
 CreatedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 Version rowversion NOT NULL,
 CONSTRAINT UQ_Payment_Request UNIQUE (TenantId, OwnerId, RequestKey)
);
CREATE INDEX IX_Payment_Page ON dbo.Payment(TenantId, OwnerId, PaymentId)
 INCLUDE (Amount, Currency, Status, CreatedAt);
CREATE TABLE dbo.Outbox (
 EventId uniqueidentifier PRIMARY KEY DEFAULT NEWID(),
 PaymentId bigint NOT NULL REFERENCES dbo.Payment(PaymentId),
 EventType varchar(100) NOT NULL,
 Payload nvarchar(max) NOT NULL CHECK (ISJSON(Payload)=1),
 CreatedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 PublishedAt datetime2(3) NULL,
 CONSTRAINT UQ_Outbox_PaymentType UNIQUE(PaymentId, EventType)
);
GO
CREATE OR ALTER PROCEDURE dbo.AcceptPayment
 @TenantId int, @OwnerId nvarchar(128), @RequestKey uniqueidentifier,
 @Amount decimal(19,2), @Currency char(3), @InjectFailure bit = 0
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 IF @@TRANCOUNT <> 0 THROW 50000, 'Procedure owns transaction', 1;
 IF @TenantId IS NULL OR @TenantId <= 0 OR @OwnerId IS NULL OR LEN(@OwnerId)=0
 OR @RequestKey IS NULL OR @Amount IS NULL OR @Amount <= 0
 OR @Currency IS NULL OR @Currency <> 'SGD'
 THROW 50001, 'Invalid payment', 1;
 DECLARE @id bigint, @oldAmount decimal(19,2), @oldCurrency char(3), @created bit=0;
 BEGIN TRY
  BEGIN TRAN;
  -- Unique index supports a serializable key-range lookup for absent keys.
  SELECT @id=PaymentId,@oldAmount=Amount,@oldCurrency=Currency
  FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND OwnerId=@OwnerId AND RequestKey=@RequestKey;
  IF @id IS NOT NULL
  BEGIN
   IF @oldAmount<>@Amount OR @oldCurrency<>@Currency
    THROW 50002, 'Request key reused for different payload', 1;
  END
  ELSE
  BEGIN
   INSERT dbo.Payment(TenantId,OwnerId,RequestKey,Amount,Currency)
   VALUES(@TenantId,@OwnerId,@RequestKey,@Amount,@Currency);
   SET @id=CONVERT(bigint,SCOPE_IDENTITY());
   SET @created=1;
   IF @InjectFailure=1 THROW 50003,'Injected failure',1;
   INSERT dbo.Outbox(PaymentId,EventType,Payload)
   VALUES(@id,'PaymentAccepted.v1',
     (SELECT @id AS paymentId,@TenantId AS tenantId,@Amount AS amount,
       @Currency AS currency FOR JSON PATH,WITHOUT_ARRAY_WRAPPER));
  END;
  COMMIT;
  SELECT @id AS PaymentId,@created AS Created;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Key scope is tenant + authenticated subject + operation (the table is specific to acceptance). The payload consists only of amount and currency. It uses typed canonical comparison rather than raw JSON byte equality. Validate decimal scale before binding to SQL; SQL decimal conversion may round. For other payloads define canonicalization and include every semantic field; immutable request fingerprints and response receipts may be needed. This lab retains payment identity indefinitely; production retention must prevent replay after expiry from duplicating a financial instruction. Never expose the fault flag over HTTP. The database procedure commits before returning; a connection failure after commit leaves outcome unknown, so retry with the same key. No payment has been posted by this procedure.

### Lab C — EF Core model and infrastructure

Create `BankDb.cs`:

```csharp
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;
using System.Data;

public sealed class Payment
{
    public long PaymentId { get; set; }
    public int TenantId { get; set; }
    public string OwnerId { get; set; } = "";
    public Guid RequestKey { get; set; }
    public decimal Amount { get; set; }
    public string Currency { get; set; } = "SGD";
    public string Memo { get; set; } = "";
    public string Status { get; set; } = "Pending";
    public DateTime CreatedAt { get; set; }
    public byte[] Version { get; set; } = [];
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<Payment> Payments => Set<Payment>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var p = b.Entity<Payment>();
        p.ToTable("Payment", "dbo");
        p.HasKey(x => x.PaymentId);
        p.Property(x => x.Amount).HasPrecision(19,2);
        p.Property(x => x.OwnerId).HasMaxLength(128);
        p.Property(x => x.Currency).HasColumnType("char(3)");
        p.Property(x => x.Status).HasColumnType("varchar(20)");
        p.Property(x => x.Memo).HasMaxLength(200);
        p.Property(x => x.CreatedAt).HasColumnType("datetime2(3)");
        p.Property(x => x.Version).IsRowVersion();
    }
}
public sealed record Acceptance(long PaymentId, bool Created);
public sealed class PaymentWriter(string connectionString)
{
    public async Task<Acceptance> Accept(int tenant, string owner, Guid key,
        decimal amount, string currency, CancellationToken ct)
    {
        await using var c = new SqlConnection(connectionString);
        await c.OpenAsync(ct);
        await using var cmd = new SqlCommand("dbo.AcceptPayment", c)
        { CommandType = CommandType.StoredProcedure, CommandTimeout = 15 };
        cmd.Parameters.Add("@TenantId", SqlDbType.Int).Value = tenant;
        cmd.Parameters.Add("@OwnerId", SqlDbType.NVarChar,128).Value = owner;
        cmd.Parameters.Add("@RequestKey", SqlDbType.UniqueIdentifier).Value = key;
        var a = cmd.Parameters.Add("@Amount",SqlDbType.Decimal);
        a.Precision=19; a.Scale=2; a.Value=amount;
        cmd.Parameters.Add("@Currency",SqlDbType.Char,3).Value=currency;
        await using var r = await cmd.ExecuteReaderAsync(ct);
        if (!await r.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return new(r.GetInt64(0),r.GetBoolean(1));
    }
}
```

No `EnsureCreated` or automatic migrations: SQL scripts own schema changes here. `PaymentWriter` is stateless and opens a new connection per operation; connection pooling is independent of DI lifetime. For production enforce column-level update permissions and stored-procedure-only acceptance. EF changes Memo only, using a rowversion predicate; client never controls status.

### Lab D — ASP.NET Core composition, contracts and endpoints

Replace `Program.cs` with the following. Auth policies use both tenant and subject; issuer must be trusted to assert these claims. Owner IDs are case-sensitive at SQL comparison (binary collation), with whitespace prohibited to avoid padded string equality surprises. The example uses integer `after` as a transparent keyset boundary rather than pretending it is a signed opaque cursor. It does not include an actual broker, worker or external payment rail.

```csharp
using System.Security.Claims;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;

var b = WebApplication.CreateBuilder(args);
var cs = b.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("ConnectionStrings:Bank required");
b.Services.AddDbContext<BankDb>(o => o.UseSqlServer(cs));
b.Services.AddSingleton(new PaymentWriter(cs));
b.Services.AddProblemDetails();
b.Services.AddOpenApi();
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
    .AddJwtBearer(o => {
        o.Authority = b.Configuration["Auth:Authority"];
        o.Audience = b.Configuration["Auth:Audience"];
        o.MapInboundClaims = false;
        o.RequireHttpsMetadata = true;
    });
b.Services.AddAuthorization(o => {
    foreach (var permission in new[] { "payments.read", "payments.write" })
        o.AddPolicy(permission, p => p.RequireAuthenticatedUser()
            .RequireAssertion(c => Actor.TryRead(c.User, out _) &&
                c.User.FindAll("scope").SelectMany(x => x.Value.Split(' ',
                   StringSplitOptions.RemoveEmptyEntries)).Contains(permission)));
});
b.Services.AddRateLimiter(o => {
    o.RejectionStatusCode = 429;
    o.AddPolicy("payments", ctx => {
        var key = Actor.TryRead(ctx.User,out var actor)
            ? $"{actor.Tenant}:{actor.Owner}" : "anonymous";
        return RateLimitPartition.GetTokenBucketLimiter(key, _ => new() {
            TokenLimit=20, TokensPerPeriod=10,
            ReplenishmentPeriod=TimeSpan.FromSeconds(1),
            AutoReplenishment=true, QueueLimit=0
        });
    });
    o.OnRejected = async (c, ct) => {
        if (c.Lease.TryGetMetadata(MetadataName.RetryAfter,out var retry))
            c.HttpContext.Response.Headers.RetryAfter =
                Math.Ceiling(retry.TotalSeconds).ToString(System.Globalization.CultureInfo.InvariantCulture);
        await Results.Problem(statusCode:429,title:"Rate limit exceeded")
            .ExecuteAsync(c.HttpContext);
    };
});
var app = b.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.UseRouting();
app.UseAuthentication();
app.UseAuthorization();
app.UseRateLimiter();
app.Use(async (ctx,next) => {
    if (ctx.Request.Path.StartsWithSegments("/v1/payments"))
        ctx.Response.Headers.CacheControl = "no-store";
    await next();
});
if (app.Environment.IsDevelopment()) app.MapOpenApi();
var group = app.MapGroup("/v1/payments").RequireRateLimiting("payments");

group.MapPost("", async (CreatePayment dto, HttpContext h,
    PaymentWriter writer, CancellationToken ct) => {
    var actor = Actor.Read(h.User);
    if (dto.Amount <= 0 || dto.Amount > 99999999999999999.99m ||
        decimal.Round(dto.Amount,2) != dto.Amount || dto.Currency != "SGD")
        return Results.ValidationProblem(new Dictionary<string,string[]> {
            ["amountOrCurrency"]=["Positive SGD amount with at most two decimal places required."] });
    if (!Guid.TryParseExact(h.Request.Headers["Idempotency-Key"].ToString(),"D",out var key)
        || key == Guid.Empty)
        return Results.Problem(statusCode:400,title:"A nonempty UUID Idempotency-Key is required");
    try {
        var result=await writer.Accept(actor.Tenant,actor.Owner,key,dto.Amount,dto.Currency,ct);
        var body=new { paymentId=result.PaymentId };
        return result.Created ? Results.Created($"/v1/payments/{result.PaymentId}",body)
                              : Results.Ok(body);
    } catch (SqlException e) when (e.Number==50002) {
        return Results.Problem(statusCode:409,title:"Idempotency key payload conflict");
    }
}).RequireAuthorization("payments.write").Produces(201).Produces(200)
  .ProducesProblem(409).ProducesValidationProblem();

group.MapGet("/{id:long}", async (long id,HttpContext h,BankDb db,CancellationToken ct) => {
    var a=Actor.Read(h.User);
    var p=await db.Payments.AsNoTracking().SingleOrDefaultAsync(x =>
        x.PaymentId==id && x.TenantId==a.Tenant && x.OwnerId==a.Owner,ct);
    if(p is null) return Results.NotFound();
    var tag=Tag(p.Version);
    h.Response.Headers.ETag=tag;
    // Single-tag or wildcard read contract; weak comparison for If-None-Match.
    var condition=h.Request.Headers.IfNoneMatch.ToString();
    if(condition.Contains(',')) return Results.Problem(statusCode:400,title:"Single validator required in this lab");
    if(condition=="*" || condition==tag || condition=="W/"+tag)
        return Results.StatusCode(304);
    return Results.Ok(new {p.PaymentId,p.Amount,p.Currency,p.Memo,p.Status,p.CreatedAt});
}).RequireAuthorization("payments.read");

group.MapGet("", async (long? after,int? limit,string? status,HttpContext h,
    BankDb db,CancellationToken ct) => {
    var a=Actor.Read(h.User); var take=limit??25; var boundary=after??0;
    if(take<1 || take>100 || boundary<0 ||
       (status is not null && status is not ("Pending" or "Processing" or "Posted" or "Rejected" or "Cancelled")))
        return Results.Problem(statusCode:400,title:"Invalid page parameters");
    var q=db.Payments.AsNoTracking().Where(x=>x.TenantId==a.Tenant &&
        x.OwnerId==a.Owner && x.PaymentId>boundary);
    if(status is not null) q=q.Where(x=>x.Status==status);
    var rows=await q.OrderBy(x=>x.PaymentId).Take(take+1)
        .Select(x=>new {x.PaymentId,x.Amount,x.Currency,x.Status,x.CreatedAt}).ToListAsync(ct);
    var more=rows.Count>take;
    if(more) rows.RemoveAt(take);
    return Results.Ok(new {items=rows,nextAfter=more ? (long?)rows[^1].PaymentId : null});
}).RequireAuthorization("payments.read");

group.MapPatch("/{id:long}/memo", async (long id,ChangeMemo dto,HttpContext h,
    BankDb db,CancellationToken ct) => {
    var a=Actor.Read(h.User);
    if(dto.Memo is null || dto.Memo.Length>200)
        return Results.Problem(statusCode:400,title:"Memo must be at most 200 characters");
    var supplied=h.Request.Headers.IfMatch.ToString();
    if(string.IsNullOrEmpty(supplied)) return Results.Problem(statusCode:428,title:"If-Match required");
    // Narrow lab contract: one strong canonical base64 tag, no wildcard/list.
    if(!TryTag(supplied,out var version))
        return Results.Problem(statusCode:400,title:"One strong ETag required");
    var p=await db.Payments.SingleOrDefaultAsync(x=>x.PaymentId==id &&
        x.TenantId==a.Tenant && x.OwnerId==a.Owner,ct);
    if(p is null) return Results.NotFound();
    if(!p.Version.AsSpan().SequenceEqual(version)) return Results.StatusCode(412);
    if(p.Status!="Pending") return Results.Problem(statusCode:409,title:"Payment is no longer editable");
    p.Memo=dto.Memo;
    // Force a conditional UPDATE even if the value is unchanged.
    db.Entry(p).Property(x=>x.Memo).IsModified=true;
    try { await db.SaveChangesAsync(ct); }
    catch(DbUpdateConcurrencyException) { return Results.StatusCode(412); }
    h.Response.Headers.ETag=Tag(p.Version);
    return Results.NoContent();
}).RequireAuthorization("payments.write");
app.Run();

static string Tag(byte[] v) => "\""+Convert.ToBase64String(v)+"\"";
static bool TryTag(string s,out byte[] v) {
    v=[];
    if(s.Length<2 || s[0]!='"' || s[^1]!='"') return false;
    try { v=Convert.FromBase64String(s[1..^1]); return v.Length==8 && Tag(v)==s; }
    catch(FormatException) { return false; }
}
public sealed record CreatePayment(decimal Amount,string Currency);
public sealed record ChangeMemo(string Memo);
public sealed record Actor(int Tenant,string Owner) {
    public static bool TryRead(ClaimsPrincipal p,out Actor actor) {
        actor=null!;
        var s=p.FindFirst("sub")?.Value;
        if(!int.TryParse(p.FindFirst("tenant_id")?.Value,out var t) || t<=0 ||
           string.IsNullOrEmpty(s) || s.Length>128 || s.Any(char.IsWhiteSpace)) return false;
        actor=new(t,s); return true;
    }
    public static Actor Read(ClaimsPrincipal p) => TryRead(p,out var a) ? a : throw new InvalidOperationException();
}
public partial class Program { }
```

Set `Auth:Authority` and `Auth:Audience` with user secrets; use HTTPS endpoint from your launch configuration. Production must fail startup on absent or invalid auth config, use explicit issuer validation, and consider subject + issuer identity when multiple issuers are allowed. This sample assumes one issuer. Strong ETag here is scoped to one fixed JSON representation contract; if serialization/media variants or representations change, include variant and schema version in validator. Use full standards-aware header parsing for general-purpose clients rather than the narrow lab subset. Avoid logging request/response bodies. Configure no-store also on gateway and earlier errors; sample middleware is downstream of auth/limiting, so those responses require separate policy. ASP.NET Core's default exception handling sanitizes unexpected errors; customize known transient failures only if safe to expose retry instructions and unknown outcome semantics.

### Lab E — HTTP contract experiments

Start `dotnet run` after setting the identity provider and connection configuration. Set shell variables `BASE` to the HTTPS origin and `TOKEN` to a development access token with both scopes. Use the following commands with synthetic data; do not disable TLS verification.

```bash
KEY=fa72cce5-ff65-4b0e-8484-d4af1b2db1e0
curl -i "$BASE/v1/payments" -H "Authorization: Bearer $TOKEN" \
  -H "Idempotency-Key: $KEY" -H 'Content-Type: application/json' \
  -d '{"amount":125.00,"currency":"SGD"}'
# Repeat exactly: expect 200, same paymentId, one outbox event.
# Change amount to 126.00 with same key: expect 409.
# Change amount to 0 or 1.234 with a fresh key: expect 400.
# Substitute returned paymentId in the next commands.
ID=1
curl -i "$BASE/v1/payments/$ID" -H "Authorization: Bearer $TOKEN"
# Copy the complete quoted ETag from the response into TAG.
curl -i "$BASE/v1/payments/$ID/memo" -X PATCH \
  -H "Authorization: Bearer $TOKEN" -H "If-Match: $TAG" \
  -H 'Content-Type: application/json' -d '{"memo":"Invoice 42"}'
# Expect 204 and new ETag. Repeat with original TAG: 412.
curl -i "$BASE/v1/payments?limit=10&after=0&status=Pending" \
  -H "Authorization: Bearer $TOKEN"
```

Use a second authorized token from another tenant, and then another subject in the same tenant; both must receive 404 for the first actor's payment and must not see it in lists. An unauthenticated request should get 401. A valid read-only token attempting POST should get 403. Check the generated OpenAPI at `/openapi/v1.json` in Development (default document name). Metadata in the lab is deliberately partial: add header definitions, security schemes, precise schemas and responses before publication. Do not expose test fault flags or credentials in public docs.

### Lab F — Transaction and concurrency failure injection

Use SQL directly in a disposable database. Run the following before/after assertions with unused request keys. Expect one committed instruction for the repeated key and zero rows for the fault key. The SQL client may report error 50003; handle it in the script deliberately.

```sql
DECLARE @key uniqueidentifier = NEWID(), @bad uniqueidentifier = NEWID();
EXEC dbo.AcceptPayment 1,N'lab-user',@key,125.00,'SGD';
EXEC dbo.AcceptPayment 1,N'lab-user',@key,125.00,'SGD';
IF (SELECT COUNT(*) FROM dbo.Payment WHERE TenantId=1 AND OwnerId=N'lab-user' AND RequestKey=@key)<>1
 THROW 50100,'Duplicate instruction',1;
IF (SELECT COUNT(*) FROM dbo.Outbox o JOIN dbo.Payment p ON p.PaymentId=o.PaymentId
    WHERE p.TenantId=1 AND p.OwnerId=N'lab-user' AND p.RequestKey=@key)<>1
 THROW 50101,'Incorrect event count',1;
BEGIN TRY
 EXEC dbo.AcceptPayment 1,N'lab-user',@bad,10.00,'SGD',1;
 THROW 50102,'Expected injected fault',1;
END TRY
BEGIN CATCH
 IF ERROR_NUMBER()<>50003 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM dbo.Payment WHERE TenantId=1 AND OwnerId=N'lab-user' AND RequestKey=@bad)
 THROW 50103,'Partial commit',1;
```

Two-session experiment: select the same fixed unused request key in two independent sessions, then call the procedure concurrently with the same actor and amount. One should create and the other replay; a deadlock victim, if observed, must retry with the same key. Verify unique row and outbox counts after both complete. Repeat with different amounts: one accepted, other conflict (or transient failure followed by conflict). For stale ETag testing issue two GETs then two concurrent PATCHes using the same ETag, expecting exactly one successful update, the other 412. Check the actual stored memo. For lost acknowledgement testing in a harness, discard the successful POST response, retry and verify the same identifier; additionally test network interruption with a controlled proxy in an isolated environment. Do not confuse a simulated dropped response with an actual socket-level fault.

### Lab G — Cursor integrity, filtering and query plans

Production cursor design: use ASP.NET Core Data Protection with a dedicated purpose, shared persisted key ring across replicas, encrypted key storage and rotation. Serialize a versioned payload `(tenant, subject, status, lastId, expiresAt)`; protect it, then unprotect and compare scope and expiry before using the boundary. Treat invalid tokens as 400 without revealing cryptographic errors. An illustrative implementation (add to a class file):

```csharp
using Microsoft.AspNetCore.DataProtection;
using System.Text.Json;
public sealed record PageCursor(int Tenant,string Owner,string? Status,long LastId,DateTimeOffset Expires);
public sealed class CursorCodec(IDataProtectionProvider provider)
{
    private readonly IDataProtector protector=provider.CreateProtector("payments.cursor.v1");
    public string Encode(PageCursor cursor)=>protector.Protect(JsonSerializer.Serialize(cursor));
    public PageCursor Decode(string token)=>JsonSerializer.Deserialize<PageCursor>(protector.Unprotect(token))
        ?? throw new InvalidOperationException("Invalid cursor");
}
```

Register `AddDataProtection()` and `AddSingleton<CursorCodec>()`. At the endpoint cap token length, catch cryptographic/JSON failures, enforce expiry and actor/filter match, and return the next protected cursor instead of `nextAfter`. The simple lab endpoint remains unchanged until this extension is applied. Sort is fixed ascending ID. For arbitrary allowed sorts, use separate expression branches and corresponding indexes; always append a unique tie-breaker. Field selection example: define `view=summary|detail` and return a typed DTO for each, with distinct validators. Never expose arbitrary entity properties or sensitive fields.

Benchmark with representative data, not production customer records. Generate 100,000 synthetic payments via direct insert in an isolated benchmark copy (not through business acceptance; no outbox expected for these artificial rows). Use separate actor `benchmark` and tenant 99.

```sql
WITH n AS (SELECT TOP (100000) ROW_NUMBER() OVER(ORDER BY (SELECT NULL)) AS i
 FROM sys.all_objects a CROSS JOIN sys.all_objects b)
INSERT dbo.Payment(TenantId,OwnerId,RequestKey,Amount,Currency)
SELECT 99,N'benchmark',NEWID(),CAST(i%1000+1 AS decimal(19,2)),'SGD' FROM n;
DECLARE @boundary bigint;
SELECT @boundary=PaymentId FROM dbo.Payment WHERE TenantId=99 AND OwnerId=N'benchmark'
ORDER BY PaymentId OFFSET 89999 ROWS FETCH NEXT 1 ROW ONLY;
SET STATISTICS IO,TIME ON;
SELECT PaymentId,Amount FROM dbo.Payment WHERE TenantId=99 AND OwnerId=N'benchmark'
ORDER BY PaymentId OFFSET 90000 ROWS FETCH NEXT 25 ROWS ONLY;
SELECT TOP (25) PaymentId,Amount FROM dbo.Payment WHERE TenantId=99 AND OwnerId=N'benchmark'
AND PaymentId>@boundary ORDER BY PaymentId;
SET STATISTICS IO,TIME OFF;
```

Compare actual plan seeks/scans, rows read vs returned, logical reads, CPU and elapsed time. The boundary lookup is setup for a cursor already known by the caller, not part of each keyset request. Compare result identity and plan quality; do not assert universal speedups. Use a fresh benchmark database or remove synthetic data before repeating. Filtered status pages may require `(TenantId,OwnerId,Status,PaymentId)` depending on workload; measure write costs too.

### Lab H — Protocol alternatives (independent extensions)

**gRPC:** create a separate `dotnet new grpc -n BankRpc -f net10.0` project; pin generated template dependencies. Contract example:

```protobuf
syntax = "proto3";
option csharp_namespace = "BankRpc";
package bank.v1;
service PaymentQueries {
  rpc GetPayment(GetPaymentRequest) returns (PaymentReply);
}
message GetPaymentRequest { int64 payment_id = 1; }
message PaymentReply { int64 payment_id = 1; int64 amount_minor = 2; string currency = 3; string status = 4; }
```

Register `AddGrpc`, map the generated service implementation with `MapGrpcService`, enforce authenticated actor filtering just as for REST, pass `ServerCallContext.CancellationToken`, map missing resources to `StatusCode.NotFound`. Use integer minor units only with explicit currency precision and overflow checks (SQL decimal(19,2) can exceed Int64 minor units; cap contract range or use a documented decimal string). Do not send financial values as double. Test deadlines, cancellation, authorization, message size and compatibility; preserve field numbers. For streaming use bounded batches and per-message backpressure.

**GraphQL:** schema illustration for a read-only facade (requires a separately selected GraphQL server library; not built into ASP.NET Core):

```graphql
type Payment { id: ID!, amount: String!, currency: String!, status: String! }
type PaymentPage { items: [Payment!]!, nextCursor: String }
type Query { payments(first: Int!, after: String): PaymentPage! }
```

Implement resolver with the same application query and actor scope; enforce max first=100 and query complexity budget, and use batching for related fields. Test aliases, nested selection, introspection policy, excessive complexity and partial-data error semantics. GraphQL's HTTP 200 can contain execution errors; clients must inspect the response. Keep mutations behind the same command service, not direct writes from field resolvers.

**SSE:** .NET 10 offers `TypedResults.ServerSentEvents` for asynchronous streams. The following development illustration emits synthetic ticks only; it does not expose account state. Register in the authenticated API before `app.Run()` and add the helper as a top-level local function. Real events require scoped durable replay, per-actor limits and a bounded stream lifetime.

```csharp
app.MapGet("/v1/demo-events", (CancellationToken ct) =>
    TypedResults.ServerSentEvents(Ticks(ct), "tick"))
    .RequireAuthorization("payments.read");

static async IAsyncEnumerable<string> Ticks(
    [System.Runtime.CompilerServices.EnumeratorCancellation] CancellationToken ct)
{
    for(int i=0;i<5;i++) {
        yield return $"tick-{i}";
        await Task.Delay(TimeSpan.FromSeconds(1),ct);
    }
}
```

Test via `curl -N` with authorization. Proxy buffering, idle timeouts and token expiry must be addressed. For replay, emit explicit IDs and honor authorized Last-Event-ID; this demo has no replay guarantee.

**WebSocket:** use a bounded message size and authenticated handshake; native browser clients cannot freely set Authorization headers for a WebSocket constructor. Prefer SignalR where supported; handle negotiated token transport carefully and suppress query-string logging. A minimal SignalR setup (add before Build and Run respectively):

```csharp
// Before Build:
b.Services.AddSignalR(o => o.MaximumReceiveMessageSize=16*1024);
// Before Run:
app.MapHub<StatusHub>("/hubs/status").RequireAuthorization("payments.read");
// Type declaration after top-level statements:
public sealed class StatusHub : Microsoft.AspNetCore.SignalR.Hub
{
    public string Ping() => "pong";
}
```

This only demonstrates authenticated connectivity. Never join a tenant/payment group solely because a client supplies a group name. Use a server-authorized subscription mapping. Test disconnections, slow consumers, cancellation, reconnect, message-size caps and cross-origin restrictions. Avoid holding DbContext across connection lifetime; create bounded work scopes. A SignalR client is not a raw WebSocket client.

### Lab I — Durable operation and webhook design

An export or settlement request can use `POST /v1/exports`, `202 Location: /v1/operations/{id}`, `Retry-After: 3`; status resource includes `state`, timestamps, sanitized error code and result URL on success. Persist the operation with a unique actor-scoped request key and outbox atomically (adapt Lab B), then let a worker claim through conditional UPDATE on state/lease generation. Every terminal update checks the generation. An expired lease permits another worker; fencing and idempotent effects are mandatory. Store durable results before publishing completion. Do not use Task.Run in an HTTP handler as reliable scheduling.

Webhook signing example for interoperable contract `v1:<unix-seconds>:<event-id>:<raw-body>` (key is secret random bytes; bytes are the exact transmitted content):

```csharp
using System.Security.Cryptography;
using System.Text;
static byte[] Sign(byte[] secret,long unixSeconds,Guid eventId,byte[] body)
{
    var prefix=Encoding.UTF8.GetBytes(FormattableString.Invariant($"v1:{unixSeconds}:{eventId:D}:"));
    return HMACSHA256.HashData(secret,[..prefix,..body]);
}
```

Receiver verifies timestamp and key ID, parses fixed-length signature bytes, recomputes on original bytes, uses `CryptographicOperations.FixedTimeEquals`, and records unique `(producer,eventId)` with local effects in one transaction. Time window limits replay of captured signatures but does not replace deduplication. Delivery retries may use a new timestamp/signature while preserving event ID. Test wrong key, modified body, stale timestamp, duplicate event, lost acknowledgement, endpoint timeout and dead-letter replay. This is a signing fragment, not a full delivery service; egress, rotation, durable scheduler and SSRF controls are essential.

### Lab J — Architecture and automated testing

Extract application contracts to `Bank.Application`, EF mapping and writer to `Bank.Infrastructure`, HTTP DTOs and policies to `Bank.Api`. Domain must not reference ASP.NET Core, EF Core or SqlClient. API composition root may reference infrastructure; other API code uses application ports. Use project-reference allowlists in CI and namespace/dependency inspection for forbidden edges. Example assembly-level xUnit assertion after extraction:

```csharp
[Fact]
public void Domain_has_no_infrastructure_dependencies()
{
    var refs=typeof(Bank.Domain.DomainMarker).Assembly.GetReferencedAssemblies();
    Assert.DoesNotContain(refs,r=>r.Name!.StartsWith("Microsoft.EntityFrameworkCore") ||
        r.Name.StartsWith("Microsoft.AspNetCore") || r.Name.StartsWith("Bank.Infrastructure") ||
        r.Name.StartsWith("Microsoft.Data.SqlClient"));
}
```

Create `DomainMarker` in the extracted domain project; add xUnit and project references. Assembly inspection cannot detect every violation (reflection, shared data, transitive references); supplement with source/project analysis. For integration tests use `Microsoft.AspNetCore.Mvc.Testing` 10.x, `WebApplicationFactory<Program>`, a real isolated SQL Server database seeded from Lab B, and a test authentication handler registered via `ConfigureTestServices`. Test auth separately with real signed tokens and issuer validation; fake auth is not proof of security. Start fresh database per test suite or use unique keys and actors. Do not wrap the procedure in a test transaction because it owns its own transaction. Assert HTTP status, headers, body, database row counts and outbox effects. Delete the lab database only after confirming name and no valuable data; no destructive cleanup should run automatically.

## 06. Enterprise scenarios and architecture decisions

| Scenario | Interface | Invariant / verification |
|---|---|---|
| Retail payment submission | REST POST, idempotency key | One durable instruction per authorized request |
| Account inquiry | REST GET or GraphQL | Actor ownership, freshness, no shared cache leaks |
| Ledger posting | Internal command/gRPC | Balanced postings per currency, atomic debit/credit |
| Edit pending payment memo | PATCH with If-Match | No lost update; reject invalid lifecycle |
| Large statement export | Async 202 + operation | Durable acceptance, scoped download, expiry |
| Payment status updates | SSE / SignalR | Authorized subscriptions and replay policy |
| Partner settlement notification | Webhooks | Signed event, durable receiver dedupe |
| Mobile aggregation | BFF | Channel shaping without copying core rules |
| Third-party integration | Gateway + ACL | Stable published contracts and semantic translation |

Financial posting must be separately atomic with ledger journal, entries, balance changes and outbox. Use decimal with explicit currency and rounding rules. No retry may generate a second debit; external rails use their own stable request IDs and reconciliation after ambiguous outcomes. A payment status is a workflow state, not proof of final settlement. Keep read projections marked with freshness/watermark, not authoritative for overdraft checks. Model compensation as new authorized entries rather than destructive ledger edits. Apply SQL Server HA/DR, access control, backup restore tests and per-identity reconciliation to accepted instructions and receipts.

```mermaid
flowchart LR
 Client --> Edge[API gateway]
 Edge --> API[Payment module]
 API --> P[(Payment and outbox)]
 P --> Relay
 Relay --> Q[Broker]
 Q --> Ledger[Ledger worker]
 Ledger --> L[(Journal and postings)]
 L --> Reconcile[Reconciliation]
 P --> Reconcile
 Q --> Projection[Read projection]
 Projection --> Query[Read API]
```

The worker and ledger are conceptual, not implemented in the API lab. In a modular monolith they can share a database with ownership enforced by schemas and permissions; independent services own separate stores and use asynchronous contracts. Only introduce network boundaries when independence, scale or security justifies them. For migration use expand-contract across both database and API schema. Data residency review includes gateway logs, backups, traces, caches, webhooks and analytics, not only the primary database.

## 07. Performance, security and operations

### Capacity and backpressure

Use Little's Law for stable mean throughput: concurrent requests L = arrival rate × mean duration. At 800 requests/s and 150 ms mean duration, L=120. If 40% are database writes, 320 writes/s; mean connection occupancy of 35 ms yields about 11.2 busy write connections, before reads, variance and headroom. A 20 KiB average response at 800/s is 15.625 MiB/s payload, excluding TLS and protocol overhead. A queue receiving 500/s and draining 400/s grows 100/s or 6,000/min; adding queue capacity only delays failure. A 30,000-message backlog drains in 300 seconds at 100/s spare capacity. These are estimates, not measured results.

Rate limiting constrains accepted traffic; throttling may delay or reject; backpressure propagates downstream capacity constraints upstream. Token bucket permits bursts within capacity; fixed/sliding windows enforce quotas; concurrency limiting bounds active work. Use bounded queues with short queue deadlines or immediate rejection. Return 429 for caller quota and 503 for service capacity where appropriate. Respect Retry-After, exponential backoff with jitter, overall deadline and retry budget. Never retry arbitrary non-idempotent POST. In-process limiters are per replica; global budgets need gateway/distributed coordination. Avoid high-cardinality limiter partitions and consider cleanup/abuse controls. Streaming requires per-connection limits and bounded outgoing buffers, not just request quotas.

### Security architecture

OAuth 2.0 access tokens authorize API calls; OpenID Connect adds identity for clients. Do not accept ID tokens as access tokens. Validate signature, allowed algorithm, issuer, audience, lifetime and intended token type as applicable. Authorization checks scopes/roles AND object ownership; claims must derive from trusted issuer. Use managed identity or workload identity for service access where available. Require TLS, rotate keys, store secrets in approved vault, restrict inbound/egress, use least privilege. CORS is a browser policy, not authentication; CSRF protection matters when credentials are automatically attached (cookies). Bearer tokens in explicit headers have different CSRF exposure but still require XSS defenses. Prevent mass assignment with DTOs, SQL injection via parameterization, excessive data exposure with explicit projections, BOLA via actor-scoped predicates and consistent policy. Limit request body size, JSON depth, GraphQL complexity, upload size and timeouts. Do not expose stack traces or token contents; redact PII, memo and payment details. Use strong tenant boundaries and separate privileged operations with audit and approvals.

### Benchmark plan

Establish release artifact, environment, database size/distribution, indexes, auth overhead, connection pools, replica count and tool versions. Use a load generator with arrival-rate control to avoid coordinated omission. Compare baseline and candidate with equal request mix, warmup, steady phase and cool down; repeat at least three times and report variation. Include cold startup, burst, sustained saturation, 429 behavior, database contention, retry amplification, streaming slow consumers and recovery. Record p50/p95/p99 latency, throughput, errors by status, CPU, allocations, GC, active requests, DB connections, logical reads, log rate, waits, queue lag and outbox age. Separate expected 409/412/429 from unexpected 5xx and report all. Validate payment identities and outbox cardinality after load. Example illustrative objectives: p95 read <200 ms, p95 acceptance <300 ms at 800/s, unexpected 5xx <0.1%, no duplicate financial effects. Agree with stakeholders; never infer SLO attainment from averages.

| Experiment | Baseline | Candidate | Evidence |
|---|---|---|---|
| Deep offset vs keyset | TBD | TBD | Actual plan + logical reads |
| REST vs internal gRPC | TBD | TBD | Equivalent business payload / TLS |
| Controller vs Minimal API | TBD | TBD | Same middleware and database |
| Rate limit saturation | TBD | TBD | 429, queue time, successful throughput |
| Lost acknowledgement retry | TBD | TBD | One instruction / event |
| Database latency injection | TBD | TBD | p99, timeouts, queue growth |

### Observability and incident response

Propagate W3C trace context across API, database and messaging; use OpenTelemetry traces, structured logs and metrics. Low-cardinality dimensions: route template, method, status class, dependency, version. Do not tag metrics with payment ID, token or tenant by default. Audit records use controlled access and retention; do not rely on sampled traces for financial proof. Track availability and latency by critical operation, not global averages. Alert on SLO burn rate and backlog age; correlate Query Store, waits and database blocking before tuning.

| Incident | Immediate action | Recovery evidence |
|---|---|---|
| 5xx spike | Stop rollout, inspect traces and dependencies | SLO recovers, no partial effects |
| Duplicate payment suspicion | Fence affected workflow, preserve receipts | Reconcile identities and ledger entries |
| Database timeout | Shed load, inspect waits/pool, bound retries | Stable latency, same-key recovery |
| 412 surge | Check client freshness / version rollout | No lost updates |
| 429 surge | Review quotas and abuse, protect capacity | Fairness, queue bounded |
| Outbox lag | Inspect worker leases and broker; don't delete rows | Publish replay and dedupe evidence |
| Credential leakage | Revoke/rotate, contain access, preserve audit | Validated new keys and incident review |
| Webhook failures | Pause offending target, retry budget, DLQ | Signed replay and inbox counts |

## 08. Best practices and anti-patterns

| Anti-pattern | Corrective action |
|---|---|
| API mirrors database tables | Model consumer tasks and explicit DTOs |
| GET mutates financial state | Use authorized command methods |
| Every response is 200 | Use status semantics and documented errors |
| Return 202 before persistence | Commit operation and durable intent first |
| Retry POST with fresh key | Preserve request identity on ambiguous outcomes |
| Key only in memory | Enforce durable uniqueness across replicas |
| Idempotency key shared globally | Scope by tenant/subject/operation |
| Ignore payload differences | Compare canonical semantic request |
| Expire key while effects remain | Define replay protection and retention |
| ETag check only in application | Add atomic database concurrency predicate |
| rowversion treated as timestamp | Use opaque change token |
| Weak ETag used for If-Match | Require strong validator |
| Unbounded pagination | Cap page size and query complexity |
| Nonunique page order | Add unique tie-breaker |
| Base64 cursor assumed secure | Protect integrity and validate actor/filter |
| Arbitrary sort SQL | Allowlist and parameterize |
| EF entity as response | Project explicit authorized fields |
| Client supplies tenant identity | Derive trusted actor from identity context |
| Gateway-only authorization | Enforce service object-level policy |
| CORS assumed authentication | Validate tokens and object access |
| JWT payload decoded but not validated | Validate issuer, audience, signature and expiry |
| Unlimited retry loops | Bound attempts and deadlines, add jitter |
| Queue without capacity limit | Apply backpressure and shedding |
| GraphQL depth alone as defense | Budget aliases, complexity, results and time |
| WebSocket unlimited buffering | Bound queues and disconnect slow consumers |
| Webhook URL arbitrary egress | SSRF controls and approved registration |
| Webhook sent before commit | Use durable outbox |
| Publish exactly-once promise | Assume duplicates and dedupe locally |
| Breaking changes without versioning | Compatibility checks and migration window |
| Log tokens and payloads | Redact and enforce retention |
| Benchmark only happy path | Include faults, saturation and correctness |
| Gateway implements financial rules | Keep invariants in owning domain |

## 09. Testing and validation

Test behavior at the lowest meaningful layer, then verify transport/database boundaries with realistic infrastructure. Contract tests confirm shape and semantics; unit tests cannot prove SQL locking or JWT signature validation. Include automated schema diff and consumer contract checks in PR gates; compare generated OpenAPI with approved artifact and test actual runtime behavior. Use isolation and synthetic data; performance results must not contain sensitive payment data.

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Valid POST | 201, Location, one instruction/event |
| T02 | Repeat identical key | 200, same ID, counts unchanged |
| T03 | Reuse key with altered amount | 409, original amount unchanged |
| T04 | Zero, negative, excessive scale | 400, no write |
| T05 | Missing/invalid key | 400, no write |
| T06 | Concurrent same-key POST | One identity; retry transient failures |
| T07 | Inject failure after insert | No instruction/outbox |
| T08 | Discard committed response | Replay same identity |
| T09 | No token | 401 |
| T10 | Wrong audience/issuer/expired token | 401 |
| T11 | Missing write scope | 403 |
| T12 | Other tenant GET/PATCH | 404, no data/change |
| T13 | Other subject same tenant | 404, no list leak |
| T14 | Conditional GET matching tag | 304, no response body |
| T15 | PATCH absent precondition | 428 |
| T16 | PATCH stale tag | 412, no lost update |
| T17 | Two simultaneous PATCHes | One update, one 412 |
| T18 | PATCH nonpending payment | 409 |
| T19 | Invalid limit/sort/filter | Rejected according to contract |
| T20 | Multiple pages | Unique order, no duplicates in static data |
| T21 | Tampered/expired protected cursor | 400 (cursor extension) |
| T22 | Cursor from another actor | Rejected (cursor extension) |
| T23 | Burst above quota | 429, bounded queue |
| T24 | Invalid media type/malformed JSON | Documented 4xx |
| T25 | Server failure | Sanitized Problem Details, trace correlation |
| T26 | Async worker crash | Durable operation resumes safely (extension) |
| T27 | Webhook signature/replay | Reject tamper; one local effect (extension) |
| T28 | GraphQL expensive query | Bounded rejection (extension) |
| T29 | gRPC deadline | Cancellation propagated (extension) |
| T30 | Slow stream/reconnect | Bounded memory, documented replay (extension) |
| T31 | API schema compatibility | Approved diff and old consumer passing |
| T32 | Architecture forbidden reference | CI failure |
| T33 | Restore backup and replay | Receipts/outbox reconciled |
| T34 | Sustained load and burst | Agreed SLO, correct committed effects |

Test status/headers as well as data; no-content responses must not include JSON payload. For load testing, generate a new idempotency key for each intended operation, keep the same key for retries, and avoid conflating replay throughput with creation throughput. Record expected vs actual separately. Fault injection, chaos and failover tests run only with explicit test-environment approval and recovery controls. Production rollout uses canary, monitoring and rollback/roll-forward strategy; incompatible database rollback can destroy data, so preserve compatibility and prefer verified forward fixes.

## 10. Production readiness checklist

- [ ] Resource and command semantics reviewed with domain owners.
- [ ] Acceptance, posting and settlement states unambiguous.
- [ ] HTTP method/status/header contract documented.
- [ ] Request and response schemas versioned.
- [ ] OpenAPI validated and compared with approved artifact.
- [ ] Consumer compatibility and deprecation policy tested.
- [ ] Explicit DTOs prevent mass assignment and disclosure.
- [ ] Auth config validated at startup; trusted issuer/audience enforced.
- [ ] Object-level authorization tested for every operation.
- [ ] Tenant/subject routing is trusted and consistent across stores.
- [ ] Secrets stored outside source and rotated.
- [ ] TLS and trusted proxy configuration verified.
- [ ] CORS/CSRF policies appropriate to credential transport.
- [ ] Input size, depth, time and complexity limits enforced.
- [ ] Durable idempotency identity and retention reviewed.
- [ ] Payload conflict and ambiguous commit tests pass.
- [ ] Atomic persistence and outbox invariants verified.
- [ ] ETag representation scope and concurrency tests pass.
- [ ] Page order/index/filter bounds validated.
- [ ] Protected cursor scope, expiry and shared key ring verified if used.
- [ ] Global and per-instance quotas coordinated.
- [ ] Queue capacity, timeout and retry budgets tested.
- [ ] Streaming lifetime, authorization and slow-consumer policy tested.
- [ ] Webhook signing, dedupe, egress and replay verified if used.
- [ ] Asynchronous operation durability, leases and retention verified.
- [ ] Structured error responses sanitized; correlation available.
- [ ] Observability and audit retention approved.
- [ ] Benchmark and failure tests meet agreed SLOs.
- [ ] Database permissions, indexes, migrations and recovery tested.
- [ ] Backup restore includes idempotency and outbox reconciliation.
- [ ] Deployment canary and rollback/roll-forward rehearsed.
- [ ] Operational ownership, incident runbooks and escalation approved.
- [ ] Financial invariants independently reconciled by record identity.
- [ ] Data residency, retention and privacy requirements reviewed.

## 11. Architecture Decision Record

**ADR-BE-006 — Public banking API contracts and reliable command processing**

Status: Proposed. Context: multiple web/mobile/partner consumers, SQL Server transactional authority, changing contracts and retry-prone networks. Decision: public REST/JSON versioned routes; Minimal APIs with explicit application handlers by default; controllers permitted where conventions improve maintainability. Use OpenAPI as reviewed contract, typed DTOs, JWT bearer authorization plus object ownership, bounded queries and stable keyset order. Require durable idempotency for payment submission and strong conditional writes for editable representations. Atomic acceptance/outbox; separate posting workflow. Use asynchronous operation resources for long work, optional BFF for channel differences, gRPC for justified internal RPC, GraphQL for justified bounded read composition, SSE/SignalR for authorized updates, and signed webhooks for partners. Keep gateway policies separate from business invariants.

Alternatives: all-RPC public surface (less portable), GraphQL-only (command and cache complexity), synchronous long jobs (timeouts), in-memory idempotency (unsafe across replicas), microservice-per-resource (unnecessary operational complexity). Consequences: durable storage and key retention cost, stricter client behavior, version overlap maintenance, concurrency conflict handling and real operational ownership. Benefits: predictable effects, compatibility, bounded resource usage and auditability. Revisit when consumer mix, throughput, team ownership or regulatory requirements materially change. Acceptance evidence: tests T01–T34 as applicable, measured SLOs, security review and restore reconciliation. No exception to financial invariants is permitted solely for latency.

Reusable ADR template:

```markdown
# ADR-BE-NNN — Decision title
Status: Proposed / Accepted / Superseded
Context and business invariants:
Constraints and consumer requirements:
Options and evidence:
Decision and rationale:
Security, consistency and operational consequences:
Migration and recovery strategy:
Validation evidence and owners:
Review triggers and supersedes:
```

## 12. Official Microsoft references and further reading

Core sources surfaced during research; version-specific links target .NET 10 where appropriate. Additional official documentation links are provided for continued study (not individually live-verified).

1. [RESTful web API design](https://learn.microsoft.com/en-us/azure/architecture/best-practices/api-design)
2. [RESTful web API implementation](https://learn.microsoft.com/en-us/azure/architecture/best-practices/api-implementation)
3. [Microservices API design](https://learn.microsoft.com/en-us/azure/architecture/microservices/design/api-design)
4. [Asynchronous Request-Reply pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/asynchronous-request-reply)
5. [Background jobs](https://learn.microsoft.com/en-us/azure/architecture/best-practices/background-jobs)
6. [What's new in ASP.NET Core 10](https://learn.microsoft.com/en-us/aspnet/core/release-notes/aspnetcore-10.0?view=aspnetcore-10.0)
7. [Minimal APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis?view=aspnetcore-10.0)
8. [API error handling](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling-api?view=aspnetcore-10.0)
9. [OpenAPI generation](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis/openapi?view=aspnetcore-10.0)
10. [Minimal API responses](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis/responses?view=aspnetcore-10.0)
11. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
12. [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
13. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
14. [EF Core DbContext configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
15. [EF Core pagination](https://learn.microsoft.com/en-us/ef/core/querying/pagination)
16. [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
17. [JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
18. [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
19. [ASP.NET Core gRPC](https://learn.microsoft.com/en-us/aspnet/core/grpc/aspnetcore?view=aspnetcore-10.0)
20. [WebSockets](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/websockets?view=aspnetcore-10.0)
21. [SignalR introduction](https://learn.microsoft.com/en-us/aspnet/core/signalr/introduction?view=aspnetcore-10.0)
22. [Backend for Frontends pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/backends-for-frontends)
23. [Gateway Aggregation pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/gateway-aggregation)
24. [Azure API Management overview](https://learn.microsoft.com/en-us/azure/api-management/api-management-key-concepts)
25. [Integration testing in ASP.NET Core](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
26. [ASP.NET Core Data Protection](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/introduction?view=aspnetcore-10.0)
27. [SQL Server rowversion](https://learn.microsoft.com/en-us/sql/t-sql/data-types/rowversion-transact-sql)
28. [C# 14 what's new](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14)

Normative companion references: [HTTP semantics RFC 9110](https://www.rfc-editor.org/rfc/rfc9110), [Problem Details RFC 9457](https://www.rfc-editor.org/rfc/rfc9457), [Additional HTTP status codes RFC 6585](https://www.rfc-editor.org/rfc/rfc6585), [OpenAPI specification](https://spec.openapis.org/oas/latest.html), [GraphQL specification](https://spec.graphql.org/). Pin contract versions in actual projects.

Handbook links: [Architecture](architecture-design-patterns-decision-guide.md), [DDD](../../software-design/decision-guides/domain-driven-design-decision-guide.md), [SOLID](../../software-design/decision-guides/solid-software-design-principles-decision-guide.md), [OO/FP](../../software-design/decision-guides/object-oriented-functional-design-decision-guide.md), [DI/IoC](../../software-design/decision-guides/dependency-injection-ioc-decision-guide.md), [SQL integration patterns](../../databases/sql-server/database-integration-patterns-decision-guide.md), [SQL observability](../../databases/sql-server/database-observability-troubleshooting-decision-guide.md), [SQL DevOps](../../databases/sql-server/database-devops-schema-evolution-decision-guide.md), [SQL HA/DR](../../databases/sql-server/high-availability-disaster-recovery-decision-guide.md).

**Validation limitations:** Markdown structure and code-fence balance checked programmatically. C# and SQL snippets have not been compiled/executed; .NET SDK and SQL client were not available in authoring environment. Mermaid not render-tested. Lab requires a configured identity provider, TLS and SQL Server; GraphQL, gRPC, SSE, SignalR, operation workers and webhook delivery are separate extensions or design exercises, not a complete deployed solution. OpenAPI annotations in the main lab are partial. Expected results and capacity numbers are illustrative, not measured. Production readiness requires actual tests, security review and reconciliation.
