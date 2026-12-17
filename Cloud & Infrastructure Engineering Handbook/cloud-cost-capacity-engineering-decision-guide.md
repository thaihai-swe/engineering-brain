# Guide 13 — Cloud Cost & Capacity Engineering Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.13 of 15 | ADR-CLOUD-013**  
**Baseline:** 14 December 2026. **Status:** authored design and laboratory workbook; selected documentation checked; no Azure billing records, cloud measurements or production approval.

## 01 — Core principles and mental models

### 1.1 Mission, boundaries and evidence

The [master roadmap](enterprise-engineering-master-roadmap.md) requires estimating and measuring cost per transaction. The [Phase 04 capstone](phase-04-security-engineering-integration-review.md) supplies the synthetic Singapore banking cell and unresolved security debt. This guide closes no previous acceptance gate. It builds a consistent planning model and a repeatable way to replace assumptions with evidence.

| Label | Meaning |
|---|---|
| V-DOC | Directly inspected handbook content or static artifact check |
| V-REF | Limited claim checked against official documentation retrieved during authoring |
| P | Proposed design, rate, workload or threshold; not a measured result |
| E | Executed experiment with environment, inputs, raw outputs and reproducible result |
| B | Authenticated billing export or invoice reconciled to its scope and period |
| A | Independent accountable acceptance |
| U | Unknown, unavailable or unverified |

All prices in worked examples are invented SGD planning inputs. No retail price retrieval, contractual price sheet, invoice, workload benchmark or production data was used. Python arithmetic checks, if reported, establish arithmetic only. Do not close a regulatory, security, capacity or financial correctness gate based on this document.

### 1.2 FinOps as an engineering control loop

FinOps is a collaborative operating practice, not an annual cost-cutting exercise. Engineers own resource demand and system behavior; finance owns accounting and reconciliation; procurement owns contracted pricing and commitment terms; product owns demand and business value; security/risk owns mandatory control acceptance. The FinOps Framework cycles through Inform, Optimize and Operate [R01]. Inform establishes trusted cost, usage, ownership and business denominators. Optimize compares architecture, rate and usage options subject to constraints. Operate implements reviewed changes, measures results and repeats. A recommendation is not a saving until a comparable counterfactual and actual usage support it.

```mermaid
flowchart LR
  A[Inform: reconcile cost and demand] --> B[Optimize: model safe alternatives]
  B --> C{Mandatory constraints satisfied?}
  C -->|No| A
  C -->|Yes| D[Operate: approved change and measure]
  D --> E[Independent verification]
  E --> A
```

Maturity progression: crawl with complete ownership and a monthly reconciled bill; walk with daily allocations, forecasts and measurable resource budgets; run with automated evidence pipelines, scenario-based planning and controlled optimization. Mature does not mean fully autonomous financial changes. Do not purchase commitments, delete data or scale down critical systems without accountable approval.

### 1.3 Economics vocabulary and decision boundaries

| Concept | Engineering interpretation | Example |
|---|---|---|
| CapEx | Capitalized acquisition under finance rules | Owned server procurement |
| OpEx | Operating expenditure under finance rules | Monthly managed service consumption |
| Fixed | Does not change over the modeled demand range | Minimum replicas, base license |
| Variable | Changes with usage | Request or data processing meter |
| Marginal | Increment for one additional unit | Extra messages or next node step |
| Sunk | Already incurred and not recoverable | Past migration effort |
| Direct | Traceable to an owner | Payment API compute |
| Shared | Allocated using a documented driver | Hub firewall |
| Indirect | Supporting operating cost | Platform on-call and audit review |
| TCO | Comparable lifecycle costs including transition and exit | 36-month hosting comparison |
| ROI | Net benefit divided by investment over agreed horizon | Automation labor reduction |

Cost optimization is constrained minimization, not minimizing invoices alone. Formally choose architecture x to minimize lifecycle cost C(x) subject to security gates, financial invariants, latency and throughput SLO, failure capacity, RTO/RPO, residency, quotas and staffing. A low cost score cannot compensate for a failed hard gate. Discount future cash flows for NPV if finance requires it; never assume a reservation accounting treatment or tax classification without finance review.

### 1.4 The denominator is a business contract

Requests include retries, failed requests, health checks and reads. Successful HTTP responses do not necessarily mean committed financial effects. Unique committed payments require durable transaction identity; independently reconciled payments require a separate verifier to match authoritative committed records to expected instructions and applicable external settlement receipts. Define cohort by commit period, reconciliation cutoff, currency and tenant scope; report late reconciliation separately and restate prior periods transparently. Never use sampled spans, queue deliveries, Redis counters or raw 200 responses as the final denominator.

| Metric | Numerator | Denominator |
|---|---|---|
| Cost/request | Allocated service cost | Eligible requests |
| Cost/successful operation | Same scope | Successful eligible operations |
| Cost/committed payment | Same scope | Distinct durable committed payments |
| Cost/reconciled payment | Same scope | Independently verified distinct payments |
| Cost/settlement obligation | Broker/worker allocation | Unique verified completed obligations |

If denominator is zero or unverified, report undefined/unknown, not zero cost. Report gross cost and cost after credits separately; match scope and period to denominator. For an illustrative S$30,000 and 30m requests, 29m successful operations, 3.01m committed and 3m reconciled, unit costs are S$0.001, 0.00103448, 0.00996678 and 0.01 respectively. The numerator is the same only to demonstrate denominator choice, not a universal allocation policy.

### 1.5 Inherited architecture constraints (V-DOC)

| ADR | Constraint carried forward |
|---|---|
| [001](cloud-architecture-fundamentals-decision-guide.md) | Managed-service-first; SQL MI compatibility gate and SQL VM fallback |
| [002](cloud-landing-zones-governance-decision-guide.md) | Separate production, nonproduction and DR subscriptions; governance and allocation |
| [003](cloud-infrastructure-as-code-decision-guide.md) | Bicep primary, separate Terraform ownership/state; approved changes |
| [004](cloud-networking-decision-guide.md) | Separate hubs, private DNS/paths, explicit denied connections |
| [005](cloud-identity-iam-decision-guide.md) | Separate deployment, runtime, grant and reconciliation identities |
| [006](cloud-compute-architecture-decision-guide.md) | ACA preferred unless AKS requirements justify complexity; measured performance |
| [007](cloud-container-engineering-decision-guide.md) | Locked .NET builds, signed digest promotion, SBOM and restricted execution |
| [008](cloud-kubernetes-fundamentals-decision-guide.md) | Local labs distinct from actual AKS; declarative lifecycle |
| [009](cloud-kubernetes-production-architecture-decision-guide.md) | Zone-loss capacity, PDB, node surge and bounded downstream budgets |
| [010](cloud-data-platforms-decision-guide.md) | SQL authority, Redis derived, Service Bus durable obligations, protected evidence |
| [011](cloud-resilience-multi-region-decision-guide.md) | Active-passive authority, exclusive writer fencing, independently verified recovery |
| [012](cloud-observability-decision-guide.md) | Correlated operational telemetry, separate unsampled financial evidence |

SQL transaction-local current entitlements, distinct maker/checker, tenant isolation, durable idempotency, append-only financial effects, transactional outbox/inbox, independent reconciliation and exclusive writer authority are non-negotiable. A Redis lock, queue lock, Kubernetes lease or sampled trace cannot replace these. Regional standby must not become an independent writer. Phase 04 debt D02–D16 remains open as applicable.

## 02 — Architecture and internal mechanisms

### 2.1 Cost and usage data architecture

```mermaid
flowchart LR
  A[Azure invoice and exports] --> B[Immutable raw landing]
  C[Contracted price sheet] --> B
  D[Azure Monitor and Prometheus] --> E[Usage fact table]
  F[Independent financial reconciliation] --> G[Verified cohort counts]
  B --> H[Versioned normalization]
  H --> I[Cost facts]
  I --> J[Allocation ledger]
  E --> J
  J --> K[Cost and capacity mart]
  G --> K
  K --> L[Forecast and decision review]
  L --> M[Approved Bicep or workload change]
  M --> D
```

Keep raw exports in a protected finance-owned account with separate reader, ingestion and audit roles. Ingest manifest, schema version, source scope, generation time, billing period, file hashes, row counts and currency. A daily month-to-date export may replace earlier partitions rather than add new charges; ingest one complete selected snapshot per coverage key and keep old snapshots for history. Never deduplicate by resource ID/date alone: distinct meters and adjustment lines can share those fields. Preserve signed charges, refunds, late postings and purchase lines. Quarantine missing files or schema changes. Publish only reconciled snapshots and label provisional periods.

Azure billing hierarchy varies by agreement: MCA billing account/profile/invoice section and EA enrollment/account structures are not identical to management group/subscription/resource group/resource hierarchy. Billing visibility and ARM permissions are separate; a resource Contributor may not see all negotiated prices. Cost Management supports different scopes and features depending on agreement and permission [R02–R04]. Map resource identity to cost center with effective-dated ownership; deleted resources must remain attributable. Use Azure Resource Graph for current inventory, not historical invoice truth. Cost Analysis is a useful exploration view, not a replacement for immutable reconciled exports.

### 2.2 Actual, amortized and FOCUS cost

Actual cost records charges and purchases in their billing representation; amortized cost allocates commitment cost across benefit periods and usage including unused portions. Do not add actual and amortized totals. FOCUS (FinOps Open Cost and Usage Specification) normalizes provider terminology and includes BilledCost and EffectiveCost [R05–R08]. Use BilledCost for invoice-oriented reconciliation and EffectiveCost for allocation economics, with documented scope, currency, tax/credit and reconciliation differences. Provider exports may add x_ fields. Check version-specific schema and unsupported scopes; retrieved Microsoft documentation states management group scope is not supported for FOCUS exports [R05]. Do not assume all invoice items appear in an arbitrary subscription export. Native export schemas differ by agreement and version; map explicitly rather than assuming field names. ListCost/ContractedCost are comparison inputs, not amounts to add to BilledCost. Usage quantity × unit price is not always the invoice amount due to tiers, discounts, rounding, credits and commitments.

Pricing sources: Retail Prices API for public list rate discovery, Azure Pricing Calculator for estimates, authenticated price sheet/contract for agreed rates, billing export/invoice for observed charges. Retail prices are not customer-specific; filter exact meter, SKU, region, currency, effective date, unit and price type, follow pagination and store raw response. Never convert USD using an unstated FX rate. Azure Hybrid Benefit depends on eligible licenses and terms; track license opportunity cost, allocation and compliance. Finance reconciles tax, credits, discounts and support charges separately. A modeled SGD value is not a converted quote.

### 2.3 Ownership, allocation and governance

Tag resources environment, workload, owner, costCenter, service, dataClass, lifecycle and expiry where supported. No customer identifiers or secrets in tags. Tags do not necessarily propagate automatically; Cost Management tag inheritance affects cost records under supported settings, not ARM resource tags themselves [R09]. Tag enforcement via policy and billing inheritance are distinct. Handle untaggable services, shared licenses, support, credits and missing resources explicitly. Allocate shared cost once, using approved consumption or capacity drivers. Keep unallocated as an explicit bucket, not hidden in a convenient workload. Showback reports costs; chargeback posts costs according to finance policy. Allocation entries must net to source cost and have effective dates and approval.

```mermaid
flowchart TD
  A[Source cost] --> B{Direct owner known?}
  B -->|Yes| C[Direct workload]
  B -->|No| D{Approved shared driver?}
  D -->|Yes| E[Weighted allocation]
  D -->|No| F[Unallocated queue]
  E --> G[Reconcile totals]
  C --> G
  F --> G
```

Example shared S$2,400 hub allocation using approved measured bytes (API 50%, workers 30%, nonprod 20%) gives 1,200/720/480. If byte counters miss private traffic, driver is unknown; use approved interim allocation explicitly, not invented measurement. For fixed reserved DR capacity, allocate by reserved criticality entitlement rather than zero traffic. Review driver stability, avoid circular allocations and retain original cost facts. Azure native allocation rules may produce allocation-specific records; do not reallocate those again without reversing/identifying the prior allocation [R10].

