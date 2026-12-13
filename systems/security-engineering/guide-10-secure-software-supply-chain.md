# Guide 10 — Enterprise Secure Software Supply Chain

**Phase 04 — Enterprise Security Engineering Handbook | ADR-SEC-010 | December 2026**

Baseline: C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 compatibility 160, Redis, Azure Container Registry (ACR), GitHub Actions / Azure DevOps and Kubernetes. Examples use disposable environments and synthetic SGD data. No production targets or credentials are required. All tests are proposed unless explicitly described as executed. This guide extends [Guide 09](guide-09-zero-trust-and-network-security.md), [Guide 07](guide-07-secrets-and-workload-identity.md), [Guide 08](guide-08-database-and-data-security.md), [SQL database DevOps](../../databases/sql-server/database-devops-schema-evolution.md) and the [distributed capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md). Do not merge their database schemas blindly.

## 01 — Core principles and mental models

### 1.1 Supply chain as a graph of trust

A release is not just a source commit. It is the result of source, compiler, build tools, package feeds, transitive packages, base images, runner images, workflow definitions, IaC modules, generated code, database migrations, registry operations and deployment configuration. Each dependency crosses a trust boundary. A compromised build identity can produce correctly signed harmful artifacts; a valid signature alone is therefore not sufficient. Establish source authorization, controlled build, independent verification, exact artifact selection and runtime resource authorization.

Secure SDLC integrates design review, implementation, verification, release and response into engineering. DevSecOps makes these controls repeatable and observable rather than moving all security responsibility to developers or a final scanner. Shift left for fast feedback; shift right for runtime exposure, drift and incident evidence. Do not equate passing scanners with security assurance.

| Property | Meaning | Evidence |
|---|---|---|
| Integrity | Bytes match approved identity | Digest, signature, immutable manifest |
| Authenticity | Expected principal produced a statement | Verified signature and identity binding |
| Provenance | Where/how an artifact was built | Verified builder, source and materials attestation |
| Reproducibility | Independent build produces identical defined outputs | Clean independent rebuild comparison |
| Hermeticity | Build depends only on declared inputs | Network isolation and declared toolchain/materials |
| Authorization | Release is permitted for specific environment | Independent approval bound to digest and target |
| Recoverability | Safe operation can be restored | Compatible rollback/forward fix, verified restore |
| Completeness | Expected financial and release history is present | Independent manifest and reconciliation |

### 1.2 Standards baseline

NIST SSDF 1.1 (SP 800-218) is the published baseline used here; check revisions before establishing an organization policy. Its four practice groups are Prepare the Organization (PO), Protect the Software (PS), Produce Well-Secured Software (PW), Respond to Vulnerabilities (RV). SLSA builds evidence of increasingly trustworthy build provenance. Build L1 requires provenance, L2 adds a hosted build platform with authenticated provenance, L3 strengthens isolation and resistance to tampering. Exact track/version requirements must be evaluated against the selected SLSA specification; source-track requirements are distinct. A workflow containing an attestation action is not by itself proof of a SLSA level. In-toto statements bind subject digests to typed predicates; SLSA provenance is one predicate. SBOMs inventory components, not proof of their benign behavior. VEX communicates product-specific vulnerability status with justification; it is not a blanket suppression list.

| SSDF group | Banking implementation | Owner | Evidence |
|---|---|---|---|
| PO | Threat model, role separation, approved tools, training | Engineering governance | Policy version and exceptions |
| PS | Protected branches, isolated runners, signed release manifests | Platform/security | Access reviews, provenance |
| PW | Dependency constraints, secure coding, testing, IaC review | Product teams | Test results and scans |
| RV | Exposure triage, containment, rebuild and lessons learned | SOC/product | Incident record and patched digest |

### 1.3 Non-negotiable invariants

| ID | Invariant | Verification |
|---|---|---|
| I01 | Production runs exact approved image digest, not mutable tag | Compare workload imageID and manifest (platform-specific digest mapping) |
| I02 | Untrusted PR cannot obtain production credentials | Isolated runner and federation negative test |
| I03 | Build and deployment identities are separate | IAM and audit review |
| I04 | All direct/transitive packages resolve from approved sources | Clean locked restore with source mapping |
| I05 | Provenance bound to exact subject and trusted builder/source | Independent verification |
| I06 | Approval binds environment, artifact, migration and policy revision | Transactional release gate |
| I07 | Maker cannot approve own release | Distinct stable actor identifiers |
| I08 | Runtime has no DDL permissions | Effective permission tests |
| I09 | Migration never changes financial effects without explicit approved contract | Exact before/after reconciliation |
| I10 | Existing financial idempotency survives mixed-version rollout | Cross-version duplicate test |
| I11 | Evidence is independently retained and cannot be overwritten by builder | Custody verification |
| I12 | Revoked release or obsolete generation cannot authorize new rollout | Current release gate and resource fencing |
| I13 | Failure of mandatory verification blocks new promotion | Fault injection |
| I14 | Rollback does not erase committed obligations | Recovery and settlement evidence |

## 02 — Architecture and internal mechanisms

### 2.1 End-to-end trust boundaries

```mermaid
flowchart LR
  D[Developer] --> PR[Protected review]
  PR --> S[Approved source commit]
  S --> B[Isolated build]
  F[Approved package mirror] --> B
  T[Digest pinned toolchain] --> B
  B --> R[ACR immutable digest]
  B --> E[SBOM tests provenance]
  R --> V[Independent verifier]
  E --> V
  V --> A[Independent release approval]
  A --> P[Deployment identity]
  P --> K[Admission enforcement]
  K --> W[Regional banking cell]
  W --> Q[Independent reconciliation]
  V --> C[Protected evidence store]
  Q --> C
```

Threat boundaries: contributor to repository; repository to build; runner to package sources; builder to registry; attestation issuer to verifier; release approver to controller; controller to admission; workload to SQL/Redis/Service Bus; migration identity to schema; audit export to independent custody. Record the principal, artifact, policy, environment, operation, expiration and failure behavior at each. A build must never authenticate as a production financial runtime. A deployer must not gain signing or ledger DML permissions just because it can update a workload; deployment authority is itself highly privileged, so use scoped controllers, protected configuration and independently enforced admission.

### 2.2 Source and pipeline protection

Protect default/release branches with mandatory PR, independent reviewers, status checks from designated trusted applications, stale approval dismissal, protected CODEOWNERS for workflows/IaC/security policy, restricted force push/deletion and audited bypass. Protect tags and release environments separately. Signed commits provide attribution evidence but not code correctness; bot identities and merge automation need governance. Protect workflow dependencies: pin third-party actions to reviewed full commit hashes, reusable workflows to immutable revisions, and external downloads to expected hashes/signatures. Review action source, nested actions and scripts. Treat issue titles, PR descriptions and external inputs as untrusted strings, not shell syntax. Never evaluate untrusted PR code in a privileged `pull_request_target` workflow. Keep PR builds credential-free with minimal repository permission. Avoid sharing caches or artifacts across trust tiers without validation.

Self-hosted runners: persistent workspaces, Docker socket, cloud metadata, cached credentials and shared network create high-value boundaries. Use single-job ephemeral runners from hardened images, workload-scoped identities, restricted egress, separate runner groups for untrusted and release tasks, no production network for PR jobs, clean storage after termination and independently retained logs. Hosted runners reduce maintenance, not the need to verify builder identity and dependencies. Network isolation can make builds unavailable when dependencies are missing; prefetch approved inputs and fail explicitly, not silently enable unrestricted network access.

### 2.3 Dependency governance

Direct packages are declared by the application; transitive packages are brought by other packages. Both can execute code at build time (MSBuild targets, analyzers, generators, tools) and at runtime. Maintain central version policy with Directory.Packages.props; lock the deployable app graph, including target frameworks and runtime identifiers. Commit `packages.lock.json` for executable applications. Restore in locked mode using a reviewed SDK and sources. Library lock files are not a contract for consuming applications. Pin tool manifests and base image digests as well. Review content hashes in lock diffs, licenses, maintainer changes, new transitive paths, signing changes, abandoned components and replacement plans. A hash proves bytes are unchanged relative to the reference, not that the reference was trustworthy.

Dependency confusion is unintended resolution from a source outside the package owner's trust domain. Prefer a single controlled mirror with upstream policy, reserved internal naming, quarantine/promotion, immutable versions and authenticated publication. With multiple sources use package source mapping for every dependency, including transitive dependencies. Exact IDs and longest prefix patterns take precedence over wildcard patterns; prevent equally specific mappings across unrelated feeds. Source mapping applies during downloads, so pre-existing global package cache entries need special attention. Use a clean per-trust-tier cache and explicit config. Treat signature verification and trusted signers as complementary; test repository versus author signature policy against the selected platform. Do not publish actual internal package identifiers to public diagnostic services without approval.

.NET 10 audit defaults to direct and transitive references for net10.0 targets. Set `NuGetAuditMode=all` explicitly to avoid ambiguous multi-target defaults. Configure approved audit sources independently of download sources. Fail on unavailable mandatory advisory data and policy-selected vulnerabilities. A cached audit result requires a freshness contract. Do not blindly upgrade during release: create a reviewed dependency change and rebuild a new artifact.

```mermaid
flowchart TD
  P[Package request] --> M{Approved source mapping?}
  M -- No --> X[Reject restore]
  M -- Yes --> C[Isolated cache or trusted mirror]
  C --> L{Lock graph and content hash match?}
  L -- No --> X
  L -- Yes --> A[Audit direct and transitive packages]
  A --> G{Risk policy and feed freshness pass?}
  G -- No --> H[Block or governed exception]
  G -- Yes --> B[Controlled build]
```

### 2.4 SBOM, vulnerability intelligence and VEX

Generate SBOM from resolved build graph and final container contents, including OS packages, runtime, tools shipped, libraries, versions, identifiers (purl/CPE where appropriate), dependency relationships, hashes, licenses, supplier and generation time. SPDX and CycloneDX are alternative interoperable formats; choose required schema version and validate. A source-only SBOM can miss native libraries and base layers. Bind SBOM to exact image digest via attestation; retain per platform for multi-architecture images. SBOM is sensitive inventory: scope access while supporting incident search. VEX statements must specify affected product/version, vulnerability ID, status, justification/evidence, issuer and review expiry. Common statuses include affected, not affected, fixed, under investigation (format-specific spelling). A VEX assertion from an untrusted producer or for a different build cannot suppress a finding.

CVE identifies publicly disclosed vulnerabilities; CVSS measures technical severity, not organizational risk; EPSS estimates probability of exploitation in the wild over the next 30 days, not probability of breach at this bank; CISA KEV identifies known exploited vulnerabilities. Prioritize using exploit evidence, reachability, exposed service, privilege, data criticality, available fixes and compensating controls. Use time-bound exceptions signed by risk owner, scoped to exact digest and vulnerability, and independently reviewed. Re-evaluate after new intelligence or changes. No CVE found does not mean no vulnerability.

| Scanner | Signal | Blind spot | Gate |
|---|---|---|---|
| SAST | Suspicious source patterns and dataflow | Runtime config and business logic | New high-confidence findings |
| SCA | Known vulnerable components | Unknown vulnerabilities, reachability | Risk policy and fresh feed |
| Secret scanner | Potential credential material | Unrecognized formats | Block and rotate real exposures |
| DAST | Running service behavior | Unvisited routes, private code | Authorized test environment only |
| Container scan | OS and application components | Runtime drift | Exact image/platform digest |
| IaC scan | Risky infrastructure declarations | Effective cloud policy, drift | Plan plus post-deploy checks |
| Manual review | Context and intent | Human error | Independent approval |

