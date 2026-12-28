# **Lesson 08 — Databricks Internal Architecture: Control Plane, Compute Plane & Storage**

**Databricks Data Engineering Master Roadmap v2.0**

## **Phase 02 — Databricks Platform Fundamentals**

M01 completed

Lesson 08 / 80

# **Understand the infrastructure behind a Databricks operation**

Primary cloud platform

**Microsoft Azure**

Engineering depth

**Fundamental to advanced**

Certification objective

**D1 / D1.a**

Suggested learning time

**5–7 hours**

Laboratory environments

**Free Edition / Enterprise Azure**

Capstone

**Enterprise Banking Lakehouse**

In Lesson 07, we learned the major components of Databricks.

Today, we investigate what happens beneath those components.

Consider a seemingly simple command:

```sql
SELECT SUM(amount)
FROM banking.banking_dev.transactions;
```

Behind this operation are several distinct systems:

- User authentication.
- Workspace services.
- Compute allocation.
- Query planning.
- Catalog authorization.
- Cloud storage authorization.
- Network connectivity.
- Transactional snapshot resolution.
- Distributed execution.
- Result delivery.

Understanding these boundaries is essential for diagnosing real enterprise failures.

A query failure might have nothing to do with SQL syntax. It could arise from Azure networking, an expired credential, an inaccessible storage endpoint, a missing Unity Catalog privilege, unavailable compute capacity or a transaction conflict.

## **1. Learning objectives, prerequisites and certification relevance**

### **1.1 Learning objectives**

By the end of this lesson, you should understand the architecture of the following systems.

**Platform infrastructure**

- Databricks accounts and workspaces.
- Control plane responsibilities.
- Classic and serverless compute planes.
- Workspace storage and analytical data storage.
- Resource ownership and infrastructure lifecycle.

**Cloud networking**

- Azure Virtual Networks.
- VNet injection.
- Host and container subnets.
- Network Security Groups.
- User-defined routes.
- NAT and outbound connectivity.
- Secure Cluster Connectivity.
- Azure Private Link.
- Private endpoints and DNS.
- Serverless network connectivity configurations.

**Identity and authorization**

- Microsoft Entra ID.
- Users, groups and service principals.
- System-assigned and user-assigned managed identities.
- Azure RBAC.
- Unity Catalog privileges.
- Storage credentials.
- External locations.
- Governed ADLS access.

**Distributed systems and reliability**

- Compute provisioning and termination.
- Driver and worker failure domains.
- Regional dependencies.
- Storage and compute independence.
- Shared responsibility.
- Data residency.
- End-to-end request tracing.

### **1.2 Prerequisites**

| Previous lesson | Required understanding                           |
| --------------- | ------------------------------------------------ |
| 03              | Storage-compute separation and lakehouses        |
| 04              | ADLS, S3, GCS, durability and replication        |
| 05              | Parquet and physical file structures             |
| 06              | CDC, checkpoints and replay                      |
| 07              | Spark, Photon, Delta, Unity Catalog and Lakeflow |

We will continue using those concepts rather than introducing unrelated data models.

### **1.3 Roadmap and certification mapping**

Our master roadmap defines Lesson 08's central objective as:

**Trace a request from a notebook through storage access, computation and result delivery.**

| Mapping                                          | Coverage                            |
| ------------------------------------------------ | ----------------------------------- |
| D1 — Databricks Intelligence Platform            | Direct                              |
| D1.a — Platform architecture, Delta and catalog  | Direct                              |
| FND — Cloud and distributed systems engineering  | Extensive                           |
| Networking and identity engineering              | Beyond associate-level fundamentals |
| Enterprise reliability and security architecture | Advanced supporting knowledge       |

The depth of this lesson goes considerably beyond the requirements of an associate certification.

That is intentional.

### **1.4 Continuing M01 artifacts**

We retain our previously completed banking fixtures:

| Dataset        | Baseline rows |
| -------------- | ------------- |
| Customers      | 1,001         |
| Accounts       | 2,000         |
| Transactions   | 100           |
| Branches       | 20            |
| Products       | 12            |
| Exchange rates | 1,825         |

Our previous local implementation also includes 20,000 synthetic transactions, four CDC delivery batches and 18 passing regression tests.

The architecture we design today must eventually support these workloads without changing their data contracts or reconciliation controls.

### **1.5 Evidence standard**

Throughout this lesson, distinguish three categories of information.

| Evidence category       | Meaning                                                                             |
| ----------------------- | ----------------------------------------------------------------------------------- |
| Documented architecture | Publicly documented platform behavior                                               |
| Conceptual architecture | Educational model explaining architectural responsibilities                         |
| Observable execution    | Information obtained from an actual workspace, query profile, API or cloud resource |

We will not invent proprietary internal microservices, undocumented deployment mechanisms, physical worker locations or measured execution results.

## **2. Fundamental concepts and terminology**

### **2.1 What is a plane?**

In distributed systems architecture, a plane is a logical grouping of responsibilities.

Consider a traditional enterprise database system:

```plaintext
Administrative operations
    Create database
    Configure security
    Schedule backup
    Configure resources

Data-processing operations
    Read pages
    Join records
    Sort
    Aggregate
    Write records
```

Administrative coordination and data execution are different responsibilities.

A **control plane** controls or coordinates a system.

A **data plane** performs operations involving the data itself.

A **compute plane** is the execution environment where computational workloads process data.

### **2.2 Four architectural layers for this lesson**

Control plane

Coordinates workloads and manages platform services.

Compute plane

Executes Spark, SQL, Photon and other workloads.

Governance and identity

Determines who can access what and under which conditions.

**Storage layer**

Persists data files, transactional metadata and other durable state.

Governance and storage are shown as separate teaching layers, not additional official Databricks deployment planes.

Azure Databricks publicly identifies a control plane and compute planes. We distinguish storage and governance separately because they are essential engineering boundaries.

### **2.3 Platform and cloud objects**

| Object                  | Responsibility                                             |
| ----------------------- | ---------------------------------------------------------- |
| Azure tenant            | Organizational identity boundary                           |
| Azure subscription      | Azure resource ownership and consumption                   |
| Resource group          | Azure resource lifecycle grouping                          |
| Databricks account      | Platform-wide administration                               |
| Databricks workspace    | Collaborative execution environment                        |
| Unity Catalog metastore | Governance container                                       |
| Catalog                 | Data namespace and governance grouping                     |
| Schema                  | Group of tables, views and other objects                   |
| Compute resource        | Executes workloads                                         |
| Storage account         | Durable Azure storage service                              |
| Access connector        | Integrates managed identities with Azure Databricks        |
| External location       | Governed association between a storage path and credential |

These objects form related but independent administrative hierarchies.

For example:

- A Databricks account is not an Azure subscription.
- A workspace is not a database.
- A catalog is not a physical storage account.
- A storage credential is not a network connection.
- A network connection is not permission to read a table.

### **2.4 Management plane versus resource data plane**

Azure itself also distinguishes management operations from resource data operations.

| Operation                    | Azure plane        |
| ---------------------------- | ------------------ |
| Create a storage account     | Management plane   |
| Configure storage networking | Management plane   |
| Assign an Azure role         | Management plane   |
| Read a blob or file          | Storage data plane |
| Write a Parquet file         | Storage data plane |

This distinction matters for Azure RBAC.

Being permitted to configure a storage resource does not necessarily grant permission to read its stored data.

Similarly, a Databricks user may have permission to execute a query without having direct access to the underlying ADLS container.

## **3. Problem statement and architectural motivation**

### **3.1 Enterprise banking scenario**

Our bank has the following platform requirements.

&#x20;**Core banking**Private SQL Server environment

&#x20;**Data storage**ADLS with restricted access

&#x20;**Finance analysts**Access only approved reports

&#x20;**Ingestion service**Process CDC continuously

The bank must answer several questions:

- Where will computation run?
- Which identity will read the source?
- Which identity will write to the lake?
- Can financial information leave the approved network?
- Can developers see production data?
- Can the pipeline recover after compute failure?
- Can an unauthorized user access raw files?
- Which party is responsible for each infrastructure component?

A simple deployment that provides unrestricted networking and shared storage credentials may be easy to configure but difficult to govern.

### **3.2 Why separate control, computation and storage?**

Imagine a monolithic platform where all responsibilities share one host.

```plaintext
Single server
├── Authentication
├── Scheduling
├── Metadata
├── Query execution
└── Persistent storage
```

If query processing consumes all CPU and memory, administrative services may become unavailable.

If the server fails, multiple responsibilities fail together.

Separating these responsibilities creates opportunities for:

- Independent scaling.
- Better fault isolation.
- Independent software lifecycles.
- Resource specialization.
- Centralized administration.
- Durable shared data.

However, separation also introduces distributed dependencies:

- Networks.
- Remote service calls.
- Authentication protocols.
- Multi-component failure scenarios.
- More complex diagnostics.

Separation improves architectural flexibility; it does not eliminate distributed systems problems.

### **3.3 Worked calculation — independent compute scaling**

Suppose our bank processes a 600 GB workload every night.

Assume an idealized worker can scan 150 MB/s.

With eight workers:

\\[ 8\times150=1200\text{ MB/s} \\]

Assuming decimal storage units:

\\[ T=\frac{600{,}000}{1200} =500\text{ seconds} \\]

Approximately 8.33 minutes.

Doubling the worker count:

\\[ 16\times150=2400\text{ MB/s} \\]

\\[ T=\frac{600{,}000}{2400} =250\text{ seconds} \\]

Approximately 4.17 minutes.

The persisted dataset has not doubled in size.

Only compute capacity has changed.

This is a theoretical throughput model. Object storage throughput, network constraints, task distribution, query operators and data skew can prevent linear scaling.

### **3.4 The architectural security equation**

A successful governed storage operation requires several conditions to be satisfied together.

Conceptually:

\\[ \text{Access} = I\land W\land U\land C\land N\land S \\]

Where:

- \\(I\\): Valid identity.
- \\(W\\): Workspace and compute access.
- \\(U\\): Applicable Unity Catalog authorization.
- \\(C\\): Valid cloud storage credential.
- \\(N\\): Network reachability and policy.
- \\(S\\): Cloud storage authorization.

If any required condition fails, the operation can fail.

This is why granting one additional permission does not necessarily fix a Databricks access error.

## **4. Architecture and internal mechanisms**

### **4.1 Complete Azure Databricks reference architecture**

**Users and applications**

Browser · SQL client · API

**Microsoft Entra ID**

Authentication and identity

Databricks-managed control plane

Workspace services

Account administration

Job scheduling

Compute coordination

REST APIs

Governance services

Classic compute plane

Customer Azure subscription

Workspace VNet

Driver + workers

Spark / Photon

Serverless compute plane

Databricks-managed environment

Managed network

Managed execution resources

Spark / Photon

Customer data resources

**SQL Server**

**ADLS Gen2**

Unity Catalog governance · Authorized storage identities · Network policy

Conceptual architecture based on documented Azure Databricks deployment boundaries. Not a proprietary service topology or packet-level trace.

The key documented difference is that classic compute executes within the customer's Azure subscription, whereas serverless compute executes in a Databricks-managed environment. The control plane is managed by Azure Databricks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **4.2 Account architecture**

A Databricks account is the organizational administration boundary.

Its responsibilities include:

- Managing workspace assignments.
- Administering users and groups.
- Managing service identities.
- Coordinating Unity Catalog metastores.
- Managing applicable security configuration.
- Usage monitoring and billing.
- Account-level network configuration.

Conceptually:

```plaintext
Databricks account
├── Identity administration
├── Workspace administration
├── Metastore administration
├── Regional network configurations
└── Usage and policy administration
```

An organization may have multiple workspaces and multiple regional deployments.

A workspace's Azure subscription and its Databricks account membership must be understood separately.

### **4.3 Workspace architecture**

A workspace is a collaboration and workload execution environment.

It contains or exposes resources such as:

```plaintext
Workspace
├── Notebooks
├── Source-code files
├── SQL queries
├── Dashboards
├── Jobs
├── Pipelines
├── Compute configurations
└── Access-control configuration
```

A workspace is not where every analytical data row must physically reside.

For example, the workspace may contain a notebook:

```plaintext
/Workspace/Shared/banking/transactions_ingestion
```

That notebook may process a table whose physical files reside in ADLS:

```plaintext
abfss://lakehouse@bankstorage.dfs.core.windows.net/
```