Budgets are notifications, not universal hard spending limits. Define actual and forecast thresholds (P: 60/80/100%), billing latency, accountable owners and escalation. At forecast 100%, review demand, anomalies, scheduled scale-out, contractual effects and noncritical waste. No automatic shutdown of financial authority, audit, security or recovery. Use separate lab subscriptions, quotas, approved replica caps, expiry policies and cleanup controls to bound exposure. Azure Advisor recommendations are leads based on observed signals and assumptions; validate tail latency, peak/failure behavior, dependency headroom and risk before implementation. Resource quota is permission ceiling; capacity reservation is a separate eligible service mechanism, potentially billable even when idle. Neither guarantees every regional SKU or dependent service will be available.

### 2.4 Capacity is a coupled system

```mermaid
flowchart LR
  A[Demand by route and tenant] --> B[Admission and API CPU]
  B --> C[SQL connection and log budget]
  B --> D[Redis memory and hot keys]
  C --> E[Durable outbox]
  E --> F[Service Bus throughput]
  F --> G[Settlement concurrency]
  G --> C
  C --> H[Independent reconciliation]
  D -->|Cache loss| C
  I[Region or zone failure] --> B
  I --> F
  J[Telemetry overhead] --> B
```

A request consumes a vector of CPU seconds, memory residency, connection hold time, log bytes, logical reads, physical I/O, network bytes, cache operations and downstream obligations. Measure distributions by bounded route class, tenant skew, payload and version. Throughput is successful unique completions/time, not requests admitted. Utilization is demand/capacity over a defined interval. Saturation appears as queues, waits, throttling, latency growth, retries and rejected work. The bottleneck may shift when one resource is scaled. Establish separate budgets for commands, optional reads, relay, settlement, reconciliation and administration. A cache outage must not starve financial commands; a retry storm must not multiply effects. Autoscaling must obey downstream constraints even if the CPU scaler requests more replicas.

### 2.5 Compute meter mechanics and resource trade-offs

| Model | Main cost drivers | Capacity risk |
|---|---|---|
| VM/VMSS | VM running allocation, OS/license, disks, network, monitoring | Deallocated vs stopped state, zone/SKU capacity, patching |
| App Service | Plan workers/tier, shared apps, slots, network | Slots share plan capacity, scaling granularity |
| ACA Consumption | Active/idle resource usage, requests and applicable grants | Minimum replicas, cold starts, SKU limits |
| ACA Dedicated | Workload profile instances and applicable management/usage meters | Idle node floor and placement |
| ACA Jobs | Execution resources and duration per hosting model | Duplicate execution, burst and downstream limits |
| Functions | Hosting-plan meters, execution/GB-s or instance capacity, storage | Cold starts, concurrency, triggers, retries |
| AKS | Cluster tier, system/user nodes, disks, networking, observability, staff | Bin-packing, DaemonSets, upgrade surge, zone loss |

Check current plan-specific pricing and billing granularity rather than apply one vCPU-hour price to all products. VM families trade CPU/memory/storage ratios; burstable credits are unsuitable for sustained peaks without proof. Spot can be evicted and should not carry sole critical capacity. Use interruptible checkpointable reporting/test workloads only with retry and cost analysis. Scale-to-zero may save idle cost but adds wake-up delay and may violate recovery or synchronous SLOs. In AKS, node allocation generally persists even when a pod is idle; requests influence scheduling, not necessarily invoice directly. Optimize bin-packing with actual allocatable resources, sidecars, daemon overhead, topology and max pods, not theoretical VM cores.

### 2.6 Data, network, registry and security meter mechanics

| Service | Capacity dimensions | Economic dimensions |
|---|---|---|
| Azure SQL DB | vCores/DTUs where supported, storage, sessions, log and I/O | Compute, storage, backup, license, replica; serverless eligibility |
| SQL MI | Tier/hardware, vCores, log governance, files, instance limits | Compute/license, storage, backups, secondary, network |
| SQL VM | VM CPU, disks/IOPS, SQL edition, HA | VM, license, disks, backup, operational labor |
| Managed Redis | Usable memory, shards, replicas, hot-key throughput | Tier/capacity, replication and transfer |
| Service Bus | Tier, MUs, payload, operations, sessions, concurrency | Premium capacity vs applicable operations/namespace meters |
| Blob/Files | Capacity, operations, access pattern, throughput, IOPS | Redundancy, tier, retrieval, early deletion, transactions |
| ACR | Image layers, concurrent pulls, replication | Tier, storage, transfer, tasks and replication |
| Key Vault | Operations, key type, HSM and throttling | Operation/key/managed HSM meters as applicable |
| Private network | Throughput, connections, IPs, SNAT | Private endpoints, processing, DNS, peering, egress |
| Firewall/NAT | Connection capacity, throughput, SNAT pools | Fixed deployment hours, data processing, IPs |
| Hybrid gateway | Circuit bandwidth, route limits | ExpressRoute/VPN gateway, provider and transfer fees |
| WAF/APIM/Front Door | Requests, units, TLS, bandwidth | Fixed tier/capacity, requests, processing and egress |

SQL MI remains a compatibility candidate, not a verified replacement. Compare SQL DB provisioned vs eligible serverless/elastic pools for other workloads; do not assume SQL MI has the same feature set or billing as SQL DB. SQL log rate and IOPS vary by tier/hardware/storage; consult resource limits [R11]. Read replicas can offload appropriately stale reads but cannot authorize transaction-local financial decisions. Storage capacity and throughput costs may rise separately from CPU. Azure Managed Redis capacity must include allocator overhead, reserved memory, replicas and shard skew. Broker Premium MU sizing requires load test, not fixed universal throughput. Blob hot/cool/cold/archive tiers differ in retrieval latency, storage/operation costs, minimum duration/early deletion conditions and supported redundancy. Immutable evidence/legal hold cannot be removed simply to save money. Never reduce key retention or audit to meet a budget.

### 2.7 Resilience and observability as explicit cost centers

Standby costs include compute, database replication/backups, broker/cache, private networking, image replication, evidence, staffing and drills. Cold standby minimizes fixed cost but increases recovery uncertainty. Warm/hot reserve capacity and prevalidate dependencies. Active-active stateless traffic is distinct from active-active financial writes. Common-mode failures (identity, DNS, artifacts, operators) can invalidate independent-region assumptions; spend on independent evidence and rehearsed recovery, not merely additional replicas. RTO includes fencing, reconciliation and traffic acceptance, not database startup only. Supplier exit includes data export, restore, alternate licenses, people, legal retention and deletion evidence.

Operational telemetry costs: Azure Monitor logs ingestion/table plans, retention, queries, export; Application Insights traces; Managed Prometheus ingested and queried samples; Grafana, Collector compute/storage; Container Insights; Sentinel/Defender as applicable. Microsoft documentation identifies sample ingestion and query processing as Managed Prometheus cost drivers [R12]. Avoid counting the same workspace ingestion under both security and observability; billing attribution depends on plan. Separate immutable audit evidence from sampled operational telemetry; no sampling of required financial evidence. Optimize optional detail with coverage tests; cost caps must not silently hide failures.

## 03 — Capability comparison matrices

### 3.1 Rate versus usage optimization

| Lever | Appropriate when | Mandatory check | Reversal |
|---|---|---|---|
| Right-size | Sustained resource headroom and SLO parity | Peak, surge, zone-loss, downstream capacity | Restore prior SKU/requests |
| Autoscale | Variable demand and measurable scale latency | Minimum capacity, quota, dependency caps | Revert approved scaler |
| Reservation | Stable eligible hourly usage and low migration risk | Scope, term, matching, utilization, exit | Contract terms; not guaranteed |
| Savings plan | Stable eligible spend across changing compute mix | Hourly coverage, unused commitment, eligible meters | Contract terms |
| Hybrid Benefit | Eligible license rights available | Procurement/legal inventory | Restore license-inclusive rate |
| Spot | Interruptible work | Eviction and checkpoint tests | On-demand fallback |
| Storage tiering | Read frequency and retention justify | Retrieval time, legal hold, early deletion | Rehydrate where supported |
| Sampling | Optional diagnostic traces | SLI coverage and audit independence | Restore sampling policy |
| Delete idle resources | Independently verified unused ownership | Dependencies, backups, legal retention | IaC restore where possible |

Retrieved Microsoft documentation distinguishes reservations tied to matching usage from savings plans tied to eligible hourly spend, and describes benefit application order [R13–R16]. Neither implies unlimited entitlement, a physical capacity guarantee or guaranteed savings. Verify current database/compute plan eligibility and contract terms; do not extrapolate compute eligibility to all services.

### 3.2 Cost measure selection

| Question | Measure | Avoid |
|---|---|---|
| What was invoiced? | Billed/actual cost, matched scope | Summing amortized as extra |
| What did this workload consume economically? | Effective/amortized cost + allocated labor | Treating unused commitment as free |
| What might next month cost? | Forecast with meters, demand and uncertainty | Multiplying a single anomalous day |
| What is an optimization worth? | Comparable counterfactual and realized cost | Using list discount as realized saving |
| Can we reduce capacity? | Measured utilization, latency and failure capacity | Average CPU alone |
| Did financial unit cost improve? | Reconciled cohort cost and count | Counting duplicates/retries |

### 3.3 Proposed decision gates (P)

| Option | Security/correctness | Capacity evidence | Cost scope | Decision |
|---|---|---|---|---|
| ACA primary | Required | Peak + zone loss | Full service equivalent | Preferred candidate, pending |
| AKS primary | Required | Mixed bin-packing and maintenance | Full cluster + operations | Conditional on orchestration need |
| SQL MI | Required | Compatibility, log/IOPS/restore | Full DB+DR | Preferred candidate, pending |
| SQL VM | Required | Same invariants and HA | Full guest ops/license | Fallback |
| Warm standby | Required | RTO/RPO and exclusive fencing | Incremental + primary baseline | Candidate |
| Hot standby | Required | Same | Higher reserve | If mandatory tolerance warrants |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Cost anomaly or growth] --> B{Billing scope reconciled?}
  B -->|No| C[Fix ingestion and allocation]
  B -->|Yes| D{Demand changed?}
  D -->|Yes| E[Model workload and forecast]
  D -->|No| F[Inspect price and waste]
  E --> G{Security and SLO parity proven?}
  F --> G
  G -->|No| H[Reject or test in sandbox]
  G -->|Yes| I{Commitment or reversible change?}
  I -->|Commitment| J[Procurement and risk review]
  I -->|Reversible| K[Controlled deployment]
  J --> K
  K --> L[Measure cost and correctness]
```

### 4.1 Selection workflow

1. Identify workload/owner, billing period, currency and independent transaction cohort. Freeze evidence snapshot.
2. Separate demand growth, unit-rate change, allocation-policy change, scope change and waste. Compare like-for-like.
3. Enumerate current and proposed architecture with dependency capacities, deployment surge, zone loss, regional recovery, isolation and compliance gates.
4. Collect dated price inputs; calculate fixed/variable/step costs, commitment exposure, staffing and exit. Compare no-change counterfactual.
5. Test in an authorized synthetic environment. Run equal workload and failure scenarios. Record actual invoice/export if available after billing delay.
6. Require business, platform, database, security, risk and finance review. Apply reversible changes through Guide 14 pipeline; commitments require procurement approval. Reconcile results and stop on adverse SLO or correctness.

Use mandatory constraints before weighted scores. A proposed 20% capacity reserve is a design target, not a provider guarantee; clarify whether headroom is reserve/capacity or extra/demand. Require explicit cost-of-failure and worst-case scenario, not just expected cost.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository and reproducibility contract

```text
finops/
  inputs/prices.model.csv           # invented planning rates; never overwrite with actual
  inputs/workload.scenarios.json
  raw/billing/manifest.json         # separate protected store in real environment
  schemas/focus-version.json
  normalized/cost-facts.parquet
  allocation/rules.versioned.json
  evidence/cohort-counts.json       # independent financial verifier
  scripts/model.py
  scripts/normalize.py
  queries/capacity.kql
  queries/metrics.promql
  infra/bicep/budget.bicep
  infra/terraform-alternative/      # separate sandbox/state/identity
  tests/
  reports/
