# Guide 09 — Enterprise Zero Trust & Network Security Decision Guide

Phase 04 — Enterprise Security Engineering Handbook | ADR-SEC-009 | Baseline: 2026-12-12

**Scope:** C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 (compatibility 160), Azure networking and identity, Kubernetes, Redis and Azure Service Bus. This is a decision guide and authorized sandbox laboratory, not a certified production configuration. Cloud capabilities depend on region, SKU, versions and tenant configuration. No knowledge assessment; verification exercises are engineering tests.

## 01 — Core principles and mental models

### 1.1 Zero Trust is a resource protection model, not a network product

NIST SP 800-207 treats trust as an explicitly evaluated property of a resource access request, not something inherited from physical or network location. SP 800-207A applies this idea to cloud-native application access across environments. Microsoft's familiar principles are verify explicitly, use least privilege and assume breach. Assume breach means design containment, detection and recovery for compromised components; it does not mean every request is malicious. A private address, healthy TLS channel, VPN membership or successful firewall check is not authorization to approve a payment.

The seven NIST tenets can be operationalized as follows (paraphrased): treat data and computing services as resources; protect communications regardless of location; grant access per session; determine access from dynamic policy; monitor asset integrity and posture; enforce authentication and authorization before access and reevaluate as appropriate; collect evidence to improve security. Continuous evaluation is bounded by actual enforcement mechanisms: a policy update does not instantly close every TCP session, revoke every token or undo a committed transaction.

| Property | Banking interpretation | Evidence |
|---|---|---|
| Explicit verification | Validate identity, audience, client and resource | Token policy tests and permission inventory |
| Least privilege | Narrow network paths AND data-plane permissions | Denied cross-cell access and direct DML tests |
| Assume breach | Compromised reporting workload cannot post payments | Isolation tests with synthetic identities |
| Defense in depth | Edge, network, workload, application, database | Independent failure tests |
| Availability | Preserve authorized settlement and receipt queries | Bounded load and recovery drills |
| Accountability | Attribute decisions to policy revision and principal | Protected audit and reconciliation |

### 1.2 Distinguish the layers

Reachability asks whether packets can traverse the network. Transport authentication proves a peer according to the selected trust configuration. Application authentication establishes a principal from trusted evidence. Authorization determines permitted actions on a resource. Financial authority enforces current entitlement, maker-checker, limits, balances, epochs and exact instruction identity at the commit boundary. A network allow is merely one necessary condition. A timeout after a request was transmitted is an unknown outcome, not evidence that no effect occurred.

North-south traffic crosses ingress/egress boundaries; east-west traffic traverses workloads. Segment by business capability, data classification and failure domain rather than by arbitrary subnet sizes. Microsegmentation reduces the permitted workload-to-workload graph. Policy must constrain both intended traffic and administration of the policy itself. A compromised cluster administrator is outside the protection of many pod-level controls; isolate high-assurance cells by cluster/subscription/identity and protect the control plane.

### 1.3 Security invariants

| ID | Invariant |
|---|---|
| Z01 | Public clients reach only explicitly published routes, not private origins. |
| Z02 | Every protected API independently validates its intended identity evidence. |
| Z03 | Network connectivity grants no financial permission. |
| Z04 | Default-deny workload ingress and egress have reviewed exceptions. |
| Z05 | No cross-tenant reads or writes without explicit authorization. |
| Z06 | Payment, reporting, relay and administrator identities are distinct. |
| Z07 | TLS validates the expected peer and trust chain; no insecure fallback. |
| Z08 | Outbound destinations are fixed or approved and constrained by network policy. |
| Z09 | Financial commit requires current entitlement and independent checker. |
| Z10 | Obsolete regional/workload authority cannot commit even with an open connection. |
| Z11 | Retries preserve business identity and unknown settlement outcomes remain held. |
| Z12 | Policy changes, denials and protected audit are observable without leaking secrets. |
| Z13 | Recovery verifies DNS, routes, identity, keys, data history and capacity before promotion. |
| Z14 | Independent expected instructions reconcile to exact postings and provider evidence. |

### 1.4 Threat and asset model

Assets include customer identity, payment instructions, ledger and holds, private DNS, service endpoints, signing keys, workload credentials, deployment manifests, policy administration and backups. Threats include stolen user tokens, compromised pods, accidental public origins, malicious configuration changes, misdirected DNS, expired certificates, unauthorized exports, dependency outages and regional partition. Threat modeling follows [Guide 01](guide-01-architecture-and-threat-modeling.md); identity lifecycle follows [Guide 02](guide-02-identity-and-authentication.md). Model an authorized operator error as well as deliberate abuse. The protection graph must include health probes, deployment agents, DNS, identity metadata/token exchange, certificate renewal, monitoring and recovery paths, not only business traffic.

## 02 — Architecture and internal mechanisms

### 2.1 NIST logical architecture and policy lifecycle

```mermaid
flowchart LR
  S[Subject and device] --> PEP[Policy enforcement point]
  PEP --> R[Protected resource]
  PE[Policy engine] --> PA[Policy administrator]
  PA --> PEP
  I[Identity and entitlements] --> PE
  D[Device and workload posture] --> PE
  T[Threat and telemetry signals] --> PE
  P[Approved policy version] --> PE
  PEP --> T
```

Policy Engine (PE) decides grant, deny or revoke using policy and evidence. Policy Administrator (PA) implements the decision by establishing or terminating communication through the Policy Enforcement Point (PEP). The PE and PA form the logical policy decision/control plane. PEP mediates traffic or resource access in the data plane. These are logical functions, not mandatory individual appliances. Distinguish NIST PA from the policy-authoring PAP terminology in Guide 03. A firewall, API gateway, mesh proxy and SQL procedure may be different PEPs. The financial transaction is a resource-specific PEP and is not a substitute for network mediation.

Policy lifecycle: classify → author version → peer review → validate against intent graph → stage → canary → activate → observe → rollback or retire. Sign and provenance-check policy artifacts; protect administrative APIs with separate identities. Require explicit deny on unavailable high-risk authorization evidence; bounded last-known-good policy may serve low-risk read-only operations only under documented validity and risk limits. Rollback is a new version, not resurrection of revoked grants. Measure policy distribution lag and existing-connection termination separately.

### 2.2 Regional banking cells and trust zones

```mermaid
flowchart TB
  U[Public clients] --> AFD[Front Door and WAF]
  AFD --> IN[Regional private ingress]
  subgraph CELL[Regional banking cell]
    IN --> G[YARP gateway]
    G --> P[Payment API]
    P --> DB[(SQL private endpoint)]
    P --> C[(Redis private endpoint)]
    W[Outbox relay] --> DB
    W --> B[(Service Bus private endpoint)]
    B --> S[Settlement worker]
    S --> E[Controlled egress]
  end
  E --> X[Approved payment provider]
  ADMIN[Privileged administration] --> BAS[Bastion or ZTNA]
  BAS --> M[Management boundary]
  M -. approved changes .-> CELL
  CELL --> O[Protected telemetry]
```

Front Door Premium Private Link is an option for supported origins; verify origin type, region and tier. Otherwise enforce an approved origin-restriction pattern, not simply a secret header: restrict network source to the appropriate Front Door backend path and validate the expected Front Door instance identity header where supported. Application Gateway is regional HTTP(S) reverse proxy and optional WAF; Front Door is global edge HTTP(S). YARP is a programmable application proxy, not a managed WAF or DDoS service. Avoid redundant TLS termination layers unless responsibility is justified; re-encrypt and validate the next hop. Separate public ingress, internal service, data endpoint, management and egress zones. Region B is a separate stamp with its own dependencies and policies. Shared DNS or firewall hubs are correlated failure domains; choose redundancy intentionally.

### 2.3 Azure virtual networking and routing

A VNet defines an IP/routing boundary, not a trust boundary. Subnets carry NSGs, route tables and service-specific delegation. Plan non-overlapping address ranges for hybrid, peered and recovery regions; include growth, AKS pod addressing and private endpoints. Peering is not transitive. Hub transit requires deliberate forwarding/routing and permitted forwarded traffic. Azure Virtual WAN offers managed hubs and routing for larger branch and region estates; compare propagation, routing intent, firewall policy and hub availability. On-premises integration uses site-to-site VPN (IPsec), point-to-site VPN for approved individual access, or ExpressRoute private connectivity. ExpressRoute is not inherently end-to-end encrypted; use TLS and approved link encryption where needed. BGP exchanges reachability, not authorization. Review advertised prefixes and failover convergence.

NSGs are stateful L3/L4 allow/deny rules evaluated by priority (lower number first), with default rules including virtual network allowances. Explicitly replace broad default allowances with reviewed rules; account for both subnet and NIC associations. ASGs group supported VM NICs logically, not arbitrary PaaS services or Kubernetes identities. Service tags simplify provider-maintained IP groups but can be broad; never equate a service tag with one resource instance. Existing flows may survive NSG changes; test new and existing sessions separately. Azure Firewall provides centralized stateful network/application filtering, threat intelligence and tier-dependent capabilities including TLS inspection/IDPS in Premium. Firewall Policy manages rule collections, hierarchy and deployment. Rules use DNAT/network/application processing semantics; do not assume arbitrary textual order. TLS inspection introduces a trusted decrypting intermediary and can conflict with mTLS or pinning; obtain explicit approval and exclusions for sensitive financial flows.

Routing uses longest prefix match first; for equal prefix normally UDR > BGP > system route, subject to platform exceptions. A default 0/0 route to a firewall does not override more-specific private endpoint, peering or service endpoint routes. Inspect effective routes and both directions. Asymmetric routing through stateful firewalls causes dropped connections. Azure Firewall SNAT behavior varies by destination and rule type; capacity-plan ports and verify source address seen by upstream. Private endpoint routing and NSG enforcement depend on subnet network policy settings; deliberately enable supported policies and verify effective route selection rather than assume inspection occurs.

```mermaid
flowchart LR
  H[Hybrid network] --> GW[VPN or ExpressRoute gateway]
  subgraph HUB[Regional hub]
    GW --> FW[Azure Firewall]
    DNS[DNS Private Resolver]
    BA[Azure Bastion]
  end
  FW --> S1[Payment spoke]
  FW --> S2[Reporting spoke]
  S1 --> PE[SQL private endpoint]
  S1 -. name resolution .-> DNS
  S2 -. name resolution .-> DNS
  BA --> VM[Approved management VM]
  FW --> EXT[Approved egress]
```

Example address plan: hub 10.10.0.0/16, payment spoke 10.20.0.0/16, reporting 10.30.0.0/16, recovery equivalents 10.110/16, 10.120/16, 10.130/16. Illustrative only; reconcile with enterprise IPAM. AzureFirewallSubnet and AzureBastionSubnet have dedicated service-specific size/name requirements; consult current deployment docs. A separate data spoke is optional: private endpoints can reside near the consumer or in a centralized endpoint network. Prefer ownership aligned to cell boundaries over excessive shared infrastructure.