The code asset and the data asset have different storage and security lifecycles.

### **4.4 Workspace versus metastore boundaries**

**Development workspace**

Developer workloads

**Production workspace**

Approved scheduled workloads

Regional Unity Catalog metastore

Governance, catalog metadata and access policy

Development catalog

Production catalog

Multiple workspaces can share a regional metastore.

This creates a powerful shared governance model, but it also means that separate workspaces are not automatically independent data-security boundaries.

For stronger isolation, consider:

- Catalog permissions.
- Catalog workspace bindings.
- External location and storage credential bindings.
- Independent storage identities.
- Separate network policy.
- Separate production service principals.

### **4.5 Internal control plane responsibilities**

Databricks does not publicly document every proprietary internal service implementation.

Nevertheless, we can model the control plane through the responsibilities it must provide.

| Logical service responsibility | Purpose                                 |
| ------------------------------ | --------------------------------------- |
| Authentication integration     | Establish user or application identity  |
| Workspace management           | Provide access to development assets    |
| Command coordination           | Dispatch execution requests             |
| Compute management             | Coordinate compute lifecycle            |
| Workflow scheduling            | Start and monitor jobs                  |
| Pipeline management            | Coordinate pipeline updates             |
| Metadata interfaces            | Resolve governed objects                |
| API services                   | Expose supported remote operations      |
| Observability                  | Surface workload status and diagnostics |

This table describes functional responsibilities, not a verified list of independently deployed microservices.

### **4.6 Control plane state versus compute state**

Consider a notebook that creates a DataFrame:

```python
transactions = spark.table(
    "workspace.banking_dev.transactions_m01_baseline"
)
```

There are several distinct categories of state.

| State                   | Example                   | Lifecycle                                |
| ----------------------- | ------------------------- | ---------------------------------------- |
| Workspace artifact      | Notebook source code      | Persists as a workspace asset            |
| Execution configuration | Compute settings          | Persists according to resource lifecycle |
| Session state           | Python variable           | Associated with current session          |
| Execution state         | Intermediate shuffle data | Usually temporary                        |
| Persistent table state  | Delta transaction data    | Durable storage                          |
| Job progress            | Job run metadata          | Platform-managed retention               |
| Streaming progress      | Checkpoint files          | Durable if correctly configured          |

If notebook compute is terminated, the notebook source and persisted table can remain.

The Python variables and transient intermediate execution state generally cannot be assumed to remain.

### **4.7 Classic compute provisioning internals**

Classic compute provisionally follows a lifecycle like this.

**Compute creation request**User, Jobs service or supported API

**Authorization and policy validation**Entitlements, compute policies, resource configuration

**Infrastructure allocation**Azure VM capacity and workspace networking

**Runtime initialization**Driver, workers, execution software and permitted libraries

**Control-plane connectivity**Establish required management communications

**Ready for execution**Accept notebook or job workloads

Conceptual provisioning sequence. Some steps execute concurrently, and proprietary implementation details are not public.

Several infrastructure problems can prevent a compute resource from reaching its ready state:

- Insufficient Azure vCPU quota.
- Unavailable VM capacity.
- Insufficient subnet IP addresses.
- Compute policy restrictions.
- Network configuration failures.
- Runtime initialization failures.
- Library installation failures.

These failures can occur before any business data transformation begins.

### **4.8 Driver and worker placement**

For a classic distributed Spark application:

```plaintext
Workspace virtual network
├── Driver node
│   ├── Application coordination
│   ├── Query planning
│   └── Task scheduling
│
├── Worker node 1
│   └── Executor processes
├── Worker node 2
│   └── Executor processes
└── Worker node 3
    └── Executor processes
```

A worker node is a machine or compute resource.

An executor is an execution process or corresponding logical execution unit.

They are not universally interchangeable terms.

Worker counts, executor configurations and task-concurrency behavior depend on the runtime and execution mode.

### **4.9 Compute lifecycle**

| Lifecycle phase | Meaning                                      |
| --------------- | -------------------------------------------- |
| Requested       | Compute creation initiated                   |
| Provisioning    | Infrastructure is allocated and initialized  |
| Ready           | Workloads can execute                        |
| Scaling         | Capacity changes                             |
| Terminating     | Execution resources are being released       |
| Terminated      | Compute is no longer available               |
| Failed          | Provisioning or execution could not continue |

These are conceptual lifecycle states. The exact UI, API state names and transitions depend on the compute resource type.

### **4.10 Autoscaling and instance pools**

A classic compute configuration might specify:

```plaintext
Minimum workers: 2
Maximum workers: 12
```

The platform can adjust worker capacity within the configured limits and supported scaling behavior.

However, think about all the dependencies required to add workers:

- Additional VM capacity.
- Available CPU quota.
- Available subnet addresses.
- Runtime initialization.
- Worker registration.
- Scheduling capacity.

An autoscaling configuration does not guarantee that the requested capacity can always be provisioned.

Instance pools can retain ready infrastructure to reduce compute startup delays, with associated infrastructure consumption. Compute policies help organizations control permitted configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **4.11 Serverless compute architecture**

Serverless compute changes the ownership and management of infrastructure.

Notebook, SQL query or scheduled job

Databricks control plane

Coordinates the execution request

Managed serverless compute plane

Execution environment

Managed capacity

Infrastructure allocation, execution and scaling abstracted from the user

**Authorized external resources**

Governed data storage, databases and supported services

With serverless:

- You do not select particular worker VM sizes in the same way as classic compute.
- Infrastructure allocation is abstracted.
- Low-level networking is managed differently.
- Runtime settings and diagnostics have feature-specific restrictions.
- Workloads still require identity, authorization and storage connectivity.

Serverless does not imply unlimited compute, zero startup delay or complete isolation from every possible platform outage.

### **4.12 Serverless isolation boundaries**

The public architecture describes managed network boundaries and security isolation between workspace workloads.

It does not expose all underlying implementation details.

Therefore, do not assume that:

- Every notebook receives its own physical machine.
- Every serverless query runs in one specific VM.
- Serverless compute uses exactly the same driver-worker topology as a visible classic cluster.
- Different workspaces automatically have completely independent platform failure domains.

Instead, rely on documented security guarantees, supported configurations and observable service behavior.

### **4.13 Platform storage architecture**

There are multiple categories of storage in Databricks.

**Workspace artifacts**Notebooks, Python files, YAML files and development assets

**Workspace system data**Platform-generated results, logs, revisions and execution metadata

**Managed table and volume storage**Governed user data with managed storage lifecycle

**External customer storage**ADLS, S3 or GCS resources integrated using approved credentials

**Ephemeral execution storage**Intermediate processing, caches, spill and temporary files

Classic workspaces have associated customer-cloud workspace storage. Serverless workspace deployments use a different default-storage arrangement. Both can integrate with separately governed external data storage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Be careful with the term *workspace storage*.

It does not refer only to your analytical tables.

### **4.14 Databricks File System — legacy DBFS versus modern storage**

Older Databricks tutorials frequently use:

```plaintext
dbfs:/FileStore/
dbfs:/mnt/
dbfs:/user/hive/warehouse/
```

The modern recommended design uses:

```plaintext
/Workspace/...
/Volumes/<catalog>/<schema>/<volume>/...
```

And governed tables:

```plaintext
catalog.schema.table
```

| Location                    | Appropriate purpose                      |
| --------------------------- | ---------------------------------------- |
| Workspace files             | Source code and development assets       |
| Unity Catalog volumes       | Governed files and landing data          |
| Managed tables              | Structured transactional datasets        |
| External locations          | Governed cloud storage integration       |
| Local compute filesystem    | Temporary execution files                |
| Legacy DBFS root and mounts | Existing legacy workloads and migrations |

DBFS root and mounts are deprecated patterns. They should not be the foundation of our new banking lakehouse. The underlying DBFS path scheme can still appear in supported modern file access; the deprecation does not mean all uses of `dbfs:/` are identical.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **5. Detailed technical explanation**

### **5.1 Azure resource hierarchy**

Consider the following proposed enterprise resource arrangement.

```plaintext
Microsoft Entra tenant
│
├── Azure subscription: banking-dev
│   ├── Resource group: rg-banking-dev-platform
│   │   ├── Azure Databricks workspace
│   │   ├── Access connector
│   │   └── Virtual network
│   │
│   └── Resource group: rg-banking-dev-data
│       └── ADLS storage account
│
└── Azure subscription: banking-prod
    ├── Resource group: rg-banking-prod-platform
    └── Resource group: rg-banking-prod-data
```

This is a proposed organizational structure, not a required arrangement for all Databricks deployments.

Azure Databricks classic workspaces also have managed infrastructure resources whose lifecycle is coordinated by the platform.

Do not manually modify or delete platform-managed resources without an explicitly supported operation.

### **5.2 Azure Virtual Network fundamentals**

An Azure Virtual Network (VNet) is a logically isolated cloud network.

It defines an IP address space and contains subnets.

Example:

```plaintext
VNet: 10.40.0.0/16

Host subnet:       10.40.1.0/24
Container subnet:  10.40.2.0/24
Endpoint subnet:   10.40.3.0/27
```

The VNet establishes network address boundaries. Subnets provide smaller groups of addresses to which network configuration can be applied.

Network isolation requires more than assigning private IP addresses.

Additional controls include:

- Routing.
- Network Security Groups.
- Private endpoints.
- Firewall policies.
- DNS.
- Peering.
- Approved outbound connectivity.

### **5.3 VNet injection**

VNet injection places classic Databricks compute resources in a customer-managed Azure VNet.

Instead of relying on the default workspace network arrangement, an enterprise can integrate the workspace into its approved network design.

Azure Databricks requires dedicated host and container subnets for a VNet-injected classic workspace. They cannot simply be shared with arbitrary unrelated resources.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Databricks control plane

Customer VNet — 10.40.0.0/16

Host subnet

10.40.1.0/24

Driver host

Worker host A

Worker host B

Container subnet

10.40.2.0/24

Driver container address

Worker A container address

Worker B container address

Separate private endpoint subnet

**Private data resources**

ADLS · Approved databases · Internal services

Logical example of VNet-injected classic compute with one host and one container address per node.

Historically, the host and container subnets are also called the public and private subnets.

Those historical names are potentially misleading.

With Secure Cluster Connectivity enabled, both can use private IP addressing.

### **5.4 Subnet delegation**

When configuring VNet injection, the required subnets are delegated to the relevant Azure Databricks service.

Delegation allows the managed service to perform supported network configuration for its resources.

A simplified representation:

```plaintext
Host subnet
    Delegation -> Microsoft.Databricks/workspaces

Container subnet
    Delegation -> Microsoft.Databricks/workspaces
```

Delegation is not equivalent to giving Databricks unrestricted control of every network resource in the Azure subscription.

It is scoped to the supported delegated service operation.

### **5.5 CIDR and IP-address capacity**

A CIDR prefix determines the number of IPv4 addresses in a subnet.

\\[ N=2^{32-p} \\]

Where \\(p\\) is the prefix length.

For a `/26`:

\\[ N=2^6=64 \\]

Azure reserves five addresses per subnet.

\\[ N\_{\text{available}}=64-5=59 \\]

Because a classic Databricks node requires an address from each of the two designated subnets, the simplified capacity is:

\\[ N\_{\text{nodes}}= \min(N\_{\text{host usable}},N\_{\text{container usable}}) \\]

Not their sum.

| Host subnet | Container subnet | Theoretical node-address capacity |
| ----------- | ---------------- | --------------------------------- |
| /26         | /26              | 59                                |
| /25         | /25              | 123                               |
| /24         | /24              | 251                               |
| /23         | /23              | 507                               |
| /26         | /24              | 59                                |

These are theoretical IP upper bounds before other allocations, deployment limits, concurrent transitions and operational headroom.

### **5.6 Interactive subnet sizing calculator**

### **Classic compute network-capacity planner**

Host subnet/24

Container subnet/24

Concurrent clusters

4

Workers per cluster

24

Operational IP reserve

20%

Theoretical node capacity

# **251**

Planned capacity after reserve

# **200**

Required nodes including drivers

# **100**

Remaining planned capacity

# **100**

Fits the simplified planning limit

Assumes one driver and the selected workers per cluster, one IP from each subnet per node, five reserved addresses per subnet and no other allocations. Not a guarantee of Azure capacity.

#### **Worked banking example**

Four concurrent clusters:

```plaintext
24 workers per cluster
1 driver per cluster
```

Required nodes:

\\[ 4\times(24+1)=100 \\]

Two `/25` subnets provide theoretical capacity for 123 nodes.

At 20% operational reserve:

\\[ \lfloor123\times0.8\rfloor=98 \\]

The four clusters do not fit the selected planning margin.

Two `/24` subnets:

\\[ \lfloor251\times0.8\rfloor=200 \\]

This provides substantially more operational headroom.

The reserve percentage is a design assumption for this exercise, not a Databricks requirement.

### **5.7 Network Security Groups**

A Network Security Group (NSG) applies network traffic rules to associated Azure resources or subnets.

Rules can constrain traffic by properties such as:

- Source.
- Destination.
- Protocol.
- Port.
- Direction.
- Priority.

Consider the following conceptual policy.

| Traffic                                 | Policy                                    |
| --------------------------------------- | ----------------------------------------- |
| Required intra-cluster communication    | Allow documented required paths           |
| Required control-plane connectivity     | Allow documented service paths            |
| Approved storage access                 | Allow                                     |
| Approved SQL Server endpoint            | Allow where necessary                     |
| Arbitrary external services             | Restrict according to organization policy |
| Unsolicited Internet ingress to compute | Deny                                      |

Do not implement this table as an exact NSG ruleset.

Databricks has deployment-specific required rules and service dependencies. Incorrectly removing required platform traffic can prevent compute provisioning or execution.

### **5.8 User-defined routes**

Azure user-defined routes (UDRs) influence how traffic leaves a subnet.

For example:

```plaintext
Databricks subnet
       |
       v
Route table
       |
       v
Approved firewall / network gateway
       |
       v
Destination network or service
```

A centralized enterprise firewall can inspect or control allowed flows.

But forced routing introduces additional dependencies:

- Firewall availability.
- Routing correctness.
- DNS availability.
- Required service endpoints.
- Capacity of the network appliance.

A faulty route table can cause an entire workspace to lose access to compute-management services or storage.

### **5.9 NAT and outbound connectivity**

A Network Address Translation gateway can provide predictable outbound public IP connectivity for supported traffic.

Consider:

```plaintext
Worker private IP: 10.40.1.12
            |
            v
NAT gateway
            |
            v
Approved destination
```

NAT provides address translation. It is not a substitute for an application-aware firewall or egress authorization policy.

An enterprise may instead use another approved explicit outbound design.

Current Azure Databricks VNet documentation highlights the need to plan explicit outbound connectivity for newly created VNets under the post-March 2026 Azure networking behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.10 Secure Cluster Connectivity**

Secure Cluster Connectivity, also called SCC or no-public-IP connectivity for classic compute, changes how clusters communicate with the control plane.

Without relying on unsolicited inbound connections to a public worker address, the classic compute resource establishes its required management connection outward.

Control plane SCC relay

Cluster-initiated HTTPS connection

Classic compute cluster

Driver

Workers

Private node IP addresses

Management communication uses the established relay connection; no public node IP is required.

Microsoft documents that the classic cluster initiates its SCC relay connection over HTTPS port 443, enabling management operations through that established channel.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Important distinctions:

- SCC applies to classic compute.
- Serverless uses a different managed networking model.
- SCC is not the same as Azure Private Link.
- SCC does not automatically make the workspace UI private.
- SCC does not automatically authorize ADLS access.
- SCC does not eliminate required outbound network dependencies.

### **5.11 Secure Cluster Connectivity versus Private Link**

| Capability                                         | SCC                 | Private Link                        |
| -------------------------------------------------- | ------------------- | ----------------------------------- |
| Avoid public IP addresses on classic compute nodes | Yes                 | Not its primary purpose             |
| Classic compute management connection              | Relay-based         | Can provide a private endpoint path |
| Private workspace UI ingress                       | No, not by itself   | Supported front-end configuration   |
| Private storage access                             | No, not by itself   | Supported storage private endpoints |
| Serverless outbound private connectivity           | Different mechanism | Supported through NCC configuration |

These capabilities solve different networking problems and can be combined in an enterprise design.

### **5.12 Azure Private Link concepts**

Private Link provides private connectivity to a supported service.

A private endpoint is a network interface associated with a particular service resource or subresource.

Conceptually:

```plaintext
Client
  |
  v
Private IP address in VNet
  |
  v
Private Link
  |
  v
Supported cloud service
```

The supported service is accessed using a private network path, while its actual service implementation remains managed by the cloud provider.

For Azure Databricks, three major private connectivity directions must be analyzed separately.

Corporate user or application

Front-end / inbound

Databricks control plane

Back-end / classic compute connectivity

Classic compute

Serverless compute

Storage endpoint

NCC private endpoint

Customer Azure resources

The arrows represent separate logical connectivity relationships. They are not one shared private connection.

### **5.13 Front-end Private Link**

Front-end Private Link addresses access from users or applications to the Databricks workspace services.

Examples:

- Corporate network to Databricks UI.
- Internal application to Workspace REST API.
- Approved private SQL client connectivity where supported.

The private workspace endpoint commonly targets the applicable Databricks UI/API subresource.

Browser-based authentication can require an additional browser authentication endpoint, depending on the deployment design.

This is important because:

```plaintext
Private workspace URL connectivity
```

and:

```plaintext
Successful browser authentication flow
```

are related but not necessarily identical requirements.

### **5.14 Back-end Private Link**

Back-end connectivity addresses communications between classic compute and the control plane.

A private endpoint configuration can provide the required private network access for supported control-plane communication paths.

This can be combined with VNet injection and SCC.

Creating only a front-end private endpoint does not automatically configure back-end connectivity.

### **5.15 Serverless outbound Private Link**

Serverless compute does not run in the same customer-managed VNet as classic compute.

Therefore, customer-created classic compute subnets cannot simply be reused as the serverless execution network.

Azure Databricks uses a managed mechanism called a **Network Connectivity Configuration**, or NCC, for serverless private endpoint configuration.

Microsoft documents these Private Link directions as independently configurable or combinable.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.16 Network Connectivity Configuration**

An NCC is a regional, account-level connectivity configuration that can be associated with workspaces.

Conceptual setup:

```plaintext
Databricks account
    |
    +--> Regional NCC
            |
            +--> Associated workspace
            |
            +--> Private endpoint rule
                    |
                    v
              Azure resource
```

Account-level NCC

Associated with approved regional workspaces

Serverless compute networking

**Private endpoint request**

Azure resource owner approves the supported connection.

**ADLS Gen2**

A documented enterprise setup requires appropriate account administration, eligible regions and plan support. The endpoint request must be approved by the target resource owner.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



NCCs can be shared by several workspaces. That is convenient, but shared connectivity is a deliberate security decision.

For separate business units requiring strong isolation, separate NCCs may be appropriate.

### **5.17 Private endpoints versus service endpoints**

| Characteristic                              | Service endpoint                          | Private endpoint                          |
| ------------------------------------------- | ----------------------------------------- | ----------------------------------------- |
| Destination service endpoint                | Service's normal endpoint                 | Private IP associated with the service    |
| Network authorization                       | Supported virtual network/service rules   | Approved private connectivity             |
| DNS requirements                            | Generally conventional service resolution | Private DNS configuration often necessary |
| Cloud resource authorization still required | Yes                                       | Yes                                       |
| Direct replacement for every network design | No                                        | No                                        |

A private endpoint does not automatically disable a storage account's public endpoint. Public access restrictions are configured separately.

Current Azure serverless documentation also describes supported storage firewall and network security perimeter mechanisms when private endpoints are not used. These rules have evolved; older tutorials that allowlist serverless subnet IDs should not be assumed current.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.18 Private DNS resolution**

A private endpoint is ineffective if the client continues resolving the service hostname to an unintended public endpoint.

Typical Azure Storage private DNS zones include:

```plaintext
privatelink.dfs.core.windows.net
privatelink.blob.core.windows.net
```

Consider a hypothetical storage account:

```plaintext
bankstorage.dfs.core.windows.net
```

For an appropriately configured private client network, the DNS resolution uses the associated private endpoint information.

**Databricks compute**

Requests standard ADLS hostname

DNS resolution

bankstorage.dfs.core.windows.net

Expected private path

Example: 10.40.3.10

Incorrect path for this design

Unintended public endpoint

Example IP is illustrative, not a real bank or service address. Expected resolution must be verified from the relevant client network.

Microsoft recommends using the appropriate private DNS zones and accounting for custom or on-premises DNS environments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Do not hardcode the private endpoint IP address in production Spark configuration. Use the approved service hostname and DNS design.

### **5.19 ADLS DFS and Blob endpoints**

ADLS Gen2 involves more than one storage service endpoint.

| Endpoint                | Common responsibility                           |
| ----------------------- | ----------------------------------------------- |
| `dfs.core.windows.net`  | Hierarchical namespace and data lake operations |
| `blob.core.windows.net` | Blob storage operations                         |

Some operations can involve both service subresources.

A deployment that configures only one required private endpoint may succeed for simple reads but fail for particular directory, ACL or storage operations.

For ADLS workloads using both paths, Microsoft recommends configuring the appropriate `dfs` and `blob` private endpoints.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.20 Microsoft Entra ID fundamentals**

Microsoft Entra ID is Microsoft's cloud identity and access management service.

It provides identity constructs including:

- Users.
- Groups.
- Applications.
- Service principals.
- Managed identities.

For our architecture, we must separate human identity from workload identity.

**Human identity**

Data engineer or analyst

**Workload identity**

Scheduled job or ingestion application

Identity provider and authentication

Authorized Databricks operations

Production pipelines should not unnecessarily depend on the continued employment, password or interactive login session of an individual engineer.

### **5.21 Authentication versus authorization**

Authentication answers:

> Who are you?

Authorization answers:

> What are you allowed to do?

A correctly authenticated user might still be denied access to a production table.

A correctly authenticated service principal might still be unable to write an ADLS object.

| Layer          | Authentication / identity      | Authorization                                  |
| -------------- | ------------------------------ | ---------------------------------------------- |
| Databricks API | OAuth or supported credentials | Account/workspace and resource permissions     |
| Job execution  | Configured execution identity  | Job and workload permissions                   |
| Unity Catalog  | Effective workload identity    | Catalog, schema, object and policy permissions |
| Azure Storage  | Supported cloud authentication | Azure data-plane RBAC/ABAC/ACL evaluation      |
| Network        | Network/source context         | Firewall, endpoint and routing policies        |

Network reachability does not identify the user or establish their data permissions.

### **5.22 Service principals**

A service principal represents an application or automated workload identity.

For example:

```plaintext
sp-banking-ingestion-prod
sp-banking-transform-prod
sp-banking-deployment
```

These are illustrative identities.

They might have different privileges.

| Identity                 | Responsibility                        |
| ------------------------ | ------------------------------------- |
| Ingestion principal      | Read approved source and write Bronze |
| Transformation principal | Read Bronze and maintain Silver       |
| Reporting principal      | Read Silver and publish approved Gold |
| Deployment principal     | Deploy reviewed workflow definitions  |

Different principals reduce unnecessary privilege sharing.

Databricks supports OAuth machine-to-machine authentication for unattended processes. Microsoft Entra-managed service principals are also supported through appropriate authentication flows.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.23 OAuth token flow**

A conceptual machine-to-machine authentication flow:

```plaintext
Application
    |
    | Authenticate using approved configuration
    v
Authorization service
    |
    | Issues access token
    v
Application
    |
    | Authorized API request
    v
Databricks API
```

Important token characteristics can include:

- Issuer.
- Subject.
- Audience.
- Expiration.
- Granted scopes or applicable permissions.

The exact token format and claims depend on the identity provider and authentication flow.

A token intended for Azure Resource Manager is not automatically a token for Azure Storage or Databricks.

Using the wrong token audience can result in authorization or authentication errors, even though the service principal itself is valid.

### **5.24 Managed identities**

Azure managed identities allow supported Azure resources to authenticate without requiring application developers to manage long-lived client secrets for those identities.

There are two principal types.

| Type            | Lifecycle                                     |
| --------------- | --------------------------------------------- |
| System-assigned | Associated with an Azure resource's lifecycle |
| User-assigned   | Independently managed Azure identity resource |

For example:

```plaintext
Azure Databricks access connector
        |
        v
Managed identity
        |
        v
Authorized access to ADLS
```