```

Pin Python and pandas versions in a reviewed lockfile, .NET SDK via global.json and NuGet lock files, signed image digests from Guide 07, Bicep and Terraform versions/providers. Use private runner and OIDC federation from Guides 03/05; do not persist credentials in scripts, plan logs or evidence. All snippets below are teaching examples; no Azure deployment or benchmark performed. Use synthetic data only. Independently generated reconciliation manifest must not be writable by cost pipeline. Store hashes and run metadata; report missing evidence as unknown.

### 5.2 Executable local arithmetic fixture

The following Python standard-library example is a complete local model, not an Azure pricing estimator. It deliberately separates monthly workload cost buckets and demonstrates capacity gates. All rates/amounts are hypothetical. Use Decimal for accounting outputs and preserve full precision until presentation.

```python
from decimal import Decimal as D
from math import ceil

monthly = {
    'api_workers_compute': D('2200'),
    'sql_compute_license': D('2400'),
    'sql_storage_backup': D('650'),
    'redis': D('480'),
    'service_bus': D('720'),
    'network_ingress': D('1800'),
    'registry_ci': D('560'),
    'identity_license': D('2120'),
    'observability_platform': D('1997.46768'),
    'protected_evidence': D('180'),
    'security_tools': D('400'),
    'primary_operations': D('4800'),
    'independent_review': D('1200'),
    'nonproduction_increment': D('3000'),
    'warm_dr_increment': D('4800'),
    'supplier_support': D('500'),
}
assert all(v >= 0 for v in monthly.values())
total = sum(monthly.values(), D(0))
reconciled = 3_000_000
unit = total / D(reconciled)
steady = ceil(1200 * 0.004 / (0.5 * 0.65))
zone_loss = 3 * ceil(steady / 2)
conn = 33*4 + 16*5 + 4*5 + 40
required_conn_cap = ceil(conn / .8)
restore_minutes = 600*1024/100/60 + 55
required_restore_rate = 600*1024/((120-55)*60)
backlog_seconds = 66000/(350-240)
assert (steady, zone_loss, conn, required_conn_cap) == (15,24,272,340)
assert abs(restore_minutes-157.4)<1e-8
assert backlog_seconds == 600
print('P: monthly SGD', total.quantize(D('.01')))
print('P: unit SGD', unit.quantize(D('.000001')))
print('P: 36-month TCO incl. 18000 transition', (36*total+18000).quantize(D('.01')))
print('P: minimum restore rate MiB/s', round(required_restore_rate,2))
```

### 5.3 Billing export normalization and reconciliation

For an actual export, select a single complete manifest snapshot for each billing scope/time coverage. Validate hashes, schema, currency and partition completeness before loading. The fixture below assumes an already selected normalized FOCUS-compatible CSV with required columns. It is not a downloader and cannot verify invoice matching without invoice inputs. Decimal aggregation prevents binary floating point rounding; preserve adjustments. Do not concatenate overlapping full-month snapshots. Use provider-specific adapters for other schemas.

```python
import pandas as pd
from decimal import Decimal as D
from pathlib import Path
import hashlib

p = Path('selected-focus.csv')
print('sha256', hashlib.sha256(p.read_bytes()).hexdigest())
f = pd.read_csv(p, dtype=str, keep_default_na=False)
required = {'BillingCurrency','BilledCost','EffectiveCost','ResourceId',
            'ChargePeriodStart','ChargePeriodEnd','ServiceName'}
assert required <= set(f.columns), 'schema mismatch'
assert set(f.BillingCurrency) == {'SGD'}, 'split currency before aggregation'
for col in ['BilledCost','EffectiveCost']:
    f[col] = f[col].map(D)
    assert f[col].map(lambda v: v.is_finite()).all()
f['ServiceName'] = f.ServiceName.replace('', 'UNALLOCATED')
summary = f.groupby('ServiceName', dropna=False)[['BilledCost','EffectiveCost']].sum()
assert sum(summary.BilledCost, D(0)) == sum(f.BilledCost, D(0))
assert sum(summary.EffectiveCost, D(0)) == sum(f.EffectiveCost, D(0))
print(summary)
# Compare BilledCost to an independently supplied, scope-matched invoice bridge.
# Compare EffectiveCost to the amortized view with documented adjustments.
# Never add the two columns; no actual reconciliation is claimed here.
```

Fixture data (not billing records):

```csv
BillingCurrency,BilledCost,EffectiveCost,ResourceId,ChargePeriodStart,ChargePeriodEnd,ServiceName
SGD,100,80,/synthetic/api,2026-11-01,2026-12-01,Compute
SGD,200,200,/synthetic/sql,2026-11-01,2026-12-01,SQL
SGD,-20,-20,/synthetic/sql,2026-11-01,2026-12-01,SQL
SGD,0,20,,2026-11-01,2026-12-01,UnusedCommitment
```

Expected arithmetic: billed 280, effective 280 in this deliberately balanced fixture. Equality is not a universal requirement for a period. Test missing schema, malformed numbers, mixed currency, duplicate snapshot, unknown owner and refunds. Add manifest coverage and invoice bridge checks outside this simple script. Billing reconciliation includes documented tax, credit, marketplace, support, rounding and scope differences; never silently force an equality.

### 5.4 Retail price discovery (unexecuted)

Use public API read-only for price discovery, follow NextPageLink, record request/response timestamps and effective dates, compare exact meter/unit. Example query URL (no rate asserted): `https://prices.azure.com/api/retail/prices?$filter=armRegionName%20eq%20%27southeastasia%27`. Filter additional service/SKU fields after discovering exact names. Public rate does not represent negotiated billing, included grants, tier effects or savings. For actual billing use finance-authorized export; never use public pricing as evidence of realized savings.

### 5.5 Bicep governance module (subscription scope, illustrative)

```bicep
targetScope = 'subscription'
@minValue(1)
param monthlyBudget int
param budgetStart string // approved first day of month, ISO timestamp
param budgetEnd string
param recipients array
resource budget 'Microsoft.Consumption/budgets@2023-05-01' = {
  name: 'banking-sandbox-budget'
  properties: {
    category: 'Cost'
    amount: monthlyBudget
    timeGrain: 'Monthly'
    timePeriod: {
      startDate: budgetStart
      endDate: budgetEnd
    }
    notifications: {
      actual80: {
        enabled: true
        operator: 'GreaterThan'
        threshold: 80
        thresholdType: 'Actual'
        contactEmails: recipients
      }
      forecast100: {
        enabled: true
        operator: 'GreaterThan'
        threshold: 100
        thresholdType: 'Forecasted'
        contactEmails: recipients
      }
    }
  }
}
```

Budget currency follows billing context, not a param named SGD. Verify API version, supported scope, start/end constraints, alert recipients and permissions before deployment. Use separate finance approval; no auto-delete action. Plan with `az deployment sub what-if` against an approved subscription/location, deploy only after review, and independently verify alert configuration. Resource tags and policy definitions are separate Guide 02/03 modules. Use approved export storage account/network settings; Cost Management export service access requirements must be checked before disabling paths. Export identity cannot change immutable evidence retention.

### 5.6 Independently owned Terraform alternative

```hcl
terraform {
  required_version = ">= 1.8, < 2.0"
  required_providers {
    azurerm = {
      source = "hashicorp/azurerm"
      version = "~> 4.0"
    }
  }
}
provider "azurerm" {
  features {}
  subscription_id = var.subscription_id
}
variable "subscription_id" { type = string }
variable "location" { type = string }
variable "run_id" { type = string }
resource "azurerm_resource_group" "finops_lab" {
  name = "rg-finops-tf-${var.run_id}"
  location = var.location
  tags = {
    environment = "sandbox"
    costCenter  = "finops-lab"
    owner       = "platform-lab"
  }
}
```

Pin resolved providers using lockfile, separately protected remote backend per Guide 03, dedicated sandbox identity. This example only creates a resource group; it does not produce an Azure billing charge fixture or manage the Bicep budget. Plan, review exact saved plan, apply, inventory, review destroy plan and clean up. Do not delete evidence or state needed for reconciliation. Verify residual costs after billing delay. Bicep and Terraform never own same resource IDs.

### 5.7 Observability queries and instrumentation

KQL workspace example using billable bytes from known Application Insights table; check schema and billing plan. This estimates observed table volume, not invoice charge:

```kusto
AppRequests
| where TimeGenerated >= ago(7d)
| where _IsBillable == 'true'
| summarize GB=sum(_BilledSize)/1e9, Rows=count() by bin(TimeGenerated, 1d), AppRoleName
| order by TimeGenerated asc
```

Custom normalized capacity table contract: `CapacitySample_CL` fields below must be implemented and validated. Aggregate utilization aligned by scope and time; missing samples are unknown, not zero. Do not join arbitrary many-to-many traces with cost facts.

```kusto
CapacitySample_CL
| where TimeGenerated >= ago(24h)
| summarize CpuP95=percentile(CpuFraction,95),
            PoolWaitP95=percentile(PoolWaitMs,95),
            SampleCount=count()
    by bin(TimeGenerated,5m), Workload, Region
| order by TimeGenerated asc
```

Azure Resource Graph inventory query (current resources only):

```kusto
Resources
| project id, type, subscriptionId, resourceGroup, location,
          owner=tostring(tags.owner), costCenter=tostring(tags.costCenter)
| summarize Resources=count(), MissingOwner=countif(isempty(owner)) by subscriptionId, type
```

PromQL examples assuming approved custom metric names/labels from Guide 12; inspect actual scrape labels and semantics first:

```promql
sum by (workload,region) (rate(bank_cpu_seconds_total[5m]))
sum by (workload,region) (bank_sql_pool_in_use)
max by (region) (bank_outbox_oldest_age_seconds)
histogram_quantile(0.95, sum by (le,workload) (rate(bank_request_duration_seconds_bucket[5m])))
```

C# 14/.NET 10 excerpt: bounded label values only, do not expose account, transaction, token or customer IDs. This counter is diagnostic, not reconciliation authority. Configure OpenTelemetry Meter registration and exporter per Guide 12; no second overlapping automatic instrumentation. Use singleton credentials/clients, EF Core scoped DbContext, SqlClient pool settings validated by connection-key count, StackExchange.Redis singleton multiplexer, ServiceBusClient singleton and BlobServiceClient with scoped identity. Azure.Identity ManagedIdentityCredential or WorkloadIdentityCredential selected deterministically by deployment; never fall back to unexpected developer credentials in production.

```csharp
using System.Diagnostics.Metrics;
public static class CapacityMetrics
{
    public const string MeterName = "Bank.Capacity";
    private static readonly Meter Meter = new(MeterName);
    private static readonly Histogram<double> PoolWait =
        Meter.CreateHistogram<double>("bank.sql.pool.wait", "ms");
    public static void RecordPoolWait(double milliseconds, bool acquired) =>
        PoolWait.Record(milliseconds,
            new KeyValuePair<string, object?>("outcome", acquired ? "ok" : "failed"));
}
```

Measure time to open connection separately from command execution; pooled Open includes authentication/network on cache misses, so name/describe measurement honestly. Use SqlClient diagnostics and SQL DMVs to disambiguate pool wait from login. EF Core retry execution strategy must preserve transactional idempotency; do not retry arbitrary financial effects. Capture elapsed dependency duration and CPU separately. BenchmarkDotNet measures isolated CPU/allocation behavior, k6 end-to-end arrival-rate and latency, xUnit/Testcontainers financial and integration invariants; local fixtures do not prove cloud SKU limits or billing.

### 5.8 Controlled experiment protocol

Use the same signed application artifact, schema, test data, authorization, private network, client mix, message size, region and resource budgets across platform alternatives. Record tool versions and resource SKU. Warm up, then step 300/600/900/1200 requests/s (P), 15-minute steady runs, repeat three times with reset state; separately burst 2,000 rps as network stress if approved. Record offered/admitted/finished, rejected overload, retries, unique committed/reconciled, latency histograms, CPU seconds, memory working set, GC pauses, SQL waits/log bytes/I/O, pool opens, cache hits, broker oldest obligation age, network and telemetry bytes. Validate load generator capacity and dropped iterations; do not call closed-loop throughput equivalent to offered arrival rate. Test zone loss, cache loss, rollout surge and recovery separately. Abort on unexplained financial discrepancy, cross-tenant access, missing writer exclusion, unauthorized network, evidence loss, or unapproved spend. Record actual experiment times, billing export lag and incremental resource allocation; compare a baseline with the same duration and workload. No tests run here.

### 5.9 Integrated implementation laboratories