### 2.5 Build, provenance and signing

Deterministic compiler output is not the same as reproducible OCI image: timestamps, generated files, file ordering, base layer digest, compression and builder metadata can differ. Define reproducibility scope (binary or manifest), normalize timestamps only where supported, pin SDK and architecture, eliminate undeclared inputs and compare independent outputs. Hermetic builds consume declared inputs without arbitrary network; a locked restore still accesses sources and is not hermetic. Split dependency acquisition from offline compilation, use verified immutable build inputs, and disable implicit restore. Provenance must describe actual inputs; never manually claim a stronger isolated builder than actually used.

Sigstore keyless signing uses short-lived signing certificate tied to OIDC identity, with transparency evidence where the selected service provides it. Cosign verifies signature, subject digest, expected issuer and identity; attestations additionally need predicate type and semantic validation. Private signing services may have different trust roots and transparency behavior. Key-based signing uses protected keys and explicit public trust. in-toto statement subject is an array; verify exact intended subject and algorithm rather than selecting first entry indiscriminately. SLSA provenance verification includes trusted builder identity, source repository and revision, build type, parameters, materials as required by policy. Signatures authenticate statements, not their truth; verifier must decide whether signer is authorized to assert them.

```mermaid
sequenceDiagram
  participant B as Trusted builder
  participant R as Registry
  participant S as Signing authority
  participant V as Independent verifier
  B->>R: Push OCI artifact
  R-->>B: Manifest digest
  B->>S: Authenticate and attest digest + provenance
  S-->>B: Signed evidence
  V->>R: Fetch exact digest and attestations
  V->>V: Verify trust roots, signer, subject, predicates
  V->>V: Evaluate current policy and approvals
```

### 2.6 Release and admission

Build once, promote the exact digest through environments. ACR tag locking and scoped registry permissions complement digest references; digest references cannot prevent deletion or ensure availability. Store artifact plus associated attestations/SBOM, retain rollback artifacts, test OCI referrer copy/replication and verify destination digest. Multi-platform index digest identifies platform manifests; verify required platform contents and scan each. Admission should require approved registry, digest, signature and verified provenance, allowed namespace/service account, and hardened pod spec. Gatekeeper validates structured admission constraints; signature verification requires trusted external data or specialized verifier. Kyverno verifyImages supports signatures and attestations; pin policy engine version and test schema, failure policy, cache freshness and exclusions. Admission is not a continuous revocation engine; monitor running workloads and reconcile after policy changes. Fail closed on missing evidence for new deployment, but do not automatically kill healthy financial workloads solely because a scanner is temporarily unavailable.

```mermaid
stateDiagram-v2
  [*] --> Proposed
  Proposed --> Verified
  Verified --> Approved
  Approved --> Deploying
  Deploying --> Canary
  Canary --> Promoted
  Canary --> Halted
  Deploying --> Unknown
  Unknown --> Halted: reconcile actual state
  Promoted --> Revoked
  Halted --> Proposed: new release identity
```

Approval binds exact image digest, migration digest, configuration digest, environment, policy revision, expiry, independent approver and verification evidence. Never allow caller to supply unchecked `verified=true`. Use verifier identity to record evidence, release maker to propose, checker to approve, deployment controller to consume approved receipt. Replay same deployment identity after unknown outcome; inspect actual desired and observed state before new action. Independent admission protects against controller bypass; a SQL gate alone cannot atomically transact Kubernetes rollout.

### 2.7 Database and distributed compatibility

Generate EF migrations in CI, review exact SQL artifact and test with restored synthetic dataset. Idempotent scripts check migration history, not all possible schema drift or partial nontransactional effects. Separate DDL identity; runtime cannot migrate. Serialize migration at database resource, use bounded lock acquisition, verify expected schema and permissions before and after; module changes require re-signing. Expand adds compatible columns/tables; backfill uses restartable bounded batches and exact row counts; switch reads/writes after compatibility checks; contract only after all old writers, jobs, replays and recovery obligations are drained. Never roll back by restoring an old database over newer committed payments. Redis cache values require versioned keys/schema; do not flush unrelated keys, and never cache release authorization as authoritative. Events need compatible schema, stable identity, tolerant readers where intended and explicit semantic versioning. Outbox/inbox and settlement idempotency persist across rollout.

```mermaid
sequenceDiagram
  participant O as Old API
  participant M as Migration controller
  participant D as SQL
  participant N as New API
  M->>D: Expand compatible schema
  O->>D: Continue old contract
  M->>D: Bounded backfill
  N->>D: Canary new contract
  N->>D: Promote after reconciliation
  M->>D: Contract only after old paths drained
```

## 03 — Capability comparison matrices

| Mechanism | Protects | Does not prove | Typical choice |
|---|---|---|---|
| Lock file | Resolved dependency identity | Safe package | Every deployable app |
| Source mapping | Download source selection | Cache integrity | Multiple feeds |
| Trusted mirror | Approved distribution path | Upstream code quality | Enterprise default |
| SBOM | Inventory | Exploitability | Every released image |
| VEX | Contextual vulnerability status | Universal safety | Verified scoped assertion |
| Artifact digest | Content identity | Authorized origin | Every deployment |
| Signature | Signer and content binding | Benign build | Release verification |
| Provenance | Build context | Full source correctness | Trusted build platform |
| Independent rebuild | Reproducibility evidence | Lack of shared compromised input | Critical artifacts |
| Admission | Deployment constraints | Existing workload revocation | Every cluster |

| Platform | Strength | Boundary to verify |
|---|---|---|
| GitHub Actions | Repository-integrated review and attestation | Event context, workflow pin, OIDC subject |
| Azure DevOps | Enterprise environments/checks and service connections | Pipeline authorization, external checks, agent isolation |
| ACR | OCI artifacts and Azure identity | Repository permissions, deletion, network and referrers |
| OPA/Gatekeeper | General structured policy | Constraint completeness, external data trust |
| Kyverno | Kubernetes-native mutation/validation and image verification | Version, admission failure handling, trust roots |
| Bicep | Azure-native resource definitions | Effective Azure Policy, runtime drift |
| Terraform | Multi-provider desired state | Provider/module trust, plan and state confidentiality |

| Rollout | Advantage | Risk | Use |
|---|---|---|---|
| Rolling | Efficient capacity | Mixed versions | Compatible changes |
| Canary | Bounded exposure | Rare financial failures may be missed | Measured staged release |
| Blue/green | Fast application switch | Duplicate capacity, shared schema | Verified compatibility |
| Cell-by-cell | Blast radius isolation | Longer fleet rollout | Banking regional cells |
| Roll-forward | Preserve committed history | Needs tested fix | Irreversible schema changes |
| Rollback | Restore previous code | Old code may be incompatible or vulnerable | Explicit compatibility and trust check |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Candidate release] --> B{Source and dependencies approved?}
 B -- No --> X[Block]
 B -- Yes --> C{Exact artifact evidence verified?}
 C -- No --> X
 C -- Yes --> D{Mandatory tests and risk policy pass?}
 D -- No --> X
 D -- Yes --> E{Independent approval for target and policy?}
 E -- No --> X
 E -- Yes --> F{Schema and event compatibility verified?}
 F -- No --> X
 F -- Yes --> G[Deploy canary by digest]
 G --> H{Technical and financial gates pass?}
 H -- Yes --> I[Promote progressively]
 H -- No --> J[Halt and reconcile; choose safe recovery]
```

Select hosted versus self-hosted builder based on isolation evidence, regulatory boundaries, required toolchain, connectivity and threat model, not price alone. Prefer no production secrets in any build. Choose package mirror if feasible; source mapping is defense in depth. Select signing based on supported trust infrastructure; keyless reduces long-lived signing keys, not trust in OIDC. Require independent verifier regardless of signing mode. For legacy non-reproducible builds retain detailed provenance and define measurable improvement milestones rather than claiming hermeticity. For a vulnerability exception, require actual exposure analysis, owner, compensating control, expiration and artifact scope; hard financial/identity failures cannot be waived by numerical severity. For rollback verify old digest remains approved, database compatibility, current policy and outstanding obligations; otherwise freeze writes selectively and roll forward.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Establish a controlled .NET repository

Use an isolated test subscription/cluster and dedicated test Entra tenant. Install approved patched .NET 10 SDK, SQL Server 2022, Redis, git, Docker/BuildKit, kubectl, Cosign, a scanner and an SBOM generator using verified distribution artifacts. Record exact versions and hashes. Do not copy credentials into source. Use the preceding Guide 09 local environment prerequisites. Create `SupplyChainLab` with `Api`, `Tests`, `ReleaseRules`, `infra`, `db`, `policy`, `evidence` and `.github/workflows`. The example uses a real API baseline in Lab B; release approval SQL in Lab F is a separate teaching control plane, not a complete deployment controller. Variables in shell examples must be set to approved test values. Placeholders are deliberately not deployable until replaced by reviewed values.

```bash
mkdir SupplyChainLab && cd SupplyChainLab
dotnet new sln --name SupplyChainLab
dotnet new web -n Api -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet new classlib -n ReleaseRules -f net10.0
dotnet sln add Api Tests ReleaseRules
dotnet add Tests reference ReleaseRules
mkdir -p infra db policy evidence
# Record the installed approved SDK, rather than selecting an arbitrary latest version.
dotnet new globaljson --sdk-version "$(dotnet --version)" --roll-forward disable
```

Pin reviewed exact package versions in the application and test projects (including Microsoft.AspNetCore.Authentication.JwtBearer, Microsoft.Data.SqlClient and EF Core SQL Server where used). Generate lock files once in the trusted maintenance workflow. Commit SDK manifest and lock files. Do not commit NuGet credentials. `Directory.Build.props`:

```xml
<Project>
  <PropertyGroup>
    <LangVersion>14.0</LangVersion>
    <Nullable>enable</Nullable>
    <RestorePackagesWithLockFile>true</RestorePackagesWithLockFile>
    <NuGetAudit>true</NuGetAudit>
    <NuGetAuditMode>all</NuGetAuditMode>
    <NuGetAuditLevel>low</NuGetAuditLevel>
    <WarningsAsErrors>$(WarningsAsErrors);NU1900;NU1903;NU1904;NU1905</WarningsAsErrors>
    <ContinuousIntegrationBuild Condition="'$(CI)' == 'true'">true</ContinuousIntegrationBuild>
    <Deterministic>true</Deterministic>
  </PropertyGroup>
</Project>
```

This illustrative warning policy blocks unavailable audit sources and high/critical findings; low/moderate require external risk policy evaluation. It is not a universal severity policy. A malicious package can suppress build warnings; protect build policy and independently audit resolved graph. Example `NuGet.Config` for a disposable public-only project; internal packages must use a different reviewed configuration and controlled mirror, not a wildcard public fallback.

```xml
<configuration>
  <packageSources><clear/><add key="public" value="https://api.nuget.org/v3/index.json"/></packageSources>
  <packageSourceMapping><packageSource key="public"><package pattern="*"/></packageSource></packageSourceMapping>
  <auditSources><clear/><add key="audit" value="https://api.nuget.org/v3/index.json"/></auditSources>