Managed identities reduce secret-management overhead, but do not eliminate the need for authorization, lifecycle management or network controls.

### **5.25 Azure Databricks access connector**

An access connector is an Azure resource used to integrate managed identities with Azure Databricks.

The connector is not:

- A Spark executor.
- A database connection pool.
- A network proxy for all file traffic.
- The same as a private endpoint.
- A replacement for Azure RBAC.

Its principal purpose in this architecture is identity integration.

The managed identity attached to it receives approved storage access.

### **5.26 Distinguishing three workload identities**

This is especially important for automated banking pipelines.

**1. Caller or trigger identity**

Who created, edited or started the job?

Example: Data engineer or deployment service.

**2. Job execution identity**

Whose privileges govern execution?

Example: Production transformation service principal.

**3. Storage-access identity**

Which cloud credential authorizes underlying storage operations?

Example: Managed identity associated with a Unity Catalog storage credential.

These identities may be different.

For production Lakeflow Jobs, a dedicated Run as service principal is generally preferable to relying on the personal account of the job creator. Individual task types and SQL asset sharing modes still require verification.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **5.27 ADLS Gen2 storage architecture**

Recall Lesson 04.

ADLS Gen2 is Azure Blob Storage with data lake capabilities including a hierarchical namespace.

The following path represents a hypothetical bank storage location:

```plaintext
abfss://lakehouse@bankstorage.dfs.core.windows.net/bronze/
```

Breakdown:

| Component              | Meaning                              |
| ---------------------- | ------------------------------------ |
| `abfss://`             | Secure Azure Blob File System scheme |
| `lakehouse`            | Storage container                    |
| `bankstorage`          | Storage account                      |
| `dfs.core.windows.net` | ADLS service endpoint                |
| `bronze/`              | Logical path                         |

The storage account is a cloud resource. The Delta table is a logical transactional object represented by physical data and metadata files.

### **5.28 Azure RBAC versus ADLS ACLs**

Azure Data Lake Storage supports identity-based authorization involving mechanisms such as Azure RBAC, ABAC and hierarchical namespace ACLs.

| Mechanism        | Role                                                                            |
| ---------------- | ------------------------------------------------------------------------------- |
| Azure RBAC       | Grants approved resource or data permissions at an applicable scope             |
| Azure ABAC       | Applies supported conditions to role assignments                                |
| ADLS ACL         | Directory/file-level access control                                             |
| Shared Key / SAS | Alternative supported storage access mechanisms with distinct security behavior |
| Unity Catalog    | Controls governed access within Databricks                                      |

An important nuance:

Azure RBAC and ADLS ACLs should not be modeled as two mandatory independent allow checks for every request.

An applicable Azure data role can grant access without a subsequent ACL grant; ACL evaluation is relevant when access has not already been granted through the applicable role-based mechanism.

Shared Key and some SAS authorization mechanisms also have different evaluation behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



This is one reason broad storage roles can undermine an intended fine-grained directory ACL design.

### **5.29 Azure roles relevant to storage**

| Role                          | Typical purpose                                                    |
| ----------------------------- | ------------------------------------------------------------------ |
| Reader                        | View applicable Azure resource configuration                       |
| Contributor                   | Manage applicable Azure resources; not inherently a blob data role |
| Storage Blob Data Reader      | Read authorized blob data                                          |
| Storage Blob Data Contributor | Read, write and delete authorized blob data                        |
| Storage Blob Data Owner       | Broad data and ACL management capabilities                         |

Grant the appropriate role at the narrowest practical supported scope.

Resource administrators may have other ways to manage access, so the distinction between management and data roles should not be interpreted as a complete security isolation guarantee.

### **5.30 Unity Catalog storage credentials**

A storage credential is a securable Unity Catalog object representing a cloud authentication mechanism.

On Azure, it can reference an appropriate managed identity through an access connector.

```plaintext
Storage credential: sc_banking_prod_lake
           |
           v
Access connector resource
           |
           v
Azure managed identity
           |
           v
Authorized storage access
```

The storage credential is not the physical storage path.

That is the responsibility of the external location.

### **5.31 Unity Catalog external locations**

An external location associates:

1. A cloud storage URL.
2. A storage credential.

Illustrative example:

```plaintext
External location:
    el_banking_prod_bronze

URL:
    abfss://bronze@bankstorage.dfs.core.windows.net/

Storage credential:
    sc_banking_prod_bronze
```

The location is a securable object.

Permissions on it govern supported path access and the ability to create eligible external data objects.

### **5.32 Complete governed storage access relationship**

**Effective Databricks workload identity**

User or production service principal

Unity Catalog

Governed table or volume

External location / managed storage configuration

Storage credential

**Azure Databricks access connector**

References the relevant managed identity

Azure managed identity

Azure storage data authorization

**ADLS Gen2**

Permitted container or data path

Logical trust and authorization chain. The access connector is not a network hop through which all Parquet bytes pass.

Once authorization is established, supported compute accesses the underlying storage through the configured data path. An external location associates the path with a credential, while the managed identity provides Azure storage authorization.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



### **5.33 Credential vending concept**

The platform must enable authorized compute to access underlying data without exposing long-term storage credentials to every user.

Conceptually, the process involves:

- Resolving the effective principal.
- Evaluating applicable data privileges.
- Resolving the storage configuration.
- Obtaining or supplying appropriate scoped storage authorization.
- Executing permitted operations.

The exact credential generation, caching and request sequence vary by cloud, workload and supported API.

Do not assume that every SQL query directly performs a new Azure token exchange or that every worker receives identical reusable credentials.

### **5.34 Storage authorization is not network authorization**

Consider this configuration:

```plaintext
Managed identity:
    Has permission to read ADLS

Storage firewall:
    Rejects the compute network
```

Result: storage access may still fail.

Now the reverse:

```plaintext
Storage private endpoint:
    Reachable

Managed identity:
    Has no data access
```

Result: storage access may still fail.

Both connectivity and applicable authorization must succeed.

### **5.35 Interactive authorization model**

### **Layered storage-access model**

Toggle an independent required condition to see the conceptual outcome.

Valid workload identity

Pass

Workspace and compute permission

Pass

Unity Catalog authorization

Pass

Valid storage credential

Pass

Approved network path

Pass

Cloud storage authorization

Pass

## **Request may proceed**

Educational Boolean model. Actual authorization considers inherited privileges, alternative role/ACL rules, service-specific behavior, token scope and resource configuration.

### **5.36 Unity Catalog privileges at different layers**

These permissions control different operations.

| Privilege                   | Typical responsibility                                  |
| --------------------------- | ------------------------------------------------------- |
| `USE CATALOG`               | Access the catalog namespace                            |
| `USE SCHEMA`                | Access the schema namespace                             |
| `SELECT`                    | Read a governed table or view                           |
| `MODIFY`                    | Perform supported table changes                         |
| `CREATE TABLE`              | Create tables in an authorized schema                   |
| `READ VOLUME`               | Read files in a governed volume                         |
| `WRITE VOLUME`              | Modify files in a governed volume                       |
| `CREATE STORAGE CREDENTIAL` | Create storage credentials at the applicable scope      |
| `CREATE EXTERNAL LOCATION`  | Create external locations with the required privileges  |
| `READ FILES`                | Direct file reads under an authorized external location |

A finance analyst with table-level `SELECT` should not automatically be granted `READ FILES` on the parent storage location.

Doing so could unnecessarily expand their access beyond the governed table abstraction.

### **5.37 Managed storage versus external storage**

| Characteristic         | Managed storage                                      | External storage                              |
| ---------------------- | ---------------------------------------------------- | --------------------------------------------- |
| Data lifecycle         | Managed by the applicable catalog/platform mechanism | Customer responsible                          |
| Object privileges      | Unity Catalog                                        | Unity Catalog                                 |
| Physical layout        | Platform-managed                                     | Defined by customer                           |
| Direct external access | Avoid bypassing managed governance                   | Controlled according to architecture          |
| Typical banking use    | Curated Silver and Gold assets                       | Existing source landing zones and shared data |

A customer-managed ADLS storage account can still contain Unity Catalog managed table storage.

Managed table and managed cloud infrastructure are not interchangeable concepts.

### **5.38 Delta Lake storage and transaction internals**

A persisted Delta table contains transactional metadata and underlying data files.

```plaintext
Transaction table
├── _delta_log/
│   ├── Transaction commits
│   └── Checkpoint metadata
├── Active Parquet files
└── Older files retained under applicable policies
```

Consider a simultaneous workload:

```plaintext
Job A reads version 10.

Job B writes updated data
and commits version 11.
```

The reader can operate against the applicable consistent snapshot while a successful writer advances the table version.

This is separate from the storage account's physical replication and durability.

Delta transactional correctness does not replace:

- Object storage durability.
- Backup policies.
- Retention configuration.
- Cross-region disaster recovery.
- Source-data reconciliation.

We will investigate optimistic concurrency, snapshot isolation and file commit behavior more deeply in Phase 05.

## **6. Implementation — inspecting Databricks architecture**

We will use two implementation environments.

| Environment                 | What we can implement                                                                                   |
| --------------------------- | ------------------------------------------------------------------------------------------------------- |
| Databricks Free Edition     | Notebook execution, catalog metadata, managed volume access, Delta tables and query diagnostics         |
| Enterprise Azure Databricks | VNet injection, private endpoints, managed identities, Azure resource inspection and external locations |

No paid cloud infrastructure is required for the Free Edition portion.

The enterprise examples below are deployment instructions for an authorized test environment, not resources that I have deployed.

### **6.1 Inspect the current execution context**

In a Databricks SQL notebook, execute:

```sql
SELECT
    current_user() AS execution_identity,
    current_catalog() AS active_catalog,
    current_schema() AS active_schema;
```

This establishes three important pieces of observable context.

| Value               | What it establishes                           |
| ------------------- | --------------------------------------------- |
| `current_user()`    | Effective identity exposed to the SQL session |
| `current_catalog()` | Current catalog resolution context            |
| `current_schema()`  | Current schema resolution context             |

It does not establish:

- Which physical machine executes the request.
- The Azure managed identity used for underlying storage.
- The precise network route.
- The internal credential-vending implementation.

### **6.2 Inspect the governed object hierarchy**

```sql
SHOW CATALOGS;
```

Replace `workspace` below with your actual writable catalog.

```sql
SHOW SCHEMAS IN workspace;
```

```sql
SHOW TABLES IN workspace.banking_dev;
```

```sql
SHOW VOLUMES IN workspace.banking_dev;
```

Conceptually, the request allows you to explore the governed object hierarchy:

```plaintext
Session identity
      |
      v
Unity Catalog namespace
      |
      +--> Catalog
      +--> Schema
      +--> Table
      +--> Volume
```

The returned objects reflect the applicable visibility and access rules.

### **6.3 Inspect the execution environment through PySpark**

```python
print("Spark version:", spark.version)

spark.sql("""
    SELECT
        current_user() AS execution_identity,
        current_catalog() AS active_catalog,
        current_schema() AS active_schema
""").show(truncate=False)
```

In classic Spark environments, you may encounter examples such as:

```python
spark.sparkContext.applicationId
```

However, direct SparkContext and RDD access can be restricted or unavailable in serverless and other managed access modes.

For our learning path, use supported DataFrame and SQL APIs rather than depending on low-level driver access.

### **6.4 Inspect the M01 governed file**

If you completed the Lesson 07 upload, your original golden fixture should be accessible through:

```plaintext
/Volumes/<actual_catalog>/banking_dev/landing/transactions.jsonl
```

Example:

```python
catalog = "workspace"

landing_path = (
    f"/Volumes/{catalog}/banking_dev/landing"
)

display(dbutils.fs.ls(landing_path))
```

Then read only the intended synthetic source file:

```python
source_path = (
    f"{landing_path}/transactions.jsonl"
)

raw = spark.read.json(source_path)

print("Source record count:", raw.count())

assert raw.count() == 100
```

Schema inference is acceptable for this limited inspection exercise. Our actual validation implementation from Lesson 07 uses an explicit schema and controlled decimal conversion.

### **6.5 Inspect the Delta table storage metadata**

Reuse the table created in Lesson 07:

```sql
DESCRIBE DETAIL
workspace.banking_dev.transactions_m01_baseline;
```

Potential metadata includes:

- Table format.
- Table identifier.
- Table name.
- Data location.
- File count.
- Size in bytes.
- Partition columns.
- Table properties.
- Supported protocol or feature information.