### 2.4 Private Link, endpoints and DNS

Private Link exposes a supported service through a private endpoint NIC in a VNet. A service endpoint instead extends VNet identity to a service public endpoint over Azure backbone; service firewall rules restrict approved subnets. It does not create a private IP for the service. Disable public network access explicitly on target services after verifying private access; merely creating a private endpoint does not close the public route. Approval of endpoint connections is privileged. Use original service FQDN for TLS hostname verification, not direct private IP or an unapproved alias. Azure SQL public cloud commonly uses `privatelink.database.windows.net`; Service Bus uses `privatelink.servicebus.windows.net`; check the actual Redis product-specific zone (Managed Redis differs from legacy Azure Cache for Redis). SQL connectivity may require additional ports depending on connection policy; verify target-specific redirect/proxy requirements instead of assuming TCP 1433 is universally sufficient.

```mermaid
sequenceDiagram
  participant A as Payment API
  participant D as Approved resolver
  participant Z as Private DNS zone
  participant P as Private endpoint
  participant S as Azure SQL
  A->>D: Resolve original SQL FQDN
  D->>Z: Resolve private-link alias
  Z-->>D: Private IP
  D-->>A: Private IP
  A->>P: TLS using original hostname
  P->>S: Private service connectivity
  S-->>A: Authenticate and enforce database grants
```

Use linked private DNS zones and approved resolvers; hybrid conditional forwarding via Azure DNS Private Resolver or approved forwarders. Avoid duplicate zones with inconsistent records; plan cross-region records and TTLs. If resolver is centralized, confirm zone linkage for the actual resolver network. DNS caching and existing connections can outlive TTL. DNS failures must not trigger fallback to public endpoint or relaxed TLS. Egress policy should permit approved resolvers only; DNS filtering is complementary to IP/application controls, and encrypted DNS outside approved paths must be governed. Protect zone changes via restricted identities, logging, policy and independent review. DNSSEC authenticates signed DNS data where supported; it does not grant application access or encrypt DNS requests. DoH/DoT protects transport to resolver but may evade organizational inspection if uncontrolled; use sanctioned resolver endpoints.

### 2.5 Kubernetes microsegmentation and identity

Kubernetes NetworkPolicy is an L3/L4 pod-centric API enforced by a supporting CNI. Without a selecting policy, direction is normally nonisolated. Policies are additive: all allowed rules combine, no general deny-overrides semantics in standard NetworkPolicy. Both source egress and destination ingress must permit a connection when isolated. A selector containing namespaceSelector AND podSelector in one peer differs from two separate peers (OR). A default-deny object does not override later broad allow policies. Host-network pods, node traffic, NAT ordering, existing connections and service IP behavior depend on implementation; verify real dataplane. Protect namespace labels, service accounts, admission and policy RBAC; pod labels are not cryptographically verified identities.

Cilium uses eBPF in the Linux kernel for networking and policy enforcement; identity derived from workload labels and security metadata enables fine-grained policies, including optional L7 and FQDN rules. Hubble provides flow visibility. Kernel and CNI modes affect observability and enforcement. eBPF is a technology, not automatic Zero Trust. Cilium DNS-based egress policies require correct DNS proxy/rules and have DNS/IP sharing limitations; use approved service identities and firewall controls as well. Do not assume a standard NetworkPolicy and Cilium deny rules combine identically. Service mesh and CNI controls have complementary boundaries; validate coexistence and avoid uncontrolled policy duplication.

Istio sidecar or ambient dataplane can implement service identity, mTLS and authorization. PeerAuthentication STRICT requires mTLS for covered inbound traffic; it does not restrict which authenticated workload may call which method. AuthorizationPolicy must allow only required principals, methods and paths. Ambient L7 policy requires appropriate waypoint configuration; sidecar examples below are not universal ambient manifests. Mesh control plane, trust bundle and certificate renewal are high-value dependencies. SPIFFE defines workload IDs (e.g. `spiffe://bank.example/ns/bank/sa/payment`); SPIRE attests nodes/workloads and issues SVIDs (X.509 or JWT). Istio has its own certificate issuance integration; external SPIRE needs explicit supported configuration. Validate trust domain, SAN identity and authorized resource; do not assume any certificate signed by the CA is an approved caller. Short-lived certificates reduce exposure but do not guarantee immediate revocation of existing sessions. Rotate trust bundles using overlapping approved roots, verify all peers, then remove old roots after migration; emergency compromise may require immediate isolation.

```mermaid
flowchart LR
  I[Ingress workload] -->|mTLS and policy| A[Payment API]
  A -->|Approved TLS and identity| D[(SQL)]
  A -->|Approved TLS and ACL| C[(Redis)]
  R[Reporting pod] -->|Denied| A
  SA[Service account] --> CA[Mesh CA or SPIRE]
  CA --> A
  CA --> I
  NP[CNI network policy] -. L3 L4 .-> A
  AP[Mesh authorization] -. L7 and principal .-> A
```

### 2.6 Ingress, egress and administration

Ingress sequence: DDoS controls appropriate to public IP/resource → TLS termination at approved edge → WAF inspection → origin restriction → gateway route and admission → resource authentication → authorization. Azure DDoS Protection applies to supported Azure public IP scenarios, not every PaaS endpoint; Front Door has platform edge protections. WAF addresses common HTTP attacks, not broken business authorization; monitor before blocking, use narrow expiring exceptions and test legitimate payments. Do not expose direct origin health endpoints publicly. Configure trusted proxy hops and strip spoofable identity headers; validate Host and forwarded metadata only from known intermediaries. Reencrypt to origin with normal hostname/chain verification. HTTP/2 and gRPC, WebSocket and streaming have distinct timeout/inspection needs. Rate limit connection and request cost; preserve receipt lookup and accepted settlement recovery capacity.

Egress: use fixed destinations, private endpoints, approved DNS and centralized egress policy. Prohibit arbitrary outbound proxying and user-supplied service URLs. Deny unauthorized internet egress, including cloud metadata exposure except required platform identity paths. Explicitly allow Entra discovery/token endpoints, certificate validation, approved artifact registries, telemetry and required management dependencies per service; avoid broad internet fallback. Use managed identities or workload federation, not network source addresses as identity. Azure Firewall application rules for HTTP/S FQDNs and network rules for approved protocols are not interchangeable. Establish an outbound data classification policy, rate/volume thresholds, destination ownership and DLP where needed. Egress allowed to a storage service is not automatically allowed to every tenant's storage account; bind resource identity and restrict access using supported controls.

ZTNA brokers application-specific access using identity, device and context instead of broad network admission. SASE combines networking and cloud-delivered security capabilities (e.g. secure web gateway, CASB, ZTNA, firewall-as-a-service); evaluate actual provider controls, not marketing terminology. Software-defined perimeter describes dynamically exposed authorized resources; it does not eliminate need for data-plane policies. VPN grants network reachability unless narrowed; ZTNA can complement, not automatically replace, site-to-site connectivity. Azure Bastion enables approved RDP/SSH access to VMs without public VM IPs; it is not general app access or SQL query mediation. Use PIM/JIT, approved management subnet, privileged workstations, MFA, separate admin identities and protected session/audit records. Emergency access is scoped, timed, independently reviewed, never a permanent broad allow. Prevent administrators of network rules from becoming payment checkers by default.

### 2.7 Financial safety and recovery

```mermaid
sequenceDiagram
  participant G as Gateway
  participant A as Payment API
  participant Q as SQL authority
  participant W as Relay
  participant B as Broker
  G->>A: Authenticated scoped command
  A->>Q: Current actor and exact intent
  Q->>Q: Check entitlement and commit postings plus outbox
  Q-->>A: Durable receipt
  Note over A,G: Response can be lost
  W->>B: Publish same event identity
  Note over W,B: Ack can be lost
  W->>B: Replay same identity if needed
```

Network loss creates partial failures. Retain stable payment identity, retry only eligible transient operations with bounded budget, resolve unknown outcomes through authoritative receipt lookup. Outbox and inbox remain durable across broker reconnect. Redis is derived state, not financial ownership or entitlement authority. Region evacuation requires verified old-owner fencing, current history, independently allocated epoch and approved capacity; do not infer fencing from DNS changes, firewall reachability probes or health signals. Two isolated SQL copies each with a local gate cannot establish exclusive ownership. Follow [Distributed Guide 17](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md) and [Distributed Capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md). For external settlement, retain holds while outcome uncertain; use original provider reference, never reissue as a new payment merely because the link failed.

## 03 — Capability comparison matrices

| Layer / mechanism | Best fit | Does not establish | Failure consideration |
|---|---|---|---|
| NSG / ASG | Subnet and VM NIC L3/L4 isolation | User or workload application identity | Existing flows and default rules |
| Azure Firewall Policy | Centralized inspected network/egress paths | Object-level authorization | Hub outage, route asymmetry, SNAT |
| Private Link | Resource-specific private connectivity | Data-plane permission | DNS, approval, public access setting |
| Service endpoint | Supported PaaS subnet restriction | Private endpoint IP | Public FQDN and firewall policy |
| VNet peering | Private routed connectivity | Transitive routing | Route overlap |
| Virtual WAN | Managed multi-hub connectivity | Automatic segmentation | Propagation and hub dependency |
| VPN | Encrypted network tunnel | Fine-grained application authorization | Tunnel and BGP convergence |
| ExpressRoute | Private hybrid link | Default end-to-end encryption | Circuit/provider diversity |
| Front Door | Global web ingress | Origin security by itself | Origin and edge config |
| Application Gateway | Regional L7 ingress | Global traffic routing | Zone and backend health |
| WAF | HTTP inspection | Business policy correctness | False positives |
| YARP | Application reverse proxy | Managed DDoS/WAF | Fleet capacity |
| NetworkPolicy | Pod L3/L4 segmentation | Cryptographic workload identity | CNI support |
| Cilium | eBPF dataplane, identity and optional L7 | Human resource rights | Kernel, agents, mode |
| Istio | Service mTLS and authorization | SQL transaction serialization | CA, proxies, policy propagation |
| SPIFFE/SPIRE | Workload identity and attestation | Permission to move money | Trust bundle and renewal |
| ZTNA | Scoped user-to-app access | Site-to-site transit | Broker availability |
| SASE | Integrated WAN/security services | Guaranteed regulatory compliance | Provider concentration |
| Bastion | Governed VM management path | Database authorization | Subnet and operator identity |

| Topology | Advantage | Trade-off | Selection |
|---|---|---|---|
| Flat VNet | Simple initial routing | Large blast radius | Disposable non-sensitive sandbox only |
| Hub and spoke | Shared controls, explicit spoke boundaries | Hub dependency and inspection load | Regional enterprise estate |
| Virtual WAN | Branch and multi-region transit | Managed route complexity | Large hybrid estate |
| Dedicated banking cells | Workload/data failure isolation | More resources and policy copies | Critical payments |
| Shared cluster namespaces | Efficient operations | Common admin/kernel boundary | Lower-assurance workloads |
| Dedicated cluster/subscription | Stronger administrative isolation | Higher cost and governance | High-assurance cells |