</configuration>
```

Enterprise alternative: configure only a controlled mirror for downloads; configure approved audit feed separately. For two feeds map reserved `Bank.*` only to internal feed and map approved external patterns to mirror. Review all transitive IDs and cache hygiene. Central Package Management uses `<ManagePackageVersionsCentrally>true</ManagePackageVersionsCentrally>` and `<PackageVersion Include="..." Version="..."/>`; remove versions from project references when migrating. Centralization does not lock transitives. Do not enable transitive pinning indiscriminately; analyze version resolution and resulting package metadata.

```bash
# initial trusted maintenance restore: review changes before committing lock files
export NUGET_PACKAGES="$(mktemp -d)"
dotnet restore --configfile NuGet.Config
# subsequent CI: use a new isolated package cache
export NUGET_PACKAGES="$(mktemp -d)"
dotnet restore --locked-mode --configfile NuGet.Config
dotnet build -c Release --no-restore
dotnet test -c Release --no-build --no-restore --logger trx
dotnet list Api/Api.csproj package --include-transitive --vulnerable --format json > evidence/packages-vulnerable.json
```

Test fixture: add a benign package only in a disposable branch without updating lock file; locked restore must fail. Change source mapping to remove a required package from all sources, restore in clean cache and assert failure. Revert fixture. Test stale or unavailable audit feed by controlled proxy isolation. Do not introduce real malicious dependencies. Ensure no secrets in diagnostic logs or exported package graphs.

### Lab B — Financial application baseline (reused, not a new ledger)

The following blocks are adapted from Guide 09 Labs B–D, renamed `SupplyChainFinancialLab`. They establish the application whose releases must be protected. The test identity setup, scope and client allowlists are described in Guide 04 and Guide 05. Configure actual test Entra application IDs and database principals; grant only mapped procedures. The core is an internal transfer lab, not external settlement. Production step-up proof and risk decisions remain separate integration requirements. The release control plane cannot bypass this financial authorization.

#### B.1 SQL financial authority

Reused SQL core from Guide 04, including mapped wrappers and restricted role. It deliberately serializes membership changes with financial effects. Mapping is immutable in fixture; production mapping changes must share the authoritative serialization boundary. A compromised runtime with procedure access can impersonate a mapped subject, so independently verified transaction proof and workload isolation remain necessary for that threat. Do not grant runtime direct table access. Apply both blocks before assigning role. Replace fixture directory/object IDs with dedicated test registration/user values, retaining internal actor IDs.

```sql
CREATE DATABASE SupplyChainFinancialLab;
GO
ALTER DATABASE SupplyChainFinancialLab SET COMPATIBILITY_LEVEL = 160;
GO
USE SupplyChainFinancialLab;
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
USE SupplyChainFinancialLab;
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

#### B.2 Hardened ASP.NET Core bearer API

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

#### B.3 EF Core and parameterized access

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



### Lab C — Reproducible build boundaries and container artifacts

Build and test from clean checkout. Pin SDK/runtime images to approved digests (including platform), not just `10.0`. The Dockerfile below assumes a previously built/published Api output and requires the runtime image reference as a build argument. It is not a hermetic build proof: the build context and runtime image must be verified separately. Run as the .NET image's non-root app user if supported by the approved image. Ensure the output does not include appsettings secrets or test credentials.

```dockerfile
ARG RUNTIME_IMAGE
FROM ${RUNTIME_IMAGE}
WORKDIR /app
COPY --chown=app:app publish/ ./
USER app
EXPOSE 8080
ENTRYPOINT ["dotnet", "Api.dll"]
```

```bash
# RUNTIME_IMAGE must be a reviewed mcr.microsoft.com/dotnet/aspnet@sha256:... reference.
# IMAGE must be a dedicated test registry repository and unique staging tag.
: "${RUNTIME_IMAGE:?approved runtime digest required}"
: "${IMAGE:?test image repository and tag required}"
dotnet publish Api -c Release --no-restore -o publish
# Build context should contain only Dockerfile and reviewed publish directory.
docker build --network=none --build-arg RUNTIME_IMAGE="$RUNTIME_IMAGE" -t "$IMAGE" .
docker push "$IMAGE"
```

Use `.dockerignore` with `**`, `!Dockerfile`, `!publish/`, `!publish/**` (verify effective context). BuildKit may fetch a base image despite `--network=none` for RUN operations; prefetch approved base in an isolated builder if hermeticity required. Obtain the actual pushed manifest digest from trusted registry/build output; do not confuse local image config ID with registry manifest digest. For ACR use `az acr repository show --name "$ACR" --image "$REPO:$TAG" --query digest -o tsv`; avoid concurrent tag overwrite by unique staging tag and scoped permissions. Deploy `registry/repo@sha256:...`, not `$TAG`. Lock retained release tag/manifest using supported ACR attributes and verify deletion privileges separately. For multi-arch, collect index and each manifest digest.

Rebuild twice from independent clean workspaces, same SDK, lock graph, platform, build options and source. Compare `sha256sum publish/Api.dll` and all relevant outputs using sorted file manifests; compare OCI manifest independently. Investigate mismatches rather than suppressing differences. Benchmark cold versus warm restore and rebuild, measuring CPU, wall time, egress and cache trust. Keep independent rebuild environment outside first builder's administrative boundary for highest assurance.

### Lab D — SBOM, vulnerability gates and attestation verification

Use approved pinned Syft/CycloneDX/SPDX tooling; example commands require installation and verification of the tool versions. Set `REF` to the exact pushed test image by digest. `syft "$REF" -o cyclonedx-json > evidence/image.cdx.json`; `syft "$REF" -o spdx-json > evidence/image.spdx.json`. Scan exact image with approved Trivy or equivalent, e.g. `trivy image --format json --output evidence/image-scan.json "$REF"`. Validate schemas, freshness, coverage and exit status. A successful command can still yield unacceptable findings; evaluate parsed evidence against current policy. Treat malformed or missing reports as failure. Scan source, secret patterns, IaC plan and running test API separately. Use only approved benign test fixtures, not live credential samples. Retain raw evidence with digest and independent access control.

Example VEX evaluation contract (not a formal VEX document): require `vulnerabilityId`, `productDigest`, `status`, `justification`, `evidenceDigest`, `issuer`, `reviewUntilUtc`. Accept only verified issuer, exact digest, supported status, applicable evidence and nonexpired review. For a reachability claim, record call-path and runtime configuration evidence. Re-evaluate if feature flags, build graph or deployment change. Export using selected standard (CycloneDX VEX or OpenVEX) and validate actual schema.

Keyless Cosign flow, only in an approved OIDC-enabled build environment:

```bash
: "${REF:?exact image digest reference required}"
cosign sign --yes "$REF"
cosign attest --yes --type cyclonedx --predicate evidence/image.cdx.json "$REF"
# Separate verifier job, expected values from reviewed policy, never from artifact itself.
: "${EXPECTED_IDENTITY:?exact approved signer identity required}"
: "${EXPECTED_ISSUER:?approved OIDC issuer required}"
cosign verify --certificate-identity "$EXPECTED_IDENTITY" \
  --certificate-oidc-issuer "$EXPECTED_ISSUER" "$REF"
cosign verify-attestation --type cyclonedx \
  --certificate-identity "$EXPECTED_IDENTITY" \
  --certificate-oidc-issuer "$EXPECTED_ISSUER" "$REF" > evidence/verified-sbom.json
```

Use a pinned supported Cosign version, check predicate type and decode verified statement via supported tooling. Do not disable transparency or certificate checks to fix a broken pipeline. Verify SLSA provenance separately using the actual builder's supported attestation mechanism; a CycloneDX attestation is not build provenance. For GitHub artifact attestations use `gh attestation verify oci://$REF --repo "$EXPECTED_REPO"` and enforce expected signer workflow/source revision via supported CLI flags or verified structured output. Private GitHub attestations may use different trust roots from public Sigstore. Never assume GitHub and Cosign verification formats interchangeable. Negative tests: wrong subject, wrong signer, missing predicate, stale policy, unsupported predicate, wrong commit, missing platform scan. Require each to block candidate promotion.

### Lab E — CI/CD identities and release evidence

GitHub Actions design: PR workflow `pull_request` with `contents: read`, hosted disposable runner, no OIDC, no secrets, no registry push. Trusted branch build workflow triggers only reviewed protected branch; separate job creates attestation with minimal `id-token: write`, `attestations: write`, `contents: read` (and registry write only if needed). Deploy workflow protected by independent environment approval, `id-token: write` only where necessary, approved exact digest input, independent verification before deployment. Pin every referenced action to a real reviewed full commit SHA; example intentionally uses non-resolving placeholders. Do not replace with mutable major tags in production. Review GitHub environment protection feature availability for the organization plan.

```yaml
# Template: replace REVIEWED_* with real immutable action commits and implement scripts.
name: trusted-build
on:
  push:
    branches: [main]
permissions:
  contents: read
jobs:
  build:
    runs-on: ubuntu-latest
    permissions:
      contents: read
    steps:
      - uses: actions/checkout@REVIEWED_CHECKOUT_SHA
        with:
          persist-credentials: false
      - uses: actions/setup-dotnet@REVIEWED_SETUP_DOTNET_SHA
        with:
          global-json-file: global.json
      - run: dotnet restore --locked-mode --configfile NuGet.Config
      - run: dotnet test -c Release --no-restore
      - run: dotnet publish Api -c Release --no-restore -o publish
      # Publish immutable build output to approved staging, not production.
      # Handoff and signing must verify artifact identity; see Lab D.
```

OIDC Entra federation: use exact issuer `https://token.actions.githubusercontent.com`, audience `api://AzureADTokenExchange`, subject matching protected environment or approved branch (for environment `repo:ORG/REPO:environment:production`). Configure Azure identity and federation by independent administrator. Protect environment and restrict deployment branches. Use pinned `azure/login` with client/tenant/subscription IDs (identifiers, not secrets). No client secret fallback. Separate `build-push`, `deploy-cell`, `migration-runner`, `runtime-payment`, `security-verifier` principals. For Azure DevOps create workload-identity-federated Azure Resource Manager service connection, authorize only designated pipeline; configure environment approvals/checks outside editable YAML, required template and branch control where supported, exclusive lock per target with appropriate cancellation semantics. Example pipeline stage skeleton:

```yaml
stages:
- stage: Verify
  jobs:
  - job: VerifyArtifact
    pool:
      vmImage: ubuntu-latest
    steps:
    - script: ./ci/verify-release.sh
- stage: Deploy
  dependsOn: Verify
  jobs:
  - deployment: CellA
    environment: bank-test-cell-a
    strategy:
      runOnce:
        deploy:
          steps:
          - script: ./ci/deploy-approved-release.sh
```

Both scripts are integration contracts, not supplied turnkey tools: verification must use Lab D and policy checks, deployment must consume Lab F release receipt, verify image and config again, use federated service connection, deploy exact artifact, persist outcome and reconcile. Pipeline success is not equivalent to application health or financial reconciliation. Avoid privileged self-hosted runner for PRs; a label alone is not an isolation boundary. Benchmark queue time, warmup and runner utilization under safe synthetic load.

### Lab F — Transactional release approval and revocation control plane