Actual columns depend on environment and table features.

Then run:

```sql
DESCRIBE HISTORY
workspace.banking_dev.transactions_m01_baseline;
```

The result demonstrates the distinction between logical table history and current computation.

For example:

```plaintext
Delta table location
    Durable table state

DESCRIBE HISTORY
    Recorded transaction operations

Notebook compute
    Executes the history query
```

These are three different responsibilities.

### **6.6 Perform M01 reconciliation through governed compute**

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_movement
FROM workspace.banking_dev.transactions_m01_baseline
WHERE status = 'POSTED'
GROUP BY
    business_date,
    currency
ORDER BY
    business_date,
    currency;
```

Expected result:

| Business date | Currency | Count | Net movement |
| ------------- | -------- | ----- | ------------ |
| 2026-12-25    | SGD      | 25    | 115.0000     |
| 2026-12-25    | USD      | 25    | -140.0000    |
| 2026-12-26    | SGD      | 25    | 365.0000     |
| 2026-12-26    | USD      | 25    | -390.0000    |

These controls were previously established by our M01 local pipeline. The new cloud execution is an exercise for your workspace.

### **6.7 Trace the execution plan**

```python
from pyspark.sql import functions as F

target = (
    f"{catalog}.banking_dev."
    "transactions_m01_baseline"
)

result = (
    spark.table(target)
    .filter(F.col("status") == "POSTED")
    .groupBy("currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_movement")
    )
)

result.explain("formatted")

display(result)
```

Illustrative execution plan:

```plaintext
Adaptive execution plan
  |
Final HashAggregate
  |
Exchange
  |
Partial HashAggregate
  |
Filter
  |
Delta / Parquet Scan
```

When inspecting your actual plan, separate:

- **Query planning evidence:** operators chosen for execution.
- **Storage evidence:** table metadata and files.
- **Performance evidence:** measured scan, shuffle and execution metrics.
- **Identity evidence:** session principal and applicable grants.

A physical plan does not expose the complete cloud network path.

### **6.8 Enterprise implementation — create the storage identity**

The following steps require an authorized Azure environment.

#### **Step 1: Create an Azure Databricks access connector**

In the Azure portal:

1. Select **Create a resource**.
2. Find **Access Connector for Azure Databricks**.
3. Select the approved subscription and resource group.
4. Enable an appropriate managed identity.
5. Complete the deployment.
6. Record the connector resource ID and managed identity principal ID.

Conceptual resource ID:

```plaintext
/subscriptions/<subscription-id>
/resourceGroups/rg-banking-dev-platform
/providers/Microsoft.Databricks
/accessConnectors/ac-banking-dev-storage
```

The resource ID identifies the Azure connector resource.

The principal ID identifies the managed identity used in Azure authorization.

Do not confuse them.

#### **Step 2: Assign storage permissions**

Grant the managed identity the necessary storage data role on the approved storage scope.

For example:

```plaintext
Target:
    Development Bronze container

Role:
    Storage Blob Data Contributor

Principal:
    Approved access connector managed identity
```

For a read-only reference dataset, a narrower read role may be sufficient.

Where appropriate, Microsoft documents more narrowly scoped delegated-storage role configurations rather than unnecessarily granting access to the entire account.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



#### **Step 3: Configure storage connectivity**

Choose the architecture appropriate to your execution environment.

```plaintext
Classic compute:
    Customer VNet
        -> Approved storage networking
        -> ADLS

Serverless compute:
    Managed networking / NCC
        -> Approved connectivity
        -> ADLS
```

Validate network reachability before restricting existing access paths in a test environment.

### **6.9 Create the Unity Catalog storage credential**

Within an authorized Unity Catalog-enabled workspace:

1. Open Catalog Explorer.
2. Locate storage credential creation.
3. Choose Azure Managed Identity.
4. Provide the Azure access connector resource ID.
5. Provide the user-assigned identity resource ID if required for that configuration.
6. Create the credential.
7. Apply appropriate workspace bindings and privileges.

Suggested development credential name:

```plaintext
sc_banking_dev_bronze
```

The connection must reference an actual authorized Azure identity. Creating a string with that name is not sufficient to establish storage access.

### **6.10 Create the external location**

Once the storage credential and ADLS path exist:

```sql
CREATE EXTERNAL LOCATION IF NOT EXISTS
    el_banking_dev_bronze
URL
    'abfss://bronze@YOUR_STORAGE_ACCOUNT.dfs.core.windows.net/'
WITH (
    STORAGE CREDENTIAL sc_banking_dev_bronze
)
COMMENT 'Approved development banking landing location';
```

This is the documented external-location SQL structure. Creating the object requires applicable metastore and storage credential privileges.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The SQL example uses a placeholder storage account and will not execute successfully until replaced with the real approved resource.

Inspect the resulting object:

```sql
DESCRIBE EXTERNAL LOCATION
    el_banking_dev_bronze;
```

And inspect its applicable grants:

```sql
SHOW GRANTS
ON EXTERNAL LOCATION el_banking_dev_bronze;
```

### **6.11 Create an external volume**

```sql
CREATE EXTERNAL VOLUME IF NOT EXISTS
    bank_dev.banking_dev.source_landing
LOCATION
    'abfss://bronze@YOUR_STORAGE_ACCOUNT.dfs.core.windows.net/m01/';
```

This volume references an approved directory under the external location.

In addition to the necessary catalog and schema privileges, external volume creation requires the applicable external-location privilege.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Its governed volume path:

```plaintext
/Volumes/bank_dev/banking_dev/source_landing/
```

A user can access that path through the volume's applicable permissions without receiving unrestricted direct access to the entire cloud container.

### **6.12 Test governed read access**

Using an authorized notebook:

```python
path = (
    "/Volumes/bank_dev/banking_dev/"
    "source_landing/transactions.jsonl"
)

transactions = spark.read.json(path)

assert transactions.count() == 100
```

This requires the M01 file to have been uploaded to the approved directory beforehand.

A successful read is evidence that the effective access path worked for that request.

It does not prove that:

- Every other workspace is blocked.
- Every unauthorized identity is blocked.
- All cloud traffic is private.
- Every possible ADLS operation is allowed.
- All required audit logs are correctly retained.

Those are separate validation responsibilities.

### **6.13 Inspect Azure resources using read-only commands**

For an authorized cloud engineer with the Azure CLI installed:

```bash
az account show
```

Inspect the approved workspace resource:

```bash
az resource show \
  --ids "$WORKSPACE_RESOURCE_ID"
```

Inspect the designated workspace subnet:

```bash
az network vnet subnet show \
  --resource-group "$NETWORK_RG" \
  --vnet-name "$VNET_NAME" \
  --name "$HOST_SUBNET"
```

Inspect an approved private endpoint:

```bash
az network private-endpoint show \
  --resource-group "$NETWORK_RG" \
  --name "$PRIVATE_ENDPOINT_NAME"
```

Inspect Azure role assignments for the intended managed identity and storage scope:

```bash
az role assignment list \
  --assignee "$MANAGED_IDENTITY_PRINCIPAL_ID" \
  --scope "$STORAGE_SCOPE" \
  --include-inherited
```

These commands read configuration; they do not create or grant resources.

They require your own authorized Azure CLI session and environment-specific variable values.

When sharing their output, redact customer-specific resource IDs, identities and internal network details where appropriate.

## **7. Internal diagrams and execution flows**

### **7.1 End-to-end notebook request**

Consider:

```python
spark.table(
    "workspace.banking_dev.transactions_m01_baseline"
).groupBy(
    "currency"
).sum(
    "signed_amount"
).show()
```

The logical request path is:

1

Authenticate user

Establish accepted platform session

2

Workspace request

Submit notebook operation through platform services

3

Execution context

Resolve authorized notebook compute and effective identity

4

Resolve table

Identify governed catalog, schema and table

5

Authorize access

Evaluate applicable table and storage access

6

Construct Delta snapshot

Resolve participating committed data files

7

Read underlying data

Use permitted storage authentication and connectivity

8

Execute operators

Scan, filter, exchange and aggregate

9

Return result

Deliver bounded aggregate output

Logical sequence only. Metadata, planning and authorization operations may overlap or be cached.

### **7.2 Request sequence diagram**

Authorized storageGovernance interfaceCompute engineWorkspace servicesUserAuthorized storageGovernance interfaceCompute engineWorkspace servicesUser#chatgpt-mermaid-\_r_4de\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4de\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4de\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4de\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4de\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4de\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4de\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4de\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4de\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4de\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4de\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4de\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4de\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4de\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4de\_ p{margin:0;}#chatgpt-mermaid-\_r_4de\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_4de\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4de\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4de\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4de\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4de\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4de\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4de\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4de\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4de\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4de\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4de\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_4de\_ .labelText,#chatgpt-mermaid-\_r_4de\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4de\_ .loopText,#chatgpt-mermaid-\_r_4de\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4de\_ .sectionTitle,#chatgpt-mermaid-\_r_4de\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4de\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_4de\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4de\_ .noteText,#chatgpt-mermaid-\_r_4de\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4de\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4de\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4de\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4de\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4de\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4de\_ .actor-man circle,#chatgpt-mermaid-\_r_4de\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_4de\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4de\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4de\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4de\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4de\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4de\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4de\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4de\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Execute scan and aggregationSubmit queryCoordinate executionResolve governed data accessAuthorized contextRead applicable table metadataSnapshot informationRead selected data filesDataQuery resultDisplay result

This is an educational sequence diagram.

It does not imply that each participant is one physical service or that every query follows exactly this number of calls.

### **7.3 Separating control traffic from data traffic**

User / application

Commands, status and results

Control plane

Workload coordination

Compute plane

Bulk data reads and writes

Cloud storage

Bulk analytical data generally travels between authorized compute and storage. Commands, metadata, results and other system information can use platform-managed paths.

The important performance implication is that a multi-terabyte scan should not require sending every scanned row through the user's browser.

The browser can receive a small aggregate result.

### **7.4 Worked calculation — data reduction across the layers**

Suppose a query scans 500 GB of transaction files.

There are 100 million input records.

The final query returns 10 currency groups.

Assume each result row is approximately 100 bytes:

\\[ 10\times100=1{,}000\text{ bytes} \\]

The result payload is approximately 1 KB, excluding transport and metadata overhead.

Storage to compute

# **500 GB**

Illustrative input scan

Distributed scan and aggregation

Final result

# **≈ 1 KB**

10 aggregate rows

Reduction from scanned bytes to modeled raw result payload:

\\[ \frac{500\times10^9}{1{,}000} =500{,}000{,}000 \\]

This does not mean the execution uses only 1 KB of network traffic. The compute layer may still read substantial storage data and exchange intermediate results among workers.

### **7.5 Compute-to-storage flow**

A simplified physical Delta read might involve:

```plaintext
1. Resolve table metadata.
2. Determine applicable Delta snapshot.
3. Identify active files.
4. Apply metadata-based file pruning.
5. Read required Parquet column chunks.
6. Decode and filter selected data.
7. Aggregate or shuffle records.
8. Return or persist results.
```

Each stage has different potential bottlenecks.

| Stage                 | Common bottleneck                               |
| --------------------- | ----------------------------------------------- |
| Metadata resolution   | Service latency or authorization                |
| Snapshot construction | Metadata size and history/checkpoint efficiency |
| File discovery        | Object count and metadata operations            |
| Storage reads         | Throughput, latency and connectivity            |
| Parquet decoding      | CPU and compression characteristics             |
| Shuffle               | Network, memory, disk spill                     |
| Aggregation           | CPU, memory and data skew                       |
| Result delivery       | Result size and client limits                   |

### **7.6 Failure sequence — inaccessible storage**

Azure StorageGovernanceComputeUserAzure StorageGovernanceComputeUser#chatgpt-mermaid-\_r_4dj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4dj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4dj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4dj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4dj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4dj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4dj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4dj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4dj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4dj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4dj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4dj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4dj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4dj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4dj\_ p{margin:0;}#chatgpt-mermaid-\_r_4dj\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_4dj\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4dj\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4dj\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4dj\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4dj\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4dj\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4dj\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4dj\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4dj\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4dj\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4dj\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_4dj\_ .labelText,#chatgpt-mermaid-\_r_4dj\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4dj\_ .loopText,#chatgpt-mermaid-\_r_4dj\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4dj\_ .sectionTitle,#chatgpt-mermaid-\_r_4dj\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4dj\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_4dj\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4dj\_ .noteText,#chatgpt-mermaid-\_r_4dj\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4dj\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4dj\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4dj\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4dj\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4dj\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4dj\_ .actor-man circle,#chatgpt-mermaid-\_r_4dj\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_4dj\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4dj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4dj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4dj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Diagnose Azure identity, RBAC and network policyQuery tableResolve authorized tableAccess context establishedRead dataRequest rejectedQuery fails

The fact that Unity Catalog can resolve a table does not guarantee successful underlying storage access.

Conversely, direct storage connectivity does not prove that a user is entitled to query the governed table.

## **8. Cloud comparisons and engineering decisions**

### **8.1 Azure, AWS and Google Cloud**

Databricks uses a similar logical platform model across its supported clouds.

The substantial differences are in cloud resources, identities, networking and storage mechanisms.

[image](https://www.google.com/s2/favicons?domain=https://azure.microsoft.com\&sz=32)

**Azure**

Azure subscription

VNet

Azure VMs

ADLS Gen2

[image](https://www.google.com/s2/favicons?domain=https://aws.amazon.com\&sz=32)

**AWS**

AWS account

VPC

EC2

Amazon S3

[image](https://www.google.com/s2/favicons?domain=https://cloud.google.com\&sz=32)

**GCP**

Cloud project

VPC

Cloud compute

GCS

Common Databricks platform capabilities

Spark · Photon · Delta Lake · Unity Catalog · Lakeflow

Databricks documents customer-cloud classic compute and platform-managed serverless compute for AWS and Google Cloud, analogous to the Azure model.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **8.2 Cloud resource comparison matrix**

| Responsibility           | Azure                       | AWS                   | Google Cloud            |
| ------------------------ | --------------------------- | --------------------- | ----------------------- |
| Cloud ownership boundary | Subscription                | AWS account           | Project / organization  |
| Virtual networking       | VNet                        | VPC                   | VPC                     |
| Classic infrastructure   | Azure VMs                   | EC2                   | Google Cloud compute    |
| Object storage           | ADLS Gen2                   | S3                    | Cloud Storage           |
| Storage URI              | `abfss://`                  | `s3://`               | `gs://`                 |
| Identity integration     | Entra ID / managed identity | IAM roles             | Service accounts / IAM  |
| Private connectivity     | Azure Private Link          | AWS PrivateLink       | Private Service Connect |
| Central governance       | Unity Catalog               | Unity Catalog         | Unity Catalog           |
| Managed execution        | Databricks serverless       | Databricks serverless | Databricks serverless   |