| Identity path | Network requirement | Resource guard |
|---|---|---|
| Browser to BFF | HTTPS ingress only | OIDC session, CSRF, resource policy |
| Gateway to API | Private HTTPS or mesh mTLS | Valid API audience, delegated scope |
| API to SQL | Private endpoint and TLS | Mapped principal, procedure-only grants |
| Relay to Service Bus | Private endpoint, TLS AMQP or supported WebSockets | Scoped sender role |
| API to Redis | Private endpoint and TLS | Narrow ACL/data access policy |
| Worker to provider | Approved egress and TLS | Provider credential, exact instruction binding |
| Operator to VM | Bastion or approved ZTNA | PIM/JIT and host-level authorization |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Classify resource and principal] --> B{Public client required?}
  B -->|Yes| C[Edge WAF and restricted origin]
  B -->|No| D[Private access or ZTNA]
  C --> E{Cloud PaaS supports private endpoint?}
  D --> E
  E -->|Yes| F[Private Link and private DNS]
  E -->|No| G[Approved service firewall and restricted path]
  F --> H{Workload to workload?}
  G --> H
  H -->|Yes| I[Network segmentation and identity mTLS if justified]
  H -->|No| J[Explicit user/device access]
  I --> K[Resource authorization]
  J --> K
  K --> L{Financial mutation?}
  L -->|Yes| M[Current transactional authority and reconciliation]
  L -->|No| N[Scoped read and audit]
```

Select the simplest architecture meeting threat and availability contracts. Use Private Link for supported sensitive PaaS; service endpoints only when public endpoint exposure model is acceptable. Use hub firewall where inspection and centralized egress justify routing complexity. Do not send local intra-cell traffic through distant centralized hub without a measured requirement. Select CNI policy as baseline for Kubernetes, service mesh only when identity, telemetry or L7 controls justify operational overhead. Prefer managed identity to static workload secrets. Choose separate clusters for administrative isolation where threat model requires it. Document each allowed flow with owner, purpose, protocol, destination resource identity, credential, expiry, expected volume, failure behavior and test evidence. Deny unidentified flows.

| Flow ID | Source → destination | Ports (illustrative) | Identity / authority | Failure action |
|---|---|---|---|---|
| F01 | Client → global ingress | 443 | User token or BFF cookie | No direct origin fallback |
| F02 | Edge → gateway | 443 | Approved origin path and TLS | Return controlled unavailable |
| F03 | Gateway → payment API | 443 or mesh service port | API token plus workload identity | Bound deadline |
| F04 | API → SQL | 1433 plus approved service requirements | Dedicated SQL principal | Unknown after dispatch |
| F05 | API → Redis | Product TLS port | Scoped workload identity | Bounded optional fallback |
| F06 | Relay → broker | 5671 or approved 443 | Sender role | Retain outbox |
| F07 | Worker → provider | 443 | Provider-approved authentication | Hold uncertain obligation |
| F08 | Workload → resolver | UDP/TCP 53 or approved resolver protocol | Approved resolver | No public fallback |
| F09 | Workload → IdP/CA | 443 or documented ports | Federation/attestation | Bounded validity; deny expired evidence |
| F10 | Operator → management | Approved Bastion path | JIT operator | No public SSH/RDP |
| F11 | Workload → telemetry | Approved collector port | Scoped exporter | Bounded buffering |
| F12 | Recovery → authoritative data | Approved replication paths | Separate recovery identity | No promotion without fencing |

## 05 — Practical implementation examples and integrated laboratories

All experiments use owned disposable resources, synthetic accounts and expressly authorized traffic. No public target testing. Baseline local implementation reuses the actual previous API and database guide; cloud and mesh manifests are separate extensions and require target provisioning. No production credentials, public origins or insecure TLS bypass. Use locked reviewed dependencies, clean environment and isolated test identities. No commands below were run against infrastructure.

### Lab A — Establish the local banking baseline

Create a disposable SQL Server 2022 instance and .NET 10 API using the [Guide 05](guide-05-api-and-web-application-security.md) Lab A prerequisites (Entra test directory/client registrations, SQL administrator for setup only). This guide embeds its core Lab B/C/D below with a renamed database `ZeroTrustFinancialLab`. Run SQL blocks in order; configure `ConnectionStrings:Bank` to the new database and only grant the mapped procedures to the API principal. Use test directory and object IDs in fixture. The core is an internal payment/approval lab, not an external settlement system. For production step-up and signed evidence integrate Guides 02/04/06. Never use fixture identity as production authorization. Network deployment must not expose this database directly to public clients.

### Lab B — SQL financial authority

Reused SQL core from Guide 04, including mapped wrappers and restricted role. It deliberately serializes membership changes with financial effects. Mapping is immutable in fixture; production mapping changes must share the authoritative serialization boundary. A compromised runtime with procedure access can impersonate a mapped subject, so independently verified transaction proof and workload isolation remain necessary for that threat. Do not grant runtime direct table access. Apply both blocks before assigning role. Replace fixture directory/object IDs with dedicated test registration/user values, retaining internal actor IDs.

```sql
CREATE DATABASE ZeroTrustFinancialLab;
GO
ALTER DATABASE ZeroTrustFinancialLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ZeroTrustFinancialLab;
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
USE ZeroTrustFinancialLab;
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


### Lab E — Azure private networking and policy deployment

Create a dedicated test subscription/resource group with a cost budget and no production peering. The following Bicep is a deliberately small **spoke-only** example: it assumes a pre-existing approved Azure SQL server in the same subscription, a separately provisioned hub/resolver/firewall and a client VM or workload in the app subnet. Review `what-if` before deployment. Do not attach a public IP to the client. This template does not create a firewall, gateway, SQL server or identity; the SQL public-access setting is a separate approved server deployment change. Resource API versions are illustrative pinned versions; validate with current provider schemas. An endpoint subnet may contain other resources only if supported and intentional.

```bicep
param location string = resourceGroup().location
param sqlServerName string
param sqlResourceGroup string = resourceGroup().name
resource sql 'Microsoft.Sql/servers@2023-08-01' existing = {
  name: sqlServerName
  scope: resourceGroup(sqlResourceGroup)
}
resource vnet 'Microsoft.Network/virtualNetworks@2024-05-01' = {
  name: 'zt-lab-spoke'
  location: location
  properties: {
    addressSpace: { addressPrefixes: ['10.20.0.0/16'] }
    subnets: [
      { name: 'app', properties: { addressPrefix: '10.20.1.0/24' } }
      { name: 'endpoints', properties: {
        addressPrefix: '10.20.2.0/24'
        privateEndpointNetworkPolicies: 'Enabled'
      } }
    ]
  }
}
resource endpoint 'Microsoft.Network/privateEndpoints@2024-05-01' = {
  name: 'zt-sql-pe'
  location: location
  properties: {
    subnet: { id: '${vnet.id}/subnets/endpoints' }
    privateLinkServiceConnections: [{
      name: 'sql'
      properties: {
        privateLinkServiceId: sql.id
        groupIds: ['sqlServer']
      }
    }]
  }
}
resource zone 'Microsoft.Network/privateDnsZones@2020-06-01' = {
  name: 'privatelink.database.windows.net'
  location: 'global'
}
resource link 'Microsoft.Network/privateDnsZones/virtualNetworkLinks@2020-06-01' = {
  parent: zone
  name: 'spoke'
  location: 'global'
  properties: {
    registrationEnabled: false
    virtualNetwork: { id: vnet.id }
  }
}
resource zoneGroup 'Microsoft.Network/privateEndpoints/privateDnsZoneGroups@2024-05-01' = {
  parent: endpoint
  name: 'default'
  properties: {
    privateDnsZoneConfigs: [{
      name: 'sql'
      properties: { privateDnsZoneId: zone.id }
    }]
  }
}
```

In a real shared estate use an existing centrally governed zone instead of deploying a duplicate. This spoke example leaves NSG and UDR association to the following exercise; it is **not** a default-deny environment yet. Before connecting workloads, create NSGs on app and endpoint subnets, explicitly allow only required directions and ports, deny remaining lateral and internet traffic, and preserve platform dependencies. Example intent table (not complete deployable NSG policy):

| Priority | Direction | Source | Destination | Service | Action |
|---|---|---|---|---|---|
| 100 | Inbound app | Approved regional gateway subnet | Payment workload | HTTPS approved port | Allow |
| 110 | Outbound app | Payment workload | Approved private resolver | TCP/UDP 53 | Allow |
| 120 | Outbound app | Payment workload | SQL endpoint IP | Required SQL ports | Allow |
| 130 | Outbound app | Payment workload | Redis endpoint IP | Product TLS port | Allow |
| 140 | Outbound app | Payment workload | Required identity and telemetry destinations | Documented ports | Allow |
| 4000 | Inbound app | Any | App subnet | Any | Deny |
| 4000 | Outbound app | App subnet | Any | Any | Deny |

NSGs see the original destination in ordinary routed flows, not merely next-hop firewall IP. If a firewall mediates external access, NSG exceptions must accommodate intended destination classes and firewall rules must enforce actual destinations. Add return traffic behavior tests, not arbitrary reverse inbound allowances for stateful connections. Use separate NSGs for data and management paths. Create Azure Firewall Policy rule collections for required approved FQDNs and network endpoints; associate route tables with the relevant subnets and inspect effective routes for each private endpoint. Enable private endpoint network policies only after checking supported inspection design. Add a specific route where required by platform routing semantics. Test a DNS resolution from each spoke and the hybrid client before disabling public access; then explicitly deny public networking on the owned SQL server and verify the public path fails from an owned test host.

Authorized read-only diagnostics (replace placeholders with owned resources):

```bash
az deployment group what-if -g "$LAB_RG" -f spoke.bicep --parameters sqlServerName="$LAB_SQL"
az network nic show-effective-route-table -g "$LAB_RG" -n "$LAB_NIC"
az network nic list-effective-nsg -g "$LAB_RG" -n "$LAB_NIC"
az network private-endpoint show -g "$LAB_RG" -n zt-sql-pe --query 'privateLinkServiceConnections[].privateLinkServiceConnectionState.status'
```

Record source identity, source/destination subnet, resolver, expected private address, certificate hostname, effective route/NSG, actual authenticated query and negative public path. Azure Network Watcher Connection Troubleshoot and IP flow verify can assist for supported endpoints; they do not validate JWT or SQL permissions. Validate on both sides of firewall, including return route and packet/flow evidence. Do not change production route tables in this exercise. Clean up the dedicated test resources only after retaining approved evidence; preserve any shared resources.