All procedures below are **NOT RUN**. Use authorized isolated synthetic resources, approved cost ceiling, independent expected outcomes, explicit start/stop and cleanup. Each row is a distinct experiment with its own evidence bundle. For cloud exercises, check subscription/context, resource names, ownership, region, quota, expected bill, permissions and approved deletion inventory before creating resources. Export evidence before removing temporary resources; reconcile residual billing after delay. Never delete held evidence, shared dependencies, or other owners' resources.

| ID | Procedure | Expected evidence / acceptance |
|---|---|---|
| L01 | Inventory roadmap cost scopes and compare source totals | Versioned reconciliation ledger; no overlapping totals added |
| L02 | Run local Python model from 5.2 | Exact arithmetic and reproducible input hash |
| L03 | Run synthetic CSV adapter from 5.3 | Both totals 280; refunds preserved |
| L04 | Inject mixed currency and missing schema | Reject before publishing |
| L05 | Supply overlapping export snapshots | Coverage validator rejects overlap |
| L06 | Reconcile a finance-approved actual export to invoice bridge | Signed variance explanation or unknown |
| L07 | Compare actual and amortized views | Distinct totals, no double count |
| L08 | Map FOCUS columns to native schema | Versioned mapping and test cases |
| L09 | Inventory missing tags with ARG | Unknown owners assigned remediation |
| L10 | Allocate shared hub using fixed approved weights | Allocations conserve source cost |
| L11 | Simulate absent shared driver | Unallocated cost visible |
| L12 | Deploy budget module in isolated subscription | Reviewed preview, alert recipients, verified scope |
| L13 | Exercise forecast budget alert on synthetic events | Owner action without critical shutdown |
| L14 | Create independent Terraform resource group | Reviewed plan, separate state, cleanup |
| L15 | Discover retail meters and compare to authorized price sheet | Dated unit/region/price-type mapping, no invented contract price |
| L16 | Replay hourly reservation demand | Unused capacity and coverage computed |
| L17 | Replay savings plan hourly commitment | Unused spend and overage shown |
| L18 | Verify Hybrid Benefit eligibility with procurement | License inventory and approval or unknown |
| L19 | Compare ACA and App Service under equivalent security | Raw load and capacity evidence |
| L20 | Compare conditional AKS and VMSS | Full platform/staffing scope and SLO parity |
| L21 | Measure CPU seconds per route and request | Demand distribution, not CPU average only |
| L22 | Stress working-set memory and GC | RSS, allocation, pause and OOM evidence |
| L23 | Measure mixed Pod bin-packing and node overhead | Allocatable vs requests and actual placement |
| L24 | Simulate rollout surge and terminating overlap | Capacity, quota and pool keys remain bounded |
| L25 | Simulate approved zone-loss workload scenario | Surviving capacity and independent SLI |
| L26 | Validate regional quota and SKU availability | Separate quota and physical availability evidence |
| L27 | Measure SQL connection pool saturation | Hold duration, active/waiting, peak keys, p95 |
| L28 | Measure SQL I/O and log rate at peak | Delta-based counters, wait evidence, tier limit comparison |
| L29 | Compare SQL MI and canonical SQL Server fixture | Compatibility, correctness and full DB cost model |
| L30 | Measure Redis object memory and shard skew | Actual memory/evictions and hot-key profile |
| L31 | Inject cache outage with bounded fallback | Commands retain budget; optional reads shed |
| L32 | Measure cache cost avoidance by counterfactual | Equal demand and DB capacity; incremental cost only |
| L33 | Measure Service Bus payload and MU throughput | Unique completions, throttling and session skew |
| L34 | Inject duplicate delivery and lock loss | Durable inbox prevents duplicate effects |
| L35 | Drain synthetic backlog under continued arrivals | Unique completion rate and oldest obligation age |
| L36 | Calculate storage lifecycle alternatives | Retrieval/early-deletion and legal-hold checks |
| L37 | Measure ACR pull transfer and deployment surge | Layer-cache and actual bytes, approved digest intact |
| L38 | Measure private network and SNAT demand | Tuple distribution, connections, throughput |
| L39 | Quantify telemetry ingestion from workspace | Billable bytes vs modeled serialized bytes |
| L40 | Measure Prometheus cardinality and samples | Actual active series, sample/query counts |
| L41 | Change optional trace sampling in sandbox | SLI and protected audit coverage unaffected |
| L42 | Rehearse Collector outage buffer sizing | Refused/dropped/queued signals independently observed |
| L43 | Model cold/warm/hot standby costs | Same baseline, recovery constraints visible |
| L44 | Exercise authorized isolated SQL restore | Measured stages, RTO/RPO, no independent writer |
| L45 | Test regional fencing and reconciliation | Former writer denied, independent expected receipts |
| L46 | Simulate common-mode dependency failure | Correlated impact and unknown telemetry handled |
| L47 | Forecast demand growth and seasonality | Baseline, peak, uncertainty and scenario sensitivity |
| L48 | Reconcile unique committed/reconciled cohort | Independent denominator and unresolved obligations |
| L49 | Review proposed rightsizing with risk and finance | Counterfactual, approvals, rollback and measurable result |
| L50 | Run integrated monthly cost/capacity review | Reconciled scopes, gaps, budget, evidence and cleanup |

## 06 — Enterprise banking scenarios

### 6.1 Canonical workload reconciliation across Guides 01–12

V-DOC: the preceding documents contain different illustrative assumptions. These are not measurements and are not all one workload. The following inventory is derived from the mounted prior Markdown files, not a cloud bill. Keep each original scenario available for regression exercises. Do not silently change the previous files.

| Guide | Original illustrative scope | Reconciliation decision |
|---|---|---|
| 01 Architecture | 600 peak rps, 20% writes; S$14,064.86 monthly TCO incl. labor | Earlier lower-demand scenario; supersede for planning, not add |
| 02 Landing zones | S$25,000 all environments, 2m posted/month | Allocation method reused; denominator and prices replaced |
| 03 IaC | S$5,903.20 cloud subset, 3m reconciled/month | Overlaps API/SQL/Redis/Bus/network/telemetry; replace all rows |
| 04 Network | 2,000 rps, 6 KiB, S$4,556 network allocation | Retain 2,000 rps as stress test; replace network base, separate DR/nonprod |
| 05 IAM | S$6,970 identity governance incl. labor/logs | Retain illustrative license 2,120; allocate staff/logs/CI once |
| 06 Compute | ACA 2,300; App Service 2,540; AKS 4,000; VMSS 4,450, incl. labor | Mutually exclusive alternatives, not simultaneous primary platforms |
| 07 Container | S$3,500 incl. compute, CI, registry, network, observability and staff | Separate artifact/CI bucket; no second compute or staff line |
| 08 K8s fundamentals | S$4,491.20 cluster scope | Learning cluster scenario, not extra primary cluster |
| 09 K8s production | S$6,365.80 cluster scope, 1,200 peak rps | Conditional AKS option; retain capacity gap; no second cluster bill |
| 10 Data | S$6,990 incl. data, network, evidence, telemetry, staff | Reuse direct SQL/Redis/Bus assumptions only; replace shared lines |
| 11 Resilience | incremental cold/warm/hot S$2,100/4,800/6,600 | Choose only warm increment for new baseline, not all alternatives |
| 12 Observability | S$3,947.47, 31.68m requests/day, 3m reconciled/month | Reuse operational platform portion; evidence/staff separate; adjust traffic consistency |

**New baseline P13:** 1,200 peak requests/s for load acceptance; 2,000 rps stress test; 30-day accounting month, 3m independently reconciled transactions/month; 20% peak financial write mix (240 offered write commands/s), 4 ms CPU per API request. These are separate peak vs monthly values; do not multiply peak by month duration to derive payment count. Guide 12's 1,200 rps ×4h/day plus 200 rps ×20h/day gives 950.4m monthly HTTP requests. If 20% of every request were a unique successful payment, it would imply 190.08m payments, inconsistent with 3m. Retain that trace volume as a **high-traffic telemetry stress scenario**; do not label it measured. Use a new accounting traffic scenario of 30m eligible requests/month, including 3m reconciled payments (10% overall, not peak mix). Mean is 11.574 rps over 30 days; burst duration and mix must be modeled and measured separately. A peak of 1,200 rps can be brief or synthetic and does not establish sustained demand. 3m reconciled at 240/s would take at least 12,500 s (3.47h/month) if all those writes became distinct reconciled payments. Actual accepted, committed and reconciled counts remain unknown.

P13 uses ACA API/workers where sufficient, warm regional standby, SQL MI conditional on compatibility, Redis derived only, Service Bus Premium candidate and protected Blob evidence. AKS production cost is a mutually exclusive alternative requiring a fresh capacity/cost comparison. Use SQL Server 2022 compatibility 160 canonical local tests, no assumption of identical SQL MI behavior. Production recovery region remains unresolved until residency, service availability, capacity and contractual checks. The architecture is a private-networked Azure landing zone, not a claim of dedicated physical private cloud.

```mermaid
flowchart TD
  A[Demand profiles: monthly, peak, stress] --> B[Canonical P13 scope]
  C[Prior guide cost scenarios] --> D[Map overlapping categories]
  D --> B
  B --> E[Primary production cost]
  B --> F[Nonproduction incremental]
  B --> G[Warm DR incremental]
  E --> H[Unified TCO]
  F --> H
  G --> H
  I[Independent reconciled count] --> J[Unit economics]
  H --> J
```

### 6.2 Unified monthly cost ledger (P, invented SGD)

The following **new planning budget** is not a sum of the earlier totals. Each line is an exclusive modeled bucket. Reuse selected amounts where useful, replace overlapping categories with one explicit estimate. Quantities and prices need actual meter-level verification. Keep both 30-day demand month and 730-hour pricing convention explicit; 730 hours is annual-average monthly normalization, not actual billing period. No taxes/FX/discounts applied; licensing eligibility unresolved. Scope includes production, nonprod, warm DR, shared support and labor; excludes unapproved AKS parallel fleet and business interruption loss.

| ID | Exclusive bucket | SGD/month | Scope/derivation |
|---|---|---:|---|
| C01 | Primary API/workers compute | 2,200 | New capacity budget; 24 API replicas ×730h ×0.10 =1,752; remainder 448 for workers/jobs; not a price quote |
| C02 | SQL primary compute/license | 2,400 | Guide 10 direct assumption |
| C03 | SQL primary storage/backup | 650 | Guide 10 direct assumption |
| C04 | Redis primary | 480 | Guide 10 direct assumption |
| C05 | Service Bus primary | 720 | Guide 10 direct assumption |
| C06 | Primary/shared ingress and network | 1,800 | New allocation excluding DR/nonprod incremental |
| C07 | Registry and CI | 560 | New combined build, signing/scanning operations infrastructure; excludes labor |
| C08 | Identity license | 2,120 | Guide 05 1,800+320 subject to nonoverlapping entitlement |
| C09 | Operational telemetry platform | 1,997.46768 | Guide 12 stress scenario total less 1,800 labor and 150 evidence |
| C10 | Protected evidence | 180 | New primary evidence allocation |
| C11 | Security tools | 400 | New incremental security licenses/meters excluding C09 and C08 |
| C12 | Primary/shared operations | 4,800 | 48 h ×100; includes platform, DB, identity, observability and release staff allocation |
| C13 | Independent review | 1,200 | 10 h ×120; separate custody/review labor |
| C14 | Nonprod incremental | 3,000 | New all-in extra environment cost; excludes already shared base |
| C15 | Warm DR incremental | 4,800 | Guide 11 warm scenario only, includes incremental staffing/network/data/telemetry |
| C16 | Supplier support | 500 | New incremental support assumption |

C01 is a budget envelope rather than a verified worker capacity estimate: 448 residual must fund continuous relay, settlement and scheduled/independent jobs; if measured required compute exceeds it, increase C01 rather than silently underprovision. At 24 replicas ×0.5 CPU effective, zone-balanced capacity is modeled below; actual ACA placement/control must be verified. C09 deliberately retains the Guide 12 high-traffic stress telemetry budget as a conservative allowance; section 7 recalculates lower-volume accounting alternative. C12 includes primary/shared staffing once; C14 and C15 only incremental labor, never count same hours twice. Finance must validate license overlap C08, security meters C11 and C07 scan costs. C06 excludes incremental DR/nonprod line. Independent approval of allocations is required.