### **8.3 Cloud storage identity mechanisms**

Azure

AWS

GCP

Managed identity

IAM role

Service account

Unity Catalog storage credential

External location and governed data access

On AWS, storage credentials can reference IAM roles with an appropriate trust relationship and bucket permissions. On GCP, a common documented GCS integration uses a Databricks-generated Google service account that receives bucket-level IAM authorization.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



The Unity Catalog abstraction remains similar, but the cloud authentication implementations are different.

### **8.4 Private network connectivity across clouds**

| Direction                       | Azure                                    | AWS                                        | Google Cloud                             |
| ------------------------------- | ---------------------------------------- | ------------------------------------------ | ---------------------------------------- |
| User to workspace               | Azure Private Link                       | AWS PrivateLink                            | Private Service Connect                  |
| Classic compute to platform     | Supported back-end connectivity          | Classic PrivateLink options                | Classic compute PSC options              |
| Serverless to private resources | NCC/private endpoints                    | NCC/PrivateLink mechanisms                 | NCC/Outbound PSC                         |
| On-premises connectivity        | VPN / ExpressRoute and supported designs | VPN / Direct Connect and supported designs | VPN / Interconnect and supported designs |

Not every service, region or deployment supports every connectivity option.

AWS and GCP have their own account-level and regional private connectivity mechanisms; they should not be configured by mechanically copying Azure settings.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **8.5 SQL Server architecture comparison**

| SQL Server concept         | Databricks comparison                                                 |
| -------------------------- | --------------------------------------------------------------------- |
| Database instance          | Execution and service environment, but not a direct equivalent        |
| SQL Server process         | Spark/Photon execution components                                     |
| Database catalog           | Unity Catalog metadata and governance                                 |
| Database data files        | Analytical cloud data files                                           |
| SQL Server service account | Workload identity concepts                                            |
| Login and database user    | Platform identity and governed privileges                             |
| Firewall rules             | Workspace, compute and storage network policies                       |
| SQL Server Agent           | Lakeflow Jobs                                                         |
| Buffer pool                | Runtime caching and distributed memory                                |
| Transaction log            | Delta transaction protocol has related but different responsibilities |

The fundamental difference:

SQL Server commonly integrates database storage management and query execution within a relational engine architecture.

Databricks distributes those responsibilities across cloud storage, execution resources, governance and managed platform services.

### **8.6 Architecture selection matrix**

| Requirement                                    | Architecture to evaluate                                         |
| ---------------------------------------------- | ---------------------------------------------------------------- |
| Personal learning with synthetic data          | Free Edition serverless                                          |
| Private corporate workspace UI                 | Front-end private connectivity                                   |
| Custom classic networking and VM configuration | VNet-injected classic compute                                    |
| Managed execution with private ADLS access     | Serverless plus approved NCC design                              |
| Existing on-premises SQL Server                | Supported private connectivity and ingestion architecture        |
| Distinct production storage permissions        | Dedicated service identities and restricted credentials          |
| Shared organizational analytical catalog       | Shared regional metastore with explicit privileges               |
| Strong business-unit isolation                 | Workspace, catalog, credential, storage and network separation   |
| Cross-region recovery                          | Explicit regional DR architecture and tested dependency recovery |

### **8.7 Cost and operational trade-offs**

| Decision                       | Benefit                           | Trade-off                                         |
| ------------------------------ | --------------------------------- | ------------------------------------------------- |
| Private endpoints              | Private network access            | Endpoint configuration, DNS and consumption costs |
| Separate workspaces            | Operational isolation             | Increased administration                          |
| Dedicated storage identities   | Reduced privilege sharing         | More identity configuration                       |
| Serverless compute             | Reduced infrastructure management | Reduced low-level configuration access            |
| Classic compute                | More infrastructure control       | Capacity, networking and lifecycle management     |
| Central firewall               | Consistent egress policy          | Shared dependency and throughput constraints      |
| Separate regional environments | Disaster-recovery potential       | Replication and operational complexity            |

There is no single universally optimal architecture.

The correct architecture depends on workload, security requirements, regulatory obligations, recovery objectives and cost constraints.

## **9. Enterprise banking architecture and reliability scenarios**

### **9.1 Proposed production banking lakehouse**

**Corporate network**

Authorized administrators, engineers and finance analysts

Private workspace ingress

Databricks control plane

Production workspace · Jobs · Governance

Ingestion compute

Approved SQL Server connectivity and CDC processing

Analytics compute

Transformations and SQL warehouses

Bank-controlled ADLS storage

Bronze

Raw source events and CDC positions

Silver

Validated transactions, reference data and history

Gold

Reconciled and approved financial reporting

Unity Catalog · Identity separation · Private paths · Audit

The design separates operational ingestion from interactive reporting where appropriate.

This prevents an engineering investigation or exploratory query from unnecessarily sharing the exact same execution resources as a critical ingestion workload.

### **9.2 Source SQL Server connectivity**

For on-premises core banking SQL Server, an example architecture is:

```plaintext
On-premises banking network
    |
SQL Server
    |
Approved private network connection
    |
Azure enterprise network
    |
Supported Databricks ingestion compute
    |
ADLS landing
```

The design must establish:

- Database authentication.
- Database-level extraction permissions.
- Approved SQL Server endpoint and port.
- TLS identity validation.
- Routing and DNS.
- Source retention and CDC access.
- Throttling and source impact.
- Recoverable source checkpoints.

A private route to the database does not authorize unlimited extraction access.

### **9.3 Environment isolation**

| Boundary         | Development                     | UAT                      | Production                  |
| ---------------- | ------------------------------- | ------------------------ | --------------------------- |
| Workspace        | Development                     | Integration testing      | Approved execution          |
| Catalog          | Development                     | UAT                      | Production                  |
| Data             | Synthetic or approved test data | Controlled test datasets | Authorized operational data |
| Storage identity | Development-scoped              | UAT-scoped               | Production-scoped           |
| Job identity     | Development service             | UAT service              | Production service          |
| Network          | Development policy              | Test policy              | Approved production policy  |

Workspace separation must be supplemented by catalog bindings, identity separation and storage/network policy.

### **9.4 Enterprise identity design**

```plaintext
Engineer identity
    -> Develop notebooks
    -> Read synthetic fixtures

Deployment identity
    -> Deploy reviewed workflow
    -> Limited workflow management

Ingestion identity
    -> Access approved source
    -> Write approved Bronze objects

Transformation identity
    -> Read Bronze
    -> Modify approved Silver

Reporting identity
    -> Read approved Gold
```

Do not assign production storage ownership to every engineer merely to simplify notebook development.

### **9.5 Failure domains**

Task failure

An individual Spark processing unit

Worker failure

Tasks and local intermediate resources

Driver failure

Spark application coordination

Workspace dependency failure

Affected workspace operations

Regional disruption

Multiple regional service and data dependencies

Conceptual ranges of increasing potential impact. Real blast radius depends on workload isolation, dependencies and cloud service behavior.

A well-designed system prevents a small component failure from unnecessarily becoming a larger service disruption.

### **9.6 Storage failure versus compute failure**

| Scenario                        | Potential effect on durable Delta data                        |
| ------------------------------- | ------------------------------------------------------------- |
| One worker terminates           | Existing committed table generally remains                    |
| Entire Spark cluster terminates | Existing committed table generally remains                    |
| Driver fails during a write     | Must establish whether the transaction committed              |
| Storage credentials revoked     | Data can remain durable but become inaccessible               |
| Storage network path blocked    | Data can remain durable but become unreachable                |
| Erroneous table deletion        | Requires recovery according to object lifecycle and retention |
| Regional storage outage         | Availability depends on storage and recovery design           |

Availability and durability are different properties.

A table can be durable but temporarily unavailable.

### **9.7 Commit acknowledgement failure**

Recall our Lesson 06 lost-acknowledgement experiment.

Suppose the following sequence occurs:

```plaintext
1. Pipeline writes Delta changes.
2. Target transaction commits.
3. Compute or connection fails.
4. Orchestrator does not receive success.
5. Job is retried.
```

The retry must not blindly produce the same business effects again.

A platform-level retry is not a substitute for:

- Stable batch identity.
- Event deduplication.
- Idempotent writes.
- Durable source progress.
- Reconciliation after ambiguous outcomes.

We already verified these principles locally using M01. They will become essential when we move to actual Delta ingestion.

### **9.8 Data residency**

For a Singapore-based banking architecture, a regional deployment might evaluate:

```plaintext
Azure region:
    Southeast Asia

Primary data storage:
    Approved regional ADLS storage

Databricks workspace:
    Approved supported region
```

This is a proposed design starting point, not a verified statement of regulatory compliance or current regional feature availability.

A real data-residency review must examine:

- Source data.
- Data files.
- Query results.
- Workspace system data.
- Metadata.
- Logs and monitoring exports.
- AI-assisted features.
- Disaster-recovery copies.
- Cross-region network paths.
- Organizational support and access arrangements.

Selecting a workspace region alone is not sufficient to prove that every data category remains within an approved jurisdiction.

### **9.9 Shared responsibility model**

| Responsibility                    | Cloud provider                 | Databricks                 | Bank                                           |
| --------------------------------- | ------------------------------ | -------------------------- | ---------------------------------------------- |
| Physical cloud infrastructure     | Primary                        | Uses cloud services        | —                                              |
| Databricks control plane          | Cloud foundation               | Primary platform operation | Configure approved usage                       |
| Classic compute configuration     | Cloud infrastructure           | Runtime integration        | Select and govern resources                    |
| Serverless infrastructure         | Cloud foundation               | Primary management         | Configure workload and authorized connectivity |
| Data classification               | —                              | Provides capabilities      | Primary                                        |
| Runtime and feature compatibility | Infrastructure services        | Platform support           | Choose supported configuration                 |
| Unity Catalog permissions         | Cloud identity integration     | Governance capabilities    | Configure policy and grants                    |
| Customer ADLS permissions         | Storage/IAM services           | Credential integration     | Configure access                               |
| Financial correctness             | —                              | Processing capabilities    | Primary                                        |
| Recovery and retention design     | Infrastructure capabilities    | Platform recovery features | Define and test requirements                   |
| Security and compliance           | Shared infrastructure controls | Platform controls          | Verify overall workload compliance             |