### Lab F — AKS NetworkPolicy: default deny and explicit service graph

Use a dedicated CNI-enabled cluster/namespace `bank-lab`, with `payment` and `gateway` labels assigned only by the deployment pipeline. Deploy existing API behind a ClusterIP, not LoadBalancer or public NodePort. These policies demonstrate pod isolation and DNS; **they do not by themselves allow cloud SQL, Entra, mesh control plane, telemetry or provider flows**. Add reviewed environment-specific rules before the full application test. Identify actual CoreDNS labels and resolver path (NodeLocal DNSCache may require different policy). Use the documented app container port; example port 8443 assumes HTTPS endpoint configured there. Both namespaces and pods are selected jointly when crossing namespace boundaries.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: default-deny
  namespace: bank-lab
spec:
  podSelector: {}
  policyTypes: [Ingress, Egress]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: gateway-to-payment-egress
  namespace: bank-lab
spec:
  podSelector:
    matchLabels: {app: gateway}
  policyTypes: [Egress]
  egress:
  - to:
    - podSelector:
        matchLabels: {app: payment}
    ports:
    - {protocol: TCP, port: 8443}
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: payment-from-gateway
  namespace: bank-lab
spec:
  podSelector:
    matchLabels: {app: payment}
  policyTypes: [Ingress]
  ingress:
  - from:
    - podSelector:
        matchLabels: {app: gateway}
    ports:
    - {protocol: TCP, port: 8443}
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-approved-dns
  namespace: bank-lab
spec:
  podSelector: {}
  policyTypes: [Egress]
  egress:
  - to:
    - namespaceSelector:
        matchLabels: {kubernetes.io/metadata.name: kube-system}
      podSelector:
        matchLabels: {k8s-app: kube-dns}
    ports:
    - {protocol: UDP, port: 53}
    - {protocol: TCP, port: 53}
```

Apply with `kubectl apply --dry-run=server -f policies.yaml` and then `kubectl apply -f policies.yaml` on the owned cluster. An authorized synthetic probe deployment per role sends a single bounded request to the approved test API; gateway succeeds at transport, reporting is denied. An allowed gateway without valid API token must still receive 401/403, not data. Probe from same/different namespace, with DNS cache cold, new connections and existing connections. Test an approved SQL private endpoint with exact IP/port rules or CNI-supported mechanisms; update address changes under governed deployment. Kubernetes service NAT can change policy interpretation, so confirm with dataplane observations. Limit who can mutate pod labels and namespace labels, create pods/service accounts or modify policies. Admission controls disallow hostNetwork, privileged containers and unmanaged sidecars except approved infrastructure. Keep kubelet probes and node-level control path separately reviewed. A passing pod probe does not prove node compromise containment.

### Lab G — Cilium and Hubble extension

For an installed supported Cilium deployment, use CiliumNetworkPolicy identity labels and optional FQDN egress when static IP policies are inappropriate. The following is an alternative *illustrative* policy for a dedicated `provider-adapter` workload (not a complete policy for payment API). Replace the reserved `.example` destination with a controlled mock provider in your sandbox. DNS rules must match actual cluster DNS labels. Limit DNS to needed names where operationally feasible; broad DNS allowance may itself enable unwanted queries. Cilium DNS proxy and CNI configuration must support these rules. Combine with egress firewall and TLS resource identity, since DNS-to-IP learning alone cannot guarantee exclusive service identity. Do not deploy with another broad egress allow and expect this to override it.

```yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: provider-egress
  namespace: bank-lab
spec:
  endpointSelector:
    matchLabels:
      app: provider-adapter
  egress:
  - toEndpoints:
    - matchLabels:
        k8s:io.kubernetes.pod.namespace: kube-system
        k8s:k8s-app: kube-dns
    toPorts:
    - ports:
      - port: '53'
        protocol: ANY
      rules:
        dns:
        - matchName: settlement.lab.example
  - toFQDNs:
    - matchName: settlement.lab.example
    toPorts:
    - ports:
      - port: '443'
        protocol: TCP
```

Use Hubble `observe --namespace bank-lab --verdict DROPPED` on the owned cluster (requires Hubble configuration and authorization). Compare expected directed flow inventory with observed allowed/dropped flows, verify DNS and identity label mapping, and use bounded retention. Hubble records observed traffic, not business permissions; flows may be sampled or lost. Validate policy rollout on existing and newly scheduled pods, DNS rotation, node replacement and CNI restart. Do not disable CNI policies to resolve a transient business outage; use scoped reviewed corrections.

### Lab H — Istio workload mTLS, SPIFFE/SPIRE and authorization

In a separately configured **sidecar** mesh lab with injected workloads and service accounts `gateway` and `payment`, enforce STRICT peer authentication plus a resource-specific authorization rule. These are Istio v1 resources; verify installed CRDs/version. The default trust domain shown is `cluster.local`; substitute actual trusted domain. This rule protects the selected payment workload and intentionally allows only the stated route and methods. If a workload has another applicable ALLOW policy the union may expand access; inspect full effective policy. Mesh authorization uses service account identity from authenticated mTLS, not user-supplied identity headers. The application still validates end-user JWT and resource authorization. Scope health probes according to supported mesh probe rewriting, and do not create anonymous financial paths. Use an application HTTPS profile supported by your mesh or terminate application TLS at the approved sidecar boundary with explicit trust in local transport; for HTTP method/path enforcement the proxy must actually see HTTP, not opaque application TLS. For this example configure HTTP on port 8080 inside the sidecar-protected workload, update NetworkPolicy and service port accordingly and keep external gateway TLS. Do not expose the cleartext port outside mesh enforcement.

```yaml
apiVersion: security.istio.io/v1
kind: PeerAuthentication
metadata:
  name: strict
  namespace: bank-lab
spec:
  mtls:
    mode: STRICT
---
apiVersion: security.istio.io/v1
kind: AuthorizationPolicy
metadata:
  name: payment-from-gateway
  namespace: bank-lab
spec:
  selector:
    matchLabels: {app: payment}
  action: ALLOW
  rules:
  - from:
    - source:
        principals: ['cluster.local/ns/bank-lab/sa/gateway']
    to:
    - operation:
        methods: ['GET', 'POST']
        paths: ['/tenants/*/payments/*', '/tenants/*/payments/*/approve']
```

Application routing remains exact; mesh wildcard patterns are coarse and must not be assumed to match only valid resource IDs. Run `istioctl analyze -n bank-lab`; inspect proxy config and peer certificate expiry through supported diagnostics. Verify correct service account passes, different account is denied even with valid mesh cert, non-mesh client fails, valid workload with wrong user scope fails, and wrong tenant fails. Verify policy behavior under CA outage before and after SVID expiry. For SPIRE extension deploy supported server/agent, register only attested workload selectors, use Workload API delivered SVID and trust bundle; rotate both using supported library/mesh integration. No custom private key export or insecure certificate validation callback. For trust-domain federation approve partner bundles and explicit authorization, not blanket trust. Do not confuse SPIFFE JWT-SVID with an OAuth access token; audience and validation profile differ.

### Lab I — YARP private gateway and safe proxy metadata

Reuse Guide 05's separate YARP host and configure a fixed private HTTPS origin. Add the following middleware configuration if the gateway itself is behind a known reverse proxy; never trust all networks. Exact forwarded header behavior depends on ingress platform, number of hops and scheme termination. Use approved proxy IP(s), restrict origin network to those hops and validate ingress source. `KnownProxies` is a list of actual trusted transport peers, not addresses supplied in client headers. Do not blindly add public address ranges. In a sidecar mesh, adjust transport peer handling explicitly; the mesh identity is not inferred from X-Forwarded-For.

```csharp
using System.Net;
using Microsoft.AspNetCore.HttpOverrides;
// Before builder.Build():
var proxy = IPAddress.Parse(builder.Configuration["Ingress:TrustedProxy"]
    ?? throw new InvalidOperationException("Trusted ingress required"));
builder.Services.Configure<ForwardedHeadersOptions>(o => {
    o.ForwardedHeaders = ForwardedHeaders.XForwardedFor | ForwardedHeaders.XForwardedProto;
    o.ForwardLimit = 1;
    o.KnownProxies.Clear();
    o.KnownIPNetworks.Clear();
    o.KnownProxies.Add(proxy);
});
// Immediately after builder.Build(), before scheme/auth/redirect handling:
app.UseForwardedHeaders();
```

The following gateway code is a separate starting host from Guide 05. Integrate the above before build and after build as indicated if deployed behind trusted ingress; configure HSTS at external edge and approved HTTPS handling. Set Kestrel TLS binding and certificate using supported hosting mechanism; no untrusted cert acceptance.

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
   "bank": {"Destinations":{"primary":{"Address":"https://payments.lab.example/"}}}
  }
 }
}
```

This route forwards only the selected payments path; actual allowed methods and endpoint inventory are enforced at origin. Configure strict host allowlist, TLS certificate policy, header normalization, explicit timeouts, WAF in monitoring then blocking mode, per-route body limit, request/response header sanitation and origin access control. Test direct origin access from an authorized but disallowed network and spoofed forwarded metadata; denial should occur at the configured boundary. WAF false positives require narrow, documented exception with expiry and tests; never disable entire rule set casually. Gateway rate above is local per process and global across this route, not per actor. A fleet with five instances permits roughly five times the nominal total under uniform distribution.


Test direct origin access from owned denied network and gateway with missing token, spoofed actor/tenant headers, incorrect host, wrong scope and unclassified routes. Restrict ingress through WAF and network, not by accepting the forwarding header as proof. Ensure backend `AllowedHosts`, trusted proxy settings, TLS identity and resource scope are independently configured. For Front Door use supported origin connection and host validation; for Application Gateway ensure health probe path is minimal and backend TLS chain/SNI valid. Do not indiscriminately combine both products; document the justification for each hop.

### Lab J — Secretless SQL, Redis and Azure Service Bus adapters

The following adapters reuse Guide 07's proven-design (not runtime-tested) snippets. For the core API, replacing `new SqlConnection(cs)` with a singleton factory `Create()` is a deliberate extension: change Store constructor to accept the factory, register the singleton and verify the actual Azure SQL principal and exact database grants. Do not expose raw database credentials in configuration. Deploy separate principals for payment API, relay and reporting. Private endpoint reachability is prerequisite, not identity.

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

Register the factory and credential as singleton services in the existing API, not as a separate anonymous host. Example: `new ManagedIdentityCredential(ManagedIdentityId.FromUserAssignedClientId(clientId))` on an approved Azure host; `new WorkloadIdentityCredential()` on configured AKS. Configure `AddDbContext` with `UseSqlServer(factory.Create(), contextOwnsConnection: true)` only for a separately permissioned read model. Do not use direct EF access to bypass mapped financial procedures. Reuse the stable callback for each identity generation.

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


### Lab K — Network failure and financial concurrency