### 6.3 Scenario: sudden demand peak during maintenance

A campaign produces 1,200 rps while one zone is unavailable and a rolling update is requested. Admission owner checks available ready replicas per zone, dependency quotas, SQL connection keys, worker concurrency and outstanding obligations. Delay nonessential rollout; do not rely on PDB to protect against involuntary failure. Maintain reserved command capacity, shed optional read/reporting work, do not weaken entitlements or maker-checker. Measure offered and admitted load, saturation, unique completions, independent reconciliation and actual bill. If 24 warm replicas cannot be placed across three zones or safe dependency budget cannot support them, do not claim peak survival; revise SKU/placement or approved degradation contract. Recovery traffic can consume capacity in both regions during validation, but only one financial writer.

### 6.4 Scenario: cache failure and retry amplification

Redis becomes unreachable at peak. Cacheable reads 960/s at 90% hit ratio normally consume 96 SQL reads/s. Safe fallback 250/s is separate from command capacity; shed/degrade 710 reads/s during complete cache loss. Avoid stale entitlement/payment authorization; serve explicitly permitted stale nonfinancial views only. Bound retries, jitter and timeouts; limit concurrency before SQL connection acquisition. Measure fallback admission, rejected requests, SQL log/CPU/pool waits, unique payments and recovery. Cache rebuild uses generation/versioned keys and bounded warm-up. The economic decision is not simply to buy larger Redis: test hit ratio improvement, hot key distribution, actual SQL capacity step cost and failure-mode constraints.

### 6.5 Scenario: broker backlog and external settlement ambiguity

An outage leaves 66,000 obligations. Continue arrivals 240/s; validated target completion 350/s means 600 s ideal drain. Broker sends/delivery attempts are not completed obligations. SQL outbox is durable, inbox commits idempotency and business effect atomically, stable EventId retained. External provider ambiguity requires independent outcome query before retrying. Track oldest durable obligation, DLQ, deferred and sessions, unique reconciled completions and retry amplification. Cost per broker delivery can fall while backlog grows; use cost per unique completed obligation and age SLO. Do not scale beyond SQL/provider safe capacity.

### 6.6 Scenario: cost anomaly caused by duplicated telemetry

An instrumentation rollout doubles application spans and adds high-cardinality account identifiers. Immediate response is privacy containment, evidence preservation, disable duplicate optional instrumentation through approved change, bounded labels, independently measure SLI and audit continuity. Do not delete protected records or turn off mandatory financial evidence. Compare ingestion before/after at same traffic, account for billing lag, update versioned cost attribution. Incident may involve privacy/risk notification assessment, not solely cost optimization.

## 07 — Performance, security and operations

### 7.1 Capacity mathematics: demand, concurrency and queues

Let λ be arrival rate (requests/s), D CPU service demand (CPU-seconds/request), C effective CPU capacity, U target utilization. CPU demand λD. For P13 peak 1,200×0.004=4.8 CPU; per replica 0.5×0.65=0.325 CPU; steady ceil(4.8/0.325)=15. Equal three-zone placement surviving one zone requires 3×ceil(15/2)=24 replicas (8/zone, surviving 16). Surviving modeled capacity=16×0.325/0.004=1,300 rps. At 2,000 rps, steady ceil(8/0.325)=25; strict equal-zone capacity=39 (13/zone, 26 survive). No empirical claim. Guide 09 HPA max 18 fails strict requirement: with balanced six per zone, surviving 12×81.25=975 rps. Raising max to 24 does not ensure warm minimum or topology; use explicit warm capacity or an approved burst/degradation contract. Verify actual SKU, placement, utilization and downstream limits.

Little's Law L=λW for stable conserved work: 1,200/s ×0.15s mean latency=180 concurrent requests, not thread count. If SQL acquisition hold averages 20 ms for 240 writes/s, mean simultaneous write connections=4.8, but peaks, read work, transaction contention, pool fragmentation and tail hold time require more. Do not use p95 latency as mean in Little's Law. Measure admission and completion over stable windows; include rejected work separately.

M/M/1 approximation with Poisson arrivals, exponential service, single server and λ<μ: ρ=λ/μ; W=1/(μ−λ), Wq=ρ/(μ−λ). At μ=100/s, λ=70 => mean system time 33.3 ms; λ=95 =>200 ms. Not valid for multi-server queues, heavy tails, bursty traffic or correlated retries; use load tests and distribution-aware models. Amdahl speedup=1/(s+(1−s)/N); serial fraction 0.10 and N=8 gives 4.706×. Universal Scalability Law relative throughput N/[1+α(N−1)+βN(N−1)] with illustrative α=.04 β=.005 N=16 gives 16/(1+.6+1.2)=5.714×; fit coefficients to measured throughput, do not extrapolate unsupported. Contention and coherence can make scale-out counterproductive.

```mermaid
flowchart LR
  A[Offered arrivals] --> B[Bounded admission]
  B --> C[Ready replicas]
  C --> D[Dependency budget]
  D --> E[Unique completions]
  D --> F[Wait or rejection]
  F --> G[Bounded jittered retries]
  G --> B
```

### 7.2 Memory, CPU and Pod/node sizing

Illustrative container memory limit 2 GiB=2048 MiB; managed heap 700, GC headroom 300, native runtime 220, thread stacks 80, network/serialization buffers 160, telemetry 80, safety 300 =1840 MiB, remaining 208. Measure working set/RSS, heap, allocation rate, LOH, GC pauses, cgroup memory events and CPU throttling. GC heap limit does not constrain all process memory. Scale CPU and memory separately; do not infer memory need from CPU. If per-request allocation 32 KiB at 1,200/s, aggregate allocation 37.5 MiB/s before background work; allocation rate is not retained working set. Check server GC heaps and effective cores inside containers.

For conditional AKS: node 8 vCPU/32 GiB; after system/DaemonSet/headroom reserve 2 CPU/8 GiB, application budget 6 CPU/24 GiB. Homogeneous pods request .5 CPU/1 GiB; CPU density 12, memory density 24; assume 45 remaining pod slots, density 12. Mixed workloads require bin-packing actual requests, init containers and topology. 24 steady + ceil(25%×24)=6 surge +3 terminating overlap=33 API pods; theoretical minimum 3 nodes ignoring topology and other workloads. Under strict zone loss, node placement/spare slots must independently support surviving demand, not just count aggregate nodes. DaemonSet overhead scales with nodes, not replicas. Check actual allocatable, ephemeral storage, IPs, taints, affinity and quota.

Guide 09 Overlay example: 30 user+6 system+ceil(.2×30)=6 user surge+1 system surge+4 repair=47 nodes. /18 Overlay provides 64 theoretical /24 blocks, leaving 17. /19 provides 32, insufficient. Azure Overlay allocates per-node /24 blocks; verify actual CNI/service support, separate node subnet usable addresses and nonoverlap. Quota example from Guide 02: family use 24+40+8=72/80; 20% reserve requires ceil(72/.8)=90 quota, not guaranteed physical capacity. Test regional SKU capacity and reservations where supported; don't assume ACA quota equals IaaS VM quota. Track deployments, scale events, node upgrade and failover simultaneous demand.

### 7.3 SQL pool, IOPS and log throughput budget

Inherited Guide 10 proposed allocation: 33 API processes×4 connections=132; 16 settlement×5=80; 4 relay×5=20; operations/reconciliation=40; total 272. In 300 modeled safe envelope, 28 free=9.33%; 20% reserve requires 240 allocated or verified capacity ≥340. This is not a SQL MI service connection limit. Pool size applies per distinct pool key/process/credential behavior; if API has two pool keys each max 4, API budget doubles. Inventory actual connection strings/identity pools without logging secrets. Reserve migration/admin and independent reconciliation; exclude standby writer until promotion, include approved read-only validation and any overlapping pools in the target. Alternative reduce API per-process cap from 4 to 3, saving 33 =>239 allocated, 61 free=20.33%; only accept if measured hold-time/p95 and throughput prove 3 sufficient. The default decision is to test both, not assert closure.

At 240 write TPS and 32 KiB log/transaction, base log rate=7.5 MiB/s; 30% allowance=9.75 MiB/s. Include settlement, outbox/inbox, audit, retries/rollback, indexes and maintenance, not just payment write commands. Delta log bytes flushed per second and WRITELOG/resource governance waits, measure p95 commit latency; compare exact SQL MI tier/hardware limits [R11]. If each transaction causes 8 physical 8 KiB reads and 4 writes, illustrative 240×12=2,880 IOPS and 22.5 MiB/s, before optional reads, scans, log, backups and other overhead. Logical reads are not physical I/O; use `sys.dm_io_virtual_file_stats` deltas, Query Store and waits. Measure disk read/write latency (delta stall ms / delta ops); resets/failovers invalidate intervals. SQL MI limits and SQL VM disk/VM caps differ. Scale vCores only after identify bottleneck, evaluate log/storage constraints and compatibility. Data growth 3m×12 KiB=34.33 GiB/month before indexes; 1.5× factor gives 51.50 GiB/month. Over 12 months 618 GiB plus base; model retention, compression, free space, tempdb and backups separately. Do not assume linear indefinite growth or backup size equals database size.

```sql
-- Read-only diagnostic snapshot, repeat at controlled interval; permissions required.
SELECT DB_NAME(database_id) AS database_name, file_id,
       num_of_reads, num_of_writes, num_of_bytes_read, num_of_bytes_written,
       io_stall_read_ms, io_stall_write_ms
FROM sys.dm_io_virtual_file_stats(NULL,NULL);
```

Query Store captures plans and runtime aggregates where configured; wait stats are cumulative and can include other workloads. Compare time-aligned deltas and per-query behavior; never clear production caches/waits for a benchmark. Use separate test resources and controlled baseline. EF Core context pooling is distinct from physical SQL connection pooling; query retry strategies can amplify demand and must honor idempotency. Measure pool acquisition latency, connection open failures, transaction duration, worker count and command concurrency. SQL MI vs SQL DB/serverless/SQL VM comparison requires license, HA, data size, restore, security and staffing parity.

### 7.4 Redis sizing and cost-benefit

500,000 entries ×(600 payload+180 key/object overhead)=390,000,000 bytes. ×1.25 allocator factor +100,000,000 operational buffer =587,500,000 bytes=0.547 GiB. At 70% utilization need 839,285,714 bytes=0.782 GiB usable; actual tier reserves and replicas may increase capacity. Measure real key sizes, fragmentation, expiry, persistence/replication buffers, shard skew and hot keys. A shard carrying 40% of memory in four-shard system has 1.6× average; size for hottest shard, not total divided equally. Cache hit ratio h=hits/(hits+misses); at 960 eligible reads/s and 250 safe fallback/s, required h≥1−250/960=73.96% in steady state. At 90%, SQL misses 96/s; during outage demand 960/s, cap at 250/s. Keep command budget separate. TTL jitter, request coalescing, bounded refresh and negative caching for appropriate non-sensitive results reduce stampede; cache cannot authorize financial actions.

Hypothetical cache costs 480/month; avoids an incremental SQL SKU step of 700/month only if measured load shows that step truly avoidable while maintaining outage capability. Additional cache operations 80/month -> net modeled benefit 140/month. If SQL tier cannot be reduced due to write/log or failure constraints, direct bill saving may be zero or negative, though latency benefit remains. Avoid charging avoided CPU twice or treating cache hit ratio as cash saved. Evaluate Redis cluster memory, replicas, network and token renewal costs with actual tier quotes.

### 7.5 Service Bus throughput and backlog economics

For payload 4 KiB, 240 unique sends/s gives 0.9375 MiB/s payload ingress; one consumer delivery adds another 0.9375 MiB/s excluding protocol/settlement/replication; topics can fan out. Retry multiplier 1.15 gives 276 send attempts/s if applicable; consumer attempts and duplicate delivery independently measured. Premium MU capacity and operations depend on payload, sessions, entity distribution, protocol and service limits; measure before purchase. Standard may have different operation billing and private networking support, so compare eligible features first. Sessions serialize within session keys; a hot session can cap throughput even with idle workers. Prefetch increases resident locked messages, may cause lock expiry under slow processing; bound by measured processing time and lock settings.