This is a simplified engineering responsibility matrix, not a contractual allocation of legal responsibility.

### **9.10 Recovery calculation — network outage and CDC backlog**

Assume the bank receives:

- 2,000 transaction changes per second.
- A 30-minute network outage.
- A recovery processing rate of 5,000 changes per second.

Backlog:

\\[ B=2{,}000\times30\times60 \\]

\\[ B=3{,}600{,}000 \\]

During recovery, new events continue arriving.

Net backlog reduction:

\\[ R\_{\text{net}}=5{,}000-2{,}000=3{,}000 \\]

Catch-up time:

\\[ T=\frac{3{,}600{,}000}{3{,}000}=1{,}200\text{ seconds} \\]

\\[ T=20\text{ minutes} \\]

Total time from outage start to steady-state recovery:

\\[ 30+20=50\text{ minutes} \\]

### **Banking CDC recovery-capacity calculator**

Network outage duration

30 min

Incoming changes/second

2,000

Recovery processing capacity/second

5,000

Backlog

# **3.60M**

changes

Net catch-up time

# **20.0 min**

Total recovery time

## **50.0 min**

Net processing capacity

## **3,000**

changes/sec

Assumes constant rates, retained source history and no additional outage. Actual recovery also depends on source, network, storage and target capacity.

The business recovery objective must include infrastructure recovery as well as subsequent pipeline backlog processing.

## **10. Practical laboratories**

### **Laboratory 01 — Observe platform boundaries in Free Edition**

**Objective:** Discover what is observable from the actual workspace.

Run:

```sql
SELECT current_user(),
       current_catalog(),
       current_schema();
```

Inspect:

- Workspace navigation.
- Notebook compute selection.
- SQL warehouse.
- Catalog Explorer.
- Jobs and pipelines.
- Query History, where available.

Record the evidence.

| Architectural component                 | Observable from Free Edition? |
| --------------------------------------- | ----------------------------- |
| Workspace                               | Yes                           |
| Effective SQL user                      | Yes                           |
| Governed catalog and schema             | Yes, subject to permissions   |
| Managed volume                          | Yes                           |
| Delta table details                     | Yes                           |
| Actual execution profile                | Where exposed                 |
| Customer Azure VNet                     | No                            |
| Azure access connector resource         | No                            |
| Control-plane internal service topology | No                            |
| Individual serverless VM deployment     | Not generally exposed         |

The limitation is itself an important architectural lesson.

A managed abstraction deliberately hides infrastructure implementation details.

### **Laboratory 02 — Verify storage and compute separation**

Using the Lesson 07 baseline table:

```sql
SELECT COUNT(*)
FROM workspace.banking_dev.transactions_m01_baseline;
```

Expected:

```plaintext
100
```

Then inspect table metadata:

```sql
DESCRIBE DETAIL
workspace.banking_dev.transactions_m01_baseline;
```

Where your workspace allows:

1. Finish the notebook session.
2. Reconnect using available compute.
3. Query the persisted table.
4. Compare the result with the earlier result.
5. Recreate session-local variables if necessary.

Expected behavior:

```plaintext
Session-local variable:
    May require recreation

Persisted Delta table:
    Remains accessible under appropriate permissions
```

This is the experimental demonstration of data persistence independent from temporary execution state.

### **Laboratory 03 — Complete the M01 architecture trace**

Trace the original 100-record fixture through this path.

**Local source fixture**

transactions.jsonl

Upload through authorized workspace interface

Unity Catalog landing volume

**Serverless notebook compute**

Read, cast, classify and validate

Persisted Delta table

**SQL warehouse reconciliation**

100 transactions · Four expected reporting groups

Document:

- Which part stores data.
- Which part executes data operations.
- Which part provides governance.
- Which part coordinates the workload.
- Which identities are observable.
- Which network paths are documented rather than measured.

This aligns with the actual Lesson 08 practical requirement in our master roadmap.

### **Laboratory 04 — Build a local subnet-capacity model**

This exercise was actually executed locally using Python.

It models the documented two-subnet addressing requirement.

```python
from ipaddress import ip_network

def node_capacity(
    host_subnet,
    container_subnet,
    reserved=5
):
    host = ip_network(host_subnet)
    container = ip_network(container_subnet)

    assert host.version == 4
    assert container.version == 4
    assert not host.overlaps(container)

    host_capacity = (
        host.num_addresses - reserved
    )

    container_capacity = (
        container.num_addresses - reserved
    )

    return max(
        0,
        min(
            host_capacity,
            container_capacity
        )
    )
```

Regression assertions:

```python
assert node_capacity(
    "10.40.0.0/26",
    "10.40.0.64/26"
) == 59

assert node_capacity(
    "10.40.0.0/25",
    "10.40.0.128/25"
) == 123

assert node_capacity(
    "10.40.0.0/24",
    "10.40.1.0/24"
) == 251
```

Actual calculated output:

0150300450600/26/25/24/23

| Subnet pair | Actual local calculation |
| ----------- | ------------------------ |
| /26 + /26   | 59                       |
| /25 + /25   | 123                      |
| /24 + /24   | 251                      |
| /23 + /23   | 507                      |

These are calculated addressing capacities, not measured cloud provisioning limits.

### **Laboratory 05 — Implement a layered authorization model**

We also implemented and executed a small local Boolean authorization model.

```python
from dataclasses import dataclass, replace

@dataclass(frozen=True)
class AccessContext:
    identity: bool = True
    workspace_compute: bool = True
    catalog: bool = True
    credential: bool = True
    network: bool = True
    storage: bool = True

def is_access_allowed(context):
    return all(vars(context).values())
```

Verify successful simplified access:

```python
normal = AccessContext()

assert is_access_allowed(normal)
```

Simulate each required layer failing independently:

```python
for field in vars(normal):
    failed = replace(
        normal,
        **{field: False}
    )

    assert not is_access_allowed(failed)

    print(field, "DENIED")
```

Actual local results:

| Condition simulated            | Outcome          |
| ------------------------------ | ---------------- |
| All conditions satisfied       | Allowed by model |
| Invalid identity               | Denied           |
| No workspace or compute access | Denied           |
| Missing catalog authorization  | Denied           |
| Invalid storage credential     | Denied           |
| Blocked network                | Denied           |
| Storage authorization failure  | Denied           |

# **10 / 10 local assertions passed**

Actual execution in this lesson

Subnet capacity assertions

3 / 3

Simplified access model assertions

7 / 7

Tests validate the Python teaching models, not the real Azure, Unity Catalog or Databricks authorization engines.

These are software assertions, not a knowledge assessment.

### **Laboratory 06 — Design the enterprise VNet**

Proposed test architecture:

```plaintext
VNet address space:
    10.40.0.0/16

Dedicated host subnet:
    10.40.1.0/24

Dedicated container subnet:
    10.40.2.0/24

Separate endpoint subnet:
    10.40.3.0/27
```

Document:

- Required workspace subnet delegation.
- SCC connectivity.
- Approved egress path.
- Azure Private Link endpoints.
- Private DNS configuration.
- Storage network access.
- SQL Server connectivity.

Verify that planned subnets do not overlap and that the IP address capacity satisfies planned concurrent workloads.

This is a paper architecture exercise unless you have an approved Azure sandbox.

### **Laboratory 07 — Enterprise private endpoint diagnostics**

For an authorized test client on the relevant customer network, a DNS lookup could be performed using:

```bash
nslookup "$STORAGE_ACCOUNT.dfs.core.windows.net"
```

And:

```bash
nslookup "$STORAGE_ACCOUNT.blob.core.windows.net"
```

For a Windows test host, an approved connectivity check:

```powershell
Test-NetConnection `
    -ComputerName "$StorageAccount.dfs.core.windows.net" `
    -Port 443
```

Interpret the evidence carefully.

| Observation                     | Meaning                                             |
| ------------------------------- | --------------------------------------------------- |
| Resolved to expected private IP | DNS resolution is consistent with intended endpoint |
| TCP connection succeeded        | Transport path is reachable                         |
| TLS request succeeded           | Secure transport established                        |
| Authorized data read succeeded  | Required read access worked for that request        |

A successful test from a laptop or Azure VM does not prove the same connectivity from Databricks serverless compute.

Test from the actual intended execution environment through supported mechanisms.

### **Laboratory 08 — Test an authorized read and expected denial**

Only in a designated enterprise sandbox:

1. Create a synthetic test volume.
2. Grant the intended test principal read access.
3. Verify the authorized read.
4. Test with a deliberately separate principal lacking the required effective privilege.
5. Confirm that the unauthorized attempt fails.
6. Inspect relevant audit evidence.
7. Confirm that the authorized principal's access remains unchanged.

Do not modify production security policy or revoke shared storage credentials simply to demonstrate a failure.

If your Free Edition environment does not allow controlled multi-identity testing, document this laboratory as conceptual.

### **Laboratory 09 — Failure-domain tabletop exercise**

Use the following engineering scenario.

```plaintext
14:00 — CDC ingestion job is processing normally.
14:05 — Approved storage network path becomes unavailable.
14:10 — Ingestion job fails.
14:30 — Connectivity is restored.
```

Create a recovery runbook with these steps:

1. Establish which source boundary was last durably committed.
2. Verify whether the destination transaction committed.
3. Confirm that missing source history is still retained.
4. Restore the intended connectivity without weakening policy.
5. Restart or repair the workload.
6. Process the retained backlog.
7. Validate deduplication and ordering.
8. Reconcile counts and monetary totals.
9. Approve publication only when acceptance conditions are satisfied.

This exercise connects Lesson 08 network architecture with Lesson 06 checkpoint and replay semantics.

### **10.10 Which laboratory evidence is available?**

### **Lesson 08 implementation evidence**

Master roadmap Lesson 08 objectives

Verified

Azure and multi-cloud architecture documentation

Verified

Local subnet model

Executed

Local layered-access model

Executed

M01 fixtures and prior regression controls

Carried forward

Free Edition workspace execution

Pending your lab

Actual VNet and Private Link deployment

Design only

Actual Azure storage identity provisioning

Design only

Real network failure and recovery

Not executed

## **11. Troubleshooting, anti-patterns and production best practices**

### **11.1 Layered troubleshooting method**

When a Databricks operation fails, diagnose it according to architectural layer.

**1. Identity**

Is the caller valid and able to authenticate?

**2. Workspace and compute**

Is the workload authorized and execution available?

**3. Governance**

Does the effective identity have the required catalog permissions?

**4. Credential**

Is the approved cloud credential correctly configured?

**5. Network**

Does the actual compute environment reach the expected endpoint?

**6. Storage authorization**

Does the cloud identity have the required data operation permissions?

**7. Table and execution**

Can the engine resolve the snapshot and execute the operation correctly?

This is a diagnostic priority sequence rather than a rigid statement about the internal ordering of all platform checks.

### **11.2 Failure diagnosis matrix**

| Symptom                                          | Likely investigation                                                     |
| ------------------------------------------------ | ------------------------------------------------------------------------ |
| Cannot sign into workspace                       | Identity provider, account assignment, authentication policy             |
| Workspace loads but notebook cannot start        | Compute permission, quotas, provisioning and availability                |
| Classic worker allocation fails                  | VM capacity, vCPU quota and subnet addresses                             |
| Cluster startup stalls                           | Required connectivity, runtime initialization and platform status        |
| Table not found                                  | Catalog/schema context and metadata visibility                           |
| Permission denied on table                       | Effective workload identity and Unity Catalog privileges                 |
| ADLS returns HTTP 403                            | Storage authorization, firewall policy, credential or network perimeter  |
| Storage request times out                        | DNS, routing, firewall and endpoint connectivity                         |
| Blob accesses work but directory operations fail | DFS endpoint and hierarchical namespace operations                       |
| External location validation fails               | Credential scope, network access and applicable file-event configuration |
| Job works interactively but fails when scheduled | Different effective execution identity or task sharing mode              |
| Query fails after infrastructure restart         | Checkpoint, committed target state and retry semantics                   |