This SQL Server lab is independent from the payment database. It stores only digest-bound release evidence and approval state, not credentials or financial balances. Map each stable actor to a dedicated database user in the lab; the current execution principal is used, not a user-supplied maker/checker name. Real human identity mapping and federated deployer identity must be independently established. Use database administrator only for setup. The verifier writes a trusted evidence digest after actual cryptographic and semantic checks (Lab D); the SQL procedure does not verify cryptographic signatures itself. Maker and checker are distinct database principals. A production release controller needs durable deployment intent, lease/fence, and target-side enforcement; this lab records eligibility, not atomic external deployment.

```sql
CREATE DATABASE SupplyChainReleaseLab;
GO
ALTER DATABASE SupplyChainReleaseLab SET COMPATIBILITY_LEVEL = 160;
GO
USE SupplyChainReleaseLab;
GO
CREATE TABLE dbo.PolicyGate(
    Id tinyint PRIMARY KEY CHECK(Id=1), Revision bigint NOT NULL CHECK(Revision>0),
    Frozen bit NOT NULL);
INSERT dbo.PolicyGate VALUES(1,1,0);
CREATE TABLE dbo.ReleaseRequest(
    ReleaseId uniqueidentifier PRIMARY KEY,
    TargetEnv varchar(32) COLLATE Latin1_General_100_BIN2 NOT NULL CHECK(TargetEnv IN ('test-cell-a','test-cell-b')),
    ImageDigest binary(32) NOT NULL, MigrationDigest binary(32) NOT NULL,
    ConfigDigest binary(32) NOT NULL, PolicyRevision bigint NOT NULL,
    Maker sysname NOT NULL, Checker sysname NULL,
    EvidenceDigest binary(32) NULL, VerifiedBy sysname NULL,
    ExpiresUtc datetime2(3) NOT NULL,
    State varchar(12) NOT NULL CHECK(State IN ('Proposed','Verified','Approved','Consumed','Revoked')),
    CONSTRAINT CK_IndependentChecker CHECK(Checker IS NULL OR Checker<>Maker));
CREATE TABLE dbo.ReleaseAudit(
    AuditId bigint IDENTITY PRIMARY KEY, ReleaseId uniqueidentifier NULL,
    Actor sysname NOT NULL, EventName varchar(32) NOT NULL,
    AtUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.DeploymentIntent(
    ReleaseId uniqueidentifier PRIMARY KEY REFERENCES dbo.ReleaseRequest(ReleaseId),
    TargetEnv varchar(32) NOT NULL, ImageDigest binary(32) NOT NULL,
    MigrationDigest binary(32) NOT NULL, ConfigDigest binary(32) NOT NULL,
    PolicyRevision bigint NOT NULL, CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME());
GO
CREATE OR ALTER PROCEDURE dbo.ProposeRelease
 @Id uniqueidentifier,@Target varchar(32),@Image binary(32),@Migration binary(32),@Config binary(32)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Standalone transaction required',1;
 BEGIN TRAN;
 DECLARE @rev bigint,@frozen bit;
 SELECT @rev=Revision,@frozen=Frozen FROM dbo.PolicyGate WITH(UPDLOCK,HOLDLOCK) WHERE Id=1;
 IF @frozen=1 THROW 51001,'Frozen',1;
 INSERT dbo.ReleaseRequest(ReleaseId,TargetEnv,ImageDigest,MigrationDigest,ConfigDigest,PolicyRevision,Maker,ExpiresUtc,State)
 VALUES(@Id,@Target,@Image,@Migration,@Config,@rev,USER_NAME(),DATEADD(minute,30,SYSUTCDATETIME()),'Proposed');
 INSERT dbo.ReleaseAudit(ReleaseId,Actor,EventName) VALUES(@Id,USER_NAME(),'Proposed');
 COMMIT;
END;
GO
CREATE OR ALTER PROCEDURE dbo.RecordVerification @Id uniqueidentifier,@Evidence binary(32)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Standalone transaction required',1;
 BEGIN TRAN;
 DECLARE @rev bigint,@frozen bit;
 SELECT @rev=Revision,@frozen=Frozen FROM dbo.PolicyGate WITH(UPDLOCK,HOLDLOCK) WHERE Id=1;
 UPDATE dbo.ReleaseRequest SET EvidenceDigest=@Evidence,VerifiedBy=USER_NAME(),State='Verified'
 WHERE ReleaseId=@Id AND State='Proposed' AND Maker<>USER_NAME()
 AND PolicyRevision=@rev AND @frozen=0 AND ExpiresUtc>SYSUTCDATETIME() AND @Evidence IS NOT NULL;
 IF @@ROWCOUNT<>1 THROW 51002,'Verification transition denied',1;
 INSERT dbo.ReleaseAudit(ReleaseId,Actor,EventName) VALUES(@Id,USER_NAME(),'Verified');
 COMMIT;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApproveRelease @Id uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Standalone transaction required',1;
 BEGIN TRAN;
 DECLARE @rev bigint,@frozen bit;
 SELECT @rev=Revision,@frozen=Frozen FROM dbo.PolicyGate WITH(UPDLOCK,HOLDLOCK) WHERE Id=1;
 UPDATE dbo.ReleaseRequest SET Checker=USER_NAME(),State='Approved'
 WHERE ReleaseId=@Id AND State='Verified' AND Maker<>USER_NAME() AND VerifiedBy<>USER_NAME()
 AND PolicyRevision=@rev AND @frozen=0 AND ExpiresUtc>SYSUTCDATETIME() AND EvidenceDigest IS NOT NULL;
 IF @@ROWCOUNT<>1 THROW 51003,'Approval transition denied',1;
 INSERT dbo.ReleaseAudit(ReleaseId,Actor,EventName) VALUES(@Id,USER_NAME(),'Approved');
 COMMIT;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ConsumeRelease @Id uniqueidentifier,@Target varchar(32),
 @Image binary(32),@Migration binary(32),@Config binary(32)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Standalone transaction required',1;
 BEGIN TRAN;
 DECLARE @rev bigint,@frozen bit;
 SELECT @rev=Revision,@frozen=Frozen FROM dbo.PolicyGate WITH(UPDLOCK,HOLDLOCK) WHERE Id=1;
 -- Replay is evidence of prior intent, not fresh deployment authorization.
 IF EXISTS(SELECT 1 FROM dbo.DeploymentIntent WHERE ReleaseId=@Id AND TargetEnv=@Target
  AND ImageDigest=@Image AND MigrationDigest=@Migration AND ConfigDigest=@Config)
 BEGIN
  COMMIT; SELECT 'ExistingIntentReconcile' AS Outcome; RETURN;
 END;
 UPDATE dbo.ReleaseRequest SET State='Consumed'
 WHERE ReleaseId=@Id AND State='Approved' AND TargetEnv=@Target
 AND ImageDigest=@Image AND MigrationDigest=@Migration AND ConfigDigest=@Config
 AND Maker<>USER_NAME() AND Checker<>USER_NAME() AND VerifiedBy<>USER_NAME()
 AND PolicyRevision=@rev AND @frozen=0 AND ExpiresUtc>SYSUTCDATETIME();
 IF @@ROWCOUNT<>1 THROW 51004,'Deployment transition denied',1;
 INSERT dbo.DeploymentIntent(ReleaseId,TargetEnv,ImageDigest,MigrationDigest,ConfigDigest,PolicyRevision)
 VALUES(@Id,@Target,@Image,@Migration,@Config,@rev);
 INSERT dbo.ReleaseAudit(ReleaseId,Actor,EventName) VALUES(@Id,USER_NAME(),'Consumed');
 COMMIT; SELECT 'NewIntent' AS Outcome;
END;
GO
CREATE OR ALTER PROCEDURE dbo.FreezeReleases @Frozen bit
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Standalone transaction required',1;
 BEGIN TRAN;
 UPDATE dbo.PolicyGate SET Frozen=@Frozen,Revision=Revision+1 WHERE Id=1;
 INSERT dbo.ReleaseAudit(Actor,EventName) VALUES(USER_NAME(),CASE WHEN @Frozen=1 THEN 'Frozen' ELSE 'Unfrozen' END);
 COMMIT;
END;
GO
CREATE ROLE release_maker;
CREATE ROLE release_verifier;
CREATE ROLE release_checker;
CREATE ROLE release_deployer;
CREATE ROLE release_governor;
GRANT EXECUTE ON dbo.ProposeRelease TO release_maker;
GRANT EXECUTE ON dbo.RecordVerification TO release_verifier;
GRANT EXECUTE ON dbo.ApproveRelease TO release_checker;
GRANT EXECUTE ON dbo.ConsumeRelease TO release_deployer;
GRANT EXECUTE ON dbo.FreezeReleases TO release_governor;
CREATE USER maker WITHOUT LOGIN;
CREATE USER verifier WITHOUT LOGIN;
CREATE USER checker WITHOUT LOGIN;
CREATE USER deployer WITHOUT LOGIN;
CREATE USER governor WITHOUT LOGIN;
ALTER ROLE release_maker ADD MEMBER maker;
ALTER ROLE release_verifier ADD MEMBER verifier;
ALTER ROLE release_checker ADD MEMBER checker;
ALTER ROLE release_deployer ADD MEMBER deployer;
ALTER ROLE release_governor ADD MEMBER governor;
GO
```

Use SQL binary(32) inputs only after exact length validation at trusted caller (SQL can pad/truncate converted values). All procedures share one gate, deliberately serializing release control operations, not production payment traffic. `THROW` with XACT_ABORT rolls back the owned transaction; caller must not use implicit or ambient transactions. RecordVerification trusts verifier principal; evidence store integrity and exact manifest linkage are external release prerequisites. Revocation in this minimum lab is a policy revision freeze, not per-release revocation or live workload termination. Current state `Revoked` reserved for extension. Never use a historical consumed intent as new authorization; current admission and deployment fencing remain mandatory.

Run the following in disposable database as setup admin; EXECUTE AS test users only within lab. Synthetic hashes are fixtures, not authentic signatures. Revert impersonation after every block, including on errors. Production never gives controller impersonation rights. In separate sessions invoke ConsumeRelease with same values concurrently, expect one NewIntent and remaining ExistingIntentReconcile. Freeze before consuming an approved release in another test: new intent denied. Freeze racing consumption has explicit SQL serialization; an intent committed before freeze may already be in flight and must be reconciled at target. SQL cannot revoke an external side effect retroactively.

```sql
DECLARE @id uniqueidentifier='11111111-1111-1111-1111-111111111111';
DECLARE @i binary(32)=HASHBYTES('SHA2_256','fixture-image'),
 @m binary(32)=HASHBYTES('SHA2_256','fixture-migration'),
 @c binary(32)=HASHBYTES('SHA2_256','fixture-config'),
 @e binary(32)=HASHBYTES('SHA2_256','fixture-evidence');
EXECUTE AS USER='maker';
EXEC dbo.ProposeRelease @id,'test-cell-a',@i,@m,@c;
REVERT;
EXECUTE AS USER='verifier';
EXEC dbo.RecordVerification @id,@e;
REVERT;
EXECUTE AS USER='checker';
EXEC dbo.ApproveRelease @id;
REVERT;
EXECUTE AS USER='deployer';
EXEC dbo.ConsumeRelease @id,'test-cell-a',@i,@m,@c;
EXEC dbo.ConsumeRelease @id,'test-cell-a',@i,@m,@c;
REVERT;
SELECT * FROM dbo.DeploymentIntent WHERE ReleaseId=@id;
SELECT * FROM dbo.ReleaseAudit WHERE ReleaseId=@id ORDER BY AuditId;
```