Backlog B=66,000, λ=240/s, μ=min(workers×rate, SQL cap, provider cap)=350/s target. Drain B/(μ−λ)=600s. If require 300s, μ≥240+66,000/300=460/s; cannot meet with downstream cap 350. Scale-up delay 60s with zero completions adds 14,400 obligations, then drain 80,400/110=730.9s +60=790.9s. If μ≤λ, no finite drain. At 3m unique reconciled obligations and S$720 broker bill, broker-only cost .00024 SGD/obligation, excluding worker, retry and DR; don't count repeated deliveries. Track DLQ, deferred, oldest SQL outbox age, unique completed inbox effects, provider receipts, lock losses and throttles. Geo-replication vs metadata-only DR affects actual message recovery and cost; test supported tier and data state, never assume broker replay alone restores financial obligations.

### 7.6 Network, storage and artifact cost models

At peak 1,200 requests/s ×6 KiB request/response payload =58.9824 Mbit/s, 30% allowance 76.677 Mbit/s. 2,000 stress case 98.304 Mbit/s before allowance, 127.795 after. Excludes SQL, broker, replication, registry and telemetry. Bandwidth-delay product at 1 Gbit/s, 40ms RTT=5,000,000 bytes (~4.77 MiB). Effective window 256 KiB yields ~52.43 Mbit/s upper bound before loss/overhead. SNAT occupancy ≈ new connections/s × effective occupancy time: 1,500×60=90,000; hypothetical 50,000 effective entries/IP with 80% target needs ceil(90,000/40,000)=3 IP-equivalents. Actual NAT Gateway/Firewall port reuse, destination tuples and protocol behavior differ; measure, not use model as SKU guarantee. Reuse HTTP/SQL/Redis/Service Bus clients, track ephemeral port usage, retries and connection pool fragmentation.

Network bill example (not added to C06): fixed firewall/gateway 1,000, private endpoints 200, DNS 100, ingress 300, 2,000 GB×.10 transfer=200 =>1,800 SGD. Separate peering, cross-region, ExpressRoute provider fees, VPN, WAF and APIM meters where applicable; avoid double counting same transfer from sender/receiver without billing evidence. Actual prices depend on direction, region, tier and provider. Use resource-specific billed meters plus observed bytes; flow logs may be incomplete and should not be authoritative billing.

Evidence storage: 3m payments ×2 receipts ×1.5 KiB=8.58 GiB/month; 20% manifest/version allowance=10.30 GiB/month. Guide 11 larger 20 KiB/txn scenario gives 58.59 GiB/month before overhead; retain as stress retention scenario. Twelve-month steady 123.6 GiB or 703.1 GiB respectively, before additional versions/copies. Storage units and replication billing differ; do not multiply LRS/ZRS internal replicas as if all separately billed. Independently retained second account costs additional actual stored copies. Model hot/cool/cold/archive tier at assumed rates: 500 GB ×.03 hot=15/month vs 500×.012 cool=6; retrieval 100 GB×.10=10 plus operation differences =>16, so cool not necessarily cheaper. Archive restore delay may violate RTO; check minimum retention and early deletion charges. WORM/legal hold overrides deletion/tiering where applicable. Include requests, file storage IOPS, backup retention and retrieval drills. ACR rollout 33 cold pulls of 121 MiB=3.90 GiB transfer before layer reuse; use digest availability and signature verification; don't delete rollback artifacts to save storage.

### 7.7 Commitment economics and rightsizing

Simple single-meter reservation model: on-demand S$0.20/hour, commitment equivalent .14/hour for 1,000 hours costs 140 regardless of use. Break-even utilization .14/.20=70%; at 500h on-demand 100 vs committed 140; at 900h on-demand 180 vs committed 140 (40 modeled difference). Real Azure reservations apply hourly to eligible matching usage and scope [R13/R14]; unused commitment may not carry forward. Monthly aggregate hours can hide hourly mismatch. Track utilization (consumed commitment/available commitment) and coverage (eligible usage benefiting/eligible usage, in compatible units). Include forecast migration risk, term, refund/exchange rules and opportunity cost. Do not make commitment purchase based on a synthetic example.

Savings plan example, single eligible meter with hypothetical PAYG .20/h and plan .15/h, hourly commitment S$1.50. At 8 units/hour, plan-consumed 1.20, unused .30, payable 1.50 vs PAYG 1.60. At 12 units/hour, plan covers 10; overage 2×.20=.40, total 1.90 vs PAYG 2.40. At 4 units/hour, payable 1.50 vs .80. Three equally frequent hours total 4.90 vs 4.80, so despite high-load savings the plan loses money. Real benefit application across meters and reservation precedence requires actual hourly replay [R15/R16]. No carryover of unused hourly spend assumed. Verify plan-specific eligibility, terms and discount order. Capacity reservations are not the same as pricing reservations; evaluate both independently.

Rightsize by workload service demand, observed p95/p99 latency, CPU/memory headroom, I/O/log, pool wait, failure load, startup, quotas and independent correctness. Compare pay-as-you-go vs reservations/savings/Hybrid Benefit with procurement. Spot for interruptible reports only if duplicate execution safe, checkpointing and eviction cost acceptable. Avoid treating sunk spend as reason to retain an unsafe design. Use fixed vs variable curve: fixed plan 600/month vs consumption fixed100+0.00002×requests gives crossover 25m requests, but ignores minimum replicas, CPU/memory meters, cold starts and security; no platform decision based solely on this crossover.

### 7.8 Observability capacity and economics

Guide 12 stress profile 31.68m requests/day ×6 spans×450 bytes=85.536 GB/day raw; 10% uniform trace sample=8.5536 GB/day; 30 days=256.608 GB. Other logs 57.024GB + native diagnostics120GB =>433.632GB; hypothetical ingestion 3/GB=1,300.896. Extended 60d storage 867.264GB×.12=104.07168; Grafana 180, Collector 300, export7.5, Prometheus25, queries80 =>1,997.46768 platform total, exclusive C09. Accounting traffic 30m/month×6×450×10%=8.1 GB sampled trace payload; if log volume scales with request count, Guide 12 57.024GB×30/950.4=1.8GB; native diagnostics held at120GB =>129.9GB; modeled ingestion389.7 and extended retention31.176, other fixed 592.5 =>1,013.376. Difference984.09168 is modeled opportunity, not realized saving. Billable bytes differ from serialized bytes; verify table plans, included retention, query/export and Sentinel/Defender overlapping meters [R12]. Preserve all required evidence outside sampling. Tail sampling may retain rare errors but adds routing/memory/latency; head sampling limits cost earlier but can miss rare traces. Compare coverage, not only volume.

Classic histogram cardinality worst-case: services5×regions2×env3×routes20×outcomes6×instances10=36,000 label tuples; 10 finite buckets +Inf +sum +count =13 series/tuple =>468,000 series. At 30s scrape interval, 1.34784 billion samples/day, ~40.4352b/month if all active; Guide 12 illustrative 50m monthly sample price assumption is not consistent with this worst-case full activity. At .50/million hypothetical, worst-case ~20,217.60/month vs25 modeled. Actual active tuples usually sparse, scrape profile and query samples matter. Set cardinality budget, eliminate unbounded IDs, aggregate bounded routes, use recording rules judiciously, independently measure active series and billable samples. To fit 50m/month at 30s, average ingested series ≤578.7 (assuming 30 days); no claim achievable without coverage assessment. If coverage requires more, increase C09 explicitly. Collector buffer 5 MB/s×600s=3GB, 2× overhead 6GB; recovered export 8 MB/s, net3 =>1,000s drain. Persistent queues are finite; monitor dropped/refused, freshness and missing telemetry. No financial evidence sampling or silent drops.

### 7.9 Resilience cost and recovery economics

Guide 10 restore: 600 GiB×1024/100 MiB/s/60=102.4min +55 other stages=157.4min; target120 leaves65min for restore, required ≥157.5385 MiB/s. At160 ->119min, at200 ->106.2min. Managed restore throughput not directly controllable; warm standby/failover or revised recovery architecture may be needed. Guide 11 also has 60-minute inherited stricter objective in earlier guides; do not silently relax it. Resolve business service recovery target, restoration alternative and BIA with owner. Modeled warm recovery 53min with parallel stages may meet 60 only if actual critical path and reconciliation pass. Business RPO illustrative 78s vs60 target requires measured acknowledged cohort and recovered durable outcomes; replication lag alone insufficient. No promotion until former writer independently excluded and missing/duplicate effects reconciled. Fencing and evidence not waived for cost.

Independent two-region failure q=.001 -> q²=.000001, availability99.9999%. Add common-mode failure probability c=.0005: failure c+(1−c)q²=.0005009995, availability99.94990005%, ~21.643min/30d before other dependencies/switching. Compare 99.95% time SLO 21.6min; even modeled correlated failure exhausts budget. Series independent API99.95%, SQL99.99%, gateway99.95% gives99.890035%, ~47.5min/30d; do not add vendor SLAs as a guarantee. Redundancy only works if remaining capacity sufficient and shared dependencies recover.

Warm increment4,800/month vs cold2,100 vs hot6,600; primary common cost excluded. At two disruptions/year, impact12,000/hour, cold4h/warm1h/hot0.5h: expected annual total121,200/81,600/91,200. Warm vs cold additional annual cost32,400, break-even avoided downtime2.7h/year. These are hypothetical, not forecasts of actual losses. Include tail risk, nonfinancial harm, legal requirements, liquidity, supplier concentration, capacity reservations, failback and exit. Never justify unsafe dual writers by a lower modeled expected cost. Regulatory applicability requires institution-specific MAS TRM/BCM/outsourcing and PDPA review.

### 7.10 Demand forecast and uncertainty

Use actual daily and hourly telemetry, independently reconciled monthly count, calendar events, business forecasts and change history. Separate seasonality from growth, version and structural breaks. Proposed model D_t=D_0(1+g)^t×seasonal factor×stress factor; forecast intervals from backtesting, not assumed normality. At 3m monthly count, 5% monthly growth: month12=3m×1.05^12=5.388m; 10% ->9.415m. Peak forecast if scales proportionally from1,200 at5% =>2,155 rps, add 20% demand uncertainty =>2,586 rps. Required steady CPU replicas ceil(2586×.004/.325)=32; strict equal-zone 48, requiring new pool/SQL/network/telemetry budgets and actual capacity proof. Demand growth not necessarily proportional peak; test burst length and mix. Evaluate 1.5m/3m/4.5m reconciled counts at fixed cost and step-cost scenarios. Capacity reserve fraction h: require capacity≥demand/(1−h); don't confuse 20% reserve with 20% extra demand. Stress correlated zone+cache loss plus deployment overlap only under approved blast radius; conservative worst case may justify deferring deployment rather than provisioning every impossible combination.

```mermaid
flowchart LR
  A[Historical usage] --> B[Baseline and seasonality]
  C[Business growth scenarios] --> B
  B --> D[Peak and uncertainty]
  D --> E[Resource budgets]
  E --> F[Stepwise capacity and cost]
  F --> G[Compare actual and backtest]
  G --> B
```

### 7.11 TCO, sensitivity and financial review

Use Python model 5.2 as source of arithmetic. One-time transition/exit allowance18,000; monthly baseline includes warm DR and nonprod. Unit cost is full platform allocation per independently reconciled payment, not marginal cloud cost or price charged to customer. For sensitivity, keep cost unchanged at half/double demand only as a denominator exercise; real capacity steps and rates change. Use 36×monthly+one-time for constant nominal TCO; separate inflation, discounting, taxes and growth. ROI example investment10,000, annual measured-equivalent benefit15,000 (hypothetical), net5,000, first-year ROI50%; payback8 months if benefits accrue uniformly and no other costs. Never treat modeled avoided outage as guaranteed cash saving.

Variance bridge: actual modeled spend 30,000 vs budget28,000 =>2,000 or7.14% over. Forecast 29,000 vs actual30,000 =>1,000 forecast error (3.45% of forecast; define convention). Split volume vs rate using quantity Q and price p: Δcost=(Q1−Q0)p0+Q1(p1−p0) for a single comparable meter; include mix, new resource and scope changes separately. Fixed and step costs require separate attribution. Unit cost change can reflect lower denominator despite flat spend; monitor committed/reconciled gap and unresolved obligations, do not reduce count by excluding difficult tenants. Allocation coverage=cost with approved owner/total eligible cost, report negative adjustments separately if denominator unstable. Cost forecast accuracy backtest with MAE and weighted absolute percentage error (WAPE=sum abs error / sum abs actual); zero actual denominator undefined. Tag coverage by resources differs from spend coverage.