A `403 Forbidden` does not automatically mean the managed identity is missing a role.

Azure Storage networking restrictions can also reject a request. Use storage logs and deployment evidence to identify the actual cause.

### **11.3 Anti-pattern — unrestricted public storage access**

```plaintext
Allow all networks
    +
Broad shared access credentials
    +
Direct object storage access
```

This makes initial experimentation easier but creates significant governance and operational risk.

A better enterprise design establishes:

- Approved private or otherwise controlled network connectivity.
- Dedicated workload identities.
- Narrow storage scope.
- Governed table and volume access.
- Explicit audit and recovery procedures.

Do not use broad public access as a permanent workaround for private endpoint or DNS problems.

### **11.4 Anti-pattern — confusing a private endpoint with authorization**

Incorrect:

```plaintext
Private endpoint exists
therefore every storage request is secure and authorized.
```

Correct:

```plaintext
Private endpoint provides a connectivity mechanism.

Identity and policy determine permitted operations.
```

Private connectivity reduces exposure of a network path; it does not replace authentication or authorization.

### **11.5 Anti-pattern — assigning excessive storage roles**

Suppose a production transformation only needs one container.

Granting account-wide storage data ownership may exceed the required permissions and undermine intended separation between Bronze, Silver and Gold.

Prefer approved scopes and distinct credentials when required.

Be especially careful when a broad Azure role bypasses the finer-grained control you intended to achieve with directory ACLs.

### **11.6 Anti-pattern — running production jobs as an individual engineer**

Problems can arise when the engineer:

- Leaves the organization.
- Changes roles.
- Loses permissions.
- Has credentials revoked.
- Receives broader privileges than the pipeline should use.

Prefer a dedicated execution identity with explicit data and workspace permissions.

Separate the identity that deploys a job from the identity under which the job executes where appropriate.

### **11.7 Anti-pattern — assuming endpoint reachability from one network proves another**

For example:

```plaintext
Corporate laptop can reach ADLS.
Therefore Databricks serverless can reach ADLS.
```

This is incorrect.

The two environments may have different:

- Source networks.
- DNS configurations.
- Endpoint access.
- Firewall policies.
- Routing.
- Cloud authorization mechanisms.

Validate connectivity from the actual workload environment.

### **11.8 Anti-pattern — insufficient subnet planning**

A workspace with small dedicated subnets may initially support development workloads.

Later, several autoscaling jobs start concurrently and exhaust available addresses.

The correct engineering calculation includes:

- All concurrent compute resources.
- Drivers.
- Maximum scaling capacity.
- Operational reserves.
- Overlapping startup and termination transitions.
- Other applicable service and subscription limits.

Subnet IP capacity and cloud VM capacity are separate constraints.

### **11.9 Anti-pattern — storing critical state on ephemeral compute**

Never rely on a worker's temporary directory as the only copy of:

- CDC checkpoints.
- Accepted event history.
- Financial reconciliation controls.
- Source manifests.
- Required audit evidence.

Ephemeral storage is appropriate for intermediate computation, not authoritative durable workload state.

### **11.10 Anti-pattern — manually reading managed table files**

Directly reading all files from a Delta table's internal location can bypass the table's logical transaction snapshot.

That may reintroduce records removed by previous transactions or include files outside the intended active state.

Use:

```python
spark.table(
    "workspace.banking_dev.transactions_m01_baseline"
)
```

Rather than treating the underlying managed Parquet files as an unrelated directory of raw data.

### **11.11 Observability and production evidence**

| Layer                | Useful evidence sources                               |
| -------------------- | ----------------------------------------------------- |
| Platform management  | Workspace and account administration, job run history |
| Classic compute      | Compute event logs, metrics and available Spark UI    |
| Serverless compute   | Query profiles and supported workload diagnostics     |
| Azure networking     | Azure resource configuration, network diagnostics     |
| Cloud identity       | Entra logs and approved identity audit sources        |
| Storage              | Azure Storage diagnostic logs                         |
| Unity Catalog        | Applicable grants, lineage and audit information      |
| Delta                | Table details and transaction history                 |
| Business correctness | M01-style reconciliation and quality controls         |

The exact availability and retention of these diagnostics depend on plan, configuration, workload and permissions.

### **11.12 Production readiness checklist**

Before deploying the proposed banking architecture:

- Verify workspace and metastore region.
- Define administrative and data ownership boundaries.
- Select appropriate classic or serverless compute.
- Establish approved network connectivity.
- Validate classical subnet capacity where applicable.
- Configure supported private access paths.
- Verify private endpoint approval and DNS.
- Separate human and workload identities.
- Restrict storage credentials and external locations.
- Bind production resources to appropriate workspaces where required.
- Establish data retention and audit policies.
- Verify source CDC recovery requirements.
- Preserve durable checkpoint state.
- Test authorized and unauthorized access.
- Test connectivity failure recovery.
- Verify business reconciliation before publication.

## **12. Key takeaways, official references and next lesson**

### **12.1 Essential architectural knowledge**

| Architecture component   | Most important lesson                                                            |
| ------------------------ | -------------------------------------------------------------------------------- |
| Databricks account       | Organizational administration boundary                                           |
| Workspace                | Collaboration and workload execution environment                                 |
| Control plane            | Coordinates platform operations                                                  |
| Classic compute plane    | Processing resources in the customer cloud environment                           |
| Serverless compute plane | Processing resources managed by Databricks                                       |
| Storage                  | Durable state independent of temporary compute                                   |
| VNet injection           | Integrates classic compute into customer-controlled Azure networking             |
| SCC                      | Establishes classic management connectivity without requiring public node IPs    |
| Private Link             | Provides private paths to supported service resources                            |
| NCC                      | Manages supported serverless outbound connectivity                               |
| Entra ID                 | Establishes human and workload identities                                        |
| Managed identity         | Supports Azure authentication without application-managed long-lived credentials |
| Access connector         | Integrates managed identities with Databricks                                    |
| Storage credential       | Represents a cloud storage authentication mechanism                              |
| External location        | Associates an approved path with a credential                                    |
| Unity Catalog            | Governs access to data and related objects                                       |
| Delta Lake               | Maintains transactional analytical table state                                   |

### **12.2 Complete mental model**

Who is making the request?

Identity and authentication

Who coordinates the request?

Control plane

Is the requested data access permitted?

Unity Catalog and cloud storage authorization

Where and how is the workload executed?

Classic or serverless compute

Where does durable data reside?

Delta Lake on governed cloud object storage

If you retain this model, you will have a strong foundation for troubleshooting future Databricks workloads.

### **12.3 Official references**

The cloud-specific architecture and networking behavior was checked against official documentation on December 26, 2026.

**Azure Databricks architecture**

1. [Azure Databricks high-level architecture](https://learn.microsoft.com/azure/databricks/getting-started/high-level-architecture?utm_source=chatgpt.com)
2. [Classic compute plane networking](https://learn.microsoft.com/azure/databricks/security/network/classic/?utm_source=chatgpt.com)
3. [VNet injection](https://learn.microsoft.com/en-us/azure/databricks/security/network/classic/vnet-inject?utm_source=chatgpt.com)
4. [Secure Cluster Connectivity](https://learn.microsoft.com/azure/databricks/security/network/classic/secure-cluster-connectivity?utm_source=chatgpt.com)
5. [Azure Databricks Private Link concepts](https://learn.microsoft.com/en-us/azure/databricks/security/network/concepts/private-link?utm_source=chatgpt.com)
6. [Serverless compute networking](https://learn.microsoft.com/en-us/azure/databricks/security/network/serverless-network-security?utm_source=chatgpt.com)
7. [Serverless outbound private connectivity](https://learn.microsoft.com/en-us/azure/databricks/security/network/serverless-network-security/serverless-private-link?utm_source=chatgpt.com)

**Identity and governance**

8. [OAuth machine-to-machine authentication](https://learn.microsoft.com/azure/databricks/dev-tools/auth/oauth-m2m?utm_source=chatgpt.com)
9. [Azure managed identities with Unity Catalog](https://learn.microsoft.com/en-us/azure/databricks/data-governance/unity-catalog/azure-managed-identities?utm_source=chatgpt.com)
10. [Connect ADLS Gen2 to Unity Catalog](https://learn.microsoft.com/azure/databricks/connect/unity-catalog/cloud-storage/external-locations-adls?utm_source=chatgpt.com)
11. [CREATE EXTERNAL LOCATION](https://learn.microsoft.com/en-us/azure/databricks/sql/language-manual/sql-ref-syntax-ddl-create-location?utm_source=chatgpt.com)
12. [Job identities and permissions](https://learn.microsoft.com/en-us/azure/databricks/jobs/privileges?utm_source=chatgpt.com)

**Azure Storage**

13. [ADLS access-control model](https://learn.microsoft.com/en-us/azure/storage/blobs/data-lake-storage-access-control-model?utm_source=chatgpt.com)
14. [Azure Storage private endpoints](https://learn.microsoft.com/en-us/azure/storage/common/storage-private-endpoints?utm_source=chatgpt.com)
15. [Azure Storage network security best practices](https://learn.microsoft.com/en-us/troubleshoot/azure/azure-storage/blobs/networking/best-practices-for-storage-network-security?utm_source=chatgpt.com)

**Multi-cloud architecture**

16. [Databricks on AWS architecture](https://docs.databricks.com/aws/en/getting-started/high-level-architecture/?utm_source=chatgpt.com)
17. [Databricks on Google Cloud architecture](https://docs.databricks.com/gcp/en/getting-started/high-level-architecture?utm_source=chatgpt.com)
18. [AWS S3 external locations](https://docs.databricks.com/aws/en/connect/unity-catalog/cloud-storage/s3?utm_source=chatgpt.com)
19. [Google Cloud Storage external locations](https://docs.databricks.com/gcp/en/connect/unity-catalog/cloud-storage/external-locations-gcs?utm_source=chatgpt.com)

**Learning environment**

20. [Databricks Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com)
21. [DBFS and modern file storage guidance](https://learn.microsoft.com/azure/databricks/dbfs/?utm_source=chatgpt.com)
22. [Databricks Certified Data Engineer Associate](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com)

### **12.4 Lesson completion checklist**

### **Lesson 08 — Learning and practical progress**

12/14

Account, workspace and metastore boundaries

Control plane responsibilities

Classic and serverless compute architecture

Compute provisioning and lifecycle

VNet injection and subnet sizing

Secure Cluster Connectivity

Private Link and NCC architecture

Identity and authorization mechanisms

Managed identities and access connectors

Storage credentials and external locations

Azure, AWS and GCP comparison

Banking failure domains and recovery

Free Edition workspace inspection

M01 persisted-table and reconciliation laboratory

Technical coverage is recorded separately from unverified workspace exercises. This is a progress checklist, not a knowledge assessment.

### **12.5 Master roadmap progress**

Lessons covered

# **8 / 80**

10% of roadmap

Milestones completed

# **1 / 12**

8.33% of milestones

**Phase 01 — Data Engineering Fundamentals**

M01 completed

**Phase 02 — Databricks Platform Fundamentals**

Lessons 07–08 covered · M02 in progress

The next major milestone, **M02 — Workspace**, remains scheduled for Lesson 12.

For this lesson, the actual executed evidence is the local subnet-capacity and simplified authorization model with ten passing assertions. We carried forward the existing M01 banking fixtures and control totals without changing them. The Databricks, networking and Azure provisioning laboratories are prepared but have not been executed against a live enterprise account.

The master roadmap file remains unchanged.

# **Next Lesson**

Phase 02 · Lesson 09 / 80

# **Workspace, Notebooks, Git Folders & Databricks Utilities**

We will move from platform infrastructure into the daily development workflow of a Databricks data engineer.

**Upcoming technical topics**

- Workspace object and file hierarchy.
- Notebook execution and session state.
- Python and SQL language magics.
- SparkSession lifecycle.
- Notebook-to-notebook execution.
- Notebook parameters and widgets.
- Databricks Utilities.
- `dbutils.fs`, `dbutils.widgets` and secret access concepts.
- Workspace files versus Unity Catalog volumes.
- Notebook-scoped dependencies.
- Git folders, branches, commits and source control.
- Reproducible execution from a clean session.
- M01 banking notebook development.
- Enterprise development and deployment practices.
- Practical Free Edition laboratories.

&#x20;Copy Lesson 09 promptStart Lesson 09&#x20;