### Lab G — C# release contract and concurrency tests

Model a verified candidate and explicit approval; the types below do not perform cryptographic verification. The production constructor boundary must be restricted to a trusted verifier adapter and actual identities, not an HTTP JSON deserializer. Bind exact digest bytes in SQL parameters; canonical lowercase sha256 text for policy checks. Use `TimeProvider` for testability. Add to ReleaseRules project:

```csharp
using System.Text.RegularExpressions;
namespace ReleaseRules;
public sealed record Candidate(Guid Id, string Target, string Image, string Migration,
    string Config, long PolicyRevision, string Maker, string Verifier,
    string Checker, DateTimeOffset Expires, bool EvidenceVerified);
public static partial class Gate
{
    [GeneratedRegex("^sha256:[0-9a-f]{64}$", RegexOptions.CultureInvariant)]
    private static partial Regex Digest();
    public static bool Eligible(Candidate c, string deployer, string target,
        long revision, bool frozen, DateTimeOffset now) =>
        c.Id != Guid.Empty && !frozen && revision > 0 && c.PolicyRevision == revision &&
        c.Target == target && (target is "test-cell-a" or "test-cell-b") &&
        c.Expires > now && c.EvidenceVerified &&
        new[]{c.Maker,c.Verifier,c.Checker,deployer}.All(s=>!string.IsNullOrWhiteSpace(s)) &&
        new[]{c.Maker,c.Verifier,c.Checker,deployer}.Distinct(StringComparer.Ordinal).Count()==4 &&
        new[]{c.Image,c.Migration,c.Config}.All(s=>s is not null && Digest().IsMatch(s));
}
```

```csharp
using ReleaseRules;
using Xunit;
public class ReleaseGateTests
{
    private static readonly string Hash = "sha256:" + new string('a',64);
    private static readonly DateTimeOffset Now = new(2026,12,12,0,0,0,TimeSpan.Zero);
    private static Candidate Valid() => new(Guid.NewGuid(),"test-cell-a",Hash,Hash,Hash,
        3,"maker-1","verifier-2","checker-3",Now.AddMinutes(10),true);
    [Fact] public void ValidCandidate() => Assert.True(Gate.Eligible(Valid(),"deploy-4","test-cell-a",3,false,Now));
    [Fact] public void SelfApprovalDenied() {
        var c=Valid(); Assert.False(Gate.Eligible(c with {Checker=c.Maker},"deploy-4","test-cell-a",3,false,Now)); }
    [Fact] public void ObsoletePolicyDenied() => Assert.False(Gate.Eligible(Valid(),"deploy-4","test-cell-a",4,false,Now));
    [Fact] public void MissingEvidenceDenied() => Assert.False(Gate.Eligible(Valid() with {EvidenceVerified=false},"deploy-4","test-cell-a",3,false,Now));
    [Fact] public void WrongTargetDenied() => Assert.False(Gate.Eligible(Valid(),"deploy-4","test-cell-b",3,false,Now));
    [Fact] public void ExpiredDenied() => Assert.False(Gate.Eligible(Valid(),"deploy-4","test-cell-a",3,false,Now.AddHours(1)));
    [Fact] public void FreezeDenied() => Assert.False(Gate.Eligible(Valid(),"deploy-4","test-cell-a",3,true,Now));
    [Fact] public void TagDenied() => Assert.False(Gate.Eligible(Valid() with {Image="latest"},"deploy-4","test-cell-a",3,false,Now));
}
```

Test actual SQL roles with separate sessions and verify exact intent count; in-memory predicate tests cannot prove transactional concurrency. In integration controller use SqlClient `SqlParameter` with `SqlDbType.Binary,32` after validating length; use `ExecuteReaderAsync` to distinguish NewIntent/ExistingIntentReconcile. If transport fails, outcome unknown; query through separately approved read procedure or audit custodian; do not generate another release ID to avoid ambiguity. An approved current target needs independent deployment lock and admission. For a long-running release orchestration extend with durable step receipts, target UID/resourceVersion, lease and monotonically increasing deployment generation; use Guide 14 workflow patterns and Guide 17 fencing. Redis may cache immutable evidence summaries with versioned key and TTL, but not current approval. On Redis outage use bounded verifier read or defer promotion; never fail open.

### Lab H — Admission policy and infrastructure verification

Use a disposable namespace and supported Kubernetes version. Install Gatekeeper or Kyverno from an independently verified pinned distribution. The following native ValidatingAdmissionPolicy is a minimal digest-format gate (not a signature verifier). Limit scope to labeled lab namespaces and protect label administration. Apply the policy and binding together; test before enforcing. It checks regular, init and ephemeral containers when present. Restrict permitted registries/repositories and service accounts separately; digest-format validity is not approval.

```yaml
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicy
metadata:
  name: bank-digest-only
spec:
  failurePolicy: Fail
  matchConstraints:
    resourceRules:
    - apiGroups: [""]
      apiVersions: ["v1"]
      operations: ["CREATE", "UPDATE"]
      resources: ["pods", "pods/ephemeralcontainers"]
  validations:
  - expression: >-
      object.spec.containers.all(c, c.image.matches('^banklab[.]azurecr[.]io/[^@]+@sha256:[0-9a-f]{64}$')) &&
      (!has(object.spec.initContainers) || object.spec.initContainers.all(c, c.image.matches('^banklab[.]azurecr[.]io/[^@]+@sha256:[0-9a-f]{64}$'))) &&
      (!has(object.spec.ephemeralContainers) || object.spec.ephemeralContainers.all(c, c.image.matches('^banklab[.]azurecr[.]io/[^@]+@sha256:[0-9a-f]{64}$')))
    message: Every image must reference the approved registry by SHA-256 digest.
---
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicyBinding
metadata:
  name: bank-digest-only
spec:
  policyName: bank-digest-only
  validationActions: [Deny]
  matchResources:
    namespaceSelector:
      matchLabels:
        bank-release-policy: enforced
```

Replace `banklab.azurecr.io` with the actual approved test registry. `kubectl apply --dry-run=server -f policy.yaml` checks API schema, not complete enforcement. Then install in the lab, test a synthetic Pod with a tag and a Pod with an approved digest; verify rejected admission and expected admission separately. Gatekeeper alternative: use a reviewed ConstraintTemplate and Constraint with Rego evaluating `input.review.object.spec` for each Pod container list, check namespace exclusions and fail policy. Example pure Rego v1 policy for offline manifest testing (not a complete ConstraintTemplate):

```rego
package bank.release
import rego.v1

default allow := false
images contains image if {
    some c in input.spec.containers
    image := c.image
}
images contains image if {
    some c in object.get(input.spec, "initContainers", [])
    image := c.image
}
images contains image if {
    some c in object.get(input.spec, "ephemeralContainers", [])
    image := c.image
}
allow if {
    count(images) > 0
    every image in images {
        regex.match(`^banklab[.]azurecr[.]io/[^@]+@sha256:[0-9a-f]{64}$`, image)
    }
}
```

Run `opa eval --fail --data policy/digest.rego --input policy/approved.json 'data.bank.release.allow == true'`; negative fixture must return nonzero. Test actual Gatekeeper admission separately; offline OPA tests do not establish Kubernetes integration. For Kyverno, use version-matched `verifyImages` examples from official documentation: require exact allowed registry pattern, `required: true`, `verifyDigest: true`, trusted keyless issuer/subject or pinned public key, required SLSA provenance and SBOM attestation with conditions binding trusted source and builder. Set validation to Enforce, verify webhook failure behavior and cache expiry. Do not invent a signature-validation rule with a plain string regex. Require all relevant container lists, test exclusions, disable broad exemptions and verify already running workloads independently. This extension requires actual signer and trust configuration; no complete Kyverno deployment is supplied.

Bicep example (test registry resource, not full network deployment):

```bicep
param registryName string
param location string = resourceGroup().location
resource acr 'Microsoft.ContainerRegistry/registries@2023-07-01' = {
  name: registryName
  location: location
  sku: { name: 'Premium' }
  properties: {
    adminUserEnabled: false
    publicNetworkAccess: 'Disabled'
  }
}
```

Provision private endpoint/DNS and scoped role assignments first or in the same reviewed rollout; disabled public access without private connectivity prevents builds/pulls. Use Guide 09 networking lab. Run Bicep build/lint and Azure deployment what-if with scoped read identity; inspect changes, policy and actual target. Terraform alternative: pin required provider versions, commit `.terraform.lock.hcl`, use `terraform init -lockfile=readonly`, `terraform validate`, `terraform plan -out=reviewed.tfplan`, scan and independently approve the plan digest, apply exact plan with controlled identity after freshness check. Lock provider checksums do not pin remote modules; pin module source versions/commits and govern downloads. Plans/state can contain secrets; protect storage, encryption, access, state lock and backup. Never attach raw plans to public PRs. IaC policy checks include public exposure, identity scopes, encryption, diagnostic settings, resource deletion and regional network paths. Reconcile actual cloud settings after deploy.

### Lab I — Secure database migration with expansion and restartable backfill

Use `SupplyChainFinancialLab` only with synthetic fixtures and capture independent manifest of payment IDs, approvals, postings, balances and outbox before migration. Reuse SQL DevOps Guide labs for full backfill and DDL blocking. The example adds an optional metadata column without modifying monetary values. Apply as a separate migration principal with reviewed DDL permissions; runtime gets no ALTER. Test against exact expected pre-state and sign the reviewed script. SQL script identity and actual applied bytes must match approved migration digest. An application lock serializes cooperative migration controllers, not unauthorized DDL; restrict all DDL identities.

```sql
USE SupplyChainFinancialLab;
GO
SET XACT_ABORT ON;
SET LOCK_TIMEOUT 5000;
IF @@TRANCOUNT<>0 THROW 51010,'Standalone migration required',1;
BEGIN TRY
 BEGIN TRAN;
 DECLARE @result int;
 EXEC @result=sys.sp_getapplock @Resource='bank-schema-change',
   @LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
 IF @result<0 THROW 51011,'Migration lock unavailable',1;
 IF COL_LENGTH('dbo.Payment','ReleaseNoteCode') IS NULL
   ALTER TABLE dbo.Payment ADD ReleaseNoteCode varchar(16) NULL;
 -- Verify exact type, length and nullability; existing wrong column is drift.
 IF NOT EXISTS(SELECT 1 FROM sys.columns c JOIN sys.types t ON c.user_type_id=t.user_type_id
    WHERE c.object_id=OBJECT_ID('dbo.Payment') AND c.name='ReleaseNoteCode'
    AND t.name='varchar' AND c.max_length=16 AND c.is_nullable=1)
   THROW 51012,'Unexpected schema',1;
 COMMIT;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK;
 THROW;
END CATCH;
```

Important: adding a nullable column may still require schema modification locks. Do not assume instant DDL. Measure lock waits and log usage. Backfill optional metadata only after review, using keyset batches with durable checkpoints and conditional updates; updating a row with rowversion changes approval revision, so never mass-update pending payment rows casually. In this lab leave existing rows NULL and do not backfill Payment; use a separate synthetic catalogue table for restartable backfill. Test old API against expanded schema, new API against expanded schema, and new API against old schema (must be rejected by deployment precondition if incompatible). Do not contract while old code, replay, historical backup recovery or migration dependencies remain. Validate effective SQL grants, RLS policies, module signatures and audit after migration.