### 7.12 Continuous operating model

Daily: ingest/validate export snapshots, investigate anomalies and unknown ownership, monitor saturation and evidence freshness. Weekly: review top cost drivers, p95/p99 and dependency capacity, compare forecast and budget, track proposed savings with change IDs. Monthly: finance reconciles invoice bridge, effective allocation and commitment utilization; independent verifier signs cohort count; owners review cost per reconciled transaction, SLOs and recovery debt. Quarterly: test failure and restore budgets, review supplier/license commitments, exit and security controls. On material change: re-run capacity tests, compare old/new cost scopes, require explicit approvals and rollback/roll-forward plan. Do not use cost optimization to circumvent identity separation or protected evidence.

| Metric | Source | Acceptance proposal |
|---|---|---|
| Billed cost reconciliation | Invoice + selected export + documented bridge | No unexplained material variance; finance threshold approved |
| Allocation conservation | Source cost + versioned allocation ledger | Exact sum before presentation rounding |
| Cost coverage | Owner inventory and cost facts | 100% critical, unknown explicitly reported |
| Unit cost | Effective cost and independent cohort | Defined scope, no unresolved denominator hidden |
| Capacity headroom | Metrics/benchmarks under peak/surge/failure | 20% modeled reserve or approved tested alternative |
| Financial correctness | SQL ledger + expected instructions/provider receipts | Zero unexplained missing or duplicate effects |
| SLO and recovery | Independent probes and recovery evidence | Business-approved latency, RTO/RPO |
| Telemetry cost | Billed meters plus sample/volume data | No mandatory audit/SLI gaps |
| Optimization realization | Equal-scope counterfactual and actual charges | Independent verification, no untested saving |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Replacement |
|---|---|---|
| Sum all guide totals | Duplicate SQL/network/staff/telemetry | Exclusive ledger and scope reconciliation |
| Add actual and amortized | Double-count commitment charges | Separate invoice and economic views |
| Treat retail rate as invoice | Ignores contract/discount/tax | Dated quote plus actual reconciled export |
| Monthly average for hourly commitment | Hidden unused hours | Hourly eligibility replay |
| Budget as kill switch | Unsafe critical shutdown | Alerts, owners, approved controls |
| Average CPU rightsizing | Misses peaks/failure/tail latency | Demand distributions and failure tests |
| Count queue deliveries as transactions | Duplicate effects hidden | Independent reconciled cohort |
| Cache hit ratio means cost saving | Fixed SQL bill unchanged | Test avoidable SKU step/counterfactual |
| Scale workers without dependency cap | SQL pool and provider saturation | Global budget and backpressure |
| Increase HPA max to solve zone loss | Not warm capacity, no placement proof | Minimum capacity and topology validation |
| Reduce audit to save ingestion | Loss of assurance | Separate protected evidence, optimize optional telemetry |
| Ignore unused reservation | Misleading workload economics | Allocate unused commitment explicitly |
| Cost forecast as measured saving | Unsupported ROI | Actual billing and like-for-like baseline |
| Delete unknown idle resources | Data loss or shared outage | Ownership, retention and dependency check |
| Treat quota as capacity | Regional allocation failure | Separate quota and SKU capacity evidence |
| Count standby as second writer | Split-brain financial corruption | Exclusive fencing and recovery approval |
| Spot sole settlement capacity | Eviction stalls obligations | Durable bounded replay, non-Spot critical floor |
| Ignore mixed currency | Invalid financial aggregation | Currency normalization with approved FX policy |
| Average replica p95 values | Incorrect population quantile | Merge compatible histogram buckets |
| Model all telemetry tuples as measured | False cost certainty | Worst-case vs observed active series |

## 09 — Testing and validation

All tests below are NOT RUN unless an explicit separate executed evidence entry says otherwise. Expected outcome is not evidence. Use immutable test manifests with test ID, control/ADR, environment, source commit, image digest, IaC/price/usage snapshot hashes, scope, timestamp, tool versions, expected/actual, raw evidence URI/hash, reviewer, freshness and expiry. Separate cost/telemetry collector from financial verifier and approval roles. No secrets/customer data. A test with missing input is UNKNOWN, not pass. Failure of mandatory integrity/security/recovery gate blocks production; exception process cannot waive legal requirements.

```json
{
  "testId": "T-001",
  "adr": "ADR-CLOUD-013",
  "environment": "isolated-synthetic",
  "status": "NOT_RUN",
  "priceSource": "illustrative-not-billing",
  "inputHash": null,
  "actual": null,
  "evidenceUri": null,
  "reviewer": null
}
```

### 9.1 Verification matrix

| ID | Verification | Expected result |
|---|---|---|
| T-001 | Selected snapshot hash | Manifest matches all files |
| T-002 | Missing export partition | Publication blocked |
| T-003 | Overlapping snapshot | Duplicate coverage blocked |
| T-004 | Schema migration | Version adapter tested |
| T-005 | Mixed currency | No implicit sum |
| T-006 | Refund/credit | Signed amount retained |
| T-007 | Invoice scope bridge | Explained variance |
| T-008 | Actual/effective separation | No combined sum |
| T-009 | Unused commitment | Explicit cost bucket |
| T-010 | Allocation weights | Sum 100%, conserve cost |
| T-011 | Unknown owner | Visible unallocated |
| T-012 | Deleted resource | Historical owner retained |
| T-013 | Tag inheritance | Billing vs ARM semantics distinguished |
| T-014 | Cross-environment billing access | Unauthorized reader denied |
| T-015 | Export custody | App runtime cannot alter raw evidence |
| T-016 | Budget notification | Owner receives approved alert |
| T-017 | Budget exceeded | Critical service not auto-stopped |
| T-018 | Retail rate selection | Meter, currency, unit, date recorded |
| T-019 | Contract price comparison | No unsupported discount claims |
| T-020 | Reservation replay | Hourly utilization and coverage match fixture |
| T-021 | Savings plan replay | Unused and overage accounted |
| T-022 | Hybrid Benefit eligibility | Independently reviewed |
| T-023 | Equivalent hosting comparison | Same workload/security/availability |
| T-024 | Load generator | No hidden dropped iterations |
| T-025 | CPU service demand | Measured CPU seconds and throughput |
| T-026 | Memory limit | No OOM under accepted envelope |
| T-027 | GC and ThreadPool | Tail latency within approved SLO |
| T-028 | Peak warm capacity | Ready placement and safe admission |
| T-029 | Zone loss | Surviving capacity or approved degradation |
| T-030 | Deployment overlap | Pool/node/IP/CPU budgets respected |
| T-031 | Quota vs capacity | Separate evidence |
| T-032 | SQL connection keys | Actual aggregate pool envelope |
| T-033 | Pool reserve | >=20% or approved measured alternative |
| T-034 | SQL log throughput | No unapproved saturation |
| T-035 | SQL IOPS and waits | Measured resource bottleneck |
| T-036 | SQL compatibility | Canonical financial contract preserved |
| T-037 | Cache memory skew | No unsafe capacity assumption |
| T-038 | Cache outage | Bounded fallback, command isolation |
| T-039 | Cache authorization | Stale cache cannot authorize write |
| T-040 | Broker concurrency | Downstream/provider limits respected |
| T-041 | Duplicate delivery | Unique durable effect |
| T-042 | Backlog drain | Unique completion and age evidence |
| T-043 | External ambiguous settlement | Independent outcome before retry |
| T-044 | Network throughput | Measured bytes and direction |
| T-045 | SNAT exhaustion | Bounded connection reuse |
| T-046 | Evidence tiering | Hold/retention/retrieval maintained |
| T-047 | Registry retirement | Active/rollback digests protected |
| T-048 | Cardinality | Actual active series vs worst case |
| T-049 | Sampling | Required evidence and SLI preserved |
| T-050 | Collector outage | Drops and freshness independently visible |
| T-051 | Restore duration | Measured business recovery stages |
| T-052 | Business RPO | Acknowledged cohort independently verified |
| T-053 | Writer fencing | Former writer cannot commit |
| T-054 | Common-mode failure | Independent observation and recovery |
| T-055 | Cohort denominator | Distinct reconciled payments |
| T-056 | Unit cost variance | Scope/demand/price bridge |
| T-057 | Forecast backtest | Error and uncertainty reported |
| T-058 | Bicep/Terraform ownership | No overlap, reviewed change |
| T-059 | Actual savings claim | Like-for-like billing and acceptance evidence |
| T-060 | Integrated acceptance | Independent financial/security/risk approval |

### 9.2 Reconciliation and optimization acceptance record

For each proposal record old/new configuration, intended benefit, meter scope, estimated and actual cost, workload parity, pre/post SLI, correctness checks, outage/restore behavior, actual resource inventory, rollback trigger and evidence. A lower total bill with lower demand is not necessarily optimization. A lower cost per payment with missed obligations is not acceptable. Compare equivalent eligible cohort, workload mix, and SLO; show uncertainty and confounders. If billing is provisional, defer realized saving status until period reconciles. Finance approval is independent of engineering implementation. Regulatory applicability, license rights and retention require qualified organizational review.

## 10 — Production readiness checklist

All unchecked. Each gate requires named owner, scope, evidence URI/hash, freshness and independent approver. No guide authoring completion closes a gate.

- [ ] G-001 Business service and cost owner assigned.
- [ ] G-002 Phase 04 residual risks linked.
- [ ] G-003 ADR-CLOUD-001–012 inherited contracts confirmed.
- [ ] G-004 Canonical workload and peak/stress scenarios approved.
- [ ] G-005 Independent cohort definition approved.
- [ ] G-006 Actual billing scope and permissions verified.
- [ ] G-007 Raw export manifest integrity verified.
- [ ] G-008 Schema and snapshot coverage validated.
- [ ] G-009 Currency and FX policy approved.
- [ ] G-010 Invoice bridge and adjustments reconciled.
- [ ] G-011 Actual versus effective cost separated.
- [ ] G-012 Commitment unused cost allocated.
- [ ] G-013 Historical resource ownership retained.
- [ ] G-014 Tag and unallocated-cost governance approved.
- [ ] G-015 Shared allocation drivers conserve cost.
- [ ] G-016 Primary/nonprod/DR scopes nonoverlapping.
- [ ] G-017 License and procurement eligibility checked.
- [ ] G-018 Retail/contract price evidence dated.
- [ ] G-019 Budget alerts and escalation verified.
- [ ] G-020 No unsafe budget-triggered shutdown.
- [ ] G-021 Capacity metrics and freshness verified.
- [ ] G-022 CPU demand and tail latency measured.
- [ ] G-023 Memory and GC capacity measured.
- [ ] G-024 Peak and burst workload tested.
- [ ] G-025 Zone-loss placement and warm capacity tested.
- [ ] G-026 Deployment surge and terminating overlap tested.
- [ ] G-027 Quota and regional SKU capacity independently checked.
- [ ] G-028 SQL compatibility against canonical baseline verified.
- [ ] G-029 SQL pool key inventory and headroom measured.
- [ ] G-030 SQL log and I/O limits measured.
- [ ] G-031 SQL migration/runtime authority separated.
- [ ] G-032 Cache capacity and hot-key skew measured.
- [ ] G-033 Cache-loss fallback and command isolation tested.
- [ ] G-034 Broker throughput and session skew measured.
- [ ] G-035 Backlog recovery and unique completions measured.
- [ ] G-036 Outbox/inbox and duplicate recovery proven.
- [ ] G-037 External settlement ambiguity handled.
- [ ] G-038 Network throughput and SNAT budgets measured.
- [ ] G-039 Private connectivity and explicit denial verified.
- [ ] G-040 Evidence retention and legal holds protected.
- [ ] G-041 Registry active/rollback digest custody verified.
- [ ] G-042 Telemetry ingestion and query meters reconciled.
- [ ] G-043 Cardinality and sample volume budget measured.
- [ ] G-044 Sampling preserves mandatory assurance.
- [ ] G-045 Collector outage and unknown telemetry tested.
- [ ] G-046 RTO and stricter inherited objective reconciled.
- [ ] G-047 Business RPO independently measured.
- [ ] G-048 Former writer exclusion and reconciliation proven.
- [ ] G-049 Common-mode failures assessed.
- [ ] G-050 Warm standby capacity and dependencies tested.
- [ ] G-051 Bicep and Terraform separate ownership.
- [ ] G-052 CI federation and private runner verified.
- [ ] G-053 Rightsizing benchmark parity established.
- [ ] G-054 Commitment scenario replay reviewed.
- [ ] G-055 Forecast uncertainty and variance reviewed.
- [ ] G-056 Cost per reconciled payment independently verified.
- [ ] G-057 Supplier exit and MAS/PDPA applicability reviewed.
- [ ] G-058 Actual savings and residual billing independently reconciled.
- [ ] G-059 All mandatory gates have fresh evidence.
- [ ] G-060 Independent business, finance, security and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-013