Use the actual SQL financial core above. Capture a baseline snapshot of accounts, Payment, Posting, SecurityAudit and Outbox. Submit a synthetic payment as maker then approve as distinct checker with the returned version. Use authorized API identities only. In separate test sessions issue the same approval concurrently; one financial effect must exist, even if callers observe different responses. Revoke checker using the approved administrative procedure before a new approval; verify no new posting. Simulate a connection drop after the database commit but before receipt response using an owned test proxy or a controlled test-only hook after the successful procedure return. Do not add a fault switch to public API. Reconnect using original payment ID and approved read identity; do not generate a new instruction. Repeat with failure before commit and validate rollback using independent database evidence. Note a retry after prior success may be rejected by current entitlement; authorized reconciliation must still establish the historical outcome.

The following independent model demonstrates the logical gate and response loss contract. It is not the SQL algorithm and must not be used to authorize payments. Put in a separate .NET 10 xUnit project; no external dependencies besides test packages.

```csharp
public sealed record Request(bool Network, bool Tls, bool Identity,
    bool Entitlement, bool SeparateChecker, bool CurrentEpoch, Guid Id, long Amount);
public sealed class EffectModel
{
    private readonly object gate = new();
    private readonly Dictionary<Guid,long> committed = new();
    public string Apply(Request r)
    {
        if (!r.Network || !r.Tls || !r.Identity || !r.Entitlement ||
            !r.SeparateChecker || !r.CurrentEpoch || r.Id == Guid.Empty || r.Amount <= 0)
            return "Denied";
        lock (gate)
        {
            if (committed.TryGetValue(r.Id, out var a))
                return a == r.Amount ? "Replay" : "Conflict";
            committed.Add(r.Id, r.Amount);
            return "Committed";
        }
    }
    public int Count { get { lock(gate) return committed.Count; } }
}
public class GateTests
{
    [Xunit.Fact]
    public void ReachableButUnentitledCannotCommit()
    {
        var m = new EffectModel();
        var r = new Request(true,true,true,false,true,true,Guid.NewGuid(),12500);
        Xunit.Assert.Equal("Denied",m.Apply(r));
        Xunit.Assert.Equal(0,m.Count);
    }
    [Xunit.Fact]
    public async Task ConcurrentDeliveryHasOneEffect()
    {
        var m = new EffectModel();
        var r = new Request(true,true,true,true,true,true,Guid.NewGuid(),12500);
        var outcomes = await Task.WhenAll(Enumerable.Range(0,32)
            .Select(_ => Task.Run(() => m.Apply(r))));
        Xunit.Assert.Single(outcomes.Where(x=>x=="Committed"));
        Xunit.Assert.Equal(31,outcomes.Count(x=>x=="Replay"));
        Xunit.Assert.Equal(1,m.Count);
        Xunit.Assert.Equal("Denied",m.Apply(r with {CurrentEpoch=false}));
    }
}
```

Real-provider tests must independently verify SQL balances and exact signed postings. The network gate in this model does not serialize real entitlement changes; use actual procedures and locks. A network partition can occur after bytes reach the resource, so a network failure is not generally equivalent to denial. The model assumes checks precede dispatch.

### Lab L — Regional isolation and disaster recovery

Use [Distributed Guide 17](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md) Labs B–D for the separate `RegionDecisionLab` shared-resource epoch demonstration; use [Guide 07](guide-07-secrets-and-workload-identity.md) Lab B for distinct principal-bound generations. Do not pretend these schemas are integrated with `ZeroTrustFinancialLab`; the full production transaction must combine current human entitlement, immutable approval proof, resource-side workload and recovery epoch, exact postings and outbox in the same authoritative boundary. The regional lab proves local serialization only. Production independently verified hard fencing or supported exclusive consensus authority remains mandatory. Exercise: in test-only region A/B, remove access to DNS resolver A, firewall A, identity endpoint and SQL separately; capture dependency graph and service-level impact. Candidate B verifies private DNS, routes, network policies, identity, keys, capacity and current data history. Fence A using independent authority before promoting B. Traffic shift is last, not fencing. Restore read-only status/receipt routes earlier only if consistency policy allows and clearly labels stale data. Failback requires a new higher epoch, reverse replication and reconciliation. Never open broad internet egress or disable mTLS as a recovery shortcut.

### Lab M — Network observability, architecture checks and benchmarks

Use a versioned directed flow contract in CI. A minimal policy intent validator detects accidental broad entries before deployment, not full Kubernetes/Azure semantics. Keep production source inventory separate from test fixtures; compare actual effective policy and observed behavior after deployment. The following Python runs on synthetic configuration only; it does not access a network.

```python
approved = {('gateway','payment',8443), ('payment','sql',1433),
            ('payment','redis',6380), ('relay','broker',5671)}
proposed = [('gateway','payment',8443), ('payment','sql',1433)]
assert all(isinstance(p,int) and 1 <= p <= 65535 for _,_,p in proposed)
unexpected = set(proposed) - approved
assert not unexpected, f'Unapproved flow intent: {unexpected}'
# Compare required edges separately, since deleting all flows is not a passing deployment.
required = {('gateway','payment',8443), ('payment','sql',1433)}
assert required <= set(proposed)
```

The Redis port is a fixture, not a universal Azure Managed Redis port. Verify product endpoint. Export network flow logs to restricted storage; use VNet flow logs for new Azure deployments, plan migration from NSG flow logs (new creation ended 2025-06-30; retirement 2027-09-30). Enable firewall diagnostic categories, Front Door/Application Gateway WAF and access logs, DNS resolver logs where supported, Azure Activity Log for policy changes, Hubble and Istio metrics, application traces and SQL evidence. Flow logs have visibility limits, including private endpoint capture limitations; use complementary client-side and service-side diagnostics. Log outcome, policy version, service identity category, cell, protocol and normalized reason; never raw tokens, keys, SQL parameters, full sensitive URLs or payloads. Protect source IP and network metadata as sensitive. Correlate using bounded operation and trace IDs, not arbitrary untrusted labels. A telemetry outage must not erase transactional audit.