EF Core: pin `dotnet-ef` local tool to reviewed 10.x patch, use a design-time context factory with test configuration, generate `dotnet ef migrations script --idempotent --output db/release.sql` from reviewed project and context. Review SQL and hash file; do not apply blindly. Migration bundle is another option, with exact executable digest and least-privilege environment-specific configuration. Disable runtime automatic `Database.Migrate` in production. This EF exercise requires adding a migration-enabled context to the project (core API uses procedures). EF generated migration history is not independent financial evidence. For nontransactional DDL and resumable operations define checkpoints and explicit recovery semantics.

### Lab J — Progressive delivery, Redis and financial compatibility

Use exact image digest and configuration digest. Start with one synthetic regional cell, verify startup/readiness and effective identity. Kubernetes rollout status only indicates controller readiness, not financial correctness. Route bounded synthetic workload, compare approval outcome and latency to baseline, and reconcile exact expected effects. Canary never mirrors real mutating payment traffic to a second writer. Shadow read-only queries may be approved only if they cannot mutate or disclose customer data. Maintain stable request identities across old/new APIs. Version Redis keys `bank:catalog:v2:{tenant}:{id}` (use safe tenant and key encoding); keep authorization and financial balance authority in SQL. For compatible cache migration, read new version, optionally derive from old validated schema or authoritative data, write new version; bound fallback and cache stampede. No global FLUSHALL. Verify old/new readers, invalidation events, TTL, consumer inbox and outbox event versions. If mixed-version incompatibility exists, freeze affected capability and coordinate cutover.

Canary policy example: 1 cell, 10 minutes, at least 1,000 eligible synthetic approvals including duplicates, no unexpected postings, no cross-tenant reads, no evidence gaps; p95 below agreed SLO and error-rate delta below agreed threshold. These are illustrative acceptance values, not bank production targets. Hard invariants override metrics. If no sample reaches required confidence, extend observation without expanding exposure. Persist rollout stage, exact release identity, cell, expected predecessor, timestamps and observed workload imageIDs. Never allow older reconciler to overwrite newer deployment; controller must enforce resourceVersion/generation and exclusive authority. Rollback to a verified previous compatible digest only; otherwise roll forward or pause affected writes. Retain unknown external payment obligations and reconcile provider evidence. Release rollback is not transaction rollback.

### Lab K — Supply chain incident and recovery exercise

In isolated lab, mark a harmless synthetic dependency version as compromised in a test advisory, then exercise incident response without introducing malware. Freeze new promotions, revoke affected release approval, identify deployed digests by SBOM and registry/runtime inventory, quarantine affected artifacts, preserve evidence and assess exposure. Stop vulnerable runtime capability when risk requires; coordinate financial containment rather than blanket deletion. Revoke relevant build/deploy credentials and inspect trust root integrity; distinguish credential revocation from live session termination. Rebuild from independently verified source/toolchain/lock graph using clean runners and new scoped credentials; sign and independently verify replacement. Restore private networking and authority in candidate cell, perform exact reconciliation, and reopen by approved stages. If signing infrastructure compromised, rotate trust policy and re-evaluate all statements during affected interval; do not trust old signer merely because signatures validate. Preserve previous artifact bytes and evidence in isolated custody for investigation, not for deployment. Assess data disclosure and regulatory reporting with authorized governance personnel.

### Lab L — Architecture, fault injection and benchmark harness

Add architecture checks in CI: no `Database.Migrate()` in runtime projects, no production credentials in source or artifacts, runtime projects do not reference deployment/rotation implementation, API only uses approved parameterized procedures, no raw SQL concatenation, no unsigned image references, all external actions pinned, no privileged workflows on untrusted PRs. Static regex is only a lint aid; use Roslyn semantic analysis and effective database permissions to prove meaningful boundaries. Test SQL and Redis with real providers in disposable environment. For .NET integration use WebApplicationFactory with explicit test authentication handler only in test host, never production; verify actual Entra tokens separately. Test failure before SQL commit and response loss after commit, with original payment ID. Compare independent expected exact signed postings and account totals, not totals alone. Reuse Guide 09 Lab K and Guide 05 reconciliation tests.