**Title:** Reconciled cost ledger and SLO-constrained capacity engineering for the synthetic banking cell.

**Status:** Proposed; prior-guide source inspection and selected official references checked; actual utilization, billing and production acceptance pending.

**Context:** Prior guides contain independent illustrative cost estimates with overlapping services and differing demand. Summing them produces invalid TCO. Guide 09 zone-loss/SQL pool gap, Guide 10 cache/backlog/restore gap, Guide 11 common-mode and recovery gap, and Guide 12 telemetry volume/cardinality mismatch remain open. The roadmap requires estimate and measure cost per transaction; only illustrative estimation and local arithmetic can be established in this environment.

**Decision:** Adopt exclusive monthly P13 cost buckets covering production, nonprod, warm DR, labor, security/evidence and support. Separate peak 1,200 rps and stress 2,000 rps from monthly 30m eligible requests/3m independently reconciled payments. Preserve Guide 12 high-volume telemetry as stress envelope. Prefer ACA where sufficient; AKS is a separate equivalent-cost candidate. SQL MI conditional on compatibility, SQL VM fallback. Keep SQL as single financial authority with transaction-local authorization, tenant isolation, maker-checker, durable idempotency, outbox/inbox, independent reconciliation and exclusive regional fencing. Require private connectivity, separate identities and protected evidence. Use actual/FOCUS exports for invoice and effective allocation views, explicit allocation rules, independent cohort denominator, approved rate inputs, hourly commitment replay, tested capacity and controlled change. Do not buy commitments or reduce critical resources until actual evidence supports it.

**Alternatives:** (a) sum existing guide estimates — rejected due to scope overlap; (b) minimize raw cloud bill — rejected due to omitted staffing, risk and correctness; (c) adopt AKS everywhere — conditional only where measured need justifies it; (d) cold DR — cheaper but may violate recovery objectives; (e) sampled telemetry denominator — rejected because not authoritative; (f) retain current cost without optimization — valid counterfactual until evidence supports change.

**Consequences:** Requires finance-owned export reconciliation, historical ownership inventory, explicit shared allocation, independent financial counts, workload benchmarks and operational staffing. Some extra measurement cost is justified by control integrity. Modeled budget may increase when worker, regional, telemetry or recovery constraints are validated. No claim that proposed budget funds actual production capacity.

**Review triggers:** Demand mix/volume changes, new region/SKU/commitment, license change, billing schema or allocation change, SLO/RTO/RPO change, pool/telemetry saturation, service migration, supplier risk, incident or material forecast variance. Reassess at least quarterly and before any irreversible commitment. Guide 14 must bind approved capacity/cost budgets and evidence to change artifacts. Guide 15 consolidates and resolves outstanding integration assumptions.

## 12 — Official references and further reading

V-REF indicates selected retrieved documentation supported a limited claim during authoring; Pointer means a starting reference not individually checked in this run. Verify exact version, region, pricing meter, supported scope, legal applicability and actual feature availability before implementing. Links are not evidence of a passing test or current price.

| ID | Reference | Status |
|---|---|---|
| R01 | [FinOps phases](https://framework.finops.org/framework/phases/) | V-REF |
| R02 | [Cost Management overview](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/overview-cost-management) | V-REF |
| R03 | [Cost Management scopes](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/understand-work-scopes) | V-REF |
| R04 | [Cost Management data](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/understand-cost-mgt-data) | V-REF |
| R05 | [Cost Management exports](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/tutorial-improved-exports) | V-REF |
| R06 | [What is FOCUS](https://learn.microsoft.com/en-us/cloud-computing/finops/focus/what-is-focus) | V-REF |
| R07 | [Validate FOCUS data](https://learn.microsoft.com/en-us/cloud-computing/finops/focus/validate) | V-REF |
| R08 | [FOCUS specification](https://focus.finops.org/) | Pointer |
| R09 | [Cost Management tag inheritance](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/enable-tag-inheritance) | Pointer |
| R10 | [Allocate Azure costs](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/allocate-costs) | V-REF |
| R11 | [SQL MI resource limits](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/resource-limits) | V-REF |
| R12 | [Azure Monitor cost and usage](https://learn.microsoft.com/en-us/azure/azure-monitor/fundamentals/cost-usage) | V-REF |
| R13 | [Azure Reservations](https://learn.microsoft.com/en-sg/azure/cost-management-billing/reservations/save-compute-costs-reservations) | V-REF |
| R14 | [Reservation purchase recommendations](https://learn.microsoft.com/en-us/azure/cost-management-billing/reservations/determine-reservation-purchase) | V-REF |
| R15 | [Savings plans](https://learn.microsoft.com/en-us/azure/cost-management-billing/savings-plan/savings-plan-overview) | V-REF |
| R16 | [Savings plan discount application](https://learn.microsoft.com/en-us/azure/cost-management-billing/savings-plan/discount-application) | V-REF |
| R17 | [Reservation versus savings plan](https://learn.microsoft.com/en-us/azure/cost-management-billing/savings-plan/decide-between-savings-plan-reservation) | V-REF |
| R18 | [Savings plan recommendations](https://learn.microsoft.com/en-us/azure/cost-management-billing/savings-plan/purchase-recommendations) | V-REF |
| R19 | [Retail Prices API](https://learn.microsoft.com/en-us/rest/api/cost-management/retail-prices/azure-retail-prices) | Pointer |
| R20 | [Pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer |
| R21 | [Azure budgets](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/tutorial-acm-create-budgets) | Pointer |
| R22 | [Cost anomaly detection](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/analyze-unexpected-charges) | Pointer |
| R23 | [Azure Advisor](https://learn.microsoft.com/en-us/azure/advisor/) | Pointer |
| R24 | [Azure Resource Graph](https://learn.microsoft.com/en-us/azure/governance/resource-graph/) | Pointer |
| R25 | [Azure VM pricing](https://azure.microsoft.com/en-us/pricing/details/virtual-machines/) | Pointer |
| R26 | [Capacity reservation](https://learn.microsoft.com/en-us/azure/virtual-machines/capacity-reservation-overview) | Pointer |
| R27 | [Spot VMs](https://learn.microsoft.com/en-us/azure/virtual-machines/spot-vms) | Pointer |
| R28 | [App Service pricing](https://azure.microsoft.com/en-us/pricing/details/app-service/) | Pointer |
| R29 | [Container Apps pricing](https://azure.microsoft.com/en-us/pricing/details/container-apps/) | Pointer |
| R30 | [Functions pricing](https://azure.microsoft.com/en-us/pricing/details/functions/) | Pointer |
| R31 | [AKS pricing](https://azure.microsoft.com/en-us/pricing/details/kubernetes-service/) | Pointer |
| R32 | [AKS cost optimization](https://learn.microsoft.com/en-us/azure/aks/cost-optimization) | Pointer |
| R33 | [Kubernetes resource management](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/) | Pointer |
| R34 | [Azure CNI Overlay](https://learn.microsoft.com/en-us/azure/aks/azure-cni-overlay) | Pointer |
| R35 | [Azure SQL pricing](https://azure.microsoft.com/en-us/pricing/details/azure-sql-database/) | Pointer |
| R36 | [SQL MI pricing](https://azure.microsoft.com/en-us/pricing/details/azure-sql-managed-instance/) | Pointer |
| R37 | [Azure Hybrid Benefit](https://azure.microsoft.com/en-us/pricing/hybrid-benefit/) | Pointer |
| R38 | [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store) | Pointer |
| R39 | [SQL I/O DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-io-virtual-file-stats-transact-sql) | Pointer |
| R40 | [SQL connection pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling) | Pointer |
| R41 | [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) | Pointer |
| R42 | [Azure Managed Redis documentation](https://learn.microsoft.com/en-us/azure/redis/) | Pointer |
| R43 | [Redis memory optimization](https://redis.io/docs/latest/operate/oss_and_stack/management/optimization/memory-optimization/) | Pointer |
| R44 | [Service Bus pricing](https://azure.microsoft.com/en-us/pricing/details/service-bus/) | Pointer |
| R45 | [Service Bus performance](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-performance-improvements) | Pointer |
| R46 | [Blob pricing](https://azure.microsoft.com/en-us/pricing/details/storage/blobs/) | Pointer |
| R47 | [Blob access tiers](https://learn.microsoft.com/en-us/azure/storage/blobs/access-tiers-overview) | Pointer |
| R48 | [Immutable Blob Storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview) | Pointer |
| R49 | [ACR pricing](https://azure.microsoft.com/en-us/pricing/details/container-registry/) | Pointer |
| R50 | [Key Vault pricing](https://azure.microsoft.com/en-us/pricing/details/key-vault/) | Pointer |
| R51 | [Bandwidth pricing](https://azure.microsoft.com/en-us/pricing/details/bandwidth/) | Pointer |
| R52 | [NAT Gateway documentation](https://learn.microsoft.com/en-us/azure/nat-gateway/) | Pointer |
| R53 | [Firewall pricing](https://azure.microsoft.com/en-us/pricing/details/azure-firewall/) | Pointer |
| R54 | [Private Link pricing](https://azure.microsoft.com/en-us/pricing/details/private-link/) | Pointer |
| R55 | [Azure Monitor pricing](https://azure.microsoft.com/en-us/pricing/details/monitor/) | Pointer |
| R56 | [Estimate Azure Monitor costs](https://learn.microsoft.com/en-au/azure/azure-monitor/fundamentals/cost-estimate) | V-REF |
| R57 | [Prometheus query functions](https://prometheus.io/docs/prometheus/latest/querying/functions/) | Pointer |
| R58 | [OpenTelemetry Collector resiliency](https://opentelemetry.io/docs/collector/resiliency/) | Pointer |
| R59 | [KQL](https://learn.microsoft.com/en-us/kusto/query/) | Pointer |
| R60 | [.NET metrics instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/metrics-instrumentation) | Pointer |
| R61 | [Azure budget ARM resource](https://learn.microsoft.com/en-us/azure/templates/microsoft.consumption/budgets) | Pointer |
| R62 | [Terraform AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R63 | [GitHub Actions Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R64 | [Azure DevOps service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/library/service-endpoints) | Pointer |
| R65 | [k6 documentation](https://grafana.com/docs/k6/latest/) | Pointer |
| R66 | [BenchmarkDotNet](https://benchmarkdotnet.org/) | Pointer |
| R67 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R68 | [FinOps Framework](https://www.finops.org/framework/) | Pointer |
| R69 | [FinOps unit economics](https://www.finops.org/framework/capabilities/unit-economics/) | Pointer |
| R70 | [Azure Well-Architected cost optimization](https://learn.microsoft.com/en-us/azure/well-architected/cost-optimization/) | Pointer |
| R71 | [MAS Technology Risk Management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer: applicability |
| R72 | [PDPC data protection obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer: applicability |

### 12.1 Recommended next step — Guide 14: Infrastructure CI/CD & Change Control

Filename: `cloud-infrastructure-cicd-change-control-decision-guide.md`. The roadmap requires testing a reviewed infrastructure change pipeline. Reuse ADR-CLOUD-001–013 and Phase 04, including explicit cost and capacity gates, private connectivity, immutable artifacts, separate identities and independent evidence. Focus on Bicep what-if vs saved Terraform plan, plan freshness and scope, policy/scanning, GitHub Actions/Azure DevOps federation, protected environments, approval independence, deployment locks, drift, canary, expand-contract migrations, rollback/roll-forward, incident and emergency changes, audit evidence, cost variance, capacity surge, destructive-change gates and reproducible sandbox lifecycle. Never claim pipeline execution or production approval without evidence; no knowledge assessment.