Benchmark on owned isolated test environment only. Measure direct internal test endpoint vs gateway vs mesh under identical request mix, TLS settings, CPU, SQL plans, connections and placement; never expose production direct endpoint for baseline. Warm up, run repeated steady-state tests, record p50/p95/p99, errors, accepted goodput, CPU, connection counts, handshake rate, drops, queue and SQL waits. Use k6 with synthetic read credentials supplied by approved harness, not script literals; avoid logging authorization headers. Separate rejected traffic and successful work. Example test script for a pre-existing authorized synthetic payment record; do not use production URLs. The approved test harness passes a short-lived token and URL through protected process environment; isolate process and clear afterwards. No response body logs.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options = {
  scenarios: { read: { executor: 'constant-arrival-rate', rate: 20,
    timeUnit: '1s', duration: '30s', preAllocatedVUs: 8, maxVUs: 20 } },
  thresholds: { http_req_failed: ['rate<0.01'], http_req_duration: ['p(95)<250'] }
};
export default function () {
  const r = http.get(__ENV.LAB_RECEIPT_URL, {
    headers: { Authorization: `Bearer ${__ENV.LAB_TOKEN}` },
    redirects: 0, timeout: '3s', tags: {name:'synthetic-receipt'}
  });
  check(r, {'approved receipt read': x => x.status === 200});
}
```

Thresholds are illustrative acceptance targets, not benchmark results. Do not increase load without budget and permission. For writes use unique approved synthetic identities and reset fixtures, reconcile every expected effect. Chaos sequence: baseline → isolate one dependency → measure → restore → reconcile → record residual risks. Test policy agent restart, CA outage, DNS failure, route misconfiguration, firewall failover, Redis/Broker outage, response loss and stale region; stop if scope or resource limits violated.

## 06 — Enterprise banking scenarios

| Scenario | Architecture decision | Acceptance evidence |
|---|---|---|
| Retail mobile payments | Global edge WAF, private BFF/API, user token and resource policy | Invalid audience and cross-tenant reads denied; valid approved payment posts once |
| Corporate maker-checker | Separate human actors and scoped approval; private API to SQL | Exact revision and current approval limit enforced in SQL |
| Compromised reporting pod | Default-deny east-west, distinct read-only SQL principal | No payment route, no financial DML, approved read projection remains available |
| Provider callback | Dedicated ingress route, signed raw event and durable inbox | Duplicate delivery does not create duplicate effect; mismatched evidence refused |
| Payment rail outage | Isolated egress worker, bounded timeouts, durable settlement intent | Unknown outcome retains hold and original provider reference |
| Branch connectivity | Diverse VPN/ExpressRoute paths, application-specific ZTNA | Routing failover preserves explicit resource access; no broad branch trust |
| Privileged DBA | Bastion/JIT management, separate migration and audit identities | Expiring access; no automatic checker entitlement |
| Cross-region recovery | Regional hubs/resolvers/firewalls, verified history and epoch | Old owner fenced; no direct origin fallback; independent reconciliation passes |
| Analytics export | Restricted projections and approved destination identity | No raw customer identifier export; volume and audit evidence retained |
| Identity provider failure | Bounded cached verification for valid tokens, no bypass for expired evidence | New protected actions fail closed when required evidence unavailable |
| DNS corruption or outage | Governed private zones and resolver redundancy | TLS validation remains strict; no public DNS fallback for protected data paths |
| Certificate expiry | Staged renewal, supported trust overlap, alert on remaining lifetime | New authenticated sessions succeed before switch; old trust retired deliberately |

### 6.1 Corporate transfer walkthrough

1. Maker authenticates through approved client, creates immutable synthetic payment ID. Edge WAF and gateway bound the request. A valid request establishes neither a posting nor external settlement.
2. Checker uses a separate actor, current membership and resource scope; API validates token audience and SQL checks the instruction version, approval limit, policy freeze and funds. Transaction commits exact signed legs, audit and outbox together.
3. If the gateway loses its response, client queries original identity. Do not automatically create a second payment. If authorization has since changed, use independent authorized reconciliation instead of exposing the receipt to a revoked actor.
4. Relay uses different workload identity to publish durable event with same message ID. Receiver uses scoped consumer identity and atomic inbox. Acknowledgement loss is handled by replay, not duplication of business effects.
5. Settlement adapter validates provider destination and TLS, uses approved identity, preserves original provider reference and durable uncertain state. This is an extension to the internal transfer lab, not implemented by network routing.
6. Reconciliation compares original expected instruction, exact postings, approval evidence and provider outcome. A successful network request or broker acknowledgment is not financial evidence.

### 6.2 Security policy change during a regional incident

A route or DNS change is reviewed under incident change authority. Freeze nonessential exports and admin changes, preserve receipt lookup and settlement recovery. Verify independently that old writer cannot commit (including already-open sessions). Verify candidate's current entitlement and ledger history, all private endpoints, DNS, certificate chain, managed identity and broker roles. Promote only after authority is established; then shift traffic in measured stages. If evidence is incomplete, keep the affected financial boundary closed while restoring safe read-only capabilities according to explicit consistency policy. Avoid emergency broad NSG allowances. Keep recovery policy artifacts and evidence outside failed region, with protected key and identity dependencies. Failback is a new migration, not a flip of DNS back to original IP.

## 07 — Performance, security and operations

### 7.1 Worked engineering calculations

All figures are illustrative assumptions, not measured service limits or prices. Use measured p95/p99, sustainable throughput, workload skew and actual provider quotas before production approval. Decimal units unless MiB/GiB explicitly used.

| # | Model | Worked example and interpretation |
|---|---|---|
| C01 | Directed segmentation graph | 40 workloads permit 40×39=1,560 directed pairs if fully connected; 85 approved pairs reduce modeled reachability by 94.55%. Not a probability of compromise. |
| C02 | Cell blast radius | 8 equally sized cells, one compromised cell = 12.5% modeled workload population; shared identities can defeat this assumption. |
| C03 | CIDR capacity | /24 has 256 IPv4 addresses; Azure reserves 5, leaving 251 for ordinary subnet allocation, before service-specific requirements. |
| C04 | Spoke growth | 4 subnets requiring 200 addresses each need four /24s = 1,024 total addresses; reserve additional space for private endpoints and growth. |
| C05 | Hub transit latency | Local RTT 2 ms, hairpin route adds 3 ms each way: approximate RTT 8 ms, +6 ms. Measure actual route. |
| C06 | Serial network budget | 3 calls at 8 ms mean network RTT each = 24 ms mean network time, excluding service processing. Do not sum p99s as exact end-to-end p99. |
| C07 | Little's Law | 2,000 requests/s × 0.04 s = 80 mean concurrent requests. |
| C08 | Concurrency headroom | 80 / 0.70 = 115 rounded-up permits under idealized occupancy model. |
| C09 | Per-replica limit | 12 DB permits × 10 replicas = 120 fleet permits; limit separately from connection pool. |
| C10 | TLS handshake CPU | 800 new connections/s × 1.5 ms CPU = 1.2 cores; at 60% target = 2 cores. |
| C11 | Connection reuse | 2,000 requests/s, 20 requests per connection mean ≈100 new connections/s, vs 2,000 without reuse. |
| C12 | Mesh proxy CPU | 4,000 requests/s × 0.15 ms extra CPU per traversed proxy × 2 proxies = 1.2 cores total. |
| C13 | Proxy memory | 120 proxies × 80 MiB = 9,600 MiB ≈9.38 GiB, excluding app memory and kernel buffers. |
| C14 | Certificate renewal | 600 workloads renew every 30 min: 600/1800=0.333/s average; synchronized over 10 s: 60/s, 180× burst. |
| C15 | DNS load | 2,000 lookups/s with 95% eligible cache hit →100 upstream/s; cold cache 2,000/s, 20×. |
| C16 | DNS convergence | TTL 30 s plus refresh check every 15 s gives approximate 45 s modeled client convergence bound only if clients honor TTL; existing connections are separate. |
| C17 | Firewall bandwidth | 5,000 requests/s × (2+8) KiB = 48.83 MiB/s payload, ≈409.6 Mbit/s before protocol overhead and repeated inspection. |
| C18 | Egress port occupancy | 1,200 new flows/s × 40 s assumed port reservation = 48,000 concurrent reservations; compare to actual SNAT allocation by destination/protocol. |
| C19 | Egress reserve | 800 Mbit/s measured safe capacity at 70% target →560 Mbit/s planned load. |
| C20 | Connection pool rotation | 40 replicas × 32 max sessions × 2 generations = 2,560 maximum sessions, not observed occupancy. |
| C21 | Retry amplification | 500 initial requests/s × maximum 3 attempts = 1,500/s worst-case attempts; bound retry budgets independently. |
| C22 | Queue drain | 12,000 queued events, 900/s service and 600/s arrivals →40 s ideal catch-up; no catch-up if service≤arrival. |
| C23 | Cache outage | 2,000 reads/s × 5% miss=100 SQL reads/s; all miss=2,000/s, 20×; cap fallback. |
| C24 | Flow log volume | 2,000 records/s × 400 bytes × 86,400 = 69.12 GB/day; 30 days × 2 copies=4.1472 TB raw. |
| C25 | Log backlog | 3 GB backlog, export 20 MB/s, new 5 MB/s →200 s drain. |
| C26 | Regional surviving capacity | Two regions each 3,000/s; loss of one leaves 3,000/s; at 70% target admits 2,100/s. Demand 2,500/s exceeds target by 400/s. |
| C27 | Availability composition | Independent series dependencies 99.95% and 99.99% yield 0.9995×0.9999=99.940005%; correlation can worsen model. |
| C28 | Error budget | 99.95% target over 30 days permits 21.6 minutes unavailable for time-based SLI; request-based budget differs. |
| C29 | Recovery critical path | Detection 30 s + fencing 60 + restore 180 + verification 240 + cutover 30 = 540 s (9 min) if strictly sequential. |
| C30 | Replication exposure | 400 accepted payments/s × 12 s lag=4,800 potentially affected identities; not measured loss. |
| C31 | Financial uncertainty | 4,800 × S$125 assumed mean=S$600,000 gross modeled exposure, not established financial loss. |
| C32 | Policy propagation | 1,200 endpoints × 20 KiB artifact = 23.44 MiB distribution payload per version before protocol overhead. |
| C33 | MTU overhead | 1,500-byte link MTU minus assumed 50-byte encapsulation = 1,450-byte effective MTU; verify actual overlay and PMTUD. |
| C34 | Log cardinality | 12 cells × 8 operations × 6 result categories=576 modeled series before other labels; never add unbounded payment ID labels. |

### 7.2 Measurement plan

Compare baseline vs segmentation vs mesh under constant approved arrival rate, synthetic data and same SQL execution plans. Track offered load, admitted load, successful business effects, duplicate effects (must be zero), latency by outcome, dependency RTT, TLS handshake and reuse rates, firewall throughput/SNAT, DNS latency and failure, proxy saturation, CNI drops, SQL blocking, broker backlog and reconciliation age. Distinguish p99 of successful operations from rejected requests. Use Little's Law only for stable systems and mean values. Measure headroom under loss of a zone or region; avoid emergency scaling dependencies (static stability). Measure policy distribution from committed change to observed denial at each PEP, separately from token/session expiry and existing connections. For certificate renewal observe expiry distribution, handshake failures and trust bundle adoption; avoid high-cardinality serial numbers in metrics. Keep synthetic probes minimal and authenticated where necessary; liveness must not depend on every downstream dependency. Readiness should reflect whether this replica can safely serve its assigned traffic, not imply financial ownership.

### 7.3 Operational runbooks

| Incident | Containment and diagnostic sequence | Recovery gate |
|---|---|---|
| R01 Origin exposed | Restrict approved origin path; verify public access flags, WAF and routes; preserve logs | Owned denied path fails, approved path works |
| R02 NSG rule regression | Freeze changes, compare effective rules and peer scope, identify existing flows | Reviewed narrow change plus negative tests |
| R03 Route asymmetry | Compare effective routes in both directions and firewall flow records | Approved symmetric path and healthy new connections |
| R04 Private DNS failure | Validate resolver, linked zone, record and actual client response; no public fallback | Correct private resolution and TLS hostname |
| R05 Firewall saturation | Shed optional workloads, reserve financial recovery capacity, inspect throughput/SNAT | Measured sustainable capacity and bounded backlog |
| R06 Mesh CA outage | Preserve valid sessions only within policy, isolate expired identity; restore CA | Valid new peer authentication and policy enforcement |
| R07 Certificate compromise | Isolate affected workloads, revoke/replace identity, terminate sessions as necessary | Verified trust bundle and replacement credentials |
| R08 CNI policy regression | Freeze rollout, inspect effective policy and expected graph, canary correction | Required flows pass; forbidden flows denied |
| R09 WAF false positive | Review sanitized evidence, scoped temporary exception with owner/expiry | Legitimate route restored, other rules preserved |
| R10 Suspicious egress | Isolate source, restrict target, preserve logs and identity evidence | Approved destinations only; assess data exposure |
| R11 Broker outage | Preserve outbox, bound retries, recover same message ID | Backlog drains, inbox dedup and financial reconciliation |
| R12 SQL response lost | Treat as unknown, retain identity, lookup authorized receipt | Exact posting/receipt evidence |
| R13 Redis outage | Bound optional fallback, deny unavailable mandatory admission evidence | No unauthorized grant or SQL overload |
| R14 Region loss | Independent fencing, verify DNS/routes/identity/keys/history, capacity and promote | Higher epoch and independent reconciliation |
| R15 Admin credential compromise | Revoke privilege, isolate sessions, freeze risky config changes | Independent review of policy history and financial effects |
| R16 Telemetry outage | Preserve durable audit, bound buffers, alert through independent path | Evidence gap quantified; approved restoration |

Escalate to security incident response and business recovery owners when unauthorized financial access or data disclosure is suspected. Preserve independent evidence before destructive remediation unless immediate containment requires otherwise. Incident record includes time, authorized operators, policy revision, impacted assets and cells, actions, verification, residual risk and rollback decision. Do not use a successful ping as incident closure evidence.

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Corrective decision |
|---|---|---|
| Trust all private IPs | Lateral compromise | Authenticate and authorize each resource |
| Flat VNet for all services | Large blast radius | Capability-aligned cells and segmentation |
| NSG default virtual network allow unnoticed | Unintended lateral traffic | Explicit reviewed rules |
| Assume ASG is workload cryptographic identity | Spoofable mapping | Verified workload identity |
| Firewall default route assumed to inspect every flow | More-specific route bypass | Effective route validation |
| Asymmetric stateful routing | Drops and retries | Verify both directions |
| Private endpoint without disabling public access | Alternate public path | Explicit public access control |
| Direct private IP for TLS | Hostname mismatch | Original approved FQDN |
| Uncontrolled private DNS zones | Conflicting answers | Central zone ownership and linkage |
| Public DNS fallback | Unexpected public path | Fail closed for protected dependencies |
| ExpressRoute assumed encrypted | Confidentiality gap | TLS/approved link encryption |
| VPN equals full authorization | Excessive user reach | ZTNA and resource policy |
| Shared admin/payment identity | Separation failure | Distinct governed principals |
| Public VM SSH/RDP | Unnecessary exposure | Bastion/JIT and private management |
| All workloads share managed identity | Permission accumulation | Purpose-specific identities |
| Kubernetes policy without supporting CNI | No actual isolation | Real dataplane tests |
| Default-deny assumed to override broad allow | Unintended union | Inspect all policies |
| Namespace label mutable by tenant | Policy bypass | Govern label mutation |
| Ignore hostNetwork/node boundary | Unmodeled traffic | Admission and node isolation |
| STRICT mTLS without authorization | Any trusted peer may call | Principal and action policy |
| Trust any SAN under CA | Overbroad peer acceptance | Explicit trust domain and peer identity |
| Disable certificate validation to recover | Peer spoofing | Restore valid certificate chain |
| Rotate certs without trust overlap | Outage | Staged bundle migration |
| Egress allow any HTTPS | Data export path | Approved destination and identity |
| DNS FQDN rule treated as full identity | Shared IP ambiguity | TLS/resource authorization |
| Trust forwarded actor headers | Identity forgery | Token validation and header stripping |
| Public origin behind WAF | WAF bypass | Restrict origin path |
| WAF treated as business authorization | Unauthorized payments | SQL financial guards |
| Gateway rate limit treated as fleet-wide | Capacity amplification | Fleet budget and distributed admission |
| Cache permit treated as financial authority | Stale authorization | Current SQL checks |
| Timeout interpreted as no commit | Duplicate payment | Original identity and receipt verification |
| New payment on unknown provider outcome | Duplicate settlement | Durable intent and reconciliation |
| DNS failover treated as fencing | Split brain | Independent exclusive authority |
| Two local epochs treated as global consensus | Dual writers | Supported fencing/consensus |
| Shared hub ignored in availability model | Correlated outage | Regional redundancy and drills |
| Disable mTLS during incident | Trust regression | Scoped correction, preserve auth |
| Export raw payloads in logs | Data leakage | Minimize and redact |
| Flow logs treated as financial audit | Missing business proof | Transactional evidence |
| Reuse broad diagnostic identity | Excessive access | Scoped monitoring rights |
| Deploy policy without negative test | Undetected exposure | Intent plus observed denial |
| Assume revocation closes connections | Stale sessions | Resource fence and session termination |
| Restore backup and reopen immediately | Lost history/permissions | Independent reconciliation |
| Benchmark only successful fast reads | Misleading capacity | Mixed workload and failure tests |
| Unbounded emergency exception | Permanent exposure | Owner, expiry, review and removal |

## 09 — Testing and validation

All tests are proposed, not executed. Run only against authorized synthetic resources. Capture policy version, identity category, expected and actual status, effective network path, audit and financial effect count. A timeout is not sufficient evidence of denial; inspect the expected enforcement point and verify no side effect. Architecture tests should compare required and prohibited flows, IaC checks, identity grants and deployment manifests. Real integration tests are needed for CNI, mTLS, DNS, SQL authorization and broker semantics; unit tests alone are insufficient.


### Azure routing and ingress

| Test | Scenario | Expected evidence |
|---|---|---|
| V01 | Approved gateway reaches private API | TLS and approved request succeed |
| V02 | Owned disallowed subnet reaches origin | Denied at intended network boundary |
| V03 | Public origin path | Unavailable after explicit restriction |
| V04 | Wrong host | Rejected without sensitive response |
| V05 | Spoofed forwarding headers | Ignored or stripped |
| V06 | NSG default allowance regression | CI detects unexpected effective flow |
| V07 | Existing connection after NSG change | Measure separate termination behavior |
| V08 | More-specific route | Effective route matches reviewed inspection design |
| V09 | Return path | Symmetric approved route |
| V10 | Firewall outage | No bypass; bounded unavailable |
| V11 | Private endpoint approval pending | No authorized data path |
| V12 | Public PaaS path | Denied after public access disabled |

### DNS and certificates

| Test | Scenario | Expected evidence |
|---|---|---|
| V13 | Private FQDN from app spoke | Approved private address |
| V14 | Private FQDN from hybrid resolver | Approved private address |
| V15 | Resolver outage | No unapproved public fallback |
| V16 | Stale DNS record | Connection fails safely or approved transition |
| V17 | Wrong hostname certificate | TLS rejects |
| V18 | Untrusted CA | TLS rejects |
| V19 | Expired cert | New connection rejected |
| V20 | Approved overlapping trust rotation | New sessions succeed |
| V21 | Old root after retirement | Rejected |
| V22 | Existing TLS session after rotation | Measure separately |

### Kubernetes and mesh

| Test | Scenario | Expected evidence |
|---|---|---|
| V23 | No matching ingress allow | Denied at CNI |
| V24 | No matching egress allow | Denied at CNI |
| V25 | Both approved directions | Connection succeeds |
| V26 | Different namespace with same app label | Denied unless explicitly allowed |
| V27 | Unexpected broad allow | Intent review fails |
| V28 | Unauthorized namespace label change | RBAC/admission rejects |
| V29 | HostNetwork workload | Admission denies outside approved infra |
| V30 | CNI restart | Measure enforcement and convergence |
| V31 | DNS TCP fallback | Approved resolution succeeds |
| V32 | Wrong service account with valid cert | Mesh authorization denies |
| V33 | Non-mesh caller | STRICT rejects |
| V34 | Allowed mesh principal wrong method | Policy denies |
| V35 | Allowed mesh principal invalid token | API denies |
| V36 | CA outage after expiry | No insecure fallback |

### Identity and financial correctness

| Test | Scenario | Expected evidence |
|---|---|---|
| V37 | Wrong JWT audience | 401 or configured denial; no effect |
| V38 | Wrong scope | 403; no effect |
| V39 | Cross-tenant read | No disclosure |
| V40 | Maker self-approval | Rejected |
| V41 | Amount over checker limit | Rejected; no postings |
| V42 | Obsolete payment revision | Rejected |
| V43 | Concurrent same approval | Exactly one financial effect |
| V44 | Concurrent competing debits | No negative available balance |
| V45 | Revocation before approval | No new financial effect |
| V46 | Approval then revocation | Historical result retained; no new unauthorized effect |
| V47 | Response lost after commit | Original receipt resolves; no duplicate |
| V48 | Failure before commit | No partial posting/outbox |
| V49 | Direct table DML as runtime | Denied |
| V50 | Relay attempts financial write | Denied |
| V51 | Old workload principal after activation | Separate epoch lab denies |
| V52 | Wrong regional epoch | Separate regional lab denies |

### Dependencies and operations

| Test | Scenario | Expected evidence |
|---|---|---|
| V53 | Redis unavailable | Bound fallback; no authorization bypass |
| V54 | Broker unavailable | Outbox retained |
| V55 | Broker ack lost | Same event identity replayed |
| V56 | Duplicate delivery | Atomic inbox one effect |
| V57 | Provider timeout | Unknown remains held in workflow extension |
| V58 | Unapproved outbound destination | Egress denied |
| V59 | Approved destination wrong TLS identity | TLS rejects |
| V60 | Token renewal burst | Bounded acquisition load |
| V61 | Firewall bandwidth pressure | Optional work shed |
| V62 | Telemetry collector failure | Durable audit persists |
| V63 | Log redaction fixture | No token or secret in output |
| V64 | Policy rollback | New approved version; no revoked grant resurrection |
| V65 | Region isolation | Old authority fenced before promotion |
| V66 | Candidate history incomplete | Promotion blocked |
| V67 | Candidate DNS broken | Promotion blocked |
| V68 | Failback | Higher epoch and reconciliation |

### Architecture and benchmarking

| Test | Scenario | Expected evidence |
|---|---|---|
| V69 | Public IP inventory | Only approved ingress |
| V70 | IaC broad allow review | Unexpected rule rejected |
| V71 | Policy artifact provenance | Unapproved version rejected |
| V72 | Permission inventory | No runtime admin role |
| V73 | Direct vs proxy baseline | Comparable workload and TLS settings |
| V74 | Load with bounded concurrency | No unbounded queue |
| V75 | Recovery capacity under region loss | Measured target headroom |
| V76 | Audit and financial reconciliation | Exact expected identities and signed legs |

Total: 76 proposed verification scenarios.

## 10 — Production readiness checklist

Every item requires an owner, current evidence and approval; unchecked means not established. No score can override a failed financial integrity or tenant isolation gate.


### Governance and threat model

- [ ] Asset inventory and classification approved
- [ ] All trust boundaries documented
- [ ] Directed flow inventory reviewed
- [ ] Policy change ownership and dual review assigned
- [ ] Emergency exceptions scoped and expiring
- [ ] Residual risk owner approves

### Azure and hybrid network

- [ ] Address plan avoids overlap
- [ ] Subnet and NIC effective NSGs verified
- [ ] ASG and service tag scope reviewed
- [ ] Hub routing and both directions verified
- [ ] Firewall Policy rule ordering reviewed
- [ ] SNAT and throughput budget verified
- [ ] Private endpoint approval and policies verified
- [ ] Public network access disabled where required
- [ ] Private DNS resolution tested from every client zone
- [ ] Hybrid routes and encryption reviewed
- [ ] Front Door origin restriction tested
- [ ] WAF and DDoS controls tested

### Kubernetes and workload identity

- [ ] CNI actually enforces policy
- [ ] Default-deny applied in both directions
- [ ] Required DNS and platform paths scoped
- [ ] No unexpected additive allow
- [ ] Namespace label and service account mutation restricted
- [ ] Host/network privileges controlled
- [ ] Mesh STRICT mTLS verified
- [ ] Mesh principal authorization verified
- [ ] Certificate expiry and trust rotation tested
- [ ] SPIFFE trust domain and attestation approved
- [ ] Managed identity and workload federation scoped
- [ ] No production developer credential fallback

### Application and financial authority

- [ ] Gateway fixed routes and header handling reviewed
- [ ] API validates issuer audience and scopes
- [ ] Resource-level tenant authorization tested
- [ ] SQL procedure-only runtime permissions verified
- [ ] Maker-checker and amount limits tested
- [ ] Payment idempotency and unknown outcomes tested
- [ ] Financial epoch and principal enforced at resource
- [ ] Redis not used as financial authority
- [ ] Broker outbox/inbox tested
- [ ] External provider evidence contract reviewed
- [ ] Independent reconciliation exact effects verified
- [ ] Current membership checked at commit

### Operations and recovery

- [ ] VNet flow logs enabled and NSG migration planned
- [ ] Firewall/DNS/mesh metrics available
- [ ] Sensitive telemetry redacted
- [ ] Audit independent from diagnostics
- [ ] Policy propagation and session revocation measured
- [ ] Bounded retries and concurrency measured
- [ ] Regional capacity headroom measured
- [ ] Private DNS and trust dependencies survive recovery
- [ ] Independent old owner fencing rehearsed
- [ ] Candidate history verified before promotion
- [ ] Failback higher epoch rehearsed
- [ ] Backup and historical key recovery tested
- [ ] Credential compromise runbook exercised
- [ ] Incident evidence custody approved
- [ ] Benchmarks and negative tests reproducible
- [ ] All release blockers resolved

## 11 — Architecture Decision Record — ADR-SEC-009

**Title:** Resource-centric Zero Trust with segmented regional banking cells and independent financial authority.

**Status:** Proposed, pending real-provider and production assurance. **Context:** Phases 01–03 established local financial ACID, explicit distributed ownership, durable workflows and regional recovery. Security Guides 01–08 added threat modeling, identity, authorization, OAuth, application security, cryptography, secrets and data protection. Network controls must contain compromise and provide a trustworthy communication path without weakening these invariants.

**Decision:** Adopt regional deployment stamps with explicit trust zones, private sensitive PaaS endpoints, governed private DNS, restricted ingress/egress, explicit workload identities and scoped policies. Prefer managed Azure services for regional edge and transit where justified. Use CNI default-deny with approved workload flows in Kubernetes; adopt Cilium and Istio selectively based on supported deployment and measured operational requirements. Use mTLS for approved service identities, not as a replacement for resource authorization. Separate administration, deployment, payment, relay and reconciliation identities. Financial write authority is enforced by current human entitlement and independently governed resource epoch inside the transaction. Preserve durable outbox/inbox and stable payment identity. Regional recovery verifies exclusive authority, data history, network, identity, key and capacity evidence before reopening.

**Alternatives:** Flat network (rejected for high-assurance workloads due to blast radius); VPN-only trust (rejected as broad network admission); centralized firewall as sole enforcement (rejected because it cannot enforce business intent); universal service mesh (deferred where operational overhead exceeds measured value); blanket active-active financial ownership (rejected without proven serialization/conflict semantics). Dedicated cells may cost more but reduce shared failure domains. Private networking may increase DNS and operational complexity. Default-deny requires maintenance of platform dependencies. Mesh adds certificate and control-plane dependencies. Explicit policy management and negative verification are mandatory, not optional documentation.

**Consequences and acceptance:** Apply the Section 10 gates, record actual measurements, preserve independent audit and financial evidence. Revisit when new region, identity provider, network path, data class, provider integration, CNI or mesh version changes. Assign architecture owner, network/security owner, application owner, financial authority owner and recovery approver. Approval requires independent security and financial review. No rollout if unknown or stale evidence could authorize financial effects.

**ADR template:** ID, title, status, context, assets and threat model, decision, alternatives, flow inventory, trust assumptions, financial invariants, failure semantics, capacity estimates, policy version, validation evidence, rollback/recovery, residual risk owner and review date.

**Implementation limitations:** Core SQL/API code is adapted from Guide 05 and uses a synthetic internal transfer with mapped Entra identity; no full external settlement. Separate epoch and workload-generation labs are referenced, not atomically combined with this financial core. Bicep is spoke/private endpoint only; hub/firewall/NSGs/UDRs, managed service provisioning, actual Entra/AKS configuration, complete mesh dependencies, production certificate lifecycle and independent cross-region fencing require implementation. No real infrastructure deployment, SQL execution, C# compilation, Kubernetes validation, Bicep compilation, Mermaid rendering or benchmarks were performed. The environment lacks dotnet, docker, sqlcmd, kubectl and az executables. Runtime and integration verification remain release blockers. Selected official NIST, Microsoft and Kubernetes documentation was checked; other links are further reading and not individually verified.

## 12 — Official technical references

Standards and selected official documentation (baseline checked 2026-12-12 where noted; product features and API versions must be revalidated at deployment):

1. [NIST SP 800-207 — Zero Trust Architecture](https://csrc.nist.gov/pubs/sp/800/207/final)
2. [NIST SP 800-207A — cloud-native access control](https://csrc.nist.gov/pubs/sp/800/207/A/final)
3. [Microsoft Zero Trust](https://learn.microsoft.com/en-us/security/zero-trust/)
4. [Azure NSGs](https://learn.microsoft.com/en-us/azure/virtual-network/network-security-groups-overview)
5. [Azure VNet routing](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-networks-udr-overview)
6. [Azure VNet peering](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-network-peering-overview)
7. [Azure Firewall](https://learn.microsoft.com/en-us/azure/firewall/overview)
8. [Azure Firewall Policy](https://learn.microsoft.com/en-us/azure/firewall/policy-overview)
9. [Azure Firewall and traffic inspection](https://learn.microsoft.com/en-us/azure/networking/design-guide/azure-firewall)
10. [Hub-spoke architecture](https://learn.microsoft.com/en-us/azure/architecture/networking/architecture/hub-spoke)
11. [Private Link in hub-spoke](https://learn.microsoft.com/en-us/azure/architecture/guide/networking/private-link-hub-spoke-network)
12. [Private endpoint overview](https://learn.microsoft.com/en-us/azure/private-link/private-endpoint-overview)
13. [Private endpoint network policies](https://learn.microsoft.com/en-us/azure/private-link/disable-private-endpoint-network-policy)
14. [Private endpoint DNS integration](https://learn.microsoft.com/en-us/azure/private-link/private-endpoint-dns-integration)
15. [Private endpoint DNS configuration](https://learn.microsoft.com/en-us/azure/private-link/private-endpoint-dns)
16. [DNS security and private resolution](https://learn.microsoft.com/en-us/azure/networking/design-guide/dns-security)
17. [Azure DNS Private Resolver](https://learn.microsoft.com/en-us/azure/dns/dns-private-resolver-overview)
18. [Service endpoints](https://learn.microsoft.com/en-us/azure/virtual-network/virtual-network-service-endpoints-overview)
19. [Virtual WAN](https://learn.microsoft.com/en-us/azure/virtual-wan/virtual-wan-about)
20. [Virtual WAN Private Link DNS](https://learn.microsoft.com/en-us/azure/architecture/networking/guide/private-link-virtual-wan-dns-guide)
21. [VPN Gateway](https://learn.microsoft.com/en-us/azure/vpn-gateway/vpn-gateway-about-vpngateways)
22. [ExpressRoute](https://learn.microsoft.com/en-us/azure/expressroute/expressroute-introduction)
23. [Azure Bastion](https://learn.microsoft.com/en-us/azure/bastion/bastion-overview)
24. [Entra PIM](https://learn.microsoft.com/en-us/entra/id-governance/privileged-identity-management/pim-configure)
25. [Azure Front Door](https://learn.microsoft.com/en-us/azure/frontdoor/front-door-overview)
26. [Front Door Private Link](https://learn.microsoft.com/en-us/azure/frontdoor/private-link)
27. [Front Door origin security](https://learn.microsoft.com/en-us/azure/frontdoor/origin-security)
28. [Application Gateway](https://learn.microsoft.com/en-us/azure/application-gateway/overview)
29. [Azure WAF](https://learn.microsoft.com/en-us/azure/web-application-firewall/overview)
30. [Azure DDoS Protection](https://learn.microsoft.com/en-us/azure/ddos-protection/ddos-protection-overview)
31. [Network Watcher](https://learn.microsoft.com/en-us/azure/network-watcher/network-watcher-overview)
32. [VNet flow logs](https://learn.microsoft.com/en-us/azure/network-watcher/vnet-flow-logs-overview)
33. [NSG flow log migration](https://learn.microsoft.com/en-us/azure/network-watcher/nsg-flow-logs-migrate)
34. [NSG troubleshooting and dates](https://learn.microsoft.com/troubleshoot/azure/virtual-network/virtual-network-troubleshoot-nsg-blocking-traffic)
35. [Kubernetes NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/)
36. [Kubernetes security checklist](https://kubernetes.io/docs/concepts/security/security-checklist/)
37. [Kubernetes pod security standards](https://kubernetes.io/docs/concepts/security/pod-security-standards/)
38. [Cilium policy](https://docs.cilium.io/en/stable/security/policy/)
39. [Cilium DNS policy](https://docs.cilium.io/en/stable/security/dns/)
40. [Hubble observability](https://docs.cilium.io/en/stable/observability/hubble/)
41. [Istio PeerAuthentication](https://istio.io/latest/docs/reference/config/security/peer_authentication/)
42. [Istio AuthorizationPolicy](https://istio.io/latest/docs/reference/config/security/authorization-policy/)
43. [Istio security concepts](https://istio.io/latest/docs/concepts/security/)
44. [SPIFFE concepts](https://spiffe.io/docs/latest/spiffe-about/spiffe-concepts/)
45. [SPIRE concepts](https://spiffe.io/docs/latest/spire-about/spire-concepts/)
46. [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview)
47. [Azure Identity credential chains](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/credential-chains)
48. [Azure SQL Entra authentication](https://learn.microsoft.com/en-us/azure/azure-sql/database/authentication-aad-overview)
49. [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication)
50. [Azure Managed Redis Entra authentication](https://learn.microsoft.com/en-us/azure/redis/entra-for-authentication)
51. [Service Bus private endpoints](https://learn.microsoft.com/en-us/azure/service-bus-messaging/private-link-service)
52. [Service Bus Entra authentication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/authenticate-application)
53. [ASP.NET Core proxy configuration](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/proxy-load-balancer)
54. [YARP configuration](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/config-files)
55. [ASP.NET Core JWT authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication)
56. [EF Core query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
57. [OWASP SSRF prevention](https://cheatsheetseries.owasp.org/cheatsheets/Server_Side_Request_Forgery_Prevention_Cheat_Sheet.html)
58. [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
59. [TLS 1.3 RFC 8446](https://www.rfc-editor.org/rfc/rfc8446)
60. [OpenTelemetry](https://opentelemetry.io/docs/)
61. [k6 documentation](https://grafana.com/docs/k6/latest/)
62. [Azure Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview)
63. [Azure deployment stamps](https://learn.microsoft.com/en-us/azure/architecture/patterns/deployment-stamp)
64. [Azure Well-Architected security](https://learn.microsoft.com/en-us/azure/well-architected/security/)

### Related handbook guides

- [Security Architecture Threat Modeling](guide-01-architecture-and-threat-modeling.md)
- [Security Identity Authentication](guide-02-identity-and-authentication.md)
- [Security Authorization Access Control](guide-03-authorization-and-access-control.md)
- [Security Oauth2 Openid Connect](guide-04-oauth2-and-openid-connect.md)
- [Security Api Web Application Security](guide-05-api-and-web-application-security.md)
- [Security Cryptography Key Management](guide-06-cryptography-and-key-management.md)
- [Security Secrets Workload Identity](guide-07-secrets-and-workload-identity.md)
- [Security Database Data Security](guide-08-database-and-data-security.md)
- [Distributed Service Discovery Load Balancing Api Gateway](../../system-design/distributed-systems/decision-guides/service-discovery-load-balancing-and-api-gateways.md)
- [Distributed Resilience Fault Tolerance](../../system-design/distributed-systems/decision-guides/resilience-and-fault-tolerance.md)
- [Distributed Observability Troubleshooting](../../system-design/distributed-systems/decision-guides/observability-and-troubleshooting.md)
- [Distributed Multi Region Architecture Disaster Recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md)
- [Distributed Enterprise Reference Architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md)
- [Sql Server Database Security Access Control](../../databases/sql-server/database-security-access-control.md)

Next: Phase 04 Guide 10 — Secure Software Supply Chain.