Benchmark controlled restore/build and admission verification. Example k6 for authorized read-only health endpoint; use dedicated isolated target and explicit approval, never public production:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options = { vus: 5, duration: '30s', thresholds: { http_req_failed: ['rate<0.01'] } };
export default function () {
  const r = http.get(`${__ENV.LAB_URL}/health`);
  check(r, { 'healthy response': x => x.status === 200 });
}
```

Provide a real test-only health route or adapt to an existing approved route before running; no route is assumed by the reused API. For financial tests use fixed synthetic actor identities and generated stable request IDs, separate create/approve stages and exact independent manifest; never use live money. BenchmarkDotNet can measure local SHA-256 and release predicate evaluation, not real network or cryptographic attestation cost. Collect real verifier latency distributions with pinned test registry and controlled concurrency. Chaos cases: scanner feed unreachable, registry unavailable, attestation missing, expired approval, policy revision changes, deployment controller response lost, SQL migration lock timeout, Redis outage, regional isolation. Expected: no unauthorized promotion, no duplicated money, explicit unknown outcomes, bounded queues and recoverable evidence. No offensive payloads or unauthorized targets are necessary.

## 06 — Enterprise banking scenarios

| Scenario | Design decision | Required proof |
|---|---|---|
| Corporate payment API update | Independent approval of image/config/migration digest | Exact payment and maker-checker tests |
| Urgent vulnerable NuGet dependency | Scoped exception only if approved; reviewed upgrade and rebuild | SBOM affected graph and patched digest |
| Third-party action change | Review action commit and nested dependencies | Workflow pin and isolated runner evidence |
| Compromised runner | Quarantine builder and rotate trust | Clean independent build and provenance |
| Registry tag overwritten | Deploy immutable digest | Actual workload platform digest |
| Wrong SQL migration | Block before execution | Reviewed hash and expected pre-schema |
| Ledger schema expansion | Separate migration identity, mixed-version checks | Exact effects and rowversion behavior |
| Redis serializer update | Versioned cache key/schema | Old/new contract and outage tests |
| Outbox event update | Backward-compatible reader and durable identity | Replay and inbox deduplication |
| Settlement workflow release | Preserve provider reference and unknown states | Provider evidence and reconciliation |
| Regional disaster | Recover verified artifact and keys, fence writers | Current policy, exclusive authority, independent history |
| Emergency deployment | Time-bound independent approval, no hard-gate bypass | Incident record and post-release review |

### Case study — dependency compromise after deployment

A test advisory marks an internal package version as affected. Inventory identifies two image digests in four cells. Freeze promotion, establish affected build interval and whether runtime exposure exists. Preserve source, build logs, SBOMs, signing records and actual imageIDs. If payment integrity is uncertain, restrict affected mutations, retain outstanding settlement obligations and reconcile expected instructions. Rebuild from known-good reviewed dependency and isolated builder, verify provenance independently, release to one cell, observe and reconcile, then progressively deploy. A new tag pointing to old digest is not remediation. Check stale workers, jobs and standby replicas too.

### Case study — migration timeout during canary

Migration controller loses response after executing reviewed expansion. Do not start an unrelated rollback. Read actual schema and migration evidence with approved principal; determine committed versus rolled-back state. If expansion committed and old application remains compatible, continue verification without repeating destructive work. If unknown, halt affected promotion and investigate. Restore to a separate database if needed; never overwrite committed newer payment history. Reconcile exact effects before resuming.

### Case study — signing authority unavailable

Existing approved healthy workloads continue subject to runtime security policy. New release verification fails closed; queue bounded work and defer noncritical change. Emergency change requires alternate independently trusted signing/verification path and explicit approval, not bypass. Measure time to recover builder trust, not merely registry connectivity.

## 07 — Performance, security and operations

### 7.1 Worked engineering calculations

All values below are hypothetical planning examples, not measured benchmarks, provider quotas or production SLOs. Use measured distributions and account for correlations, overhead and retries.

| # | Model | Worked example | Interpretation |
|---|---|---|---|
| 01 | Sequential pipeline | 2+5+8+3+4 = 22 min | Critical path if all serial |
| 02 | Parallel scanning | max(8,3,4)=8 min vs 15 min | Shared resources may reduce saving |
| 03 | Runner occupancy | 12 jobs/h × 20/60 h = 4 | Mean concurrent jobs |
| 04 | Target runner count | ceil(4/0.7)=6 | Headroom for variation |
| 05 | Build cache speedup | 18/6=3× | Validate cache trust |
| 06 | Download traffic | 60 builds × 0.8 GB=48 GB/day | Cold dependency traffic |
| 07 | Mirror hit ratio | 48×(1−0.9)=4.8 GB/day | Upstream bytes idealized |
| 08 | SBOM storage | 100 releases × 2 MB × 365=73 GB/year | Before retention copies |
| 09 | Evidence copies | 73×2=146 GB | Independent custody |
| 10 | Registry capacity | 500 images × 400 MB=200 GB | Upper raw estimate before shared layers |
| 11 | Pull bandwidth | 40 × 400 MB / 60 s=266.7 MB/s | ~2.13 Gbit/s payload |
| 12 | Verifier concurrency | 30/s × 0.2 s=6 | Little's Law |
| 13 | Verifier permits | ceil(6/0.6)=10 | Capacity headroom |
| 14 | Cache outage | 1/(1−0.95)=20× | Eligible verification-cache amplification |
| 15 | Revocation window | 60 s poll + 30 s cache + 15 s propagation=105 s | Conservative sequential bound, only if all bounded |
| 16 | Approval expiry | 30 min−12 min queue−8 min verification=10 min | Remaining validity budget |
| 17 | Canary exposure | 2,000/s × 0.01 × 600=12,000 requests | Not necessarily unique payments |
| 18 | Zero-failure upper bound | 3/1,000≈0.003 | Approximate 95% binomial bound if independent |
| 19 | Regional rollout | 8 cells × 12 min=96 min | Serial staged rollout |
| 20 | Blue/green capacity | 6 replicas × 2=12 | Double app capacity, dependencies separate |
| 21 | Migration log growth | 5 million rows × 300 B=1.5 GB | Simplified log bytes; measure indexes/overhead |
| 22 | Backfill time | 5 million/2,000 per s=2,500 s | ~41.7 min excluding pauses |
| 23 | Backfill batch time | 1,000/2,000=0.5 s | Idealized work time |
| 24 | Connection rotation | 30 pods × 32 pool × 2 gens=1,920 | Configured upper bound |
| 25 | Retry amplification | 1+0.1+0.01=1.11 | Two retries, independent 10% failure assumption |
| 26 | Audit ingestion | 200/s × 800 B=160 kB/s | 13.824 GB/day |
| 27 | Security evidence retention | 13.824×30×2=829.44 GB | Raw decimal storage |
| 28 | Recovery restore | 500 GB / 0.2 GB/s=2,500 s | ~41.7 min before verification |
| 29 | Recovery duration | 10+42+15+20+8=95 min | Sequential detection/restore/keys/reconcile/reopen |
| 30 | Affected instructions | 400/s × 12 s=4,800 | Potential identity exposure, not loss |
| 31 | Rollout error budget | 0.001×1,000,000=1,000 errors | Example request SLO; financial invariant has zero tolerance |
| 32 | Scan backlog | 1,200 pending/(20−12)/min=150 min | Requires service rate greater than arrival |

Benchmark record: commit, image digest, SDK, runner image, CPU/memory, cache state, dependency feed snapshot, tool versions, concurrency, sample count, p50/p95/p99, failures, throughput and confidence assumptions. Compare clean baseline and controlled changes. Do not compare warm cache to cold without labeling. For financial testing report goodput of unique correct effects, not HTTP successes alone. Record rejected, duplicate, unknown and reconciled counts separately.

### 7.2 Security observability

Emit bounded structured events: release proposed, verification accepted/refused, approval, consumed intent, policy freeze, admission denial, rollout stage, schema version, migration result, reconciliation mismatch, credential access, registry deletion and trust-root changes. Include stable release ID, artifact digest, target cell, policy revision, actor identity reference and reason code in protected audit. Do not emit bearer tokens, secret values, customer payment payloads or raw plans. Metrics use bounded labels (stage, cell, outcome), not digest or user ID; trace/log lookup uses protected correlation. OpenTelemetry ActivitySource/Meter around build controller and deployment orchestration; trace context is not authorization evidence. Independent audit retention with write-only producer permissions and read-only custodian. Alert on missing evidence as well as explicit errors. Monitor registry pull failures, admission webhook errors, verification cache age, runner queue depth, scan feed freshness, migration lock waits and outbox backlog. SLOs: release verification availability, time to remediate affected exposure, deployment lead time, change failure rate, time to recover trusted delivery; hard gates remain independent.

### 7.3 Operational runbooks

| Trigger | Immediate action | Verification before closure |
|---|---|---|
| Unknown builder | Freeze promotion and isolate runner | Independent provenance and clean build |
| Dependency advisory | Match exact SBOM and runtime inventory | Patched digest or scoped approved exception |
| Exposed credential | Revoke at target, preserve evidence | Old credential and sessions cannot act |
| Invalid signature | Block exact artifact | Expected signer and subject verified |
| Missing SBOM | Block candidate | Schema-valid digest-bound SBOM |
| Stale advisory feed | Defer promotion | Fresh verified feed |
| Registry outage | Bound pulls, preserve approved running workload | Exact retained artifacts available |
| Admission outage | Block new protected workload | Restored policy and negative tests |
| Release timeout | Read actual intent and target state | No duplicate or stale deployment |
| Migration block | Stop expansion, inspect lock chain | Expected schema and financial evidence |
| Canary regression | Halt rollout, choose compatible recovery | Reconcile exact effects |
| Trust root compromise | Freeze, rotate policy and revalidate history | Approved replacement root and rebuilt artifacts |
| Regional recovery | Verify candidate identity, artifacts, keys and fencing | Independent reconciliation |
| Audit gap | Preserve evidence, stop sensitive promotion | Complete independently verified history |

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mode | Better design |
|---|---|---|
| Mutable production tags | Unreviewed bytes deployed | Exact digest |
| Rebuild for each environment | Different untested artifact | Build once, promote |
| Trust signature alone | Compromised authorized builder | Independent provenance and risk checks |
| Trust SBOM alone | Unknown or malicious behavior missed | Layered verification |
| Only scan direct dependencies | Transitive exposure missed | Full resolved graph |
| Floating SDK/package versions | Nonreproducible graph | Pin reviewed versions |
| Lock file without locked restore | Graph silently changes | Fail on mismatch |
| Shared untrusted cache | Poisoned restore/build inputs | Trust-tier isolation |
| Public fallback for internal packages | Wrong trust domain | Mirror and mapping |
| Ignore advisory outage | False clean report | Explicit freshness gate |
| CVSS as sole priority | Misaligned business risk | Exploit and exposure context |
| Permanent VEX suppression | Stale evidence | Scoped expiring review |
| Scan source only | Final image components missed | Scan actual digest |
| Unpinned CI actions | Workflow dependency drift | Reviewed full commit SHA |
| PR with production credential | Untrusted execution privilege | Separate jobs and identities |
| Persistent shared runners | Cross-job contamination | Ephemeral isolated runners |
| Deployment identity signs own evidence | Collapsed trust | Independent verifier |
| Maker approves own deployment | No separation of duties | Independent checker |
| Approval bound to tag | Artifact substitution | Bind all digests and target |
| Redis stores authoritative approval | Stale permit | SQL current gate |
| Retry creates new release ID | Duplicate side effects | Durable identity and reconcile |
| Admission only checks tags | Untrusted signed/unsigned content | Digest and signature/provenance |
| Broad namespace exemptions | Enforcement gap | Govern narrow exceptions |
| Fail open on verifier outage | Unverified deployment | Block new promotion |
| Kill all running pods on scanner outage | Availability cascade | Risk-based runtime containment |
| Runtime performs migrations | Excessive DDL permissions | Dedicated migration controller |
| Idempotent SQL assumed drift-safe | Partial/incorrect schema | Preconditions and postconditions |
| Contract in same rollout | Old API breaks | Expand–contract |
| Backfill pending payment revisions blindly | Invalid approval evidence | Explicit version-aware design |
| Rollback restores old database over live history | Lost committed obligations | Isolated restore and reconcile |
| Shadow mutating traffic | Duplicate financial effects | Read-only or synthetic shadow |
| Canary only checks HTTP status | Financial errors hidden | Exact-effect reconciliation |
| Unbounded registry retries | Outage amplification | Bounded retry and backpressure |
| Publish raw Terraform plan | Secret leakage | Protected plan custody |
| Treat IaC plan as effective state | Drift missed | Post-deploy verification |
| Ignore init/ephemeral containers | Policy coverage gap | All image fields |
| Assume private endpoint is authorization | Excessive data access | Scoped resource IAM |
| Ignore standby image inventory | Compromised failover | All-region inventory |
| Delete incident evidence | Cannot investigate | Isolated protected retention |
| Claim SLSA level from action name | Unsupported assurance | Verify exact track requirements |

## 09 — Testing and validation

All tests must use authorized isolated resources and synthetic fixtures. Expected results are acceptance criteria, not executed results. Capture tool version, policy revision, artifact identity, evidence location and reviewer. Each negative case must verify absence of unauthorized side effects, not just error status.

### Source and dependency governance

| ID | Authorized fixture | Expected evidence |
|---|---|---|
| V01 | Unreviewed protected branch change | Merge blocked |
| V02 | Workflow edit without required owner | Merge blocked |
| V03 | Stale review after change | Independent reapproval required |
| V04 | Untrusted PR requests OIDC | No production credential |
| V05 | Unpinned action | Lint gate rejects |
| V06 | Locked package graph changed | Restore fails |
| V07 | Unmapped transitive package in clean cache | Restore fails |
| V08 | Wrong trust-tier cache | Cache refused or rebuilt |
| V09 | Unavailable mandatory audit source | Promotion blocked |
| V10 | High-severity dependency fixture | Risk gate rejects |
| V11 | Expired vulnerability exception | Promotion blocked |
| V12 | VEX for different product digest | Suppression rejected |

### Build and artifact evidence

| ID | Authorized fixture | Expected evidence |
|---|---|---|
| V13 | Clean independent rebuild | Defined output hashes compare |
| V14 | Changed compiler version | Build identity differs and approval required |
| V15 | Undeclared network dependency | Hermetic experiment fails |
| V16 | Unexpected files in image | Inventory gate rejects |
| V17 | Missing platform SBOM | Promotion blocked |
| V18 | Malformed SBOM | Schema validation rejects |
| V19 | Wrong subject digest | Verification rejects |
| V20 | Wrong OIDC issuer | Verification rejects |
| V21 | Wrong signer workflow | Verification rejects |
| V22 | Wrong source commit | Policy rejects |
| V23 | Missing provenance predicate | Promotion blocked |
| V24 | Untrusted evidence writer | Permission denied |

### Release and deployment

| ID | Authorized fixture | Expected evidence |
|---|---|---|
| V25 | Maker attempts checker action | Denied and no intent |
| V26 | Verifier attempts approval | Denied |
| V27 | Deployer attempts proposal | Denied |
| V28 | Expired approval | New intent denied |
| V29 | Policy freeze before consumption | New intent denied |
| V30 | Concurrent freeze and consume | One serialized outcome; reconcile prior intent |
| V31 | Wrong target | Denied |
| V32 | Wrong image digest | Denied |
| V33 | Wrong migration digest | Denied |
| V34 | Wrong config digest | Denied |
| V35 | 32 concurrent consumption attempts | Exactly one durable intent |
| V36 | Lost response after consume | Existing intent recovered, no new authorization |
| V37 | Unsigned digest | Signature gate rejects |
| V38 | Mutable tag | Admission rejects |
| V39 | Unapproved init image | Admission rejects |
| V40 | Unapproved ephemeral image | Admission rejects |
| V41 | Verifier outage | New promotion blocked |
| V42 | Older deployment controller resumes | Target rejects obsolete generation |

### Financial and schema compatibility

| ID | Authorized fixture | Expected evidence |
|---|---|---|
| V43 | Runtime attempts DDL | Permission denied |
| V44 | Concurrent migration controller | One cooperative lock owner |
| V45 | Migration lock timeout | No unapproved partial effects |
| V46 | Existing wrong column type | Drift detected |
| V47 | Old API against expanded schema | Approved old contract works |
| V48 | New API against incompatible schema | Promotion blocked |
| V49 | Duplicate payment across old/new nodes | One financial effect |
| V50 | Maker self-approval | No postings |
| V51 | Revoked checker | No new posting |
| V52 | Lost response after financial commit | Original receipt reconciled |
| V53 | Failure before financial commit | No partial postings |
| V54 | Unknown settlement during rollback | Hold remains until definitive evidence |
| V55 | Cache schema mismatch | Safe bounded fallback |
| V56 | Redis unavailable | No authorization fail-open |
| V57 | Outbox replay after deployment | One consumer effect |
| V58 | Pending payment metadata change | Revision and approval checked |

### Operations and recovery

| ID | Authorized fixture | Expected evidence |
|---|---|---|
| V59 | Scanner advisory feed stale | Release deferred |
| V60 | Registry unavailable | Bounded retries and existing workload preserved subject to policy |
| V61 | Canary technical SLO breached | Rollout halts |
| V62 | Canary financial mismatch | Immediate affected mutation halt and reconciliation |
| V63 | Audit destination unavailable | Sensitive promotion blocked or durable evidence retained under policy |
| V64 | Runner compromised fixture | Freeze affected trust and rebuild |
| V65 | Revoked release in standby cell | Recovery candidate blocked |
| V66 | Prior image incompatible with schema | Rollback refused |
| V67 | Old region cannot be independently fenced | Financial promotion refused |
| V68 | Independent evidence missing | Recovery remains incomplete |
| V69 | Restore to isolated target | Original history preserved |
| V70 | Policy cache stale after revocation | Current admission policy enforced |
| V71 | Plan contains sensitive value | Public export blocked |
| V72 | Unexpected cloud drift | Deployment blocked or remediated |
| V73 | Capacity test under cache outage | Bounded queues and protected financial goodput |

Traceability: I01→digest and admission tests; I02–I04→source and dependency tests; I05–I07→artifact and release tests; I08–I10→schema and financial tests; I11–I14→operations/recovery tests. Keep each evidence record linked to the corresponding requirement and release digest. Tests for target-side generation fencing, real signatures, cloud drift and provider settlement are extension acceptance tests, not implemented by the local SQL release gate.

## 10 — Production readiness checklist

All unchecked items require evidence and named owner before production. Do not treat document completion as approval.

### Source, build and dependencies
- [ ] Threat model covers build and release trust boundaries.
- [ ] Protected branches and review enforcement verified.
- [ ] Workflow changes require designated owner approval.
- [ ] Bypass permissions tightly governed and audited.
- [ ] Untrusted PR cannot acquire production credentials.
- [ ] Third-party actions pinned and reviewed.
- [ ] Runner trust tiers and ephemeral cleanup verified.
- [ ] SDK, tool and base image identities pinned.
- [ ] Approved package sources and mapping documented.
- [ ] Internal package namespace reserved.
- [ ] Clean locked restore passes.
- [ ] Direct and transitive audit enabled.
- [ ] Advisory feed freshness tested.
- [ ] Dependency exceptions scoped and expiring.
- [ ] Reproducibility scope and limitations recorded.
- [ ] Build inputs and isolation independently verified.

### Evidence and approval
- [ ] Final image SBOM includes each required platform.
- [ ] SBOM schema and digest binding verified.
- [ ] SAST, SCA, DAST, secret, image and IaC scan evidence retained.
- [ ] VEX claims independently validated.
- [ ] Expected signer and issuer policy configured.
- [ ] Provenance predicate and source/build identity checked.
- [ ] Trust root rotation and incident process tested.
- [ ] Evidence custody independent of builder.
- [ ] Exact artifact, migration and config digests approved.
- [ ] Approval target and policy revision bound.
- [ ] Maker, verifier, checker and deployer separated.
- [ ] Approval expiry and revocation tested.
- [ ] Deployment intent and unknown outcome recovery tested.
- [ ] Current target-side generation enforcement verified.

### Infrastructure and runtime
- [ ] ACR admin account disabled where applicable.
- [ ] Registry identities scoped to required repositories/actions.
- [ ] Private connectivity and DNS verified.
- [ ] Immutable artifacts retained for recovery.
- [ ] Referrer/attestation retention and replication verified.
- [ ] Admission checks regular, init and ephemeral images.
- [ ] Signature/provenance admission enforced.
- [ ] Webhook failure behavior verified.
- [ ] Policy cache freshness and exclusions governed.
- [ ] Federated CI/CD identities scoped to approved environments.
- [ ] IaC plan digest approved and sensitive state protected.
- [ ] Effective infrastructure drift checked.
- [ ] Runtime image and configuration identity monitored.
- [ ] No production secrets present in artifacts.

### Financial compatibility and recovery
- [ ] Runtime cannot perform DDL.
- [ ] Migration identity and SQL permissions reviewed.
- [ ] Reviewed script hash verified before execution.
- [ ] Expected pre/post schema verified.
- [ ] Module signatures and RLS verified after migration.
- [ ] Expand–contract compatibility proven.
- [ ] Backfill checkpoints and financial revisions protected.
- [ ] Redis schema and outage behavior verified.
- [ ] Cross-version payment idempotency proven.
- [ ] Outbox and inbox replay compatibility proven.
- [ ] Independent financial manifest and exact postings reconciled.
- [ ] Canary hard invariants and SLO criteria approved.
- [ ] Rollback compatibility and trusted artifact checked.
- [ ] Outstanding settlement obligations preserved.
- [ ] Regional candidate artifact and independent fencing verified.
- [ ] Security incident and compromised-dependency recovery rehearsed.
- [ ] Protected audit and evidence restoration tested.
- [ ] Capacity and failure tests executed and reviewed.
- [ ] Residual risks approved with named owners and expiry.

## 11 — Architecture Decision Record — ADR-SEC-010

**Status:** Proposed teaching reference, not production approval. **Context:** Banking cells depend on trusted software artifacts, compatible financial schemas and independently controlled release authority. Compromise of source, dependency, runner or deployment identity can bypass ordinary application defenses. **Decision:** Adopt secure SDLC with SSDF practices, controlled dependency sources, locked builds, isolated runners, digest-bound provenance/SBOM, independent verification and release approval, federated identities, admission enforcement and progressive delivery. Financial correctness remains resource-authoritative; migration and rollback must preserve committed obligations. **Alternatives:** unsigned tag-based deploy (rejected: weak identity); single privileged pipeline (rejected: collapsed authority); full reproducibility for every artifact immediately (defer based on feasibility, document gap); manual-only release (insufficient repeatability). **Consequences:** increased evidence storage, build/verification latency and operational complexity; reduced drift and clearer recovery evidence. Mandatory verification outage blocks new promotion; existing workloads managed under explicit risk policy. **Validation:** section 09, actual SQL integration and independent target enforcement, policy tests, incident drill. **Review triggers:** builder trust change, new major SDK/registry/policy engine, incident, financial schema change, regulatory requirement, regional architecture change. **Owners:** platform, security, financial domain, release governance and independent reconciliation teams. **Residual risk:** authorized malicious code, shared compromised toolchain, unverifiable runtime compromise and cross-region control-plane failure require additional controls. No compliance claim.

Reusable ADR template: context and assets; decision and constraints; alternatives; exact evidence requirements; trust boundaries; operational and financial consequences; migration/recovery; owners and review triggers; residual risks; acceptance criteria.

## 12 — Official technical references

Selected references checked during authoring: NIST SSDF, Microsoft NuGet source mapping/audit/lock files, EF migration application, GitHub attestations and Kyverno image verification. Remaining links are authoritative starting points; exact version and availability should be verified before implementation.

1. [NIST SSDF 1.1](https://csrc.nist.gov/pubs/sp/800/218/final)
2. [NIST SSDF project](https://csrc.nist.gov/Projects/ssdf)
3. [SLSA specification](https://slsa.dev/spec/)
4. [in-toto](https://in-toto.io/)
5. [Sigstore documentation](https://docs.sigstore.dev/)
6. [Cosign verification](https://docs.sigstore.dev/cosign/verifying/verify/)
7. [SPDX](https://spdx.dev/)
8. [CycloneDX](https://cyclonedx.org/)
9. [OpenVEX](https://openvex.dev/)
10. [CVE](https://www.cve.org/)
11. [FIRST CVSS](https://www.first.org/cvss/)
12. [FIRST EPSS](https://www.first.org/epss/)
13. [CISA KEV](https://www.cisa.gov/known-exploited-vulnerabilities-catalog)
14. [OWASP dependency check](https://owasp.org/www-project-dependency-check/)
15. [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
16. [OWASP ZAP](https://www.zaproxy.org/docs/)
17. [NuGet security practices](https://learn.microsoft.com/en-us/nuget/concepts/security-best-practices)
18. [NuGet source mapping](https://learn.microsoft.com/en-us/nuget/consume-packages/package-source-mapping)
19. [NuGet auditing](https://learn.microsoft.com/en-us/nuget/concepts/auditing-packages)
20. [NuGet PackageReference and locks](https://learn.microsoft.com/en-us/nuget/consume-packages/package-references-in-project-files)
21. [NuGet configuration](https://learn.microsoft.com/en-us/nuget/schema/nuget-config-file)
22. [Central package management](https://learn.microsoft.com/en-us/nuget/consume-packages/central-package-management)
23. [.NET restore](https://learn.microsoft.com/en-us/dotnet/core/tools/dotnet-restore)
24. [.NET global.json](https://learn.microsoft.com/en-us/dotnet/core/tools/global-json)
25. [EF Core migrations](https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/applying)
26. [EF tooling](https://learn.microsoft.com/en-us/ef/core/cli/dotnet)
27. [SQL application locks](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
28. [GitHub Actions security](https://docs.github.com/en/actions/security-for-github-actions/security-guides/security-hardening-for-github-actions)
29. [GitHub artifact attestations](https://docs.github.com/en/actions/concepts/security/artifact-attestations)
30. [GitHub Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure)
31. [GitHub branch protection](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches)
32. [Azure DevOps service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/library/service-endpoints)
33. [Azure DevOps approvals and checks](https://learn.microsoft.com/en-us/azure/devops/pipelines/process/approvals)
34. [Azure workload federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation)
35. [ACR documentation](https://learn.microsoft.com/en-us/azure/container-registry/)
36. [ACR image locking](https://learn.microsoft.com/en-us/azure/container-registry/container-registry-image-lock)
37. [ACR private link](https://learn.microsoft.com/en-us/azure/container-registry/container-registry-private-link)
38. [Kubernetes admission](https://kubernetes.io/docs/reference/access-authn-authz/validating-admission-policy/)
39. [Kubernetes images](https://kubernetes.io/docs/concepts/containers/images/)
40. [Gatekeeper](https://open-policy-agent.github.io/gatekeeper/website/docs/)
41. [OPA](https://www.openpolicyagent.org/docs/)
42. [Kyverno verify images v1.15](https://release-1-15-0.kyverno.io/docs/policy-types/cluster-policy/verify-images/)
43. [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/)
44. [Terraform dependency lock](https://developer.hashicorp.com/terraform/language/files/dependency-lock)
45. [Terraform plan](https://developer.hashicorp.com/terraform/cli/commands/plan)
46. [Docker build](https://docs.docker.com/build/)
47. [OCI image specification](https://github.com/opencontainers/image-spec)
48. [Syft](https://github.com/anchore/syft)
49. [Trivy](https://trivy.dev/)
50. [OpenTelemetry](https://opentelemetry.io/docs/)
51. [Redis security](https://redis.io/docs/latest/operate/oss_and_stack/management/security/)
52. [k6](https://grafana.com/docs/k6/latest/)
53. [BenchmarkDotNet](https://benchmarkdotnet.org/)
54. [Reproducible builds](https://reproducible-builds.org/docs/)

### Related handbook guides

- [security-architecture-threat-modeling-decision-guide](guide-01-architecture-and-threat-modeling.md)
- [security-identity-authentication-decision-guide](guide-02-identity-and-authentication.md)
- [security-authorization-access-control-decision-guide](guide-03-authorization-and-access-control.md)
- [security-oauth2-openid-connect-decision-guide](guide-04-oauth2-and-openid-connect.md)
- [security-api-web-application-security-decision-guide](guide-05-api-and-web-application-security.md)
- [security-cryptography-key-management-decision-guide](guide-06-cryptography-and-key-management.md)
- [security-secrets-workload-identity-decision-guide](guide-07-secrets-and-workload-identity.md)
- [security-database-data-security-decision-guide](guide-08-database-and-data-security.md)
- [security-zero-trust-network-security-decision-guide](guide-09-zero-trust-and-network-security.md)
- [sql-server-database-devops-schema-evolution-decision-guide](../../databases/sql-server/database-devops-schema-evolution.md)
- [distributed-workflow-orchestration-state-machines-decision-guide](../../system-design/distributed-systems/decision-guides/workflow-orchestration-and-state-machines.md)
- [distributed-multi-region-architecture-disaster-recovery-decision-guide](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md)
- [distributed-enterprise-reference-architecture-decision-guide](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md)

### Validation status and scope

Document structure and local relative links checked programmatically. No .NET SDK, Docker or sqlcmd available in authoring environment. SQL/C# compilation, container builds, cloud provisioning, policy admission, actual signing, Mermaid rendering and benchmarks were not executed. The banking SQL/API core is reused from Guide 09; release SQL gate and C# rule tests are new teaching examples. Pipeline YAML, actual attestations, complete deployment controller, per-release revocation, target-side fencing, full migration tooling, scanner policy integration and production settlement are extensions requiring environment-specific implementation and verification. No production release or security assurance is claimed.
